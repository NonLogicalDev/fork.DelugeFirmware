#pragma once
#include "model/fx_routing/routing_mode.h"
inline struct Epoch {
	uint32_t snapshotLocked() const { return 1; }
	bool currentLocked(uint32_t value) const { return value == 1; }
} routingSnapshotEpoch;
struct Kit : Output {
	static auto& kitRoutingOwnerRegistry() {
		static deluge::fx_routing::AudioRoutingRegistry registry;
		return registry;
	}
	deluge::fx_routing::AudioRoutingOwner* kitRoutingOwnerLocked() { return nullptr; }
	uint32_t kitRoutingDelayRateSnapshot(Song*) { return 0; }
};
inline Output* selectedTrack(Song* song) { return song ? song->firstOutput : nullptr; }
inline Output* soundTrack(Song*, Sound* sound) { return sound->track; }
