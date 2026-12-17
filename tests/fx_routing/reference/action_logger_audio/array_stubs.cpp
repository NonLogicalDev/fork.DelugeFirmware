// Minimal bounded pointer array for Clip membership tests. It deliberately does
// not claim to model the target allocator, circular storage, or capacity growth.
#include "util/container/array/resizeable_array.h"
#include <cstdlib>
#include <cstring>

extern uint32_t fx_test_allocations;

Error ResizeableArray::insertAtIndex(int32_t index, int32_t count, void*) {
	if (elementSize != sizeof(void*) || count != 1 || index < 0 || index > numElements || memoryStart != 0)
		std::abort();
	if (!memory) {
		++fx_test_allocations;
		memory = std::calloc(8, sizeof(void*));
		if (!memory) return Error::INSUFFICIENT_RAM;
		memoryAllocationStart = memory;
		memorySize = 8;
	}
	if (numElements >= memorySize) std::abort();
	auto* entries = static_cast<void**>(memory);
	std::memmove(entries + index + 1, entries + index, (numElements - index) * sizeof(void*));
	entries[index] = nullptr;
	++numElements;
	return Error::NONE;
}

void ResizeableArray::deleteAtIndex(int32_t index, int32_t count, bool) {
	if (elementSize != sizeof(void*) || count != 1 || index < 0 || index >= numElements || memoryStart != 0)
		std::abort();
	auto* entries = static_cast<void**>(memory);
	std::memmove(entries + index, entries + index + 1, (numElements - index - 1) * sizeof(void*));
	entries[--numElements] = nullptr;
}
