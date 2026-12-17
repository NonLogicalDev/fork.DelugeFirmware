// Minimal bounded pointer array for Clip membership tests. It deliberately does
// not claim to model the target allocator, circular storage, or capacity growth.
#include "util/container/array/resizeable_array.h"
#include <cstdlib>
#include <cstring>

extern uint32_t fx_test_allocations;
void (*fxDuringArrayInsert)() = nullptr;
void (*fxDuringArrayDelete)() = nullptr;
bool fxFailClipInsert = false;
void (*fxDuringFailedClipInsert)() = nullptr;

Error ResizeableArray::insertAtIndex(int32_t index, int32_t count, void*) {
	if (count != 1 || index < 0 || index > numElements || memoryStart != 0)
		std::abort();
	if (fxFailClipInsert && elementSize == sizeof(void*)) {
		if (fxDuringFailedClipInsert) fxDuringFailedClipInsert();
		return Error::INSUFFICIENT_RAM;
	}
	if (fxDuringArrayInsert) fxDuringArrayInsert();
	if (!memory) {
		++fx_test_allocations;
		memory = std::calloc(8, elementSize);
		if (!memory) return Error::INSUFFICIENT_RAM;
		memoryAllocationStart = memory;
		memorySize = 8;
	}
	if (numElements >= memorySize) std::abort();
	auto* entries = static_cast<unsigned char*>(memory);
	std::memmove(entries + (index + 1) * elementSize, entries + index * elementSize, (numElements - index) * elementSize);
	std::memset(entries + index * elementSize, 0, elementSize);
	++numElements;
	return Error::NONE;
}

void ResizeableArray::deleteAtIndex(int32_t index, int32_t count, bool) {
	if (count != 1 || index < 0 || index >= numElements || memoryStart != 0)
		std::abort();
	if (fxDuringArrayDelete) fxDuringArrayDelete();
	auto* entries = static_cast<unsigned char*>(memory);
	std::memmove(entries + index * elementSize, entries + (index + 1) * elementSize, (numElements - index - 1) * elementSize);
	std::memset(entries + --numElements * elementSize, 0, elementSize);
}
