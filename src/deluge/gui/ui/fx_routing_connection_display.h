// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#ifndef snprintf
#include <cstdio>
#endif

namespace deluge::gui::fx_routing {

// Control cables use bipolar percent depth. Zero is the centre of the ruler.
inline void formatControlDepth(char* text, size_t size, int32_t depth) {
	snprintf(text, size, "%s%ld%%", depth > 0 ? "+" : "", static_cast<long>(depth));
}

constexpr int controlDepthPosition(int32_t depth, int first, int last) {
	const int bounded = std::clamp<int32_t>(depth, -100, 100);
	return first + ((bounded + 100) * (last - first) + 100) / 200;
}

// Audio cable values are persisted in millidecibels, even though the encoder moves in whole dB.
inline void formatConnectionGain(char* text, size_t size, int32_t milliDb) {
	const int64_t magnitude = milliDb < 0 ? -static_cast<int64_t>(milliDb) : milliDb;
	if (magnitude % 1000 == 0) {
		snprintf(text, size, "%s%ld dB", milliDb < 0 ? "-" : "", static_cast<long>(magnitude / 1000));
	}
	else {
		snprintf(text, size, "%s%ld.%03ld dB", milliDb < 0 ? "-" : "",
		              static_cast<long>(magnitude / 1000), static_cast<long>(magnitude % 1000));
	}
}

// Map -120 through +24 dB onto an inclusive OLED ruler without overflow.
constexpr int connectionGainPosition(int32_t milliDb, int first, int last) {
	const int64_t bounded = std::clamp<int64_t>(milliDb, -120000, 24000);
	return first + static_cast<int>(((bounded + 120000) * (last - first) + 72000) / 144000);
}
} // namespace deluge::gui::fx_routing
