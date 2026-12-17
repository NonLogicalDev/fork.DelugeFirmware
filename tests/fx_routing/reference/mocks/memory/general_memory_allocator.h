#pragma once
#include <cstdlib>
#include <cstdint>
extern uint32_t fx_test_allocations;
extern "C" void delugeDealloc(void*);
// Host harness substitute for the target-only stack checker; it does not implement DSP.
class GeneralMemoryAllocator {
public:
	static GeneralMemoryAllocator& get() { static GeneralMemoryAllocator allocator; return allocator; }
	void checkStack(const char*) {}
	void* allocMaxSpeed(uint32_t n, void* = nullptr) { return std::malloc(n); }
	void* allocExternal(uint32_t n) { ++fx_test_allocations; return std::calloc(1, n); }
	void dealloc(void* p) { std::free(p); }
	void deallocExternal(void* p) { std::free(p); }
};
