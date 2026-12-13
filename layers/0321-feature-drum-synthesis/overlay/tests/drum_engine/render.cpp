// SPDX-License-Identifier: GPL-3.0-or-later
// From the firmware root, build with c++ -std=c++20 -O2 -Isrc/deluge tests/drum_engine/render.cpp -o /tmp/drums
// Run /tmp/drums for checks, or /tmp/drums demo.wav for a mono 44.1 kHz preview.
#include "dsp/drum_engine.h"
#include "gui/menu_item/osc/drum_decay_value.h"

#include <array>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <vector>

using Model = DrumEngine::Model;
constexpr Model models[]{Model::Kick, Model::Snare, Model::Clap, Model::ClosedHat, Model::OpenHat, Model::Maraca,
                         Model::Rim, Model::Claves, Model::Crash, Model::Cowbell, Model::Tom, Model::Conga};
static_assert(std::size(models) == static_cast<size_t>(Model::Count));
constexpr int rate = 44100;
constexpr uint32_t c3 = static_cast<uint32_t>(130.8128 * 4294967296.0 / rate);

struct Hit {
	std::vector<int32_t> samples;
	int32_t peak = 0;
	int clipped = 0;
};

Hit hit(Model model, uint32_t pitch = c3, int32_t decay = 0, int32_t punch = 0, int32_t color = INT32_MIN) {
	DrumEngine drum{};
	assert(!drum.active());
	assert(drum.render(model, pitch, decay, punch, color) == 0);
	drum.trigger();
	Hit result;
	while (drum.active()) {
		int32_t s = drum.render(model, pitch, decay, punch, color);
		assert(s >= -(1 << 30) && s <= (1 << 30));
		result.peak = std::max(result.peak, std::abs(s));
		result.clipped += std::abs(s) == (1 << 30);
		result.samples.push_back(s);
		assert(result.samples.size() < rate * 5);
	}
	assert(drum.render(model, pitch, decay, punch, color) == 0);
	assert(result.peak > (1 << 24));
	return result;
}

void writeDemo(const char* path, const std::vector<int16_t>& audio) {
	std::ofstream file(path, std::ios::binary);
	auto put = [&](uint32_t v, int bytes = 4) {
		for (int i = 0; i < bytes; ++i) {
			file.put(static_cast<char>(v >> (8 * i)));
		}
	};
	file.write("RIFF", 4);
	put(36 + 2 * audio.size());
	file.write("WAVEfmt ", 8);
	put(16);
	put(1, 2);
	put(1, 2);
	put(rate);
	put(rate * 2);
	put(2, 2);
	put(16, 2);
	file.write("data", 4);
	put(2 * audio.size());
	for (auto s : audio) {
		put(static_cast<uint16_t>(s), 2);
	}
	assert(file.good());
}

int main(int argc, char** argv) {
	static_assert(sizeof(DrumEngine) <= 32);
	using namespace deluge::gui::menu_item::osc;
	assert(drumDecayHundredths(INT32_MIN) == 0);
	assert(drumDecayHundredths(0) == 2500);
	assert(drumDecayHundredths(INT32_MAX) == 5000);
	assert(stepDrumDecay(0, 0, false) == 0);
	assert(stepDrumDecay(INT32_MIN, -1, true) == INT32_MIN);
	assert(stepDrumDecay(INT32_MAX, 1, false) == INT32_MAX);
	assert(stepDrumDecay(0, 1, true) == 858993);
	const auto defaultSnare = hit(Model::Snare, c3, 0);
	const auto shortSnare = hit(Model::Snare, c3, -(1 << 30));
	assert(shortSnare.samples.size() * 2 < defaultSnare.samples.size());
	std::vector<int16_t> demo;
	for (Model model : models) {
		auto normal = hit(model);
		assert(normal.clipped == 0);
		assert(normal.samples == hit(model).samples);
		assert(normal.samples != hit(model, c3 * 2).samples);
		assert(normal.samples != hit(model, c3, 0, INT32_MAX).samples);
		assert(normal.samples != hit(model, c3, 0, 0, INT32_MAX).samples);
		assert(normal.samples.size() < hit(model, c3, INT32_MAX).samples.size());
		int maxClips = 0;
		for (auto pitch : {c3, UINT32_MAX}) {
			for (auto d : {INT32_MIN, INT32_MAX}) {
				for (auto p : {INT32_MIN, INT32_MAX}) {
					for (auto c : {INT32_MIN, INT32_MAX}) {
						maxClips = std::max(maxClips, hit(model, pitch, d, p, c).clipped);
					}
				}
			}
		}
		assert(maxClips == 0);
		std::printf("model %d, peak %.3f, samples %zu, max clipped %d\n", static_cast<int>(model),
		            normal.peak / 0x1p30, normal.samples.size(), maxClips);
		for (auto tone : {INT32_MIN, INT32_MAX}) {
			auto sound = hit(model, c3, 0, tone == INT32_MIN ? 0 : INT32_MAX, tone);
			sound.samples.resize(rate);
			for (auto s : sound.samples) {
				demo.push_back(static_cast<int16_t>(s / 40000));
			}
		}
		DrumEngine voice{};
		voice.trigger();
		for (int retrigger = 0; retrigger < 50; ++retrigger) {
			int32_t previous = 0;
			for (int i = 0; i < 151; ++i) {
				previous = voice.render(model, c3, 0, 0, INT32_MIN);
			}
			voice.trigger();
			assert(voice.render(model, c3, 0, 0, INT32_MIN) == previous);
		}
	}
	if (argc == 2) {
		writeDemo(argv[1], demo);
	}
	std::array<DrumEngine, 16> voices{};
	int64_t checksum = 0;
	constexpr int blocks = 10000;
	auto start = std::chrono::steady_clock::now();
	for (int b = 0; b < blocks; ++b) {
		for (unsigned v = 0; v < voices.size(); ++v) {
			if (b % 32 == 0) {
				voices[v].trigger();
			}
			for (int i = 0; i < 32; ++i) {
				checksum += voices[v].render(models[v % std::size(models)], c3 + v, 0, 0, INT32_MIN);
			}
		}
	}
	std::chrono::duration<double, std::micro> elapsed = std::chrono::steady_clock::now() - start;
	std::printf("Host 16 voices x 32 samples %.2f us/block, checksum %lld\n", elapsed.count() / blocks,
	            static_cast<long long>(checksum));
}
