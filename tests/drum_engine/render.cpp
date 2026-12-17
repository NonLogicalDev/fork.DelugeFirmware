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
                         Model::Rim, Model::Claves, Model::Crash, Model::Cowbell, Model::Tom, Model::Conga,
                         Model::SynthKick, Model::SynthSnare, Model::Kickall};
static_assert(std::size(models) == static_cast<size_t>(Model::Count));
constexpr int rate = 44100;
constexpr uint32_t kitNote = static_cast<uint32_t>(261.6256 * 4294967296.0 / rate);

struct Hit {
	std::vector<int32_t> samples;
	int32_t peak = 0;
	int clipped = 0;
};

Hit hit(Model model, uint32_t pitch = kitNote, int32_t decay = 0, int32_t punch = 0, int32_t color = 5931642,
        uint8_t time = 0, uint8_t accent = 40, uint8_t strike = 25) {
	DrumEngine drum{};
	const DrumEngine::Block block(model, pitch, decay, punch, color, time, accent, strike);
	assert(!drum.active());
	assert(drum.render(block) == 0);
	drum.trigger();
	Hit result;
	while (drum.active()) {
		int32_t s = drum.render(block);
		assert(s >= -(1 << 30) && s <= (1 << 30));
		result.peak = std::max(result.peak, std::abs(s));
		result.clipped += std::abs(s) == (1 << 30);
		result.samples.push_back(s);
		assert(result.samples.size() < rate * 17);
	}
	assert(drum.render(block) == 0);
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
	static_assert(sizeof(DrumEngine) <= 100);
	using namespace deluge::gui::menu_item::osc;
	assert(drumDecayHundredths(INT32_MIN) == 0);
	assert(drumDecayHundredths(0) == 2500);
	assert(drumDecayHundredths(INT32_MAX) == 5000);
	assert(stepDrumDecay(0, 0, false) == 0);
	assert(stepDrumDecay(INT32_MIN, -1, true) == INT32_MIN);
	assert(stepDrumDecay(INT32_MAX, 1, false) == INT32_MAX);
	assert(stepDrumDecay(0, 1, true) == 858993);
	// Verify model tuning and the split points in the Punch macro.
	const DrumEngine::Block kick(Model::Kick, kitNote, 0, 0, 5931642);
	const DrumEngine::Block snare(Model::Snare, kitNote, 0, 0, 5931642);
	const DrumEngine::Block synth(Model::SynthKick, kitNote, 0, 0, 5931642);
	const DrumEngine::Block kall(Model::Kickall, kitNote, 0, 0, 0);
	assert(std::abs(kick.c.f * rate - 52.325f) < 0.01f);
	assert(std::abs(snare.c.f * rate - 183.138f) < 0.01f);
	assert(std::abs(kall.kickall.fundamental * rate - 75.49f) < 0.02f);
	assert(kall.kickall.bend * rate == 1250.0f);
	// Tune is linear in Hz. Frequency is linear in semitones. Both track the played note.
	for (int i = -48; i <= 48; ++i) {
		const float pos = i / 48.f;
		for (auto model : {Model::Kick, Model::SynthKick, Model::Snare, Model::SynthSnare, Model::Kickall}) {
			const DrumEngine::Block b(model, kitNote, 0, 0, 0, 0, 40, 25, pos);
			const bool bass = model == Model::Kick || model == Model::SynthKick;
			const float expected = model == Model::Kickall ? 27.5f + (i + 48) * 95.971f / 96.f
			                      : (bass ? 52.325113f : 183.137896f) * std::exp2(i / 12.f);
			assert(std::abs(b.c.f * rate - expected) < 0.002f);
			const DrumEngine::Block lower(model, kitNote / 2, 0, 0, 0, 0, 40, 25, pos);
			if (expected > 6.f) assert(std::abs(lower.c.f * rate * 2 - expected) < 0.002f);
		}
	}
	assert(kick.c.attackFM == 1 && kick.c.selfFM == 1);
	assert(synth.c.attackFM == 1 && synth.c.fmTime == 0);
	// Rack's Bend is cubic and Time is linear. Test every detent, including the center.
	for (int i = 0; i <= 50; ++i) {
		const float x = i / 50.0f;
		const auto knob = static_cast<int32_t>((x - 0.5f) * 0x1p31f);
		const DrumEngine::Block k(Model::Kickall, kitNote, knob, knob, 0, i);
		assert(std::abs(k.kickall.bend * rate - 10000 * x * x * x) < 0.003f);
		assert(std::abs(1 / (k.kickall.pitchStep * rate) - (0.0075f + 0.9925f * x)) < 1e-6f);
		assert(std::abs(1 / (k.kickall.volumeStep * rate) - 0.075f * std::pow(4 / 0.075f, x)) < 1e-5f);
		const DrumEngine::Block sk(Model::SynthKick, kitNote, knob, knob, 0);
		assert(std::abs(sk.c.attackFM - std::min(2 * x, 1.f)) < 1e-6f);
		assert(std::abs(sk.c.fmTime - std::max(2 * x - 1, 0.f)) < 1e-6f);
		const DrumEngine::Block ss(Model::SynthSnare, kitNote, knob, knob, 5931642);
		assert(std::abs(ss.c.tone - x * x) < 1e-6f);
	}
	const auto defaultSnare = hit(Model::Snare, kitNote, 0);
	const auto shortSnare = hit(Model::Snare, kitNote, -(1 << 30));
	assert(shortSnare.samples.size() * 2 < defaultSnare.samples.size());
	// Exercise the actual post-patcher endpoints. Extreme int32 inputs alone
	// would miss nearly flat macros caused by using the stored parameter scale.
	for (auto model : models) {
		auto soft = hit(model, kitNote, 0, -(1 << 30), 0);
		auto hard = hit(model, kitNote, 0, (1 << 30) - 4, 0);
		auto colored = hit(model, kitNote, 0, -(1 << 30), 11863280);
		auto difference = [&](const Hit& other) {
			double diff = 0, energy = 0;
			for (int i = 0; i < rate / 50; ++i) {
				double x = soft.samples[i];
				double delta = x - other.samples[i];
				diff += delta * delta;
				energy += x * x;
			}
			return diff / energy;
		};
		assert(difference(hard) > 0.1);
		assert(difference(colored) > 0.1);
		assert(hit(model, kitNote, -(1 << 30)).samples.size() < hit(model).samples.size());
		if (model >= Model::Clap && model <= Model::Conga) {
			auto normal = hit(model);
			auto shortStrike = hit(model, kitNote, 0, 0, 5931642, 0, 40, 0);
			auto longStrike = hit(model, kitNote, 0, 0, 5931642, 0, 40, 50);
			assert(shortStrike.samples.size() == longStrike.samples.size());
			assert(shortStrike.samples != longStrike.samples);
			assert(hit(model, kitNote, 0, 0, 5931642, 0, 0).peak < normal.peak);
			auto longer = hit(model, kitNote, 429496730);
			assert(std::abs(double(longer.samples.size()) / normal.samples.size() - 2.0) < 0.01);
		}
	}
	static_assert(static_cast<int>(Model::Kickall) == 14);
	// Time changes sweep duration only. Without any bend it must be inaudible.
	const auto quick = hit(Model::Kickall, kitNote, 0, 0, 0, 0);
	const auto slow = hit(Model::Kickall, kitNote, 0, 0, 0, 50);
	assert(quick.samples.size() == slow.samples.size());
	assert(quick.samples != slow.samples);
	assert(hit(Model::Kickall, kitNote, 0, -(1 << 30), 0, 0).samples
	       == hit(Model::Kickall, kitNote, 0, -(1 << 30), 0, 50).samples);
	const auto shortest = hit(Model::Kickall, kitNote, -(1 << 30));
	const auto longest = hit(Model::Kickall, kitNote, 1 << 30);
	assert(std::abs(int(shortest.samples.size()) - int(0.085 * rate)) < 3);
	assert(std::abs(int(longest.samples.size()) - int(4.01 * rate)) < rate / 100);
	std::vector<int16_t> demo;
	for (Model model : models) {
		auto normal = hit(model);
		assert(normal.clipped == 0);
		assert(normal.samples == hit(model).samples);
		assert(normal.samples != hit(model, kitNote / 2).samples);
		assert(normal.samples != hit(model, kitNote, 0, 1 << 30).samples);
		assert(normal.samples != hit(model, kitNote, 0, 0, 11863280).samples);
		assert(normal.samples.size() < hit(model, kitNote, INT32_MAX).samples.size());
		int maxClips = 0;
		for (auto pitch : {kitNote / 2, kitNote, UINT32_MAX}) {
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
		for (auto tone : {0, 11863280}) {
			auto sound = hit(model, kitNote, 0, tone == 0 ? 0 : (1 << 30), tone);
			sound.samples.resize(rate);
			for (auto s : sound.samples) {
				demo.push_back(static_cast<int16_t>(s / 40000));
			}
		}
		const DrumEngine::Block block(model, kitNote, 0, 0, 0);
		DrumEngine voice{};
		voice.trigger();
		for (int retrigger = 0; retrigger < 50; ++retrigger) {
			int32_t previous = 0;
			for (int i = 0; i < 151; ++i) {
				previous = voice.render(block);
			}
			voice.trigger();
			assert(voice.render(block) == previous);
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
			const DrumEngine::Block block(models[v % std::size(models)], kitNote + v, 0, 0, 0);
			for (int i = 0; i < 32; ++i) {
				checksum += voices[v].render(block);
			}
		}
	}
	std::chrono::duration<double, std::micro> elapsed = std::chrono::steady_clock::now() - start;
	std::printf("Host 16 voices x 32 samples %.2f us/block, checksum %lld\n", elapsed.count() / blocks,
	            static_cast<long long>(checksum));
	return 0;
}
