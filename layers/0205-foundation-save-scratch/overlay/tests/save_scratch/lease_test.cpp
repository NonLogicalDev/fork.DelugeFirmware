#include "storage/save_scratch.h"
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <cstddef>
#include <cstdint>

using namespace deluge::storage;
static bool excluded, failAllocate, reenterOnAlloc, reenterOnFree;
static SaveScratchSlot slot;
extern "C" void ENTER_CRITICAL_SECTION() { assert(!excluded); excluded = true; }
extern "C" void EXIT_CRITICAL_SECTION() { assert(excluded); excluded = false; }
static void* allocate(size_t);
static void release(void*);
static SaveScratchAllocator allocator{allocate, release};
static void* allocate(size_t n) {
	assert(!excluded);
	if (reenterOnAlloc) { reenterOnAlloc = false; SaveScratchLease nested(slot, allocator, n); assert(!nested.valid()); }
	return failAllocate ? nullptr : std::malloc(n);
}
static void release(void* p) {
	assert(!excluded);
	if (reenterOnFree) { reenterOnFree = false; SaveScratchLease nested(slot, allocator, 8); assert(!nested.valid()); }
	std::free(p);
}
static void* misalignedAllocate(size_t n) { return static_cast<unsigned char*>(std::malloc(n + 1)) + 1; }
static void misalignedRelease(void* p) { std::free(static_cast<unsigned char*>(p) - 1); }
struct FakeOutput { size_t bytes; size_t requiredSaveScratchBytes() const { return bytes; } };
static size_t required(const FakeOutput* outputs, size_t count) {
	size_t result = 0;
	for (size_t i = 0; i < count; ++i) result = std::max(result, outputs[i].requiredSaveScratchBytes());
	return result;
}
static bool saveRoot(size_t bytes, bool stopAfterOpen, int& opens) {
	SaveScratchLease lease(slot, allocator, bytes);
	if (!lease.valid()) return false;
	++opens;
	if (stopAfterOpen) return false;
	return bytes == 0 || lease.get()->get<uint64_t>();
}
int main() {
	FakeOutput song[]{{0}, {8}, {16}};
	assert(required(song, 3) == 16);
	int opens = 0;
	for (int root = 0; root < 4; ++root) { // Song, instrument, row, startup.
		failAllocate = true;
		const int before = opens;
		assert(!saveRoot(16, false, opens) && opens == before);
		failAllocate = false;
		reenterOnAlloc = reenterOnFree = true;
		assert(!saveRoot(16, true, opens));
		assert(saveRoot(16, false, opens));
	}
	failAllocate = true;
	assert(saveRoot(0, false, opens)); // No buffer allocation for a legacy save.
	failAllocate = false;
	alignas(uint64_t) unsigned char raw[sizeof(uint64_t) + 1]{};
	SaveScratch tooSmall{raw, sizeof(uint64_t) - 1};
	SaveScratch misaligned{raw + 1, sizeof(uint64_t)};
	assert(!tooSmall.get<uint64_t>() && !misaligned.get<uint64_t>());
	SaveScratchLease invalidAlignment(slot, {allocate, release}, 16, 3);
	assert(!invalidAlignment.valid());
	SaveScratchLease misalignedLease(slot, {misalignedAllocate, misalignedRelease}, 16, alignof(uint64_t));
	assert(!misalignedLease.valid());
	SaveScratchLease held(slot, allocator, 16);
	const int beforeNested = opens;
	assert(held.valid() && !saveRoot(16, false, opens) && opens == beforeNested);
}
