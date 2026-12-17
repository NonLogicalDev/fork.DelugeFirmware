// SPDX-License-Identifier: GPL-3.0-or-later
#include "model/fx_routing/routing_mode.h"
#include <cassert>

int main() {
	using namespace deluge::fx_routing;
	RoutingMode mode = RoutingMode::FixedChain;
	assert(parseRoutingMode("graph", mode) && mode == RoutingMode::Graph);
	assert(!graphEnabled(mode, false) && graphEnabled(mode, true));
	assert(!parseRoutingMode("unknown", mode) && mode == RoutingMode::Graph);
	assert(!parseRoutingMode("Graph", mode) && mode == RoutingMode::Graph);
	assert(parseRoutingMode("fixed", mode) && mode == RoutingMode::FixedChain);
	assert(!graphEnabled(mode, false) && !graphEnabled(mode, true));
}
