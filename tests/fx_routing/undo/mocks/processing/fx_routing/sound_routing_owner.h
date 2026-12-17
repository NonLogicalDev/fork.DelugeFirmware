#pragma once
#include "model/fx_routing/patch.h"
namespace deluge::fx_routing {
struct SoundRoutingOwner {
	uint32_t identityValue{1};
	int current{};
	int actionPins{};
	bool retired{}, refusePrepare{}, refuseCommit{};
	bool custom{true};
	uint32_t identity() const { return identityValue; }
	bool pinActionLocked() { if (retired) return false; ++actionPins; return true; }
	void unpinAction() { --actionPins; }
	bool actionTargetAliveLocked() const { return !retired; }
	bool hasCustomPatch() const { return custom; }
	void service() {}
	struct PreparedActivation {
		SoundRoutingOwner* owner{};
		int candidate{};
		bool canCommit() const { return owner && !owner->retired && !owner->refuseCommit; }
		Error commit() { if (!canCommit()) return Error::Busy; owner->current = candidate; return Error::None; }
	};
	Error prepareActivation(bool enabled, PreparedActivation& edit, uint32_t) {
		if (retired || refusePrepare) return Error::Busy;
		edit.owner = this; edit.candidate = enabled ? 1 : 0; return Error::None;
	}
	struct PreparedEdit {
		SoundRoutingOwner* owner{};
		int candidate{};
		bool canCommit() const { return owner && !owner->retired && !owner->refuseCommit; }
		Error commit() { if (!canCommit()) return Error::Busy; owner->current = candidate; return Error::None; }
	};
	Error preparePatch(const Patch& patch, bool, PreparedEdit& edit, uint32_t) {
		if (retired || refusePrepare) return Error::Busy;
		edit.owner = this; edit.candidate = patch.cableCount; return Error::None;
	}
};
}
