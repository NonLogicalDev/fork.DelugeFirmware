// Empty host containers for constructing a Song; mutation is outside this probe.
#include "util/container/array/resizeable_array.h"
#include <cstdlib>

ResizeableArray::ResizeableArray(int32_t size, int32_t maxEmpty, int32_t extra)
    : elementSize(size), emptyingShouldFreeMemory(true), staticMemoryAllocationSize(0), memory(nullptr),
      numElements(0), memorySize(0), memoryStart(0), lock(false), memoryAllocationStart(nullptr),
      maxNumEmptySpacesToKeep(maxEmpty), numExtraSpacesToAllocate(extra) {}
ResizeableArray::~ResizeableArray() { if (memory) std::abort(); }
