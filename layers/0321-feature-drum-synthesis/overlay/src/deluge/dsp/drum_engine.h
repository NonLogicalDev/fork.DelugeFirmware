// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

// One independent one-shot per oscillator. Envelope times use the Deluge's fixed 44.1 kHz clock.
// Host gain, velocity, filtering, note-off and choking still belong to the voice.
class DrumEngine {
public:
	enum class Model : uint8_t { Kick, Snare, Clap, ClosedHat, OpenHat, Maraca, Rim, Claves, Crash, Cowbell, Tom, Conga, Count };

	void trigger() {
		phase_ = overtone_ = age_ = 0;
		body_ = transient_ = 1.0f;
		low_ = 0.0f;
		// Retain the previous output for a short crossfade and advance noise between hits.
	}

	bool active() const { return body_ > 0.0f; }

	// One full turn is 2^32. The three controls use signed host values, with defaults 0, 0, INT_MIN.
	int32_t render(Model model, uint32_t phaseIncrement, int32_t decay, int32_t punch, int32_t color) {
		if (!active()) {
			return 0;
		}
		const float attack = unit(punch);
		const float tone = unit(color);
		// Pulse width spans zero to INT_MAX. Negative patched values may shorten the hit.
		const float damp = 1.0f - unit(decay);
		const float damp2 = damp * damp;
		// Reciprocals of decay times, skewed for finer control of shorter hits.
		const float loss = (2.5f + 100.0f * damp2 * damp2) / sampleRate;
		const float pitch = static_cast<float>(phaseIncrement);
		random_ = random_ * 1664525u + 1013904223u;
		const float noise = static_cast<int32_t>(random_) * 0x1p-31f;
		float sample;
		float speed;
		switch (model) {
		case Model::Kick: {
			// At C3 the body settles near 52 Hz. Punch bends the onset and adds a beater.
			const float sweep = transient_ * transient_;
			float wave = oscillate(phase_, pitch * (0.4f + 6.0f * attack * attack * sweep));
			wave += tone * wave * (1.0f - wave * wave);
			sample = 0.84f * wave + 0.15f * noise * sweep * sweep * attack;
			speed = 1.0f;
			break;
		}
		case Model::Snare: {
			const float drum = pitch * (1.4f + attack * transient_);
			const float skin = 0.65f * oscillate(phase_, drum) + 0.35f * oscillate(overtone_, drum * 1.61f);
			low_ += (noise - low_) * 0.18f;
			const float wire = noise - low_;
			sample = skin * (0.65f - 0.45f * tone) * (0.55f + 0.45f * attack)
			         + wire * (0.38f + 0.28f * tone + 0.12f * transient_ * attack);
			speed = 2.1f;
			break;
		}
		case Model::Clap: {
			// Three hand strikes about 11 ms apart, followed by diffuse noise.
			constexpr uint32_t gap = static_cast<uint32_t>(sampleRate * 0.011f);
			if (age_ == gap || age_ == 2 * gap) {
				transient_ = 1.0f;
			}
			const float filter = std::clamp(pitch * 0x1p-26f, 0.04f, 0.65f);
			low_ += filter * (noise - low_);
			const float burst = transient_ * transient_;
			sample = (low_ * (1.6f - tone) + noise * (0.15f + 0.55f * tone))
			         * (0.4f + attack * burst * burst);
			speed = 2.6f;
			break;
		}
		case Model::ClosedHat:
		case Model::OpenHat: {
			// Two inharmonic carriers produce metallic sidebands. Noise softens the pitched ring.
			const float metal = oscillate(phase_, pitch * 43.0f) * oscillate(overtone_, pitch * 18.7f);
			const float raw = noise * (0.67f - 0.4f * tone) + metal * (0.33f + 0.4f * tone);
			low_ += 0.57f * (raw - low_);
			sample = (raw - low_) * (0.85f + 0.9f * attack * transient_);
			speed = model == Model::ClosedHat ? 7.5f : 1.15f;
			break;
		}
		case Model::Maraca: {
			const float filter = std::clamp(pitch * 0x1p-25f, 0.04f, 0.65f);
			low_ += filter * (noise - low_);
			sample = (noise - low_ * (0.5f + 0.4f * tone)) * (0.5f + 0.5f * attack * transient_);
			speed = 5.5f;
			break;
		}
		case Model::Rim: {
			const float pitchSweep = 1.0f + attack * transient_;
			const float shell = oscillate(phase_, pitch * 3.4f * pitchSweep);
			const float overtone = oscillate(overtone_, pitch * 6.1f * pitchSweep);
			sample = 0.5f * shell + (0.15f + 0.3f * tone) * overtone + 0.12f * noise * transient_ * attack;
			speed = 5.0f;
			break;
		}
		case Model::Claves: {
			const float pitchSweep = 1.0f + 0.3f * attack * transient_;
			const float wood = oscillate(phase_, pitch * 7.0f * pitchSweep);
			const float overtone = oscillate(overtone_, pitch * 10.5f * pitchSweep);
			sample = 0.65f * wood + (0.08f + 0.25f * tone) * overtone + 0.06f * noise * transient_ * attack;
			speed = 4.0f;
			break;
		}
		case Model::Crash: {
			const float metal = oscillate(phase_, pitch * 33.0f) * oscillate(overtone_, pitch * 21.7f);
			const float raw = noise * (0.75f - 0.4f * tone) + metal * (0.25f + 0.4f * tone);
			low_ += 0.32f * (raw - low_);
			sample = (raw - low_) * (0.75f + 0.7f * attack * transient_);
			speed = 1.0f;
			break;
		}
		case Model::Cowbell: {
			const float first = oscillate(phase_, pitch * 4.1f);
			const float second = oscillate(overtone_, pitch * 6.1f);
			sample = (0.5f * first + (0.2f + 0.3f * tone) * second) * (0.75f + 0.5f * attack * transient_);
			speed = 1.6f;
			break;
		}
		case Model::Tom:
		case Model::Conga: {
			const float bend = 1.0f + (0.4f + attack) * transient_ * transient_;
			const float body = oscillate(phase_, pitch * bend);
			const float overtone = oscillate(overtone_, pitch * (model == Model::Tom ? 1.62f : 2.13f) * bend);
			sample = 0.68f * body + (0.08f + 0.25f * tone) * overtone + 0.08f * noise * attack * transient_;
			speed = model == Model::Tom ? 1.7f : 2.5f;
			break;
		}
		default: return 0;
		}
		sample *= body_;
		// Round off exceptionally loud transients at extreme macro settings.
		if (std::abs(sample) > 0.8f) {
			const float excess = std::abs(sample) - 0.8f;
			sample = std::copysign(0.8f + excess / (1.0f + 5.0f * excess), sample);
		}
		if (age_ < 16) {
			sample = last_ + (sample - last_) * (static_cast<float>(age_) / 16.0f);
		}
		last_ = sample;
		++age_;
		transient_ = transient_ > 0.00001f ? transient_ * (1.0f - 60.0f / sampleRate) : 0.0f;
		body_ *= 1.0f - speed * loss;
		if (body_ < 0.00001f) {
			body_ = 0.0f;
		}
		return static_cast<int32_t>(last_ * 0x1p30f);
	}

private:
	static constexpr float sampleRate = 44100.0f;

	static float unit(int32_t value) { return 0.5f + static_cast<float>(value) * 0x1p-32f; }

	static float oscillate(uint32_t& phase, float increment) {
		phase += static_cast<uint32_t>(std::min(increment, 0x1p30f));
		const float x = static_cast<int32_t>(phase) * 0x1p-31f;
		const float curve = 4.0f * x * (1.0f - std::abs(x));
		return curve * (0.775f + 0.225f * std::abs(curve));
	}

	uint32_t phase_ = 0;
	uint32_t overtone_ = 0;
	uint32_t random_ = 0;
	uint32_t age_ = 0;
	float body_ = 0;
	float transient_ = 0;
	float low_ = 0;
	float last_ = 0;
};
