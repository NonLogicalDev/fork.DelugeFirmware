#pragma once
#include "processing/audio_output.h"
enum class DrumType { SOUND, OTHER };
struct Drum { Drum* next{}; DrumType type{DrumType::OTHER}; };
struct Kit : Output {
	Drum* firstDrum{};
	Kit() { type = OutputType::KIT; }
	deluge::fx_routing::AudioRoutingOwner* bus{};
	static deluge::fx_routing::AudioRoutingRegistry& kitRoutingOwnerRegistry() {
		return AudioOutput::routingOwnerRegistry();
	}
	auto* kitRoutingOwnerLocked() { return bus; }
	uint32_t kitRoutingDelayRateSnapshot(Song*) { return 100; }
};
