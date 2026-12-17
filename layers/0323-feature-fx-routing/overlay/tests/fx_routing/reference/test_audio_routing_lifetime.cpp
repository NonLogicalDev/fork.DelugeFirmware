// SPDX-License-Identifier: GPL-3.0-or-later
#include "processing/fx_routing/audio_routing_lifetime.h"
#include <cassert>
#include <cstddef>
#include <new>

using deluge::fx_routing::AudioRoutingLifetime;
using deluge::fx_routing::AudioRoutingRegistry;
using Status = AudioRoutingRegistry::WalkStatus;

namespace deluge::fx_routing {
struct AudioRoutingLifetimeTestAccess {
	static void setPins(AudioRoutingLifetime& node, uint32_t value) { node.pins_ = value; }
	static void setMembershipEpoch(AudioRoutingLifetime& node, uint32_t value) { node.membershipEpoch_ = value; }
};
}

struct Owner : AudioRoutingLifetime { int routingState{42}; };

int main() {
	int song{};
	AudioRoutingRegistry registry, other;
	Owner first, second, third;
	int output1{}, output2{}, output3{};
	assert(!registry.attachInSongLocked(first, nullptr, &song));
	assert(registry.attachInSongLocked(first, &output1, &song));
	assert(registry.attachInSongLocked(second, &output2, &song));
	assert(registry.attachInSongLocked(third, &output3, &song));
	assert(!registry.attachInSongLocked(first, &output1, &song));
	assert(!other.retireLocked(second)); // A node belongs to exactly one registry.
	assert(!other.pinLocked(second));
	const auto snapshot = registry.snapshotLocked();
	auto cursor = registry.firstPinnedLocked(snapshot);
	assert(cursor.status == Status::Item && cursor.node == &third);
	assert(third.targetLocked() == &output3);
	auto next = registry.nextPinnedLocked(*cursor.node, snapshot);
	assert(next.status == Status::Item && next.node == &second);
	assert(registry.unpinLocked(third));
	cursor = registry.nextPinnedLocked(*next.node, snapshot);
	assert(cursor.status == Status::Item && cursor.node == &first);
	assert(registry.nextPinnedLocked(*cursor.node, snapshot).status == Status::End);
	assert(registry.unpinLocked(first));

	// Deletion while an operation yields invalidates the target and traversal,
	// but the outstanding pin keeps the owner out of the reclaim queue.
	assert(registry.retireLocked(second));
	assert(second.targetLocked() == nullptr);
	assert(!registry.pinLocked(second));
	assert(!registry.retireLocked(second));
	assert(!registry.currentLocked(snapshot));
	assert(registry.nextPinnedLocked(second, snapshot).status == Status::Changed);
	assert(registry.claimReclaimLocked() == nullptr);
	assert(second.routingState == 42);
	assert(registry.unpinLocked(second));
	assert(!registry.unpinLocked(second));
	assert(registry.claimReclaimLocked() == &second);
	assert(registry.claimReclaimLocked() == nullptr);
	assert(!registry.attachInSongLocked(second, &output2, &song)); // Claimed owners cannot be resurrected.

	// A nested control-side reclaimer may run after a claim, but cannot take the
	// same owner again. Other unpinned retired owners remain independently ready.
	assert(registry.retireLocked(first));
	assert(registry.retireLocked(third));
	assert(registry.readyCountLocked() == 2);
	assert(registry.claimReclaimLocked() == &first);
	assert(registry.requeueClaimedLocked(first));
	assert(!registry.requeueClaimedLocked(first));
	assert(registry.readyCountLocked() == 2);
	assert(registry.claimReclaimLocked() == &third);
	assert(registry.claimReclaimLocked() == &first);
	assert(registry.claimReclaimLocked() == nullptr);

	// Reuse the same storage and Output address: an old snapshot must still fail.
	alignas(Owner) std::byte storage[sizeof(Owner)];
	auto* oldOwner = new (storage) Owner;
	assert(registry.attachInSongLocked(*oldOwner, &output1, &song));
	auto oldSnapshot = registry.snapshotLocked();
	assert(registry.retireLocked(*oldOwner));
	assert(registry.claimReclaimLocked() == oldOwner);
	oldOwner->~Owner();
	auto* newOwner = new (storage) Owner;
	assert(registry.attachInSongLocked(*newOwner, &output1, &song));
	assert(registry.firstPinnedLocked(oldSnapshot).status == Status::Changed);
	assert(registry.retireLocked(*newOwner));
	assert(registry.claimReclaimLocked() == newOwner);
	newOwner->~Owner();

	// Exhaustion fails closed; retirement is always possible even when it
	// saturates the generation and invalidates every snapshot.
	AudioRoutingRegistry almostFull(AudioRoutingRegistry::kExhausted - 2);
	Owner last, rejected;
	assert(almostFull.attachInSongLocked(last, &output1, &song));
	const auto lastSnapshot = almostFull.snapshotLocked();
	assert(almostFull.attachInSongLocked(rejected, &output2, &song));
	assert(!almostFull.currentLocked(lastSnapshot));
	assert(almostFull.retireLocked(last));
	assert(!almostFull.currentLocked(AudioRoutingRegistry::kExhausted));
	assert(almostFull.leaveSongLocked(rejected, &song));
	assert(almostFull.joinSongLocked(rejected, &song, &output2)); // Undo/Redo still works at exhaustion.
	assert(almostFull.retireLocked(rejected));
	assert(almostFull.claimReclaimLocked() == &last);
	assert(almostFull.claimReclaimLocked() == &rejected);

	AudioRoutingRegistry pinOverflow;
	Owner full;
	assert(pinOverflow.attachInSongLocked(full, &output1, &song));
	deluge::fx_routing::AudioRoutingLifetimeTestAccess::setPins(full, UINT32_MAX);
	assert(!pinOverflow.pinLocked(full));
	assert(pinOverflow.firstPinnedLocked(pinOverflow.snapshotLocked()).status == Status::PinOverflow);
	assert(pinOverflow.retireLocked(full));
	assert(!pinOverflow.claimReclaimLocked());
	deluge::fx_routing::AudioRoutingLifetimeTestAccess::setPins(full, 1);
	assert(pinOverflow.unpinLocked(full));
	assert(pinOverflow.claimReclaimLocked() == &full);

	// Unpublished objects can be deferred without changing the live registry
	// snapshot. A claimed object is requeued at the tail if its cleanup waits.
	AudioRoutingRegistry deferred;
	Owner detached, later;
	const auto unchanged = deferred.snapshotLocked();
	assert(deferred.retireUnpublishedLocked(detached));
	assert(deferred.currentLocked(unchanged));
	assert(!deferred.retireUnpublishedLocked(detached));
	assert(deferred.retireUnpublishedLocked(later));
	assert(deferred.claimReclaimLocked() == &detached);
	assert(deferred.requeueClaimedLocked(detached));
	assert(deferred.claimReclaimLocked() == &later);
	assert(deferred.claimReclaimLocked() == &detached);
	assert(!deferred.claimReclaimLocked());

	// Membership epoch exhaustion must not prevent removal and re-addition.
	// Transactions cannot validate once its value reaches the sentinel.
	AudioRoutingRegistry membershipSaturation;
	Owner saturating;
	assert(membershipSaturation.attachInSongLocked(saturating, &output1, &song));
	deluge::fx_routing::AudioRoutingLifetimeTestAccess::setMembershipEpoch(saturating, UINT32_MAX - 1);
	assert(membershipSaturation.leaveSongLocked(saturating, &song));
	assert(membershipSaturation.joinSongLocked(saturating, &song, &output1));
	assert(!saturating.membershipCurrentLocked(saturating.membershipSnapshotLocked(), &song));
	assert(membershipSaturation.retireLocked(saturating));
	assert(membershipSaturation.claimReclaimLocked() == &saturating);

	// A wrong-Song hook makes the affected target and global population
	// unavailable without freeing the Output or preventing future playback.
	AudioRoutingRegistry inconsistent;
	Owner affected, unaffected;
	int wrongSong{};
	assert(inconsistent.attachInSongLocked(affected, &output1, &song));
	assert(inconsistent.attachInSongLocked(unaffected, &output2, &song));
	const auto beforeFault = inconsistent.snapshotLocked();
	assert(!inconsistent.leaveSongLocked(affected, &wrongSong));
	assert(inconsistent.invalidateMembershipLocked(affected));
	assert(affected.isOfflineLocked() && !affected.targetInSongLocked(&song));
	assert(!inconsistent.currentLocked(beforeFault));
	assert(!inconsistent.currentLocked(inconsistent.snapshotLocked()));
	assert(!inconsistent.resetPopulationFaultIfEmptyLocked());
	assert(inconsistent.invalidateMembershipLocked(affected)); // Already offline is safe and stays invalid.
	assert(inconsistent.joinSongLocked(affected, &song, &output1));
	assert(!affected.targetInSongLocked(&song)); // Rejoining cannot erase the fault.
	assert(inconsistent.retireLocked(affected));
	assert(!inconsistent.currentLocked(inconsistent.snapshotLocked()));
	assert(inconsistent.retireLocked(unaffected));
	assert(inconsistent.currentLocked(inconsistent.snapshotLocked())); // All targets retired: safe recovery.
	assert(!inconsistent.currentLocked(beforeFault));
	assert(inconsistent.claimReclaimLocked() == &affected);
	assert(inconsistent.claimReclaimLocked() == &unaffected);

	// A fault reported for an unattached object is recoverable explicitly when
	// the registry is empty; it cannot create a usable target accidentally.
	AudioRoutingRegistry emptyFault;
	Owner unattached;
	assert(!emptyFault.invalidateMembershipLocked(unattached));
	assert(!emptyFault.currentLocked(emptyFault.snapshotLocked()));
	assert(emptyFault.resetPopulationFaultIfEmptyLocked());
	assert(emptyFault.currentLocked(emptyFault.snapshotLocked()));
	assert(!emptyFault.attachOfflineLocked(unattached, &output1));
}
