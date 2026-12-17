// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string_view>

namespace deluge::fx_routing {
enum class RoutingMode : uint8_t { FixedChain, Graph };

constexpr bool parseRoutingMode(std::string_view value, RoutingMode& result) {
	if (value == "fixed") result = RoutingMode::FixedChain;
	else if (value == "graph") result = RoutingMode::Graph;
	else return false;
	return true;
}

constexpr bool graphEnabled(RoutingMode mode, bool featureFlag) {
	return featureFlag && mode == RoutingMode::Graph;
}
} // namespace deluge::fx_routing
