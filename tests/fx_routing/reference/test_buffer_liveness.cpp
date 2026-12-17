// SPDX-License-Identifier: GPL-3.0-or-later
#include "model/fx_routing/compile.h"
#include "model/fx_routing/routing_state.h"
#include "processing/fx_routing/execute.h"
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <span>

// Firmware's printf macro must not rewrite the host diagnostic below.
#undef printf

using namespace deluge::fx_routing;

namespace {
constexpr std::array<Cable, 9> possible{{
    {{1, Port::Output}, {2, Port::Input}, 0, false},
    {{1, Port::Output}, {3, Port::Input}, 0, false},
    {{1, Port::Output}, {4, Port::Input}, 0, false},
    {{2, Port::Output}, {3, Port::Input}, 0, false},
    {{2, Port::Output}, {4, Port::Input}, 0, false},
    {{3, Port::DelayMix}, {2, Port::Input}, 0, false},
    {{3, Port::DelayWet}, {2, Port::Input}, 0, false},
    {{3, Port::DelayMix}, {4, Port::Input}, 0, false},
    {{3, Port::DelayWet}, {4, Port::Input}, 0, false},
}};

StereoSample referenceNode(const Patch& patch, Endpoint endpoint, StereoSample input) {
	if (endpoint.module == kInputId) return input;
	StereoSample sum{};
	for (unsigned i = 0; i < patch.cableCount; ++i) {
		const auto& cable = patch.cables[i];
		if (cable.to.module != endpoint.module || cable.muted) continue;
		const auto value = referenceNode(patch, cable.from, input);
		sum.l += value.l;
		sum.r += value.r;
	}
	if (endpoint.module == kEqualizerId) return {sum.l / 2, sum.r / 2};
	if (endpoint.module == kDelayId) {
		const StereoSample wet{sum.l / 4, sum.r / 4};
		return endpoint.port == Port::DelayWet ? wet : StereoSample{sum.l + wet.l, sum.r + wet.r};
	}
	return sum;
}
} // namespace

int main() {
	unsigned checked = 0, defaultBuffers = 0;
	for (unsigned mask = 1; mask < (1u << possible.size()); ++mask) {
		for (unsigned muted = 0; muted < 2; ++muted) {
			Patch patch = RoutingState::fixedRenderPatch();
			patch.cableCount = 0;
			for (unsigned i = 0; i < possible.size(); ++i) {
				if (!(mask & (1u << i))) continue;
				auto cable = possible[i];
				cable.muted = muted && i % 3 == 1;
				patch.cables[patch.cableCount++] = cable;
			}
			Plan plan{};
			if (compile(patch, plan) != deluge::fx_routing::Error::None) continue;
			++checked;
			if (plan.defaultRoute) defaultBuffers = plan.buffers;
			for (unsigned i = 0; i < plan.count; ++i) {
				const auto& op = plan.instructions[i];
				if (op.op == Op::Add || op.op == Op::Equalize || op.op == Op::Delay)
					assert(op.input != op.output);
				if (op.op == Op::Delay) assert(op.wet != op.input && op.wet != op.output);
			}
			for (size_t size : {size_t{1}, size_t{7}, size_t{128}}) {
				std::array<StereoSample, SSI_TX_BUFFER_NUM_SAMPLES> samples{}, expected{};
				std::array<StereoSample, (kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES> scratch{};
				for (size_t i = 0; i < size; ++i) {
					samples[i] = {static_cast<int32_t>(113 + i * 7), -static_cast<int32_t>(319 + i * 11)};
					expected[i] = referenceNode(patch, {kOutputId, Port::Input}, samples[i]);
				}
				GainRamps gains;
				gains.sync(plan);
				assert(execute(plan, std::span(samples).first(size), scratch, gains,
				               [](auto audio) { for (auto& s : audio) { s.l /= 2; s.r /= 2; } },
				               [](auto audio, auto wet) {
					               for (size_t i = 0; i < audio.size(); ++i) {
						               wet[i] = {audio[i].l / 4, audio[i].r / 4};
						               audio[i].l += wet[i].l; audio[i].r += wet[i].r;
					               }
				               }));
				for (size_t i = 0; i < size; ++i)
					assert(samples[i].l == expected[i].l && samples[i].r == expected[i].r);
			}
		}
	}
	assert(checked == 502 && defaultBuffers > 0);
	std::printf("checked %u valid graph/mute combinations; default uses %u buffers\n", checked, defaultBuffers);
}
