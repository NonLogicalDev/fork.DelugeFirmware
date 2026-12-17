// Copyright 2016 Emilie Gillet.
//
// Author: Emilie Gillet (emilie.o.gillet@gmail.com)
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.
//
// See http://creativecommons.org/licenses/MIT/ for more information.
// SPDX-License-Identifier: MIT
// One-shot ports of plaits/dsp/drums/{analog,synthetic}_{bass,snare}_drum.h
// pichenettes/eurorack f4cfa7697095a28d292bff758beb51deb49b5a86.
// Deluge supplies pitch, velocity and per-voice noise. Keep coefficients on
// the render stack, not in every unison source. No sustain oscillator path.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace dr1 {
constexpr float rate = 44100.0f;
inline float ratio(float semitones) { return std::exp2(semitones / 12.0f); }

inline float pole(float& state, float x, float coefficient) {
	state += coefficient * (x - state);
	return state;
}

// Trapezoidal state variable filter. Only the two integrators survive a block.
struct Filter {
	float g, r, h;
	static float fastTan(float f) {
		const float x = std::min(f, 0.5f) * 3.14159265f;
		return x * (1.0f + x * x * (0.326f + 0.1823f * x * x));
	}
	void tune(float f, float q) {
		g = fastTan(f);
		r = 1.0f / q;
		h = 1.0f / (1.0f + r * g + g * g);
	}
};
struct Integrators {
	float s1, s2;
	float process(float x, Filter f, float& low) {
		const float high = (x - (f.r + f.g) * s1 - s2) * f.h;
		const float band = f.g * high + s1;
		s1 = f.g * high + band;
		low = f.g * band + s2;
		s2 = f.g * band + low;
		return band;
	}
};

// The caller constructs one parameter set for the whole audio span.
struct Controls {
	float f, attack, color, decay, accent;
	float attackFM, selfFM, preGain, postGain, dirt, fmTime;
	static float clip(float x) {
		x = std::clamp(x, -3.0f, 3.0f);
		return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
	}
	float tone, q, noiseDecay, bodyDecay, gain[6];
	Filter filters[6];
};

struct AnalogKick {
	float pulse, pulseLP, fmLP, retrigger, low, output;
	Integrators resonator;

	static void prepare(Controls& c) {
		c.q = 1500.0f * ratio(80.0f * c.decay);
		c.tone = std::min(4.0f * c.f * ratio(108.0f * c.color), 1.0f);
	}
	static float diode(float x) { return x >= 0 ? x : 1.4f * x / (1.0f - 2.0f * x); }

	float next(const Controls& c, uint32_t age) {
		constexpr uint32_t width = uint32_t(rate * 0.001f);
		constexpr uint32_t fmWidth = uint32_t(rate * 0.006f);
		if (age < width) pulse = 3.0f + 7.0f * c.accent - float(age + 1 == width);
		else pulse *= 1.0f - 1.0f / (0.0002f * rate);
		const float exciter = diode(1.044f * pulse - pole(pulseLP, pulse, 1.0f / (0.0001f * rate)));
		if (age + 1 == fmWidth) retrigger = -0.8f;
		else retrigger *= 1.0f - 1.0f / (0.05f * rate);
		pole(fmLP, float(age < fmWidth), 1.0f / (0.0001f * rate));
		const float self = (0.7f + diode(10.0f * low - 1.0f)) * 0.08f * c.selfFM;
		const float f = std::clamp(c.f * (1.0f + fmLP * 1.7f * c.attackFM + self), 0.0f, 0.4f);
		Filter filter;
		filter.tune(f, 1.0f + c.q * f);
		const float band = resonator.process((exciter - 0.2f * retrigger) * (0.001f / c.f), filter, low);
		const float raw = pole(output, band + exciter * (0.02f + 0.08f * c.color), c.tone);
		return Controls::clip(raw * c.preGain) * c.postGain;
	}
};

struct AnalogSnare {
	Integrators shell[5], wires;
	float pulse, pulseLP, noiseEnv;

