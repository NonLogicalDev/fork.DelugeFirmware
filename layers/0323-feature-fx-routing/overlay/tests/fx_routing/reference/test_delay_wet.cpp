// SPDX-License-Identifier: GPL-3.0-or-later
#include "dsp/delay/delay.h"
#include <array>
#include <cstdint>
#include <cstdio>

int main() {
	constexpr size_t frames = 64;
	for (bool pingPong : {false, true}) {
		Delay delay{};
		delay.pingPong = pingPong;
		std::array<StereoSample, frames> input{};
		std::array<StereoSample, frames> wet{};
		input[0] = {1024, -2048};
		wet.fill({1, 1});
		Delay::State inactive{};
		delay.process(input, inactive, wet);
		if (input[0].l != 1024 || input[0].r != -2048) return 1;
		for (auto s : wet) if (s.l || s.r) return 2;
		bool sawWet = false;
		for (size_t pos = 0; pos < 8192; pos += frames) {
			input.fill({0, 0});
			if (pos == 1024) input[0] = {1 << 24, -(1 << 23)};
			auto dry = input;
			wet.fill({1, 1});
			Delay::State state{.doDelay = false, .userDelayRate = 536870912,
			                   .delayFeedbackAmount = 500000000, .analog_saturation = 5};
			delay.setupWorkingState(state, 1u << 24, pos <= 1024);
			delay.process(input, state, wet);
			for (size_t i = 0; i < frames; ++i) {
				if (static_cast<int64_t>(dry[i].l) + wet[i].l != input[i].l
				    || static_cast<int64_t>(dry[i].r) + wet[i].r != input[i].r) {
					std::fprintf(stderr, "MIX != dry + WET at %zu\n", pos + i);
					return 3;
				}
				sawWet |= wet[i].l != 0 || wet[i].r != 0;
			}
		}
		if (!sawWet) return 4;
	}
	return 0;
}
