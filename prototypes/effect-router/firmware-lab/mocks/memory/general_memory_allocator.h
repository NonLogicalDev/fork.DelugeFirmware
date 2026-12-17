#pragma once
#include <cstdlib>
#include <cstdint>
extern uint32_t fx_test_allocations;
inline int64_t fx_test_fail_allocation = -1;
extern bool fx_fail_stealable;
extern "C" void delugeDealloc(void*);
extern "C" void* delugeAlloc(uint32_t, bool = true);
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
	template <typename T> void* allocStealable() { return fx_fail_stealable ? nullptr : std::calloc(1, sizeof(T)); }
	void dealloc(void* p) { std::free(p); }
	void deallocExternal(void* p) { std::free(p); }
	uint32_t shortenRight(void*, uint32_t) { std::abort(); }
};
