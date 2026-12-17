// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "memory/general_memory_allocator.h"
#include "storage/save_scratch.h"
namespace deluge::storage {
inline SaveScratchAllocator firmwareSaveScratchAllocator() {
	return {[](size_t size) -> void* {
		        if (size > UINT32_MAX) return nullptr;
		        return GeneralMemoryAllocator::get().allocExternal(static_cast<uint32_t>(size));
	        },
	        [](void* memory) { delugeDealloc(memory); }};
}
} // namespace deluge::storage
