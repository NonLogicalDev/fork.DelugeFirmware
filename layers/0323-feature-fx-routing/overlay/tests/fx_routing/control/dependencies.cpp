#include "model/fx_routing/control_value.h"
#include "model/fx_routing/dependency_order.h"
#include <array>
#include <cassert>
#include <climits>
#include <cstdio>

using namespace deluge::fx_routing;

// Copy of the previous audio compiler's order selection, retained as a test
// oracle while that compiler uses the shared dependency sorter.
bool previousOrder(const std::array<uint16_t, 4>& ids, std::span<const uint8_t> from,
                   std::span<const uint8_t> to, int output, std::array<uint8_t, 4>& order) {
	std::array<uint8_t, 4> incoming{};
	std::array<bool, 4> visited{};
	for (auto target : to) ++incoming[target];
	for (int n = 0; n < 4; ++n) {
		int chosen = -1;
		for (int i = 0; i < 4; ++i)
			if (!visited[i] && !incoming[i] && (chosen < 0 || (chosen == output && i != output)
			    || (i != output && chosen != output && ids[i] < ids[chosen]))) chosen = i;
		if (chosen < 0) return false;
		order[n] = chosen;
		visited[chosen] = true;
		for (size_t e = 0; e < from.size(); ++e) if (from[e] == chosen) --incoming[to[e]];
	}
	return true;
}

int main() {
	// Audio: input -> EQ -> output, and EQ -> envelope follower. The control
	// link follower -> EQ completes a cycle only when both domains are combined.
	const std::array<uint16_t, 4> ids{1, 2, 3, 4};
	const std::array<uint8_t, 4> from{0, 1, 1, 2}, to{1, 3, 2, 1};
	std::array<uint8_t, 4> order{};
	assert(!orderDependencies(ids, from, to, 3, order));
	assert(orderDependencies(ids, std::span(from).first(3), std::span(to).first(3), 3, order));
	assert(orderDependencies(ids, std::span(from).last(1), std::span(to).last(1), 3, order));
	assert(orderDependencies(ids, std::span(from).first(3), std::span(to).first(3), 3, order));
	assert((order == std::array<uint8_t, 4>{0, 1, 2, 3}));
	const std::array<uint8_t, 1> invalid{4};
	assert(!orderDependencies(ids, invalid, invalid, 3, order));

	const std::array<uint16_t, 4> unsortedIds{7, 2, 12, 1};
	std::array<uint8_t, 16> allFrom{}, allTo{};
	std::array<uint8_t, 4> previous{};
	for (unsigned mask = 0; mask < (1u << 16); ++mask) {
		unsigned count = 0;
		for (unsigned i = 0; i < 16; ++i) if (mask & (1u << i)) {
			allFrom[count] = i / 4;
			allTo[count++] = i % 4;
		}
		for (uint8_t output = 0; output < 4; ++output) {
			const auto source = std::span(allFrom).first(count), destination = std::span(allTo).first(count);
			const bool oldResult = previousOrder(unsortedIds, source, destination, output, previous);
			const bool newResult = orderDependencies(unsortedIds, source, destination, output, order);
			assert(oldResult == newResult);
			if (oldResult) assert(order == previous);
		}
	}

	std::array<ControlContribution, 2> values{{{INT32_MAX, 100}, {INT32_MAX, -100}}};
	assert(applyControl(123, values) == 123); // Clamp once, after cancellation.
	values[1].depthPercent = 0;
	assert(applyControl(1, values) == INT32_MAX);
	values[0] = {INT32_MAX, -100};
	assert(applyControl(-2, values) == INT32_MIN);
	assert(values[0].value == INT32_MAX && values[0].depthPercent == -100);
	values[1].depthPercent = 101;
	assert(applyControl(12, values) == 12);
	std::array<ControlContribution, kMaxCables + 1> oversized{};
	assert(applyControl(17, oversized) == 17);
	std::puts("Combined audio/control dependencies, 262144 legacy graph orderings, and bounded control values pass.");
}