	static void prepare(Controls& c) {
		constexpr float modes[] = {1.0f, 2.0f, 3.18f, 4.16f, 5.62f};
		const float d = c.decay;
		const float q = 2000.0f * ratio(84.0f * d * (1.0f + d * (d - 1.0f)));
		c.noiseDecay = 1.0f - 0.0017f * ratio(-c.decay * (50.0f + 10.0f * c.color));
		for (int i = 0; i < 5; ++i) {
			const float f = std::min(0.4f, c.f * modes[i]);
			c.filters[i].tune(f, 1.0f + f * (i ? 0.25f * q : q));
		}
		const float n = std::min(c.f * 16.0f, 0.4f);
		c.filters[5].tune(n, 1.0f + n * 1.5f);
		c.gain[5] = std::clamp(1.1f * c.color - 0.05f, 0.0f, 1.0f);
		float t = c.attack * 1.5f;
		if (t < 1.0f) {
			c.gain[0] = 1.5f + (1 - t) * (1 - t) * 4.5f;
			c.gain[1] = 2.0f * t + 0.15f;
			c.gain[2] = c.gain[3] = c.gain[4] = 0;
		}
		else {
			t = 2.0f * (t - 1.0f);
			c.gain[0] = 1.5f - t * 0.5f;
			c.gain[1] = 2.15f - t * 0.7f;
			for (int i = 2; i < 5; ++i) { c.gain[i] = t; t *= t; }
		}
	}
	float next(const Controls& c, uint32_t age, float noise) {
		constexpr uint32_t width = uint32_t(rate * 0.001f);
		if (!age) noiseEnv = 2.0f;
		if (age < width) pulse = 3.0f + 7.0f * c.accent - float(age + 1 == width);
		else pulse *= 1.0f - 1.0f / (0.0001f * rate);
		pole(pulseLP, pulse, 0.75f);
		float low, sum = 0;
		const float leak = c.color * (2.0f - c.color) * 0.1f;
		for (int i = 0; i < 5; ++i) {
			const float x = i ? 0.026f * pulse : 1.006f * pulse - pulseLP;
			sum += c.gain[i] * (shell[i].process(x, c.filters[i], low) + x * leak);
		}
		sum = std::clamp(sum, -3.0f, 3.0f);
		sum *= (27.0f + sum * sum) / (27.0f + 9.0f * sum * sum);
		noiseEnv *= c.noiseDecay;
		const float wire = wires.process(std::max(0.0f, noise) * noiseEnv * c.gain[5] * 2.0f, c.filters[5], low);
		return wire + sum * (1.0f - c.gain[5]);
	}
};

struct SyntheticKick {
	Integrators click;
	float phase, jitter, fm, fmLP, body, bodyLP, tick, tickLP, output, clickLP, clickHP, noiseLP, noiseHP;

	static void prepare(Controls& c) {
		c.bodyDecay = 1.0f - ratio(-60.0f * c.decay * c.decay) / (0.02f * rate);
		c.filters[0].tune(5000.0f / rate, 2.0f);
		c.tone = std::min(4.0f * c.f * ratio(108.0f * c.color), 1.0f);
		c.noiseDecay = 1.0f - 1.0f / (0.008f * rate * (1.0f + 4.0f * c.fmTime * c.fmTime));
	}
	float next(const Controls& c, uint32_t age, float noise, float random) {
		if (!age) {
			fm = 1.0f;
			body = tick = 0.3f + 0.7f * c.accent;
		}
		pole(jitter, 0.5f * noise, 0.002f);
		if (age < uint32_t(rate * 0.0013f)) phase = 0.25f;
		else {
			fm *= c.noiseDecay;
			phase += std::min(0.5f, c.f * (1.0f + 3.5f * c.attackFM * fmLP));
			if (phase >= 1.0f) phase -= 1.0f;
		}
		// Plaits starts the click when the counter reaches zero, then decays on the next sample.
		constexpr uint32_t pulse = uint32_t(rate * 0.001f);
		const bool strike = age + 1 >= pulse;
		if (age >= pulse) {
			body *= c.bodyDecay;
			tick *= 1.0f - 1.0f / (0.005f * rate);
		}
		pole(bodyLP, body, 0.1f);
		pole(tickLP, tick, 0.1f);
		pole(fmLP, fm, 0.1f);
		const float dirt = c.dirt * std::max(0.0f, 1.0f - 8.0f * c.f);
		float p = phase + jitter * dirt;
		p -= std::floor(p);
		const float triangle = 4.0f * std::min(p, 1.0f - p) - 1.0f;
		const float dirty = 2.0f * triangle / (1.0f + std::abs(triangle));
		// Polynomial sine in place of the Plaits wavetable.
		const float y = 2.0f * (p < 0.75f ? p - 0.25f : p - 1.25f);
		const float parabola = 4.0f * y * (1.0f - std::abs(y));
		const float clean = parabola * (0.775f + 0.225f * std::abs(parabola));
		const float s = (clean + dirt * (dirty - clean) - 0.6f) * bodyLP;
		const float vca = 3.0f * s / (2.0f + std::abs(s)) + 0.3f * bodyLP;
		pole(clickLP, float(strike), strike ? 0.5f : 0.1f);
		float beater;
		click.process(clickLP - pole(clickHP, clickLP, 0.04f), c.filters[0], beater);
		pole(noiseLP, random, 0.05f);
		beater += noiseLP - pole(noiseHP, noiseLP, 0.005f);
		return pole(output, -vca - beater * tickLP * c.color, c.tone);
	}
};

