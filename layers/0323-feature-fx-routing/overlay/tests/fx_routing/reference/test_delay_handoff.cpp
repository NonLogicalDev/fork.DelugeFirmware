// SPDX-License-Identifier: GPL-3.0-or-later
#include "processing/fx_routing/delay_handoff.h"
#include "processing/fx_routing/retirement.h"
#include <array>
#include <cassert>
#include <cstdint>

extern uint32_t fx_test_allocations;
extern uint32_t fx_test_deallocations;
extern void (*fx_test_before_deallocate)();

static deluge::fx_routing::DelayHandoff* reclaiming;
static deluge::fx_routing::RoutingRetirement* retiring;
static Delay* retiringDelay;
static bool capturedDuringFree;
static void retireDuringFree() {
	capturedDuringFree = retiring->capture(*retiringDelay, *reclaiming, nullptr, nullptr, nullptr, nullptr);
	assert(capturedDuringFree);
	assert(!retiring->handoff.needsReclaim()); // The allocation was detached before destruction.
}

int main() {
	using deluge::fx_routing::DelayHandoff;
	using deluge::fx_routing::RoutingRetirement;
	using deluge::fx_routing::RoutingRetirementList;
	constexpr uint32_t rate = 536870912;
	DelayHandoff handoff;
	Delay delay{};
	assert(!handoff.prepare(0, 1, true));
	assert(handoff.prepare(rate, 1, true));
	assert(!handoff.prepare(rate, 2, true));
	auto allocations = fx_test_allocations, releases = fx_test_deallocations;
	assert(!handoff.matches(rate + 1, 1));
	assert(handoff.adopt(delay, 9) == DelayHandoff::Result::Stale);
	assert(!delay.isActive());
	assert(fx_test_allocations == allocations && fx_test_deallocations == releases);
	assert(handoff.reclaim());
	assert(fx_test_deallocations == releases + 1);
	assert(handoff.prepare(rate, 2, true));
	allocations = fx_test_allocations;
	releases = fx_test_deallocations;
	assert(handoff.matches(rate, 2));
	assert(handoff.adopt(delay, 2) == DelayHandoff::Result::Applied);
	assert(delay.secondaryBuffer.isActive() && !delay.primaryBuffer.isActive());
	assert(fx_test_allocations == allocations && fx_test_deallocations == releases);
	// Automation can change the rate during the transition fade. The first
	// render uses the prepared buffer by resampling, without replacing it.
	delay.syncLevel = SYNC_LEVEL_NONE;
	Delay::State working{.doDelay = false, .userDelayRate = static_cast<int32_t>(rate + 10000000),
	                     .delayFeedbackAmount = 500000000, .analog_saturation = 5};
	delay.setupWorkingState(working, 1u << 24, true);
	std::array<StereoSample, 64> block{};
	delay.process(block, working);
	assert(fx_test_allocations == allocations && fx_test_deallocations == releases);
	assert(handoff.reclaim());
	assert(handoff.prepare(0, 3, false));
	allocations = fx_test_allocations;
	releases = fx_test_deallocations;
	assert(handoff.adopt(delay, 3) == DelayHandoff::Result::Applied);
	assert(!delay.isActive());
	assert(fx_test_allocations == allocations && fx_test_deallocations == releases);
	assert(handoff.reclaim());
	assert(fx_test_deallocations == releases + 1);
	assert(handoff.prepare(rate, 7, true));
	allocations = fx_test_allocations;
	releases = fx_test_deallocations;
	assert(handoff.adopt(delay, 8) == DelayHandoff::Result::Stale);
	assert(!delay.isActive());
	assert(fx_test_allocations == allocations && fx_test_deallocations == releases);
	assert(handoff.reclaim());
	assert(fx_test_deallocations == releases + 1);
	assert(handoff.prepare(rate, 9, true));
	releases = fx_test_deallocations;
	assert(handoff.cancelPrepared());
	assert(fx_test_deallocations == releases + 1);
	assert(!handoff.cancelPrepared());

	// Readiness and transfer use the same predicate. Busy and retired
	// destinations must reject without consuming the source or allocating.
	DelayHandoff source, destination;
	assert(source.prepare(rate, 20, true));
	assert(!source.canTransferTo(source) && !source.transferReadyTo(source));
	assert(destination.prepare(rate, 21, true));
	assert(!source.canTransferTo(destination) && !source.transferReadyTo(destination));
	assert(source.matches(rate, 20) && destination.matches(rate, 21));
	destination.cancelForPanic();
	assert(!source.canTransferTo(destination) && !source.transferReadyTo(destination));
	assert(destination.reclaim());
	allocations = fx_test_allocations;
	releases = fx_test_deallocations;
	assert(source.canTransferTo(destination));
	assert(source.transferReadyTo(destination));
	assert(!source.pending() && destination.matches(rate, 20));
	assert(fx_test_allocations == allocations && fx_test_deallocations == releases);
	assert(destination.cancelPrepared());

	// A destroyed output moves its owned buffers to its preallocated node;
	// the render-side transfer and enqueue must not free them.
	RoutingRetirement node, second;
	RoutingRetirementList retired;
	assert(!retired.takeAll());
	assert(handoff.prepare(rate, 10, true));
	assert(delay.primaryBuffer.init(rate) == ::Error::NONE);
	allocations = fx_test_allocations;
	releases = fx_test_deallocations;
	assert(node.capture(delay, handoff, nullptr, nullptr, nullptr, nullptr));
	retired.push(&node);
	retired.push(&second);
	assert(fx_test_allocations == allocations && fx_test_deallocations == releases);
	assert(retired.takeAll() == &second && second.next == &node && node.next == nullptr);
	assert(!retired.takeAll());
	assert(node.handoff.cancelPrepared());
	node.primary.discard();
	assert(fx_test_deallocations == releases + 2);

	RoutingRetirement concurrentRetirement;
	assert(handoff.prepare(rate, 11, true));
	assert(handoff.adopt(delay, 12) == DelayHandoff::Result::Stale);
	reclaiming = &handoff;
	retiring = &concurrentRetirement;
	retiringDelay = &delay;
	fx_test_before_deallocate = retireDuringFree;
	releases = fx_test_deallocations;
	assert(handoff.reclaim());
	assert(capturedDuringFree && fx_test_deallocations == releases + 1);
}
