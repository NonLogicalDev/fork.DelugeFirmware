// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "model/action/routing_snapshot_epoch.h"

// History operations can yield while allocating or freeing consequences.
// A detached routing transaction must reject every history mutation spanning
// its snapshot, including removal and later reuse of the same Action address.
inline RoutingSnapshotEpoch routingHistoryEpoch;

class ScopedRoutingHistoryMutation {
public:
	ScopedRoutingHistoryMutation() {
		ENTER_CRITICAL_SECTION();
		begun_ = routingHistoryEpoch.beginLocked();
		EXIT_CRITICAL_SECTION();
	}
	~ScopedRoutingHistoryMutation() {
		if (!begun_) return;
		ENTER_CRITICAL_SECTION();
		routingHistoryEpoch.endLocked();
		EXIT_CRITICAL_SECTION();
	}
	ScopedRoutingHistoryMutation(const ScopedRoutingHistoryMutation&) = delete;
	ScopedRoutingHistoryMutation& operator=(const ScopedRoutingHistoryMutation&) = delete;
private:
	bool begun_{};
};
