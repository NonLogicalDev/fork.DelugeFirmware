// SPDX-License-Identifier: GPL-3.0-or-later
#include "processing/fx_routing/overdub_reservation.h"
#include "model/fx_routing/routing_state.h"
#include <cassert>
#include <cstdlib>
using namespace deluge::fx_routing;

int main() {
	OverdubReservationSlot slot;
	OverdubReservation first{}, refill{};
	first.generation = 1;
	first.enabled = true;
	assert(slot.install(&first));
	assert(!slot.install(&refill)); // one pending destination at a time
	assert(!slot.take(2, true)); // route changed
	assert(!slot.take(1, false)); // feature flag changed
	assert(slot.take(1, true) == &first);
	assert(!slot.take(1, true)); // simultaneous second launch is refused
	refill.generation = 1;
	refill.enabled = true;
	assert(slot.install(&refill));
	assert(slot.take(1, true) == &refill); // control-side refill supports next layer
	assert(slot.install(&first));
	assert(slot.release() == &first); // Song/output teardown
	assert(!slot.release());
	Patch patch = RoutingState::fixedRenderPatch();
	patch.cableCount = 1;
	patch.cables[0] = {{kInputId, Port::Output}, {kOutputId, Port::Input}, 0, false};
	int attempts = 0, releases = 0;
	auto free = [&](void* p) { ++releases; std::free(p); };
	auto failFirst = [&](size_t) -> void* { ++attempts; return nullptr; };
	assert(slot.prepare(patch, 3, true, failFirst, free) == OverdubReservationSlot::PrepareResult::NoMemory);
	assert(!slot.get() && attempts == 1 && releases == 0);
	auto failSecond = [&](size_t bytes) -> void* { return ++attempts == 2 ? nullptr : std::malloc(bytes); };
	attempts = 0;
	assert(slot.prepare(patch, 3, true, failSecond, free) == OverdubReservationSlot::PrepareResult::NoMemory);
	assert(!slot.get() && attempts == 2 && releases == 1);
	auto failThird = [&](size_t bytes) -> void* { return ++attempts == 3 ? nullptr : std::malloc(bytes); };
	attempts = 0;
	assert(slot.prepare(patch, 3, true, failThird, free) == OverdubReservationSlot::PrepareResult::NoMemory);
	assert(!slot.get() && attempts == 3 && releases == 3);
	auto failFourth = [&](size_t bytes) -> void* { return ++attempts == 4 ? nullptr : std::malloc(bytes); };
	attempts = 0;
	assert(slot.prepare(patch, 3, true, failFourth, free) == OverdubReservationSlot::PrepareResult::NoMemory);
	assert(!slot.get() && attempts == 4 && releases == 6);
	auto allocate = [](size_t bytes) { return std::malloc(bytes); };
	assert(slot.prepare(patch, 3, true, allocate, free) == OverdubReservationSlot::PrepareResult::Ready);
	auto* produced = slot.take(3, true);
	assert(produced && produced->scratch && produced->storage);
	assert(produced->retirement);
	produced->retirement->~RoutingRetirement();
	free(produced->retirement);
	free(produced->scratch);
	produced->storage->~Storage();
	free(produced->storage);
	produced->~OverdubReservation();
	free(produced);
	assert(slot.prepare(patch, 4, false, allocate, free) == OverdubReservationSlot::PrepareResult::Ready);
	produced = slot.take(4, false);
	assert(produced && produced->storage && produced->retirement && !produced->scratch);
	produced->storage->~Storage();
	free(produced->storage);
	produced->retirement->~RoutingRetirement();
	free(produced->retirement);
	produced->~OverdubReservation();
	free(produced);
}
