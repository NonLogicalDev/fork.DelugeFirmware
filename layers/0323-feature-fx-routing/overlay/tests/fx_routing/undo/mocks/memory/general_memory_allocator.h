#pragma once
#include <cstdlib>
#include <cassert>
#include "OSLikeStuff/timers_interrupts/timers_interrupts.h"
extern bool fxUndoAllocationFails;
inline void (*fxUndoDuringAllocation)(){};
struct GeneralMemoryAllocator {
	static GeneralMemoryAllocator& get() { static GeneralMemoryAllocator allocator; return allocator; }
	void* allocExternal(unsigned n) {
		assert(fxUndoCriticalDepth == 0);
		if (fxUndoDuringAllocation) { auto callback = fxUndoDuringAllocation; fxUndoDuringAllocation = nullptr; callback(); }
		return fxUndoAllocationFails ? nullptr : std::malloc(n);
	}
};
inline void delugeDealloc(void* p) { assert(fxUndoCriticalDepth == 0); std::free(p); }
