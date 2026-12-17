// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "dsp/delay/delay_buffer.h"
#include "model/fx_routing/routing_state.h"
#include "processing/fx_routing/delay_handoff.h"

namespace deluge::fx_routing {
struct OverdubReservation;
// One node is reserved before an output can acquire routing-owned resources.
struct RoutingRetirement {
	RoutingRetirement* next{};
	StereoSample* scratch{};
	RoutingState::Storage* storage{};
	OverdubReservation* standby{};
	OverdubReservation* consumed{};
	DelayHandoff handoff{};
	DelayBuffer primary{};
	DelayBuffer secondary{};
	bool capture(Delay& delay, DelayHandoff& source, StereoSample* ownedScratch, RoutingState::Storage* ownedStorage,
	             OverdubReservation* ownedStandby, OverdubReservation* ownedConsumed) {
		if (primary.isActive() || secondary.isActive() || scratch || storage || standby || consumed) return false;
		if (!source.transferAllTo(handoff)) return false;
		if (!primary.takeFrom(delay.primaryBuffer) || !secondary.takeFrom(delay.secondaryBuffer)) return false;
		scratch = ownedScratch;
		storage = ownedStorage;
		standby = ownedStandby;
		consumed = ownedConsumed;
		return true;
	}
};

// External synchronization protects the list; neither operation allocates or frees.
class RoutingRetirementList {
public:
	void push(RoutingRetirement* node) { node->next = head_; head_ = node; }
	RoutingRetirement* takeAll() { auto* result = head_; head_ = nullptr; return result; }
private:
	RoutingRetirement* head_{};
};
} // namespace deluge::fx_routing
