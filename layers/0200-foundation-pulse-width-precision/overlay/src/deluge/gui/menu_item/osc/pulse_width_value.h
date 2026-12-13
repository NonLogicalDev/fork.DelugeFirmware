#pragma once
#include <algorithm>
#include <cstdint>

namespace deluge::gui::menu_item::osc {
constexpr int32_t pulseWidthHundredths(int32_t raw) {
	constexpr int64_t span = int64_t{1} << 31;
	return static_cast<int32_t>((static_cast<int64_t>(raw) * 5000 + span / 2) / span);
}
constexpr int32_t stepPulseWidth(int32_t raw, int32_t offset, bool fine) {
	const int64_t delta = static_cast<int64_t>(offset) * 42949672 / (fine ? 100 : 1);
	return std::clamp<int64_t>(static_cast<int64_t>(raw) + delta, 0, INT32_MAX);
}
}
