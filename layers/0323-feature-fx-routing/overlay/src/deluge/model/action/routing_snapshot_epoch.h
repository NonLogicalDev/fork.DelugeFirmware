// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "OSLikeStuff/timers_interrupts/timers_interrupts.h"
#include <cstdint>

// Routing Undo snapshots index into the Song's Clip arrays. Writers bracket
// structural mutations, including their yielding portions; readers capture
// and validate a generation under audio exclusion before dereferencing.
// Saturation fails closed rather than permitting an old snapshot to revive.
class RoutingSnapshotEpoch {
public:
	uint32_t snapshotLocked() const { return generation_; }
	bool currentLocked(uint32_t snapshot) const {
		return !poisoned_ && depth_ == 0 && snapshot != UINT32_MAX && snapshot == generation_;
	}
	bool beginLocked() {
		if (depth_ == UINT32_MAX) { poisoned_ = true; return false; }
		++depth_;
		advanceLocked();
		return true;
	}
	void endLocked() {
		if (!depth_) { poisoned_ = true; return; }
		advanceLocked();
		--depth_;
	}
	// Allows exhaustion and nesting to be exercised without billions of calls.
	explicit RoutingSnapshotEpoch(uint32_t initial = 0) : generation_(initial) {}
private:
	void advanceLocked() { if (generation_ != UINT32_MAX) ++generation_; }
	uint32_t generation_{};
	uint32_t depth_{};
	bool poisoned_{};
};

inline RoutingSnapshotEpoch routingSnapshotEpoch;

class ScopedRoutingSnapshotMutation {
public:
	ScopedRoutingSnapshotMutation() {
		ENTER_CRITICAL_SECTION();
		begun_ = routingSnapshotEpoch.beginLocked();
		EXIT_CRITICAL_SECTION();
	}
	~ScopedRoutingSnapshotMutation() {
		if (!begun_) return;
		ENTER_CRITICAL_SECTION();
		routingSnapshotEpoch.endLocked();
		EXIT_CRITICAL_SECTION();
	}
	ScopedRoutingSnapshotMutation(const ScopedRoutingSnapshotMutation&) = delete;
	ScopedRoutingSnapshotMutation& operator=(const ScopedRoutingSnapshotMutation&) = delete;
private:
	bool begun_{};
};
