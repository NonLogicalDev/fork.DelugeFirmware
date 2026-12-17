#pragma once
#include "playback/playback_handler.h"
#include "processing/fx_routing/audio_routing_owner.h"
static deluge::fx_routing::AudioRoutingRegistry registry;
deluge::fx_routing::AudioRoutingRegistry& AudioOutput::routingOwnerRegistry() { return registry; }
uint32_t AudioOutput::routingDelayRateSnapshot() const {
	assert(fxUndoCriticalDepth && !removed);
	return owner->rate;
}
