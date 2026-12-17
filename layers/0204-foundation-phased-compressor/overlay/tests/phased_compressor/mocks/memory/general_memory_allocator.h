#pragma once
#include <cstdlib>
#include <cstdint>
extern uint32_t fx_test_allocations;
inline int64_t fx_test_fail_allocation = -1;
extern "C" void delugeDealloc(void*);
extern "C" void* delugeAlloc(uint32_t, bool = true);
// Host harness substitute for the target-only stack checker; it does not implement DSP.
class GeneralMemoryAllocator {
public:
	static GeneralMemoryAllocator& get() { static GeneralMemoryAllocator allocator; return allocator; }
	void checkStack(const char*) {}
	void* allocMaxSpeed(uint32_t n, void* = nullptr) { return std::malloc(n); }
	void* allocLowSpeed(uint32_t n, void* = nullptr) { return std::malloc(n); }
	void* allocExternal(uint32_t n) {
		++fx_test_allocations;
		return fx_test_allocations == fx_test_fail_allocation ? nullptr : std::calloc(1, n);
	}
	template <typename T> void* allocStealable() { return std::calloc(1, sizeof(T)); }
	void dealloc(void* p) { std::free(p); }
	void deallocExternal(void* p) { std::free(p); }
};
