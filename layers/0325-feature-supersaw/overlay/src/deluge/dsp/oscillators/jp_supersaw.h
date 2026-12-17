// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "supersaw.h"
#include <cmath>

namespace deluge::dsp {

// Both variants share the six phases. Only JP needs the filter and decimator history.
struct SawStack {
	Supersaw::SidePhases sides = Supersaw::sidePhasesFrom(0);
	float low = 0;
	float previous = 0;

	// Seven raw 24-bit ramps at twice the Deluge rate. Detune ratios from the 39C3
	// SuperSaw slide. The knob curves, gain compensation and filters are local choices.
	void renderJP(int32_t* out, int32_t frames, uint32_t increment, int32_t detune, int32_t mix,
	              uint32_t& centre) {
		constexpr int offsets[] = {128, -128, 816, -824, 1408, -1440};
		const float amount = 0.5f + detune * 0x1p-31f;
		const float level = 0.5f + mix * 0x1p-32f;
		const float gain = 0.25f / std::sqrt(1.f + 6.f * level * level);
		// Store the 24-bit phase in the high bits so unsigned addition wraps naturally.
		const uint32_t pitch = (increment + 256u) >> 9;
		const float depth = pitch * (0.11f / 1440.f) * amount * amount;
		std::array<uint32_t, 6> steps;
		for (size_t i = 0; i < sides.size(); ++i) {
			steps[i] = uint32_t(float(pitch) + offsets[i] * depth + 0.5f) << 8;
		}

		// One-pole high-pass near 0.7 times the fundamental, before 2:1 decimation.
		const float g = 0.7f * 3.14159265f * pitch * 0x1p-24f;
		const float coefficient = g / (1.f + g);
		auto tick = [&]() {
			centre += pitch << 8;
			int32_t sum = 0;
			for (size_t i = 0; i < sides.size(); ++i) {
				sides[i] += steps[i];
				sum += int32_t(sides[i]) >> 8;
			}
			const float input = (float(int32_t(centre) >> 8) + level * sum) * 256.f;
			const float residual = input - low;
			const float change = coefficient * residual;
			low += 2.f * change;
			return residual - change;
		};
		for (int32_t i = 0; i < frames; ++i) {
			const float a = tick();
			const float b = tick();
			const float value = (previous + 2.f * a + b) * (0.25f * gain);
			previous = b;
			out[i] = int32_t(std::clamp(value, -0x1p31f, 0x1.fffffep30f));
		}
	}
};

} // namespace deluge::dsp
