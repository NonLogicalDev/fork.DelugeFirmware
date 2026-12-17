// Scratch-only guard for parameter collection and backup-array ownership.
#pragma once
#include "model/action/routing_snapshot_epoch.h"

inline RoutingSnapshotEpoch routingParamEpoch;

class ScopedRoutingParamMutation {
public:
	explicit ScopedRoutingParamMutation(bool enabled = true) {
		if (!enabled) return;
		ENTER_CRITICAL_SECTION();
		begun_ = routingParamEpoch.beginLocked();
		EXIT_CRITICAL_SECTION();
	}
	~ScopedRoutingParamMutation() {
		if (!begun_) return;
		ENTER_CRITICAL_SECTION();
		routingParamEpoch.endLocked();
		EXIT_CRITICAL_SECTION();
	}
	ScopedRoutingParamMutation(const ScopedRoutingParamMutation&) = delete;
	ScopedRoutingParamMutation& operator=(const ScopedRoutingParamMutation&) = delete;
private:
	bool begun_{};
};
