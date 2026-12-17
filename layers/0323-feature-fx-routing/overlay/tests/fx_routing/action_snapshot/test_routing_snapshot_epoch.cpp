// SPDX-License-Identifier: GPL-3.0-or-later
#include "model/action/routing_snapshot_epoch.h"
#include "model/action/routing_history_epoch.h"
#include <cassert>

static int criticalDepth;
extern "C" void ENTER_CRITICAL_SECTION() { ++criticalDepth; }
extern "C" void EXIT_CRITICAL_SECTION() { assert(criticalDepth > 0); --criticalDepth; }

int main() {
	RoutingSnapshotEpoch epoch;
	const auto original = epoch.snapshotLocked();
	assert(epoch.currentLocked(original));
	assert(epoch.beginLocked());
	const auto duringOuter = epoch.snapshotLocked();
	assert(!epoch.currentLocked(original) && !epoch.currentLocked(duringOuter));
	assert(epoch.beginLocked());
	epoch.endLocked();
	assert(!epoch.currentLocked(epoch.snapshotLocked())); // Outer mutation still active.
	epoch.endLocked();
	assert(epoch.currentLocked(epoch.snapshotLocked()));
	assert(!epoch.currentLocked(original));

	RoutingSnapshotEpoch nearSaturation(UINT32_MAX - 2);
	assert(nearSaturation.beginLocked());
	nearSaturation.endLocked();
	assert(!nearSaturation.currentLocked(nearSaturation.snapshotLocked()));
	assert(nearSaturation.beginLocked()); // Writers remain functional at saturation.
	nearSaturation.endLocked();
	assert(!nearSaturation.currentLocked(nearSaturation.snapshotLocked()));

	RoutingSnapshotEpoch unmatched;
	unmatched.endLocked();
	assert(!unmatched.currentLocked(unmatched.snapshotLocked()));

	const auto before = routingSnapshotEpoch.snapshotLocked();
	{
		ScopedRoutingSnapshotMutation outer;
		assert(criticalDepth == 0 && !routingSnapshotEpoch.currentLocked(before));
		{
			ScopedRoutingSnapshotMutation nested;
			assert(criticalDepth == 0 && !routingSnapshotEpoch.currentLocked(routingSnapshotEpoch.snapshotLocked()));
		}
		assert(!routingSnapshotEpoch.currentLocked(routingSnapshotEpoch.snapshotLocked()));
	}
	assert(criticalDepth == 0 && routingSnapshotEpoch.currentLocked(routingSnapshotEpoch.snapshotLocked()));

	const auto historyBefore = routingHistoryEpoch.snapshotLocked();
	{
		ScopedRoutingHistoryMutation outer;
		assert(criticalDepth == 0 && !routingHistoryEpoch.currentLocked(historyBefore));
		{
			ScopedRoutingHistoryMutation nested;
			assert(criticalDepth == 0 && !routingHistoryEpoch.currentLocked(routingHistoryEpoch.snapshotLocked()));
		}
	}
	assert(!routingHistoryEpoch.currentLocked(historyBefore));
	assert(routingHistoryEpoch.currentLocked(routingHistoryEpoch.snapshotLocked()));
}
