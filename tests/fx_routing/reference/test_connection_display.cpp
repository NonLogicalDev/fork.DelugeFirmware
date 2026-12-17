// SPDX-License-Identifier: GPL-3.0-or-later
#include "gui/ui/fx_routing_connection_display.h"
#include <cassert>
#include <cstring>

using deluge::gui::fx_routing::connectionGainPosition;
using deluge::gui::fx_routing::formatConnectionGain;

int main() {
	assert(connectionGainPosition(-120000, 6, 121) == 6);
	assert(connectionGainPosition(24000, 6, 121) == 121);
	assert(connectionGainPosition(-200000, 6, 121) == 6);
	assert(connectionGainPosition(50000, 6, 121) == 121);
	assert(connectionGainPosition(0, 6, 121) == 102);
	for (int gain = -120000, previous = 6; gain <= 24000; gain += 1000) {
		const int position = connectionGainPosition(gain, 6, 121);
		assert(position >= previous && position <= 121);
		previous = position;
	}
	char text[24];
	using deluge::gui::fx_routing::controlDepthPosition;
	using deluge::gui::fx_routing::formatControlDepth;
	assert(controlDepthPosition(-100, 6, 121) == 6);
	assert(controlDepthPosition(0, 6, 121) == 64);
	assert(controlDepthPosition(100, 6, 121) == 121);
	formatControlDepth(text, sizeof(text), -100);
	assert(!std::strcmp(text, "-100%"));
	formatControlDepth(text, sizeof(text), 0);
	assert(!std::strcmp(text, "0%"));
	formatControlDepth(text, sizeof(text), 75);
	assert(!std::strcmp(text, "+75%"));
	formatConnectionGain(text, sizeof(text), 0);
	assert(std::strcmp(text, "0 dB") == 0);
	formatConnectionGain(text, sizeof(text), -500);
	assert(std::strcmp(text, "-0.500 dB") == 0);
	formatConnectionGain(text, sizeof(text), 24000);
	assert(std::strcmp(text, "24 dB") == 0);
	formatConnectionGain(text, sizeof(text), -120000);
	assert(std::strcmp(text, "-120 dB") == 0);
}
