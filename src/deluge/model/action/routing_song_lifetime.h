// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

// One routing cleanup may hold a Song while freeing a detached Redo chain.
// Every method requires the caller to exclude audio and to serialize control
// work. This object never allocates or destroys either pointer.
class RoutingSongLifetime {
public:
	struct Retired { void* song{}; void* allocation{}; };
	enum class Retirement { Immediate, Deferred, AlreadyDeferred };

	bool pinLocked(void* song) {
		if (!song || retired_ || (song_ && song_ != song) || pins_ == UINT32_MAX) return false;
		song_ = song;
		++pins_;
		return true;
	}

	// A Song not held here remains the caller's responsibility. A deferred
	// Song may no longer be pinned and must not be destroyed by its caller.
	Retirement retireLocked(void* song, void* allocation) {
		if (!song || song_ != song || !pins_) return Retirement::Immediate;
		if (retired_) return Retirement::AlreadyDeferred;
		retired_ = true;
		allocation_ = allocation;
		return Retirement::Deferred;
	}

	// The final unpin transfers the deferred Song to the caller, which must
	// destroy it outside audio exclusion. Claiming clears this slot first, so
	// re-entry during destruction cannot claim or destroy the same Song twice.
	Retired unpinLocked(void* song) {
		if (!song || song_ != song || !pins_) return {};
		if (--pins_) return {};
		Retired result = retired_ ? Retired{song_, allocation_} : Retired{};
		song_ = nullptr;
		allocation_ = nullptr;
		retired_ = false;
		return result;
	}

	bool activeLocked() const { return pins_ != 0; }
	bool holdsLocked(void* song) const { return song_ == song && pins_ && !retired_; }

private:
	void* song_{};
	void* allocation_{};
	uint32_t pins_{};
	bool retired_{};
};
