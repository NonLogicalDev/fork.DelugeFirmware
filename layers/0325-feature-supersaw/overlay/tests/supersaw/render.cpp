// SPDX-License-Identifier: GPL-3.0-or-later
#include "dsp/oscillators/jp_supersaw.h"
#include <array>
#include <cassert>
#include <cmath>
using deluge::dsp::Supersaw;
using deluge::dsp::SawStack;

int main() {
	constexpr uint32_t step = 42852281;
	constexpr int32_t maxSpread = (1 << 30) - 1;
	for (auto mix : {INT32_MIN, 0, INT32_MAX}) {
		for (int detune : {-(1 << 30), 0, maxSpread}) {
			SawStack a, b;
			uint32_t p = 0, q = 0;
			std::array<int32_t, 258> whole{}, split{};
			a.renderJP(whole.data(), 257, step, detune, mix, p);
			b.renderJP(split.data(), 13, step, detune, mix, q);
			b.renderJP(split.data() + 13, 244, step, detune, mix, q);
			assert(whole == split && whole.back() == 0 && p == q && a.sides == b.sides);
			assert(a.low == b.low && a.previous == b.previous && a.low != 0);
			assert(p == ((step + 256u) >> 9) * 512u * 257u);
			if (detune == -(1 << 30)) assert(a.sides == Supersaw::sidePhasesFrom(p));
			if (detune == maxSpread) assert(a.sides != Supersaw::sidePhasesFrom(p));
			SawStack neutral;
			uint32_t phase = 0;
			neutral.renderJP(split.data(), 257, step, -(1 << 30), mix, phase);
			if (detune == maxSpread) assert((whole == split) == (mix == INT32_MIN));
		}
	}
	for (int count = 1; count <= 7; ++count) {
		assert(Supersaw::numSawsFromPulseWidth(Supersaw::widthForCount(count)) == count);
		for (bool limit : {false, true}) {
			for (int spread : {-(1 << 30), 0, maxSpread}) {
				alignas(16) std::array<int32_t, 260> whole{}, split{};
				uint32_t phase = 42, otherPhase = phase;
				auto sides = Supersaw::sidePhasesFrom(phase);
				auto otherSides = sides;
				Supersaw::render(whole.data(), 256, step, spread, count, phase, sides, limit);
				for (int pos = 0; pos < 256; pos += 32) {
					Supersaw::render(split.data() + pos, 32, step, spread, count, otherPhase, otherSides, limit);
				}
				assert(phase == 42u + step * 256u && phase == otherPhase && sides == otherSides);
				assert(whole == split && whole[256] == 0);
				double power = 0;
				for (int32_t sample : whole) power += std::pow(sample / 0x1p29, 2);
				assert(power > 1 && power < 1024);
				if (count > 1 && spread == maxSpread) assert(sides[0] != Supersaw::sidePhasesFrom(phase)[0]);
				if (count == 1) assert(sides == Supersaw::sidePhasesFrom(42));
			}
		}
	}
}
