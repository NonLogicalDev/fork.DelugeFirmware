// SPDX-License-Identifier: GPL-3.0-or-later
// Adapted from VCVRack/Befaco src/Kickall.cpp and src/plugin.hpp,
// 5774d41468be885902ea3bdd399f0872996b98a2. Copyright 2019-2021 VCV and contributors.
// Deluge supplies the gate, tuned fundamental and gain. Use eight substeps
// and a fixed decimator instead of Rack's 8x ChowDSP oversampler.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace dr1 {
struct Kickall {
	// Rack's Tune knob is linear in Hz. Transpose and note tracking act on this frequency.
	static constexpr float centerHz = 75.4855f;
	static constexpr float halfRangeHz = 47.9855f;
	static constexpr float tuneHz(float position) { return centerHz + halfRangeHz * position; }
	static constexpr int32_t tuneRaw(float hz) {
		const float position = std::clamp((hz - centerHz) / halfRangeHz, -1.0f, 1.0f);
		return position == 1.0f ? INT32_MAX : int32_t(position * 0x1p31f);
	}

	struct Controls {
		float fundamental, bend, pitchStep, volumeStep, shape;
		void prepare(float f, float sweep, float color, float decay, uint8_t time) {
			fundamental = f;
			bend = (10000.0f / 44100.0f) * sweep * sweep * sweep;
			const float t = std::min(time * 0.02f, 1.0f);
			pitchStep = 1.0f / (44100.0f * (0.0075f + 0.9925f * t));
			volumeStep = std::exp2(-decay * 5.7369656f) / (44100.0f * 0.075f);
			const float s = color * 0.99f;
			shape = 4.0f * s / ((1.0f - s) * (1.0f - s));
		}
	};
	float phase, pitch, volume, carry, nextCarry;

	static float sine(float phase) {
		const float x = phase - 0.5f;
		const float x2 = x * x;
		return x * (-6.283185307f + x2 * (33.19863968f - 32.44191367f * x2))
		       / (1.0f + x2 * (1.296008659f + 0.7028072946f * x2));
	}
	static float cube(float x) { return x * x * x; }

	float next(const Controls& c, uint32_t age) {
		const bool rising = age < 441;
		volume = rising ? float(age + 1) / 441.0f : std::max(0.0f, volume - c.volumeStep);
		const bool sweepAttack = age < 73;
		pitch = sweepAttack ? std::min(1.0f, float(age + 1) / (0.00165f * 44100.0f))
		                    : std::max(0.0f, pitch - c.pitchStep);
		const float step = 0.125f * (c.fundamental + c.bend * (sweepAttack ? pitch : cube(pitch)));
		float samples[8];
		for (float& sample : samples) {
			phase += step;
			if (phase >= 1.0f) phase -= 1.0f;
			const float x = sine(phase);
			sample = x * (1.0f + c.shape) / (1.0f + std::abs(x) * c.shape);
		}
		// Three cascaded eight-sample averages, evaluated only at the output rate.
		const auto& [s0, s1, s2, s3, s4, s5, s6, s7] = samples;
		const float filtered = carry + 36 * s0 + 28 * s1 + 21 * s2 + 15 * s3 + 10 * s4 + 6 * s5 + 3 * s6 + s7;
		carry = nextCarry + 28 * s0 + 36 * s1 + 42 * s2 + 46 * s3 + 48 * s4 + 48 * s5 + 46 * s6 + 42 * s7;
		nextCarry = s2 + 3 * s3 + 6 * s4 + 10 * s5 + 15 * s6 + 21 * s7;
		return filtered * (0.8f / 512.0f) * (rising ? std::sqrt(volume) : cube(volume));
	}
};
} // namespace dr1
