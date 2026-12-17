#pragma once
#include <atomic>
#include <cstdint>
#include "model/fx_routing/patch.h"

namespace deluge::fx_routing {
static_assert(std::atomic<uint32_t>::is_always_lock_free);
// Control-thread only. Values are transient; zero means unassigned.
inline uint32_t reserveControlIdentity() {
	static std::atomic<uint32_t> next{1};
	uint32_t identity = next.load(std::memory_order_relaxed);
	do {
		if (identity == UINT32_MAX) return 0;
	} while (!next.compare_exchange_weak(identity, identity + 1, std::memory_order_relaxed));
	return identity;
}

// Files contain stable module IDs, never an oscillator's live identity.
// Keep the identities of unchanged modules across edits and Undo.
inline bool assignControlIdentities(Patch& patch) {
	if (patch.moduleCount > kMaxModules) return false;
	for (uint8_t i = 0; i < patch.moduleCount; ++i) {
		auto& module = patch.modules[i];
		if (module.type != ModuleType::Lfo || module.runtimeIdentity) continue;
		module.runtimeIdentity = reserveControlIdentity();
		if (!module.runtimeIdentity) return false;
	}
	return true;
}
}
