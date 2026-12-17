// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "dsp/drum_engine.h"
#include "modulation/params/drum_params.h"

namespace dr1 {
constexpr bool detailApplies(DrumEngine::Model m, int id) {
	using namespace deluge::modulation::params;
	using enum DrumEngine::Model;
	switch (id) {
	case UNPATCHED_DR1_KICKALL_TUNE:
	case UNPATCHED_DR1_KICKALL_TIME: return m == Kickall;
	case UNPATCHED_DR1_ACCENT: return m != Kickall && m < Count;
	case UNPATCHED_DR1_STRIKE_TIME: return m >= Clap && m <= Conga;
	case UNPATCHED_DR1_FREQUENCY: return m == Kick || m == Snare || m == SynthKick || m == SynthSnare;
	default: return false;
	}
}

// Step from the actual pitch. Saved values and automation remain linear in Hz.
inline int32_t stepKickallTune(int32_t raw, int32_t offset) {
	if (!offset) return raw;
	constexpr float low = Kickall::tuneHz(-1);
	constexpr float high = Kickall::tuneHz(1);
	const float fraction = std::clamp<int32_t>(offset, -96, 96) / 96.f;
	const float next = Kickall::tuneHz(raw * 0x1p-31f) * std::pow(high / low, fraction);
	// Allow for accumulated float rounding across the 96 steps.
	if (next <= low + 0.001f) return INT32_MIN;
	if (next >= high - 0.001f) return INT32_MAX;
	return Kickall::tuneRaw(next);
}

constexpr int32_t pitchRaw(int32_t step) {
	return step == 48 ? INT32_MAX : int32_t(int64_t(step) * (int64_t{1} << 31) / 48);
}

constexpr int32_t pitchDetent(int32_t raw) {
	return int32_t((int64_t(raw) * 48 + (int64_t{1} << 30)) >> 31);
}

// Keep the full resolution of automation and MIDI input between encoder detents.
template <typename Params>
float pitchValue(DrumEngine::Model model, Params* values) {
	using namespace deluge::modulation::params;
	if (model == DrumEngine::Model::Kickall) return values->getValue(UNPATCHED_DR1_KICKALL_TUNE) * 0x1p-31f;
	if (detailApplies(model, UNPATCHED_DR1_FREQUENCY)) return values->getValue(UNPATCHED_DR1_FREQUENCY) * 0x1p-31f;
	return 0;
}
} // namespace dr1