struct SyntheticSnare {
	// Trapezoidal one-pole used for the Plaits shell low-pass and wire high-pass.
	static float coefficient(float f) {
		const float g = Filter::fastTan(f);
		return g / (1.0f + g);
	}
	static float lowPass(float& state, float input, float k) {
		const float delta = k * (input - state);
		const float low = state + delta;
		state = low + delta;
		return low;
	}
	Integrators band;
	float phase[2], body, wire, fm, shellLP, noiseLP;
	uint32_t hold;

	static void prepare(Controls& c) {
		const float d = c.decay;
		c.tone = c.attack * c.attack;
		c.bodyDecay = 1.0f - ratio(-72.0f * d * (1 + d * (d - 1)) - 12 * c.tone + 7 * c.color) / (0.015f * rate);
		c.noiseDecay = 1.0f - ratio(-60 * c.decay - 7 * c.color) / (0.01f * rate);
		c.color = std::clamp(1.1f * c.color - 0.05f, 0.0f, 1.0f);
		c.gain[0] = std::sqrt(1 - c.color);
		c.gain[1] = std::sqrt(c.color);
		c.filters[0].tune(35 * c.f, 0.5f + 2 * c.color);
		c.gain[2] = coefficient(3 * c.f);
		c.gain[3] = coefficient(10 * c.f);
	}
	static float distorted(float p) {
		const float triangle = std::min(p, 1.0f - p) * 4.0f - 1.3f;
		return 2.0f * triangle / (1.0f + std::abs(triangle));
	}
	float next(const Controls& c, uint32_t age, float random) {
		if (!age) {
			body = wire = 0.3f + 0.7f * c.accent;
			fm = 1.0f;
			hold = uint32_t((0.04f + c.decay * 0.03f) * rate);
		}
		if (body > 0.03f || (age & 1)) body *= c.bodyDecay;
		if (age >= hold) wire *= c.noiseDecay;
		fm *= 1.0f - 1.0f / (0.007f * rate);
		const float a = std::max(0.0f, 1 - 8 * c.f);
		const float amount = a * a * c.tone;
		const float reset = ((phase[0] > 0.5f ? -1 : 1) + (phase[1] > 0.5f ? -1 : 1)) * amount * 0.025f;
		const float f = c.f * (1 + 4 * c.tone * fm);
		phase[0] += f;
		phase[1] += f * 1.47f;
		for (auto& p : phase) {
			if (amount > 0.1f) {
				if (p >= 1 + reset) p = 1 - p;
			}
			else if (p >= 1) p -= 1;
		}
		const float shell = -0.1f + 0.6f * distorted(phase[0]) + 0.25f * distorted(phase[1]);
		const float drum = lowPass(shellLP, shell * body * c.gain[0], c.gain[2]);
		float noise;
		band.process(random, c.filters[0], noise);
		const float high = noise - lowPass(noiseLP, noise, c.gain[3]);
		return drum + (high + 0.1f) * (wire + fm) * c.gain[1];
	}
};

union Voice {
	AnalogKick kick;
	AnalogSnare snare;
	SyntheticKick synthKick;
	SyntheticSnare synthSnare;
};
} // namespace dr1
