#pragma once
#include "model/fx_routing/patch.h"
#include "model/fx_routing/routing_mode.h"
#include "OSLikeStuff/timers_interrupts/timers_interrupts.h"
#include <cassert>
namespace deluge::fx_routing { struct AudioRoutingOwner; struct AudioRoutingRegistry; }
enum class OutputType { AUDIO, SYNTH, KIT, OTHER };
inline int fxAccessesAfterRemoval{};
struct Output {
	Output* next{};
	OutputType type{OutputType::AUDIO};
	deluge::fx_routing::RoutingMode mode{deluge::fx_routing::RoutingMode::Graph};
	auto fxRoutingMode() const { return mode; }
	void setFxRoutingModeLocked(deluge::fx_routing::RoutingMode value) { mode = value; }
};
struct AudioOutput : Output {
	static deluge::fx_routing::AudioRoutingRegistry& routingOwnerRegistry();
	deluge::fx_routing::AudioRoutingOwner* owner{};
	deluge::fx_routing::AudioRoutingOwner* routingOwnerLocked() const {
		assert(fxUndoCriticalDepth > 0);
		if (removed) ++fxAccessesAfterRemoval;
		return owner;
	}
	uint32_t routingDelayRateSnapshot() const;
	struct Routing { bool custom{}; bool hasCustomPatch() const { return custom; } } fxRouting;
	uint64_t fxIdentity_{};
	int current{};
	bool refusePrepare{}, refuseCommit{};
	bool removed{};
	int prepareCalls{};
	struct PreparedRoutingEdit {
		AudioOutput* output{};
		int candidate{};
		bool canCommit() const { return output && !output->refuseCommit; }
		deluge::fx_routing::Error commit() {
			if (output->refuseCommit) return deluge::fx_routing::Error::Busy;
			output->current = candidate;
			return deluge::fx_routing::Error::None;
		}
	};
	deluge::fx_routing::Error prepareRoutingActivation(bool enabled, PreparedRoutingEdit& edit) {
		if (removed) { ++fxAccessesAfterRemoval; return deluge::fx_routing::Error::Busy; }
		if (refusePrepare) return deluge::fx_routing::Error::Busy;
		edit.output = this; edit.candidate = enabled ? 1 : 0; return deluge::fx_routing::Error::None;
	}
	void serviceRoutingResources() {}
	deluge::fx_routing::Error prepareRoutingPatch(const deluge::fx_routing::Patch& patch, PreparedRoutingEdit& edit) {
		if (removed) { ++fxAccessesAfterRemoval; return deluge::fx_routing::Error::Busy; }
		++prepareCalls;
		if (refusePrepare) return deluge::fx_routing::Error::Busy;
		edit.output = this;
		edit.candidate = patch.cableCount;
		return deluge::fx_routing::Error::None;
	}
};
