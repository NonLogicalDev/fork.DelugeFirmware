// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "memory/general_memory_allocator.h"
#include "storage/fx_routing_preset_processor.h"
#include <new>

namespace deluge::fx_routing {

// Owns the values changed by a preset, not the graph or timeline automation.
// The caller owns and pins the target throughout capture, validation and apply.
class PresetChange {
public:
	static PresetChange* create(const GraphPreset& after, RoutingState::Domain domain,
	                            ParamManager& manager, ModControllableAudio& owner) {
		void* memory = GeneralMemoryAllocator::get().allocExternal(sizeof(PresetChange));
		if (!memory) return nullptr;
		auto* change = new (memory) PresetChange;
		change->domain_ = domain;
		change->after_ = after;
		// Capture the fields the new graph changes, including fields for modules
		// absent from the old graph. Undo must restore those shared native values.
		if (!validateCompletePreset(after, domain, manager, owner)
		    || !processorSettingsReady(after, owner)
		    || !captureNativeValues(after.graph, domain, manager, change->before_)
		    || !captureProcessorSettings(owner, change->before_)) {
			change->destroy();
			return nullptr;
		}
		return change;
	}

	void destroy() { this->~PresetChange(); delugeDealloc(this); }
	const GraphPreset& before() const { return before_; }
	const GraphPreset& after() const { return after_; }

	bool ready(bool redo, ParamManager& manager, ModControllableAudio& owner) const {
		const auto& snapshot = redo ? after_ : before_;
		return validateCompletePreset(snapshot, domain_, manager, owner) && processorSettingsReady(snapshot, owner);
	}

	// Call only outside audio exclusion, after revalidating the pinned target,
	// stopped transport and silence, and only when the caller guarantees that
	// these remain true until all values and the graph have been published.
	// Preflight all allocations and graph edits before calling this function.
	bool apply(bool redo, ModelStackWithThreeMainThings* stack, ParamManager& manager,
	           ModControllableAudio& owner) const {
		if (!ready(redo, manager, owner)) return false;
		return applyNativeAndProcessorSettings(redo ? after_ : before_, domain_, stack, manager, owner);
	}

private:
	RoutingState::Domain domain_{};
	GraphPreset before_{};
	GraphPreset after_{};
};
} // namespace deluge::fx_routing
