#pragma once
#include <algorithm>
#include <cstdint>

namespace deluge::gui::menu_item::osc {
constexpr int32_t drumDecayHundredths(int32_t raw) {
	return static_cast<int32_t>(((static_cast<int64_t>(raw) - INT32_MIN) * 5000 + (int64_t{1} << 31)) >> 32);
}
constexpr int32_t stepDrumDecay(int32_t raw, int32_t offset, bool fine) {
	const int64_t delta = static_cast<int64_t>(offset) * 85899345 / (fine ? 100 : 1);
	return std::clamp<int64_t>(static_cast<int64_t>(raw) + delta, INT32_MIN, INT32_MAX);
}
}
