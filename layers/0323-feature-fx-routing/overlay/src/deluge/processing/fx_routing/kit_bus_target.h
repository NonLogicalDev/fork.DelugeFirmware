// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "model/action/routing_snapshot_epoch.h"
#include "model/instrument/kit.h"
#include "model/settings/runtime_feature_settings.h"
#include "model/song/song.h"
#include "processing/audio_output.h"

namespace deluge::fx_routing {

// The editor checks Affect Entire. This token checks the selected Kit and its membership under audio exclusion.
// A pin keeps the bus owner alive across allocations, never the Kit, Clip or Song.
class KitBusTarget {
public:
	bool captureLocked(Song* song, Clip* clip, Kit* kit) {
		*this = {};
		epoch_ = routingSnapshotEpoch.snapshotLocked();
		if (!selectedLocked(song, clip, kit)) return false;
		song_ = song;
		clip_ = clip;
		kit_ = kit;
		clipIdentity_ = clip->routingSnapshotIdentity();
		membership_ = kit->kitRoutingMembershipSnapshotLocked();
		return clipIdentity_ && kit->kitRoutingMembershipCurrentLocked(membership_, song);
	}

	bool currentLocked() const {
		return selectedLocked(song_, clip_, kit_) && clipIdentity_ && clip_->routingSnapshotIdentity() == clipIdentity_
		       && kit_->kitRoutingMembershipCurrentLocked(membership_, song_);
	}

	AudioRoutingOwner* pinSelectedRoutingOwnerLocked() const {
		if (!currentLocked()) return nullptr;
		auto* owner = kit_->kitRoutingOwnerLocked();
		auto& registry = Kit::kitRoutingOwnerRegistry();
		return owner && owner->targetInSongLocked(song_) == kit_ && registry.pinLocked(*owner) ? owner : nullptr;
	}

	// Preparation can allocate and yield. Only the detached Patch and the shared bus DSP are involved;
	// the Audio Output registry never sees a Kit.
	static Error prepareUnpublishedRoutingOwner(const Patch& detachedPatch, bool enabled, AudioRoutingOwner*& result) {
		return AudioOutput::prepareUnpublishedRoutingOwner(detachedPatch, enabled, result);
	}

	// A live Kit without an owner has the fixed signal path. Preserve its running Delay when opening the
	// editor. Apply custom patches afterwards via PreparedEdit so a topology change gets a Delay handoff.
	bool attachSelectedRoutingOwnerLocked(AudioRoutingOwner* owner) const {
		if (!owner || !currentLocked() || kit_->kitRoutingOwnerLocked() || owner->state().hasCustomPatch()
		    || !owner->attachInSongLocked(Kit::kitRoutingOwnerRegistry(), kit_, song_)) return false;
		owner->transition().panic(owner->state(), true);
		owner->rendered() = true;
		kit_->draftBusOwner_ = owner;
		return true;
	}

private:
	bool selectedLocked(Song* song, Clip* clip, Kit* kit) const {
		// Kit destruction brackets the entire teardown with a snapshot mutation. Check the epoch before
		// following saved pointers, even if a replacement Kit has the same address and membership count.
		return routingSnapshotEpoch.currentLocked(epoch_) && song && currentSong == song && clip
		       && song->getCurrentClip() == clip && kit && clip->output == kit && kit->type == OutputType::KIT
		       && graphEnabled(kit->fxRoutingMode(), runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting));
	}

	Song* song_{};
	Clip* clip_{};
	Kit* kit_{};
	uint32_t clipIdentity_{};
	uint32_t membership_{};
	uint32_t epoch_{};
};

} // namespace deluge::fx_routing
