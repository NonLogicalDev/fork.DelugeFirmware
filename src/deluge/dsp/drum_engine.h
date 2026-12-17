// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "kickall.h"
#include "plaits_drums.h"
#include <algorithm>
#include <iterator>
#include <cmath>
#include <cstdint>

// One independent one-shot per oscillator. Envelope times use the Deluge's fixed 44.1 kHz clock.
// Host gain, velocity, filtering, note-off and choking still belong to the voice.
class DrumEngine {
public:
	enum class Model : uint8_t { Kick, Snare, Clap, ClosedHat, OpenHat, Maraca, Rim, Claves, Crash, Cowbell, Tom, Conga, SynthKick, SynthSnare, Kickall, Count };

	void trigger() {
		phase_ = overtone_ = age_ = 0;
		body_ = transient_ = 1.0f;
		low_ = 0.0f;
		// Retain the previous output for a short crossfade and advance noise between hits.
	}

	bool active() const { return body_ > 0.0f; }

	// Use the patcher's final values, not the signed values stored in the Kit.
	struct Block {
		Model model;
		float pitch, attack, tone, loss, strikeLoss;
		dr1::Controls c;
		dr1::Kickall::Controls kickall;
		Block(Model m, uint32_t phase, int32_t decay, int32_t punch, int32_t color, uint8_t time = 0,
		      uint8_t accent = 40, uint8_t strikeTime = 25, float tuning = 0)
		    : model(m), pitch(float(phase)), loss(0), strikeLoss(0) {
			// Width and wave index span +/-2^30. Carrier feedback reaches twice its neutral value.
			attack = c.attack = std::clamp(0.5f + float(punch) * 0x1p-31f, 0.0f, 1.0f);
			c.decay = std::clamp(0.5f + float(decay) * 0x1p-31f, 0.0f, 1.0f);
			tone = c.color = std::clamp(float(color) / (2.0f * 5931642.0f), 0.0f, 1.0f);
			c.accent = accent * 0.02f;
			if (m >= Model::Clap && m <= Model::Conga) {
				// Seconds to -60 dB at Decay 25, in model order. Ten steps double the time.
				static constexpr float seconds[] = {0.32f, 0.105f, 0.64f, 0.15f, 0.11f, 0.18f, 1.45f, 0.48f, 0.62f, 0.37f};
				static_assert(std::size(seconds) == int(Model::Conga) - int(Model::Clap) + 1);
				c.accent = 0.4f + 0.75f * c.accent;
				const float center = seconds[int(m) - int(Model::Clap)];
				loss = (6.907755f / sampleRate) * std::exp2(2.5f - 5 * c.decay) / center;
				strikeLoss = (60.0f / sampleRate) * std::exp2((25 - int(strikeTime)) * 0.08f);
				return;
			}
			const bool kick = m == Model::Kick || m == Model::SynthKick;
			// MIDI 60 is the Kit reference. Keep the played note and pitch modulation independent.
			const float note = pitch * 0x1p-32f;
			if (m == Model::Kickall) {
				c.f = std::clamp(note * (dr1::Kickall::tuneHz(tuning) / 261.625565f), 10.0f / sampleRate, 0.06f);
			}
			else {
				const float ratio = tuning == 0 ? 1.0f : std::exp2(4.0f * tuning);
				c.f = std::clamp(note * (kick ? 0.2f : 0.7f) * ratio, 3.0f / sampleRate, 0.067f);
			}
			switch (m) {
			case Model::Kickall:
				kickall.prepare(c.f, c.attack, c.color, c.decay, time);
				break;
			case Model::Kick: {
				c.attackFM = std::min(4 * c.attack, 1.0f);
				c.selfFM = std::clamp(4 * c.attack - 1, 0.0f, 1.0f);
				const float drive = std::max(2 * c.attack - 1, 0.0f) * std::max(0.0f, 1 - 16 * c.f);
				const float d = 0.5f + 0.5f * drive;
				const float d2 = d * d;
				c.preGain = d * (0.5f + (24 * d2 * d2 - 0.5f) * d2);
				c.postGain = 1 / dr1::Controls::clip(0.33f + d * (2 - d) * (c.preGain - 0.33f));
				dr1::AnalogKick::prepare(c);
				break;
			}
			case Model::Snare: dr1::AnalogSnare::prepare(c); break;
			case Model::SynthKick:
				c.attackFM = std::min(2 * c.attack, 1.0f);
				c.fmTime = std::max(2 * c.attack - 1, 0.0f);
				c.dirt = 0.4f - 0.25f * c.decay * c.decay;
				dr1::SyntheticKick::prepare(c);
				break;
			case Model::SynthSnare: dr1::SyntheticSnare::prepare(c); break;
			default: break;
			}
		}
	};

