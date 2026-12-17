// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <atomic>
#include <cstdint>

namespace deluge::fx_routing {
// Sound destruction increments this under audio exclusion. Saturation prevents
// an old snapshot from becoming valid again after wraparound.
class SoundRetirementGeneration {
public:
	explicit SoundRetirementGeneration(uint32_t initial = 0) : value_(initial) {}
	uint32_t snapshot() const { return value_.load(std::memory_order_relaxed); }
	void retireLocked() {
		const uint32_t value = snapshot();
		if (value != UINT32_MAX) value_.store(value + 1, std::memory_order_relaxed);
	}
	// Bracket Sound-list insertion and removal, including any yielding allocation.
	void beginListChangeLocked() { ++listChanges_; retireLocked(); }
	void endListChangeLocked() { retireLocked(); --listChanges_; }
	bool current(uint32_t previous) const {
		return previous != UINT32_MAX && listChanges_ == 0 && snapshot() == previous;
	}
private:
	std::atomic<uint32_t> value_;
	uint32_t listChanges_{};
};
}
