// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "definitions.h"
#include "dsp/stereo_sample.h"
#include "model/fx_routing/patch.h"
#include "processing/fx_routing/transition.h"
#include "processing/fx_routing/control_runtime.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <utility>
#include <type_traits>

namespace deluge::fx_routing {
// Test builds can force Default through the general executor when scratch is
// available. Production always keeps the original straight-line Default path.
constexpr bool useLegacyDefault(bool defaultReady, bool forceGeneral, bool scratchAvailable) {
	return defaultReady && (!forceGeneral || !scratchAvailable);
}
// Equalizer and delay callbacks must write only to their assigned outputs.
// The input and scratch storage must not overlap.
template <class Equalize, class Delay, class Stutter, class ModFX, class ReverbSend, class ReverbBus,
          class Saturation, class Filters, class BitReduction, class LevelPan, class Compressor, class Recorder>
bool execute(const Plan& plan, std::span<StereoSample> input, std::span<StereoSample> scratch, GainRamps& gains,
             Equalize&& equalize, Delay&& delay, Stutter&& stutter, ModFX&& modfx, ReverbSend&& reverbSend,
	             ReverbBus&& reverbBus, Saturation&& saturation, Filters&& filters, BitReduction&& bitReduction,
	             LevelPan&& levelPan, Compressor&& compressor, Recorder&& recorder, ControlRuntime* control = nullptr) {
	if (input.size() > SSI_TX_BUFFER_NUM_SAMPLES || plan.buffers == 0 || plan.buffers > kMaxBuffers
	    || scratch.size() < (plan.buffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES) return false;
	if (plan.hasControl && (!control || !std::is_invocable_v<Equalize, std::span<StereoSample>, const ControlRuntime*>)) return false;
	if (control) control->beginSegment(plan);
	std::array<std::span<StereoSample>, kMaxBuffers> slots{};
	slots[0] = input;
	for (size_t n = 1; n < plan.buffers; ++n)
		slots[n] = scratch.subspan((n - 1) * SSI_TX_BUFFER_NUM_SAMPLES, input.size());
	auto clamp = [](int64_t x) { return static_cast<int32_t>(std::clamp<int64_t>(x, INT32_MIN, INT32_MAX)); };
	for (size_t i = 0; i < plan.count; ++i) {
		const Instruction& op = plan.instructions[i];
		switch (op.op) {
		case Op::Lfo:
			if (!control || op.input >= kMaxModules || !control->render(op.input, op.moduleId, static_cast<uint32_t>(op.gainQ27), input.size(),
			                                                        plan.lfoRates[op.input], plan.lfoShapes[op.input])) return false;
			break;
		case Op::Constant:
			if (!control || !control->setConstant(op.input, op.gainQ27)) return false;
			break;
		case Op::ControlAdd:
			if (!control || (!op.muted && !control->add(op.input, op.gainQ27, op.destination.port))) return false;
			break;
		case Op::Clear: {
			const size_t begin = i + 1;
			size_t end = begin;
			while (end < plan.count && plan.instructions[end].op == Op::Add) ++end;
			for (size_t frame = 0; frame < input.size(); ++frame) {
				int64_t left = 0, right = 0;
				for (size_t n = begin; n < end; ++n) {
					const auto& cable = plan.instructions[n];
					auto sample = slots[cable.input][frame];
					int32_t gain = gains.next(n);
					if (isMonoPort(cable.source.port)) {
						const int32_t mono = isRightPort(cable.source.port) ? sample.r : sample.l;
						const int64_t value = (static_cast<int64_t>(mono) * gain) >> 27;
						if (isRightPort(cable.destination.port)) right += value;
						else left += value;
					}
					else {
						left += (static_cast<int64_t>(sample.l) * gain) >> 27;
						right += (static_cast<int64_t>(sample.r) * gain) >> 27;
					}
				}
				slots[op.output][frame] = {clamp(left), clamp(right)};
			}
			i = end - 1;
			break;
		}
		case Op::Add: break;
		case Op::Equalize:
			std::copy(slots[op.input].begin(), slots[op.input].end(), slots[op.output].begin());
			if constexpr (std::is_invocable_v<Equalize, std::span<StereoSample>, const ControlRuntime*>)
				equalize(slots[op.output], control);
			else equalize(slots[op.output]);
			break;
		case Op::Delay:
			std::copy(slots[op.input].begin(), slots[op.input].end(), slots[op.output].begin());
			delay(slots[op.output], slots[op.wet]);
			break;
		case Op::Stutter:
			std::copy(slots[op.input].begin(), slots[op.input].end(), slots[op.output].begin());
			stutter(slots[op.output]);
			break;
		case Op::ModFX:
			std::copy(slots[op.input].begin(), slots[op.input].end(), slots[op.output].begin());
			if (op.wet != kNoBuffer) std::fill(slots[op.wet].begin(), slots[op.wet].end(), StereoSample{});
			modfx(slots[op.output], op.wet == kNoBuffer ? std::span<StereoSample>{} : slots[op.wet]);
			break;
		case Op::ReverbSend:
			std::copy(slots[op.input].begin(), slots[op.input].end(), slots[op.output].begin());
			reverbSend(slots[op.output]);
			break;
		case Op::ReverbBus:
			reverbBus(slots[op.input]);
			break;
		case Op::Recorder:
			recorder(slots[op.input]);
			break;
		case Op::Saturation:
		case Op::Filters:
		case Op::BitReduction:
		case Op::LevelPan:
		case Op::Compressor:
			std::copy(slots[op.input].begin(), slots[op.input].end(), slots[op.output].begin());
			if (op.op == Op::Saturation) saturation(slots[op.output]);
			else if (op.op == Op::Filters) filters(slots[op.output]);
			else if (op.op == Op::BitReduction) bitReduction(slots[op.output]);
			else if (op.op == Op::LevelPan) levelPan(slots[op.output]);
			else compressor(slots[op.output]);
			break;
		case Op::Finish:
			std::copy(slots[op.input].begin(), slots[op.input].end(), input.begin());
			break;
		}
	}
	return true;
}

template <class Equalize, class Delay, class Stutter, class ModFX, class ReverbSend, class ReverbBus,
          class Saturation, class Filters, class BitReduction, class LevelPan, class Compressor>
bool execute(const Plan& plan, std::span<StereoSample> input, std::span<StereoSample> scratch, GainRamps& gains,
             Equalize&& equalize, Delay&& delay, Stutter&& stutter, ModFX&& modfx, ReverbSend&& reverbSend,
             ReverbBus&& reverbBus, Saturation&& saturation, Filters&& filters, BitReduction&& bitReduction,
             LevelPan&& levelPan, Compressor&& compressor) {
	for (unsigned i = 0; i < plan.count; ++i) if (plan.instructions[i].op == Op::Recorder) return false;
	return execute(plan, input, scratch, gains, std::forward<Equalize>(equalize), std::forward<Delay>(delay),
	               std::forward<Stutter>(stutter), std::forward<ModFX>(modfx), std::forward<ReverbSend>(reverbSend),
	               std::forward<ReverbBus>(reverbBus), std::forward<Saturation>(saturation), std::forward<Filters>(filters),
	               std::forward<BitReduction>(bitReduction), std::forward<LevelPan>(levelPan), std::forward<Compressor>(compressor), [](auto) {});
}

// Older callers cannot run nodes for which they have not supplied processors.
template <class Equalize, class Delay, class Stutter, class ModFX, class ReverbSend, class ReverbBus,
          class Saturation, class Filters, class BitReduction>
bool execute(const Plan& plan, std::span<StereoSample> input, std::span<StereoSample> scratch, GainRamps& gains,
             Equalize&& equalize, Delay&& delay, Stutter&& stutter, ModFX&& modfx, ReverbSend&& reverbSend,
             ReverbBus&& reverbBus, Saturation&& saturation, Filters&& filters, BitReduction&& bitReduction,
             ControlRuntime* control = nullptr) {
	for (unsigned i = 0; i < plan.count; ++i)
		if (plan.instructions[i].op == Op::LevelPan || plan.instructions[i].op == Op::Compressor
		    || plan.instructions[i].op == Op::Recorder) return false;
	return execute(plan, input, scratch, gains, std::forward<Equalize>(equalize), std::forward<Delay>(delay),
	               std::forward<Stutter>(stutter), std::forward<ModFX>(modfx), std::forward<ReverbSend>(reverbSend),
	               std::forward<ReverbBus>(reverbBus), std::forward<Saturation>(saturation), std::forward<Filters>(filters),
	               std::forward<BitReduction>(bitReduction), [](auto) {}, [](auto) {}, [](auto) {}, control);
}

// Pre-FX operations are not usable until a caller supplies their real processors.
template <class Equalize, class Delay, class Stutter, class ModFX, class ReverbSend, class ReverbBus>
bool execute(const Plan& plan, std::span<StereoSample> input, std::span<StereoSample> scratch, GainRamps& gains,
             Equalize&& equalize, Delay&& delay, Stutter&& stutter, ModFX&& modfx, ReverbSend&& reverbSend,
             ReverbBus&& reverbBus) {
	for (unsigned i = 0; i < plan.count; ++i)
		if (plan.instructions[i].op == Op::Saturation || plan.instructions[i].op == Op::Filters
		    || plan.instructions[i].op == Op::BitReduction) return false;
	return execute(plan, input, scratch, gains, std::forward<Equalize>(equalize), std::forward<Delay>(delay),
	               std::forward<Stutter>(stutter), std::forward<ModFX>(modfx), std::forward<ReverbSend>(reverbSend),
	               std::forward<ReverbBus>(reverbBus), [](auto) {}, [](auto) {}, [](auto) {});
}

// Existing callers cannot execute a reverb-bearing plan until they supply both
// callbacks. Check before touching audio or invoking any processor.
template <class Equalize, class Delay, class Stutter, class ModFX>
bool execute(const Plan& plan, std::span<StereoSample> input, std::span<StereoSample> scratch, GainRamps& gains,
             Equalize&& equalize, Delay&& delay, Stutter&& stutter, ModFX&& modfx) {
	for (unsigned i = 0; i < plan.count; ++i)
		if (plan.instructions[i].op == Op::ReverbSend || plan.instructions[i].op == Op::ReverbBus
		    || (plan.instructions[i].op == Op::ModFX && plan.instructions[i].wet != kNoBuffer)) return false;
	return execute(plan, input, scratch, gains, std::forward<Equalize>(equalize), std::forward<Delay>(delay),
	               std::forward<Stutter>(stutter), [&](auto audio, auto) { modfx(audio); }, [](auto) {}, [](auto) {});
}

template <class Equalize, class Delay, class Stutter>
bool execute(const Plan& plan, std::span<StereoSample> input, std::span<StereoSample> scratch, GainRamps& gains,
             Equalize&& equalize, Delay&& delay, Stutter&& stutter) {
	for (unsigned i = 0; i < plan.count; ++i) if (plan.instructions[i].op == Op::ModFX) return false;
	return execute(plan, input, scratch, gains, std::forward<Equalize>(equalize), std::forward<Delay>(delay),
	               std::forward<Stutter>(stutter), [](auto) {});
}

// Callers that have no Stutter processor must reject such a plan, not silently bypass it.
template <class Equalize, class Delay>
bool execute(const Plan& plan, std::span<StereoSample> input, std::span<StereoSample> scratch, GainRamps& gains,
             Equalize&& equalize, Delay&& delay) {
	for (unsigned i = 0; i < plan.count; ++i)
		if (plan.instructions[i].op == Op::Stutter || plan.instructions[i].op == Op::ModFX) return false;
	return execute(plan, input, scratch, gains, std::forward<Equalize>(equalize), std::forward<Delay>(delay), [](auto) {});
}

inline void applyTransitionGain(std::span<StereoSample> audio, Transition& transition) {
	if (transition.stage() == Transition::Stage::Stable) return;
	for (auto& sample : audio) {
		const int32_t gain = transition.nextGain();
		sample.l = static_cast<int32_t>((static_cast<int64_t>(sample.l) * gain) >> 16);
		sample.r = static_cast<int32_t>((static_cast<int64_t>(sample.r) * gain) >> 16);
	}
}
} // namespace deluge::fx_routing
