// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "dsp/stereo_sample.h"
#include "model/fx_routing/patch.h"
#include "model/fx_routing/compile.h"
#include "definitions.h"
#include "processing/fx_routing/retirement.h"
#include <new>

namespace deluge::fx_routing {
// Prepared outside rendering for at most the next new-track overdub.
struct OverdubReservation {
	Patch patch{};
	Plan plan{};
	RoutingState::Storage* storage{};
	StereoSample* scratch{};
	RoutingRetirement* retirement{};
	uint32_t generation{};
	bool enabled{};
};

// The control side installs and retires one reservation; the launch side takes it once.
class OverdubReservationSlot {
public:
	enum class PrepareResult : uint8_t { Ready, Occupied, NoMemory, Invalid };
	OverdubReservation* get() const { return reservation_; }
	bool install(OverdubReservation* reservation) {
		if (!reservation || reservation_) return false;
		reservation_ = reservation;
		return true;
	}
	template<class Allocate, class Free>
	PrepareResult prepare(const Patch& patch, uint32_t generation, bool enabled, Allocate&& allocate, Free&& free) {
		if (reservation_) return PrepareResult::Occupied;
		void* memory = allocate(sizeof(OverdubReservation));
		if (!memory) return PrepareResult::NoMemory;
		auto* candidate = new (memory) OverdubReservation;
		candidate->patch = patch;
		candidate->generation = generation;
		candidate->enabled = enabled;
		if (compile(patch, candidate->plan) != Error::None) {
			candidate->~OverdubReservation(); free(memory); return PrepareResult::Invalid;
		}
		void* storageMemory = allocate(sizeof(RoutingState::Storage));
		if (!storageMemory) { candidate->~OverdubReservation(); free(memory); return PrepareResult::NoMemory; }
		candidate->storage = new (storageMemory) RoutingState::Storage;
		void* retirementMemory = allocate(sizeof(RoutingRetirement));
		if (!retirementMemory) {
			candidate->storage->~Storage(); free(storageMemory);
			candidate->~OverdubReservation(); free(memory); return PrepareResult::NoMemory;
		}
		candidate->retirement = new (retirementMemory) RoutingRetirement;
		if (enabled) {
			candidate->scratch = static_cast<StereoSample*>(allocate(sizeof(StereoSample) * 7 * SSI_TX_BUFFER_NUM_SAMPLES));
			if (!candidate->scratch) {
				candidate->retirement->~RoutingRetirement(); free(retirementMemory);
				candidate->storage->~Storage(); free(storageMemory);
				candidate->~OverdubReservation(); free(memory); return PrepareResult::NoMemory;
			}
		}
		reservation_ = candidate;
		return PrepareResult::Ready;
	}
	OverdubReservation* take(uint32_t generation, bool enabled) {
		if (!reservation_ || reservation_->generation != generation || reservation_->enabled != enabled) return nullptr;
		return release();
	}
	OverdubReservation* release() {
		auto* result = reservation_;
		reservation_ = nullptr;
		return result;
	}
private:
	OverdubReservation* reservation_{};
};
} // namespace deluge::fx_routing
