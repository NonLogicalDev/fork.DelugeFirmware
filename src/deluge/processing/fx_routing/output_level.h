// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "dsp/stereo_sample.h"
#include "util/fixedpoint.h"
#include "util/functions.h"
#include <cstddef>
#include <cstdint>
#include <span>

namespace deluge::fx_routing {
// Apply the fixed fader calculation for a segment of a single hardware block.
// `previous` is the value at block entry, not the value at the previous segment.
inline void processOutputLevel(std::span<StereoSample> audio, int32_t postFXVolume, int32_t postReverbVolume,
                               int32_t previous, int32_t pan, bool stereo, size_t offset, size_t blockSize) {
	if (audio.empty() || blockSize == 0) return;
	int32_t left = multiply_32x32_rshift32(postReverbVolume, postFXVolume) << 5;
	int32_t right = left;
	const auto volumeIncrement = static_cast<int32_t>(static_cast<double>(postReverbVolume - previous) / blockSize);
	int32_t incrementLeft = multiply_32x32_rshift32(postFXVolume, volumeIncrement) << 5;
	int32_t incrementRight = incrementLeft;
	if (pan != 0 && stereo) {
		int32_t panLeft, panRight;
		shouldDoPanning(pan, &panLeft, &panRight);
		left = multiply_32x32_rshift32(left, panLeft) << 2;
		right = multiply_32x32_rshift32(right, panRight) << 2;
		incrementLeft = multiply_32x32_rshift32(incrementLeft, panLeft) << 2;
		incrementRight = multiply_32x32_rshift32(incrementRight, panRight) << 2;
	}
	left = static_cast<int32_t>(static_cast<uint32_t>(left) + static_cast<uint32_t>(incrementLeft) * offset);
	right = static_cast<int32_t>(static_cast<uint32_t>(right) + static_cast<uint32_t>(incrementRight) * offset);
	for (auto& sample : audio) {
		left += incrementLeft;
		right += incrementRight;
		sample.l = multiply_32x32_rshift32(sample.l, left) << 5;
		sample.r = multiply_32x32_rshift32(sample.r, right) << 5;
	}
}
} // namespace deluge::fx_routing
