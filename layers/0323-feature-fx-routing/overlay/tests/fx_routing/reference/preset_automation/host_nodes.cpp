#include "util/container/array/resizeable_array.h"
#include <cstdlib>
#include <cstring>

// Host storage for production AutoParam node operations.
ResizeableArray::ResizeableArray(int32_t size, int32_t empty, int32_t extra)
    : elementSize(size), maxNumEmptySpacesToKeep(empty), numExtraSpacesToAllocate(extra) {
	emptyingShouldFreeMemory = true;
	staticMemoryAllocationSize = 0;
	numElements = 0;
	memory = memoryAllocationStart = nullptr;
	memorySize = memoryStart = 0;
}
ResizeableArray::~ResizeableArray() { std::free(memoryAllocationStart); }
Error ResizeableArray::insertAtIndex(int32_t index, int32_t count, void*) {
	if (index < 0 || count <= 0 || index > numElements || memoryStart != 0) std::abort();
	void* grown = std::realloc(memoryAllocationStart, static_cast<size_t>(numElements + count) * elementSize);
	if (!grown) return Error::INSUFFICIENT_RAM;
	memoryAllocationStart = memory = grown;
	std::memmove(static_cast<char*>(memory) + (index + count) * elementSize,
	             static_cast<char*>(memory) + index * elementSize, (numElements - index) * elementSize);
	std::memset(static_cast<char*>(memory) + index * elementSize, 0, count * elementSize);
	numElements += count;
	memorySize = numElements;
	return Error::NONE;
}
bool ResizeableArray::ensureEnoughSpaceAllocated(int32_t count) {
	if (count < 0 || memoryStart != 0) std::abort();
	if (memorySize >= numElements + count) return true;
	const int32_t size = numElements + count;
	void* grown = std::realloc(memoryAllocationStart, static_cast<size_t>(size) * elementSize);
	if (!grown) return false;
	memoryAllocationStart = memory = grown;
	memorySize = size;
	return true;
}
