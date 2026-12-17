#pragma once
#include "processing/fx_routing/sound_routing_owner.h"
struct Sound {
	Output* track{};
	inline static uint32_t generation{};
	inline static bool populationChanging{};
	deluge::fx_routing::SoundRoutingOwner* owner{};
	uint32_t rate{100};
	auto* routingOwner() const { return owner; }
	uint32_t routingDelayRateSnapshot() const { return rate; }
	static uint32_t routingRetirementGeneration() { return generation; }
	static bool routingRetirementGenerationIsCurrent(uint32_t value) {
		return !populationChanging && value != UINT32_MAX && value == generation;
	}
};