	int32_t render(const Block& block) {
		if (!active()) return 0;
		const auto& [model, pitch, attack, tone, loss, strikeLoss, c, kickall] = block;
		const float noise = randomSample();
		float sample;
		switch (model) {
		case Model::Kickall:
			if (!age_) kickall_ = dr1::Kickall{};
			sample = kickall_.next(kickall, age_);
			if (!kickall_.volume) body_ = 0;
			break;
		case Model::Kick:
			if (!age_) voice_.kick = dr1::AnalogKick{};
			sample = voice_.kick.next(c, age_);
			break;
		case Model::Snare:
			if (!age_) voice_.snare = dr1::AnalogSnare{};
			sample = voice_.snare.next(c, age_, noise);
			break;
		case Model::SynthKick:
			if (!age_) voice_.synthKick = dr1::SyntheticKick{};
			sample = voice_.synthKick.next(c, age_, noise, 0.5f + 0.5f * randomSample());
			break;
		case Model::SynthSnare:
			if (!age_) voice_.synthSnare = dr1::SyntheticSnare{};
			sample = voice_.synthSnare.next(c, age_, 0.5f + 0.5f * noise);
			break;
		case Model::Clap: {
			// Three hand strikes about 11 ms apart, followed by diffuse noise.
			constexpr uint32_t gap = static_cast<uint32_t>(sampleRate * 0.011f);
			if (age_ == gap || age_ == 2 * gap) {
				transient_ = 1.0f;
			}
			const float filter = std::clamp(pitch * 0x1p-26f, 0.04f, 0.65f);
			low_ += filter * (noise - low_);
			const float burst = transient_ * transient_;
			sample = (low_ * (1.6f - tone) + noise * (0.04f + 0.87f * tone))
			         * (0.26f + 1.35f * attack * burst * burst);
			break;
		}
		case Model::ClosedHat:
		case Model::OpenHat: {
			// Two inharmonic carriers produce metallic sidebands. Noise softens the pitched ring.
			const float metal = oscillate(phase_, pitch * 31.0f) * oscillate(overtone_, pitch * 13.7f);
			const float raw = noise * (0.98f - 0.88f * tone) + metal * (0.04f + 0.94f * tone);
			low_ += 0.57f * (raw - low_);
			sample = (raw - low_) * (0.78f + 1.4f * attack * transient_);
			break;
		}
		case Model::Maraca: {
			const float filter = std::clamp(pitch * 0x1p-26f, 0.04f, 0.80f);
			low_ += filter * (noise - low_);
			sample = (low_ * (1.1f - 2.1f * tone) + noise * tone)
			         * (0.75f + 1.3f * attack * transient_);
			break;
		}
		case Model::Rim: {
			const float pitchSweep = 1.0f + attack * transient_;
			const float shell = oscillate(phase_, pitch * 3.4f * pitchSweep);
			const float overtone = oscillate(overtone_, pitch * 6.1f * pitchSweep);
			sample = (0.73f - 0.44f * tone) * shell + (0.04f + 0.57f * tone) * overtone
			         + 0.12f * noise * transient_ * attack;
			break;
		}
		case Model::Claves: {
			const float pitchSweep = 1.0f + 0.3f * attack * transient_;
			const float wood = oscillate(phase_, pitch * 7.0f * pitchSweep);
			const float overtone = oscillate(overtone_, pitch * 10.5f * pitchSweep);
			sample = (0.79f - 0.47f * tone) * wood + (0.04f + 0.57f * tone) * overtone
			         + 0.06f * noise * transient_ * attack;
			break;
		}
		case Model::Crash: {
			const float metal = oscillate(phase_, pitch * 33.0f) * oscillate(overtone_, pitch * 21.7f);
			const float raw = noise * (0.95f - 0.76f * tone) + metal * (0.08f + 0.82f * tone);
			low_ += 0.32f * (raw - low_);
			sample = (raw - low_) * (0.72f + 1.2f * attack * transient_);
			break;
		}
		case Model::Cowbell: {
			const float first = oscillate(phase_, pitch * 2.06f);
			const float second = oscillate(overtone_, pitch * 3.05f);
			sample = ((0.74f - 0.45f * tone) * first + (0.06f + 0.64f * tone) * second)
			         * (0.70f + 1.0f * attack * transient_);
			break;
		}
		case Model::Tom:
		case Model::Conga: {
			const float bend = 1.0f + (model == Model::Tom ? 0.9f : 1.35f) * attack * transient_ * transient_;
			const float base = pitch * (model == Model::Tom ? 0.68f : 0.82f);
			const float body = oscillate(phase_, base * bend);
			const float overtone = oscillate(overtone_, pitch * (model == Model::Tom ? 1.62f : 2.13f) * bend);
			sample = (0.81f - 0.34f * tone) * body + (0.02f + 0.47f * tone) * overtone
			         + 0.20f * noise * attack * transient_;
			break;
		}
		default: return 0;
		}
		if (loss > 0) {
			sample *= body_ * c.accent;
		}
		else if (model != Model::Kickall) {
			// Reuse the unused phase counter for consecutive quiet samples.
			// Keep the resonator's own decay. Fade only at the safety limit.
			phase_ = std::abs(sample) < 0.0001f ? phase_ + 1 : 0;
			constexpr uint32_t limit = 16 * 44100;
			if (age_ >= limit - 882) sample *= float(limit - age_) / 882.0f;
			if (phase_ >= 2205 || age_ >= limit) body_ = 0;
		}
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
		transient_ = transient_ > 0.00001f ? transient_ * (1.0f - strikeLoss) : 0.0f;
		body_ *= 1.0f - loss;
		if (body_ < 0.00001f) {
			body_ = 0.0f;
		}
		return static_cast<int32_t>(last_ * 0x1p30f);
	}

private:
	static constexpr float sampleRate = 44100.0f;

	static float oscillate(uint32_t& phase, float increment) {
		phase += static_cast<uint32_t>(std::min(increment, 0x1p30f));
		const float x = static_cast<int32_t>(phase) * 0x1p-31f;
		const float curve = 4.0f * x * (1.0f - std::abs(x));
		return curve * (0.775f + 0.225f * std::abs(curve));
	}

	float randomSample() {
		random_ = random_ * 1664525u + 1013904223u;
		return static_cast<int32_t>(random_) * 0x1p-31f;
	}

	union {
		dr1::Voice voice_;
		dr1::Kickall kickall_;
	};
	uint32_t phase_ = 0;
	uint32_t overtone_ = 0;
	uint32_t random_ = 0;
	uint32_t age_ = 0;
	float body_ = 0;
	float transient_ = 0;
	float low_ = 0;
	float last_ = 0;
};
