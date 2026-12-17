// SPDX-License-Identifier: GPL-3.0-or-later
// Render the same graphs with different compiler versions to compare scheduling.
#include "dsp/delay/delay.h"
#include "model/fx_routing/compile.h"
#include "model/fx_routing/routing_state.h"
#include "processing/fx_routing/execute.h"
#include <array>
#include <cstdio>
#include <fstream>

using namespace deluge::fx_routing;

int main(int argc, char** argv) {
	if (argc != 2) return 1;
	std::ofstream output(argv[1], std::ios::binary);
	if (!output) return 2;
	for (int shape = 0; shape < 3; ++shape) {
		Patch patch = RoutingState::fixedRenderPatch();
		if (shape == 1) {
			patch.cableCount = 5;
			patch.cables[0] = {{kInputId, Port::Output}, {kEqualizerId, Port::Input}, 0, false};
			patch.cables[1] = {{kEqualizerId, Port::Output}, {kDelayId, Port::Input}, 0, false};
			patch.cables[2] = {{kInputId, Port::Output}, {kOutputId, Port::Input}, 0, false};
			patch.cables[3] = {{kDelayId, Port::DelayMix}, {kOutputId, Port::Input}, 0, false};
			patch.cables[4] = {{kDelayId, Port::DelayWet}, {kOutputId, Port::Input}, 0, false};
		} else if (shape == 2) {
			patch.cableCount = 4;
			patch.cables[0] = {{kInputId, Port::Output}, {kDelayId, Port::Input}, 0, false};
			patch.cables[1] = {{kDelayId, Port::DelayWet}, {kEqualizerId, Port::Input}, 0, false};
			patch.cables[2] = {{kEqualizerId, Port::Output}, {kOutputId, Port::Input}, 0, false};
			patch.cables[3] = {{kDelayId, Port::DelayMix}, {kOutputId, Port::Input}, 0, false};
		}
		Plan plan{};
		if (compile(patch, plan) != deluge::fx_routing::Error::None) return 3;
		GainRamps gains;
		gains.sync(plan);
		Delay delay{};
		delay.pingPong = shape == 2;
		std::array<StereoSample, (kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES> scratch{};
		bool heardTail = false;
		for (size_t pos = 0; pos < 8192; pos += 64) {
			std::array<StereoSample, 64> audio{};
			if (pos == 1024) audio[0] = {1 << 24, -(1 << 23)};
			Delay::State state{.doDelay = false, .userDelayRate = 536870912,
			                   .delayFeedbackAmount = 500000000, .analog_saturation = 5};
			delay.setupWorkingState(state, 1u << 24, pos <= 1024);
			if (!execute(plan, audio, scratch, gains,
			             [](auto block) { for (auto& sample : block) { sample.l /= 2; sample.r /= 2; } },
			             [&](auto block, auto wet) { delay.process(block, state, wet); })) return 4;
			if (pos > 1088) for (auto sample : audio) heardTail |= sample.l != 0 || sample.r != 0;
			output.write(reinterpret_cast<const char*>(audio.data()), sizeof(audio));
		}
		if (!heardTail) { std::fprintf(stderr, "graph %d produced no delay tail\n", shape); return 5; }
	}
	return output ? 0 : 6;
}
