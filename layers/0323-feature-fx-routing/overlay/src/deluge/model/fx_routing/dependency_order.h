// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "model/fx_routing/patch.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace deluge::fx_routing {

// Order a bounded set of module dependencies, regardless of signal type. Callers
// validate port compatibility and duplicate edges before ordering. `last` is the
// audio Output module, which stays after other ready nodes to retain fixed-path
// behavior. The source and destination arrays contain indices, not module IDs.
inline bool orderDependencies(std::span<const uint16_t> ids, std::span<const uint8_t> from,
                              std::span<const uint8_t> to, uint8_t last, std::span<uint8_t> order) {
	if (ids.size() > kMaxModules || from.size() != to.size() || from.size() > kMaxCables
	    || order.size() < ids.size() || last >= ids.size()) return false;
	std::array<uint8_t, kMaxModules> incoming{};
	std::array<bool, kMaxModules> visited{};
	for (std::size_t e = 0; e < from.size(); ++e) {
		if (from[e] >= ids.size() || to[e] >= ids.size()) return false;
		++incoming[to[e]];
	}
	for (std::size_t n = 0; n < ids.size(); ++n) {
		int chosen = -1;
		for (std::size_t i = 0; i < ids.size(); ++i) {
			if (visited[i] || incoming[i]) continue;
			if (chosen < 0 || (chosen == last && i != last)
			    || (i != last && chosen != last && ids[i] < ids[chosen])) chosen = i;
		}
		if (chosen < 0) return false;
		order[n] = chosen;
		visited[chosen] = true;
		for (std::size_t e = 0; e < from.size(); ++e)
			if (from[e] == chosen) --incoming[to[e]];
	}
	return true;
}

} // namespace deluge::fx_routing
