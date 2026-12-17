#pragma once
#include "model/fx_routing/patch.h"
#include "memory/general_memory_allocator.h"
#include <cstddef>
#include <cstdint>
#include <new>

namespace deluge::fx_routing {
struct AudioRoutingOwner;
struct AudioRoutingRegistry {
	enum class WalkStatus { Item, End, Changed };
	struct Walk { AudioRoutingOwner* node; WalkStatus status; };
	AudioRoutingOwner* live{};
	uint32_t generation{};
	uint32_t snapshotLocked() const { return generation; }
	bool currentLocked(uint32_t g) const { return g == generation; }
	Walk firstPinnedLocked(uint32_t g) {
		if (!currentLocked(g)) return {nullptr, WalkStatus::Changed};
		if (!live) return {nullptr, WalkStatus::End};
		return pinLocked(*live) ? Walk{live, WalkStatus::Item} : Walk{nullptr, WalkStatus::Changed};
	}
	Walk nextPinnedLocked(AudioRoutingOwner&, uint32_t g) {
		return {nullptr, currentLocked(g) ? WalkStatus::End : WalkStatus::Changed};
	}
	bool pinLocked(AudioRoutingOwner& owner);
	bool unpinLocked(AudioRoutingOwner& owner);
};
struct AudioRoutingOwner {
	struct Allocator { void* (*allocate)(size_t); void (*release)(void*); };
	void* target{};
	const void* song{};
	uint32_t membership{1}, generation{1}, rate{100};
	int pins{}, current{};
	Patch committedPatch{};
	bool retired{}, refusePrepare{}, refuseCommit{};
	bool hasCustomPatch() const { return true; }
	AudioRoutingOwner& state() { return *this; }
	void* targetInSongLocked(const void* expected) const {
		assert(fxUndoCriticalDepth > 0);
		return !retired && song == expected ? target : nullptr;
	}
	uint32_t membershipSnapshotLocked() const { assert(fxUndoCriticalDepth > 0); return membership; }
	bool membershipCurrentLocked(uint32_t epoch, const void* expected) const {
		return epoch != UINT32_MAX && membership == epoch && targetInSongLocked(expected);
	}
	struct PreparedEdit {
		static PreparedEdit* create(Allocator allocator) {
			void* memory = allocator.allocate(sizeof(PreparedEdit));
			return memory ? new (memory) PreparedEdit{allocator} : nullptr;
		}
		bool snapshotLocked(AudioRoutingRegistry& registry, AudioRoutingOwner& owner, const void* song,
		                    const Patch& patch, bool enabled, uint32_t rate) {
			if (!owner.targetInSongLocked(song) || !registry.pinLocked(owner)) return false;
			registry_ = &registry; owner_ = &owner; song_ = song; epoch_ = owner.membership;
			generation_ = owner.generation; candidate_ = patch.cableCount; enabled_ = enabled; rate_ = rate;
			patch_ = patch;
			return true;
		}
		Error prepare() {
			if (!owner_ || owner_->refusePrepare) return Error::Busy;
			resource_ = allocator_.allocate(1);
			return resource_ ? Error::None : Error::NoMemory;
		}
		Error commitLocked(const void* song, bool enabled, uint32_t rate) {
			if (!owner_ || owner_->refuseCommit || !owner_->membershipCurrentLocked(epoch_, song)
			    || song != song_ || owner_->generation != generation_ || enabled != enabled_ || rate != rate_)
				return Error::Busy;
			owner_->current = candidate_;
			owner_->committedPatch = patch_;
			++owner_->generation;
			return Error::None;
		}
		bool discard() {
			if (resource_) allocator_.release(resource_);
			if (owner_) { ENTER_CRITICAL_SECTION(); registry_->unpinLocked(*owner_); EXIT_CRITICAL_SECTION(); }
			auto release = allocator_.release;
			this->~PreparedEdit();
			release(this);
			return true;
		}
		Allocator allocator_;
		AudioRoutingRegistry* registry_{};
		AudioRoutingOwner* owner_{};
		const void* song_{};
		void* resource_{};
		uint32_t epoch_{}, generation_{}, rate_{};
		int candidate_{};
		Patch patch_{};
		bool enabled_{};
	};
	struct PreparedActivation : PreparedEdit {
		static PreparedActivation* create(Allocator allocator) {
			void* p = allocator.allocate(sizeof(PreparedActivation));
			return p ? new (p) PreparedActivation{{allocator}} : nullptr;
		}
		bool snapshotLocked(AudioRoutingRegistry& registry, AudioRoutingOwner& owner, const void* song,
		                    bool before, bool after, uint32_t rate) {
			Patch patch{};
			patch.cableCount = after;
			return PreparedEdit::snapshotLocked(registry, owner, song, patch, before, rate);
		}
		bool canCommitLocked(const void* song, bool before, uint32_t rate) const {
			return owner_ && !owner_->refuseCommit && owner_->membershipCurrentLocked(epoch_, song)
			       && enabled_ == before && rate_ == rate && generation_ == owner_->generation;
		}
	};
};
inline bool AudioRoutingRegistry::pinLocked(AudioRoutingOwner& owner) {
	assert(fxUndoCriticalDepth > 0);
	if (owner.retired) return false;
	++owner.pins;
	return true;
}
inline bool AudioRoutingRegistry::unpinLocked(AudioRoutingOwner& owner) {
	assert(fxUndoCriticalDepth > 0);
	if (!owner.pins) return false;
	--owner.pins;
	return true;
}
}
