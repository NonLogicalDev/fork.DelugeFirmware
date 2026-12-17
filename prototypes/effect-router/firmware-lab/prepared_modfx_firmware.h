// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "prepared_modfx.h"
#include "dsp/granular/GranularProcessor.h"
#include "memory/general_memory_allocator.h"
#include <new>

namespace deluge::fx_routing {
inline ModFXResourceFactory firmwareModFXFactory() {
	return {nullptr,
	        [](void*, size_t n) -> void* { return delugeAlloc(n); },
	        [](void*, void* memory) { delugeDealloc(memory); },
	        [](void*) -> GranularProcessor* {
		        void* memory = GeneralMemoryAllocator::get().allocMaxSpeed(sizeof(GranularProcessor));
		        return memory ? new (memory) GranularProcessor : nullptr;
	        },
	        [](void*, const GranularProcessor* grain) { return grain && grain->hasGrainBuffer(); },
	        [](void*, GranularProcessor* grain) { grain->~GranularProcessor(); delugeDealloc(grain); }};
}
}
