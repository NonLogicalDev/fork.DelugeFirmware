// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "model/instrument/kit.h"
#include "processing/audio_output.h"
#include "processing/fx_routing/audio_routing_owner.h"

namespace deluge::fx_routing {
// The two registries contain different target types. Convert the stored
// complete-object address before adjusting it to the Output base.
struct RoutingBus {
	bool kit{};
	AudioRoutingRegistry& registry() const {
		return kit ? Kit::kitRoutingOwnerRegistry() : AudioOutput::routingOwnerRegistry();
	}
	AudioRoutingOwner* ownerLocked(Output* track) const {
		return kit ? static_cast<Kit*>(track)->kitRoutingOwnerLocked()
		           : static_cast<AudioOutput*>(track)->routingOwnerLocked();
	}
	Output* targetLocked(AudioRoutingOwner& owner, Song* song) const {
		auto* raw = owner.targetInSongLocked(song);
		if (!raw) return nullptr;
		Output* track = kit ? static_cast<Output*>(static_cast<Kit*>(raw))
		                    : static_cast<Output*>(static_cast<AudioOutput*>(raw));
		return ownerLocked(track) == &owner ? track : nullptr;
	}
	uint32_t rateLocked(Output* track, Song* song) const {
		return kit ? static_cast<Kit*>(track)->kitRoutingDelayRateSnapshot(song)
		           : static_cast<AudioOutput*>(track)->routingDelayRateSnapshot();
	}
};
}
