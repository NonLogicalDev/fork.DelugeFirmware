// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "model/fx_routing/patch.h"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <span>

namespace deluge::fx_routing {

// One sampled control signal and its signed cable depth. Producers and the
// base parameter use the Deluge signed 32-bit parameter domain; the result is
// transient and must never be written back to the automated base parameter.
struct ControlContribution {
	int32_t value;
	int16_t depthPercent; // -100 through +100.
};

// Inputs are bounded by the compiled cable capacity. Accumulate in 64 bits and
// clamp only after summing so opposing sources cancel even near the endpoints.
// This does no allocation and leaves the caller's base and source values intact.
inline int32_t applyControl(int32_t base, std::span<const ControlContribution> contributions) {
	if (contributions.size() > kMaxCables) return base;
	int64_t value = base;
	for (const auto& contribution : contributions) {
		if (contribution.depthPercent < -100 || contribution.depthPercent > 100) return base;
		value += (static_cast<int64_t>(contribution.value) * contribution.depthPercent) / 100;
	}
	return static_cast<int32_t>(std::clamp<int64_t>(value, std::numeric_limits<int32_t>::min(),
	                                                  std::numeric_limits<int32_t>::max()));
}

} // namespace deluge::fx_routing
