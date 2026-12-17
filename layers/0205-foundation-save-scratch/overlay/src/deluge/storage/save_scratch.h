// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "OSLikeStuff/timers_interrupts/timers_interrupts.h"
#include <cstddef>
#include <cstdint>

namespace deluge::storage {
struct SaveScratchAllocator { void* (*allocate)(size_t); void (*release)(void*); };

struct SaveScratch {
	void* memory{};
	size_t size{};
	template<typename T> T* get() const {
		if (!memory || size < sizeof(T) || reinterpret_cast<uintptr_t>(memory) % alignof(T)) return nullptr;
		return static_cast<T*>(memory);
	}
};

class SaveScratchSlot {
public:
	bool acquire() {
		ENTER_CRITICAL_SECTION();
		const bool available = !inUse_;
		if (available) inUse_ = true;
		EXIT_CRITICAL_SECTION();
		return available;
	}
	void release() { ENTER_CRITICAL_SECTION(); inUse_ = false; EXIT_CRITICAL_SECTION(); }
private:
	bool inUse_ = false;
};

class SaveScratchLease {
public:
	SaveScratchLease(SaveScratchSlot& slot, SaveScratchAllocator allocator, size_t size, size_t alignment = 1)
	    : slot_(slot), allocator_(allocator) {
		if (!allocator_.allocate || !allocator_.release || !alignment || (alignment & (alignment - 1)) || !slot_.acquire()) return;
		claimed_ = true;
		if (!size) { valid_ = true; return; }
		scratch_ = {allocator_.allocate(size), size};
		if (scratch_.memory && reinterpret_cast<uintptr_t>(scratch_.memory) % alignment == 0) valid_ = true;
		else {
			if (scratch_.memory) { allocator_.release(scratch_.memory); scratch_ = {}; }
			slot_.release(); claimed_ = false;
		}
	}
	~SaveScratchLease() {
		if (scratch_.memory) allocator_.release(scratch_.memory);
		if (claimed_) slot_.release();
	}
	SaveScratchLease(const SaveScratchLease&) = delete;
	SaveScratchLease& operator=(const SaveScratchLease&) = delete;
	bool valid() const { return valid_; }
	SaveScratch* get() { return valid_ ? &scratch_ : nullptr; }
private:
	SaveScratchSlot& slot_;
	SaveScratchAllocator allocator_;
	SaveScratch scratch_{};
	bool claimed_{}, valid_{};
};

inline SaveScratchSlot saveScratchSlot;
} // namespace deluge::storage
