// SPDX-License-Identifier: GPL-3.0-or-later
#include "dsp/granular/GranularProcessor.h"
#include "util/functions.h"
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>

static std::array<int, 64> indices{};
static unsigned count = 0;
static unsigned nonzero = 0;
namespace AudioEngine {
void feedReverbBackdoorForGrain(int index, int32_t sample) {
	assert(count < indices.size());
	indices[count++] = index;
	nonzero += sample != 0;
}
}

int main() {
	functionsInit();
	GranularProcessor grain;
	std::array<StereoSample, 40> audio{};
	int32_t postFXVolume = 1 << 27;
	grain.processGrainFX(audio, 1 << 26, 1 << 26, 0, 0, &postFXVolume, true, 120.0f, 1 << 26, 24);
	assert(count == audio.size());
	for (unsigned i = 0; i < count; ++i) assert(indices[i] == static_cast<int>(24 + i));

	// Grain must fill its delay buffer before it creates audible grains. Exercise
	// split blocks after that point, not only the silent startup interval above.
	std::array<StereoSample, 64> block{};
	for (unsigned frame = 0; frame < kModFXGrainBufferSize * 2u; frame += block.size()) {
		for (unsigned i = 0; i < block.size(); ++i) {
			const auto input = static_cast<int32_t>(((frame + i) % 127 + 1) << 21);
			block[i] = {input, input / 2};
		}
		count = 0;
		postFXVolume = 1 << 27;
		grain.processGrainFX(std::span{block}.first(23), 1 << 30, 1 << 30, 0, 0, &postFXVolume,
		                     true, 120.0f, 1 << 26, 0);
		postFXVolume = 1 << 27;
		grain.processGrainFX(std::span{block}.subspan(23), 1 << 30, 1 << 30, 0, 0, &postFXVolume,
		                     true, 120.0f, 1 << 26, 23);
		assert(count == block.size());
		for (unsigned i = 0; i < count; ++i) assert(indices[i] == static_cast<int>(i));
	}
	assert(nonzero > 0);
	std::fprintf(stderr, "Grain produced %u nonzero reverb samples with correct split-block offsets\n", nonzero);
}
