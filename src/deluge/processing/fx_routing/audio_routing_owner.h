// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "model/fx_routing/render_context.h"
#include "model/fx_routing/control_identity.h"
#include "processing/fx_routing/control_runtime.h"
#include "processing/fx_routing/audio_routing_lifetime.h"
#include "processing/fx_routing/overdub_reservation.h"
#include <atomic>
#include <cstddef>
#include <new>

namespace deluge::fx_routing {

// The Audio Output owns a pointer to this object, not its storage. Its lifetime
// node is registered while the Output is live. Every control-side operation
// that can yield must hold a registry pin; a pin never protects the Output.
class AudioRoutingOwner : public AudioRoutingLifetime {
public:
	struct Allocator { void* (*allocate)(size_t); void (*release)(void*); };
	class InitialPreparation {
	public:
		static InitialPreparation* create(Allocator allocator) {
			if (!allocator.allocate || !allocator.release) return nullptr;
			void* memory = allocator.allocate(sizeof(InitialPreparation));
			return memory ? new (memory) InitialPreparation(allocator) : nullptr;
		}
		InitialPreparation(const InitialPreparation&) = delete;
		InitialPreparation& operator=(const InitialPreparation&) = delete;
		// If the source belongs to a live Output, its caller holds audio exclusion
		// and validates the Output before copying. No allocation occurs here.
		bool snapshotLocked(const Patch& source) {
			if (inUse_) return false;
			patch_ = source;
			captured_ = true;
			return true;
		}
		bool discard() {
			if (inUse_) return false;
			auto release = allocator_.release;
			this->~InitialPreparation();
			release(this);
			return true;
		}
	private:
		friend class AudioRoutingOwner;
		explicit InitialPreparation(Allocator allocator) : allocator_(allocator) {}
		Allocator allocator_;
		Patch patch_{};
		Plan plan_{};
		RoutingState::Prepared prepared_{};
		bool captured_{}, inUse_{};
	};
	class PreparedEdit {
	public:
		static PreparedEdit* create(Allocator allocator);
		bool snapshotLocked(AudioRoutingRegistry& registry, AudioRoutingOwner& owner, const void* song, const Patch& patch,
		                    bool enabled, uint32_t delayRate);
		Error prepare();
		bool canCommitLocked(const void* song, bool enabled, uint32_t delayRate) const;
		Error commitLocked(const void* song, bool enabled, uint32_t delayRate);
		bool discard();
	private:
		explicit PreparedEdit(Allocator allocator) : allocator_(allocator) {}
		Allocator allocator_;
		AudioRoutingRegistry* registry_{};
		AudioRoutingOwner* owner_{};
		const void* song_{};
		Patch patch_{};
		Plan plan_{};
		RoutingState::Prepared graph_{};
		RoutingState::Storage* storage_{};
		ControlRuntime* control_{};
		bool needsControl_{};
		void* scratch_{};
		DelayHandoff handoff_{};
		size_t scratchBytes_{};
		uint32_t generation_{}, membershipEpoch_{}, rate_{};
		bool enabled_{}, rendered_{}, needsStorage_{}, needsScratch_{}, previousDelay_{};
		bool pendingDelay_{};
		bool custom_{}, hasHandoff_{}, attachDelay_{}, attempted_{}, preparing_{}, ready_{}, committed_{}, cleaning_{};
	};
	class PreparedActivation {
	public:
		static PreparedActivation* create(Allocator allocator);
		bool snapshotLocked(AudioRoutingRegistry& registry, AudioRoutingOwner& owner, const void* song, bool before, bool after,
		                    uint32_t delayRate);
		Error prepare();
		bool canCommitLocked(const void* song, bool before, uint32_t delayRate) const;
		Error commitLocked(const void* song, bool before, uint32_t delayRate);
		bool discard();
	private:
		explicit PreparedActivation(Allocator allocator) : allocator_(allocator) {}
		Allocator allocator_;
		AudioRoutingRegistry* registry_{};
		AudioRoutingOwner* owner_{};
		const void* song_{};
		void* scratch_{};
		DelayHandoff handoff_{};
		size_t scratchBytes_{}, neededScratchBytes_{};
		uint32_t generation_{}, membershipEpoch_{}, rate_{};
		bool before_{}, after_{}, rendered_{}, needsScratch_{}, needsHandoff_{}, attachDelay_{}, previousDelay_{};
		bool hasHandoff_{}, reuseHandoff_{}, cancelHandoff_{}, attempted_{}, preparing_{}, ready_{}, committed_{}, cleaning_{};
	};

	static AudioRoutingOwner* create(Allocator allocator, size_t scratchBytes) {
		if (!allocator.allocate || !allocator.release) return nullptr;
		void* memory = allocator.allocate(sizeof(AudioRoutingOwner));
		return memory ? new (memory) AudioRoutingOwner(allocator, scratchBytes) : nullptr;
	}
	AudioRoutingOwner(const AudioRoutingOwner&) = delete;
	AudioRoutingOwner& operator=(const AudioRoutingOwner&) = delete;

	// Before publication only. A failed preparation releases its partial
	// resources; the owner remains available for a retry or discard. The
	// caller allocates and snapshots the context before this operation can yield.
	Error prepareInitial(InitialPreparation& initial, bool enabled) {
		if (preparing_ || initialized_ || isLiveLocked() || !initial.captured_ || initial.inUse_) return Error::Busy;
		if (!assignControlIdentities(initial.patch_)) return Error::Capacity;
		preparing_ = true;
		initial.inUse_ = true;
		Error result = routingLayoutValid(initial.patch_) ? compile(initial.patch_, initial.plan_) : Error::InvalidModule;
		const bool custom = !RoutingState::isCanonical(initial.patch_);
		if (result == Error::None && enabled && custom
		    && scratchBytes_ < (initial.plan_.buffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES * sizeof(StereoSample))
			result = Error::BufferCapacity;
		RoutingState::Storage* storage = nullptr;
		void* scratch = nullptr;
		if (result == Error::None && custom) {
			void* memory = allocator_.allocate(sizeof(RoutingState::Storage));
			if (memory) storage = new (memory) RoutingState::Storage;
			else result = Error::NoMemory;
		}
		if (result == Error::None && custom && enabled) {
			scratch = scratchBytes_ ? allocator_.allocate(scratchBytes_) : nullptr;
			if (!scratch) result = Error::NoMemory;
		}
		ControlRuntime* control = nullptr;
		if (result == Error::None && initial.plan_.hasControl) {
			control = allocateControl(allocator_);
			if (!control) result = Error::NoMemory;
		}
		if (result == Error::None) {
			result = state_.prepareValidated(initial.patch_, initial.plan_, initial.prepared_, storage);
			if (result == Error::None) {
				control_ = control;
				control = nullptr;
				initial.prepared_.commit();
				if (state_.hasStorage()) storage = nullptr;
				scratch_ = scratch;
				scratch = nullptr;
				initialized_ = true;
				generation_ = 1;
			}
		}
		if (storage) { storage->~Storage(); allocator_.release(storage); }
		releaseControl(allocator_, control);
		if (scratch) allocator_.release(scratch);
		initial.inUse_ = false;
		preparing_ = false;
		return result;
	}

	bool attachOfflineLocked(AudioRoutingRegistry& registry, void* output) {
		return initialized_ && !retired_ && !reservedBy_ && registry.attachOfflineLocked(*this, output);
	}
	bool attachInSongLocked(AudioRoutingRegistry& registry, void* output, const void* song) {
		return initialized_ && !retired_ && !reservedBy_ && registry.attachInSongLocked(*this, output, song);
	}

	// The control side prepares a detached owner before launch. Under audio
	// exclusion, install only while the source generation and setting still
	// match the captured patch. Ownership moves to this slot on success; the
	// caller must not access or destroy the candidate until it is taken back.
	bool installOverdubOwnerLocked(AudioRoutingOwner* candidate, const void* song, uint32_t expectedGeneration, bool enabled) {
		const uint32_t membership = membershipSnapshotLocked();
		if (!membershipCurrentLocked(membership, song) || retired_ || destroying_ || generation_ != expectedGeneration || overdubOwner_
		    || !candidate || candidate == this || !candidate->isUnpublishedLocked() || !candidate->initialized_
		    || candidate->preparing_ || candidate->retired_ || candidate->destroying_ || candidate->reservedBy_
		    || (enabled && candidate->state_.hasCustomPatch() && !candidate->scratch_)) return false;
		overdubOwner_ = candidate;
		overdubOwnerGeneration_ = expectedGeneration;
		overdubOwnerMembership_ = membership;
		overdubOwnerSong_ = song;
		overdubOwnerEnabled_ = enabled;
		candidate->reservedBy_ = this;
		return true;
	}

	// Launch side: no allocation or free. On a setting/generation mismatch the
	// slot remains intact for control-side release. The caller owns a successful
	// take and must either attach it, reinstall it, or dispose of it off audio.
	AudioRoutingOwner* takeOverdubOwnerLocked(const void* song, uint32_t expectedGeneration, bool enabled) {
		if (!hasMatchingOverdubOwnerLocked(song, expectedGeneration, enabled)) return nullptr;
		return releaseOverdubOwnerLocked();
	}
	bool hasMatchingOverdubOwnerLocked(const void* song, uint32_t expectedGeneration, bool enabled) const {
		return song == overdubOwnerSong_ && membershipCurrentLocked(overdubOwnerMembership_, song)
		       && !retired_ && generation_ == expectedGeneration && overdubOwner_
		       && overdubOwnerGeneration_ == expectedGeneration && overdubOwnerEnabled_ == enabled;
	}

	// Caller owns the returned unpublished candidate. Destruction is permitted
	// only after leaving audio exclusion and the audio callback.
	AudioRoutingOwner* releaseOverdubOwnerLocked() {
		auto* candidate = overdubOwner_;
		overdubOwner_ = nullptr;
		if (candidate) candidate->reservedBy_ = nullptr;
		return candidate;
	}

	// Queue a detached owner rather than freeing it in an audio callback. The
	// caller transfers its sole ownership on success and must stop using it.
	// Claimed-owner cleanup can fail while a plan lease is held; the registry's
	// FIFO requeue and per-pass budget make that failure retryable without spin.
	bool retireUnpublishedLocked(AudioRoutingRegistry& registry) {
		if (!isUnpublishedLocked() || preparing_ || retired_ || destroying_ || reservedBy_) return false;
		if (!registry.retireUnpublishedLocked(*this)) return false;
		transition_.clear();
		retired_ = true;
		return true;
	}

	// Atomically transfer the slot's candidate to deferred disposal under the
	// same exclusion. A failed transfer leaves the candidate in the slot.
	bool deferOverdubOwnerLocked(AudioRoutingRegistry& registry) {
		auto* candidate = overdubOwner_;
		if (!candidate) return true;
		candidate->reservedBy_ = nullptr;
		if (!candidate->retireUnpublishedLocked(registry)) {
			candidate->reservedBy_ = this;
			return false;
		}
		overdubOwner_ = nullptr;
		return true;
	}

	// Audio exclusion is held across this call and the Output's pointer is
	// detached by its caller. No allocation or free occurs here. Delay remains
	// owned by the Output until its two buffers have moved into this owner.
	bool retireLocked(AudioRoutingRegistry& registry, Delay& delay) {
		if (!registry.ownsAttachedLocked(*this) || retired_ || retiredPrimary_.isActive() || retiredSecondary_.isActive())
			return false;
		transition_.clear();
		if (delay.primaryBuffer.isActive()) retiredPrimary_.takeFrom(delay.primaryBuffer);
		if (delay.secondaryBuffer.isActive()) retiredSecondary_.takeFrom(delay.secondaryBuffer);
		retired_ = true;
		return registry.retireLocked(*this);
	}

	// Only the creator of an unpublished owner may discard it. A preparation
	// callback can re-enter here; it must not destroy the object being prepared.
	bool discardUnattached() {
		if (preparing_ || !isUnpublishedLocked() || retired_ || reservedBy_) return false;
		return destroy();
	}

	// Only after claimReclaimLocked returns this node and outside audio
	// exclusion. An external plan lease must also hold a registry pin. If a
	// lease remains, leave the claimed owner intact and retry after release.
	bool destroyClaimed() {
		if (!retired_ || !isClaimedLocked()) return false;
		return destroy();
	}

	// Caller owns a registry pin throughout the call. Handoff reclamation may
	// yield to deletion or nested service; the pin keeps this object alive.
	void servicePinned() {
		if (servicing_.test_and_set(std::memory_order_acquire)) return;
		handoff_.reclaim();
		servicing_.clear(std::memory_order_release);
	}

	// Render and edit access is synchronized by the existing routing contract.
	// No returned object or reference keeps the owner or Output alive.
	RoutingState& state() { return state_; }
	Transition& transition() { return transition_; }
	GainRamps& gains() { return gains_; }
	const Plan*& gainPlan() { return gainPlan_; }
	DelayHandoff& handoff() { return handoff_; }
	OverdubReservationSlot& overdubReserve() { return overdubReserve_; }
	OverdubReservation*& consumedReserve() { return consumedReserve_; }
	uint32_t& generation() { return generation_; }
	bool& rendered() { return rendered_; }
	Allocator allocator() const { return allocator_; }
	size_t scratchBytes() const { return scratchBytes_; }
	// The prepared edit owns candidate until this transfer succeeds. Caller
	// holds audio exclusion and validates owner identity and edit generation.
	bool adoptScratchLocked(void*& candidate, size_t candidateBytes) {
		if (!candidate || scratch_ || retired_ || destroying_ || candidateBytes < scratchBytes_) return false;
		scratch_ = candidate;
		candidate = nullptr;
		return true;
	}
	std::span<StereoSample> scratch() {
		return scratch_ ? std::span(static_cast<StereoSample*>(scratch_), scratchBytes_ / sizeof(StereoSample))
		                : std::span<StereoSample>{};
	}
	bool hasScratch() const { return scratch_ != nullptr; }
	ControlRuntime* control() const { return control_; }
	RenderContext renderContext(int32_t* reverb) {
		RenderContext context{&transition_, &gains_, &gainPlan_, &handoff_,
		                      generation_ - (handoff_.pending() ? 1u : 0u), scratch(), reverb};
		context.control = control_;
		return context;
	}

private:
	AudioRoutingOwner(Allocator allocator, size_t scratchBytes) : allocator_(allocator), scratchBytes_(scratchBytes) {
		gains_.resetToDefault();
	}
	~AudioRoutingOwner() = default;

	static void releaseReservation(Allocator allocator, OverdubReservation* reserve) {
		if (!reserve) return;
		if (reserve->scratch) allocator.release(reserve->scratch);
		if (reserve->storage) { reserve->storage->~Storage(); allocator.release(reserve->storage); }
		if (reserve->retirement) { reserve->retirement->~RoutingRetirement(); allocator.release(reserve->retirement); }
		reserve->~OverdubReservation();
		allocator.release(reserve);
	}

	bool destroy() {
		if (destroying_) return false;
		destroying_ = true;
		// No other operation owns a claimed or unpublished source. A retained
		// candidate is detached before any callback can re-enter its owner.
		auto* overdubOwner = releaseOverdubOwnerLocked();
		if (overdubOwner && !overdubOwner->discardUnattached()) {
			overdubOwner_ = overdubOwner;
			overdubOwner->reservedBy_ = this;
			destroying_ = false;
			return false;
		}
		transition_.clear();
		const bool hasStorage = state_.hasStorage();
		auto* storage = state_.takeStorage();
		if (hasStorage && !storage) { destroying_ = false; return false; }
		// Detach all reclaimable pointers before any release can re-enter.
		auto allocator = allocator_;
		void* scratch = scratch_; scratch_ = nullptr;
		auto* control = control_; control_ = nullptr;
		auto* reserve = overdubReserve_.release();
		auto* consumed = consumedReserve_; consumedReserve_ = nullptr;
		DelayHandoff handoff;
		DelayBuffer primary, secondary;
		// The destination was just constructed and cannot contain a buffer.
		(void)handoff_.transferAllTo(handoff);
		if (retiredPrimary_.isActive()) primary.takeFrom(retiredPrimary_);
		if (retiredSecondary_.isActive()) secondary.takeFrom(retiredSecondary_);
		if (storage) { storage->~Storage(); allocator.release(storage); }
		if (scratch) allocator.release(scratch);
		releaseControl(allocator, control);
		releaseReservation(allocator, reserve);
		releaseReservation(allocator, consumed);
		if (handoff.pending()) handoff.cancelPrepared();
		else handoff.reclaim();
		primary.discard();
		secondary.discard();
		this->~AudioRoutingOwner();
		allocator.release(this);
		return true;
	}

	Allocator allocator_;
	size_t scratchBytes_{};
	RoutingState state_{};
	Transition transition_{};
	GainRamps gains_{};
	const Plan* gainPlan_{};
	DelayHandoff handoff_{};
	DelayBuffer retiredPrimary_{}, retiredSecondary_{};
	// Retain the runtime while an older plan can still render during a fade.
	ControlRuntime* control_{};
	static ControlRuntime* allocateControl(Allocator allocator) {
		void* memory = allocator.allocate(sizeof(ControlRuntime));
		return memory ? new (memory) ControlRuntime : nullptr;
	}
	static void releaseControl(Allocator allocator, ControlRuntime* control) {
		if (!control) return;
		control->~ControlRuntime();
		allocator.release(control);
	}
	void* scratch_{};
	OverdubReservationSlot overdubReserve_{};
	OverdubReservation* consumedReserve_{};
	AudioRoutingOwner* overdubOwner_{};
	AudioRoutingOwner* reservedBy_{};
	uint32_t overdubOwnerGeneration_{};
	uint32_t overdubOwnerMembership_{};
	const void* overdubOwnerSong_{};
	uint32_t generation_{};
	std::atomic_flag servicing_ = ATOMIC_FLAG_INIT;
	bool rendered_{}, initialized_{}, preparing_{}, retired_{}, destroying_{}, overdubOwnerEnabled_{};
};

inline AudioRoutingOwner::PreparedEdit* AudioRoutingOwner::PreparedEdit::create(Allocator allocator) {
	if (!allocator.allocate || !allocator.release) return nullptr;
	void* memory = allocator.allocate(sizeof(PreparedEdit));
	return memory ? new (memory) PreparedEdit(allocator) : nullptr;
}

inline bool AudioRoutingOwner::PreparedEdit::snapshotLocked(AudioRoutingRegistry& registry, AudioRoutingOwner& owner,
	                          const void* song, const Patch& patch, bool enabled, uint32_t delayRate) {
	const uint32_t membership = owner.membershipSnapshotLocked();
	if (owner_ || cleaning_ || !registry.ownsLiveLocked(owner) || !owner.membershipCurrentLocked(membership, song)
	    || owner.generation_ == UINT32_MAX
	    || !registry.pinLocked(owner)) return false;
	registry_ = &registry;
	owner_ = &owner;
	song_ = song;
	membershipEpoch_ = membership;
	patch_ = patch;
	pendingDelay_ = owner.handoff_.pending();
	enabled_ = enabled;
	rate_ = delayRate;
	generation_ = owner.generation_;
	rendered_ = owner.rendered_;
	needsStorage_ = !owner.state_.hasStorage();
	needsControl_ = !owner.control_;
	needsScratch_ = !owner.scratch_;
	scratchBytes_ = owner.scratchBytes_;
	previousDelay_ = Transition::usesDelay(owner.transition_.current());
	return true;
}

inline Error AudioRoutingOwner::PreparedEdit::prepare() {
	if (!owner_ || attempted_ || preparing_ || ready_ || committed_ || cleaning_) return Error::Busy;
	attempted_ = true;
	preparing_ = true;
	owner_->servicePinned();
	Error result = !assignControlIdentities(patch_) ? Error::Capacity
	               : routingLayoutValid(patch_) ? compile(patch_, plan_) : Error::InvalidModule;
	custom_ = !RoutingState::isCanonical(patch_);
	if (result == Error::None && enabled_ && custom_
	    && scratchBytes_ < (plan_.buffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES * sizeof(StereoSample))
		result = Error::BufferCapacity;
	if (result == Error::None && custom_ && needsStorage_) {
		void* memory = allocator_.allocate(sizeof(RoutingState::Storage));
		if (memory) storage_ = new (memory) RoutingState::Storage;
		else result = Error::NoMemory;
	}
	if (result == Error::None && enabled_ && custom_ && needsScratch_) {
		scratch_ = scratchBytes_ ? allocator_.allocate(scratchBytes_) : nullptr;
		if (!scratch_) result = Error::NoMemory;
	}
	if (result == Error::None && plan_.hasControl && needsControl_) {
		control_ = allocateControl(allocator_);
		if (!control_) result = Error::NoMemory;
	}
	const Plan* target = enabled_ && custom_ ? &plan_ : nullptr;
	attachDelay_ = Transition::usesDelay(target);
	if (result == Error::None && enabled_ && rendered_ && !pendingDelay_ && previousDelay_ != attachDelay_) {
		if (!handoff_.prepareEdit(rate_, generation_, attachDelay_)) result = Error::NoMemory;
		else hasHandoff_ = true;
	}
	ready_ = result == Error::None;
	preparing_ = false;
	return result;
}

inline bool AudioRoutingOwner::PreparedEdit::canCommitLocked(const void* song, bool enabled, uint32_t delayRate) const {
	if (!ready_ || committed_ || !owner_ || song != song_ || !registry_->ownsLiveLocked(*owner_)
	    || !owner_->membershipCurrentLocked(membershipEpoch_, song)
	    || enabled != enabled_ || owner_->generation_ != generation_ || owner_->rendered_ != rendered_
	    || owner_->handoff_.pending() != pendingDelay_
	    || Transition::usesDelay(owner_->transition_.current()) != previousDelay_
	    || (custom_ && needsStorage_ != !owner_->state_.hasStorage())
	    || (enabled_ && custom_ && needsScratch_ != !owner_->scratch_)
	    || (hasHandoff_ && attachDelay_ && rate_ != delayRate)) return false;
	if (pendingDelay_ && previousDelay_ != attachDelay_)
		return generation_ && owner_->handoff_.canRetainForEdit(attachDelay_, generation_ - 1);
	return !hasHandoff_ || handoff_.canTransferTo(owner_->handoff_);
}

inline Error AudioRoutingOwner::PreparedEdit::commitLocked(const void* song, bool enabled, uint32_t delayRate) {
	if (!canCommitLocked(song, enabled, delayRate)) return Error::Busy;
	Transition::EditDestination destination(owner_->transition_, owner_->state_);
	if (auto error = owner_->state_.prepareValidated(patch_, plan_, graph_, storage_, true); error != Error::None) return error;
	if (hasHandoff_ && !handoff_.transferReadyTo(owner_->handoff_)) { graph_.cancel(); return Error::Busy; }
	hasHandoff_ = false;
	if (scratch_) { owner_->scratch_ = scratch_; scratch_ = nullptr; }
	if (control_) { owner_->control_ = control_; control_ = nullptr; }
	if (pendingDelay_) owner_->handoff_.supersedeLocked(generation_, previousDelay_ != attachDelay_);
	graph_.commit();
	if (storage_ && owner_->state_.hasStorage()) storage_ = nullptr;
	++owner_->generation_;
	committed_ = true;
	return Error::None;
}

inline bool AudioRoutingOwner::PreparedEdit::discard() {
	if (preparing_ || cleaning_) return false;
	cleaning_ = true;
	graph_.cancel();
	if (control_) {
		auto* control = control_; control_ = nullptr;
		releaseControl(allocator_, control);
	}
	if (hasHandoff_) { handoff_.cancelPrepared(); hasHandoff_ = false; }
	if (scratch_) { void* scratch = scratch_; scratch_ = nullptr; allocator_.release(scratch); }
	if (storage_) { auto* storage = storage_; storage_ = nullptr; storage->~Storage(); allocator_.release(storage); }
	if (owner_) {
		ENTER_CRITICAL_SECTION();
		registry_->unpinLocked(*owner_);
		EXIT_CRITICAL_SECTION();
	}
	auto release = allocator_.release;
	this->~PreparedEdit();
	release(this);
	return true;
}

inline AudioRoutingOwner::PreparedActivation* AudioRoutingOwner::PreparedActivation::create(Allocator allocator) {
	if (!allocator.allocate || !allocator.release) return nullptr;
	void* memory = allocator.allocate(sizeof(PreparedActivation));
	return memory ? new (memory) PreparedActivation(allocator) : nullptr;
}

inline bool AudioRoutingOwner::PreparedActivation::snapshotLocked(AudioRoutingRegistry& registry,
	        AudioRoutingOwner& owner, const void* song, bool before, bool after, uint32_t delayRate) {
	const uint32_t membership = owner.membershipSnapshotLocked();
	if (owner_ || cleaning_ || before == after || !registry.ownsLiveLocked(owner)
	    || !owner.membershipCurrentLocked(membership, song)
	    || !owner.generation_ || owner.transition_.stage() != Transition::Stage::Stable) return false;
	auto desired = after ? owner.state_.acquirePlan() : RoutingState::Lease{};
	if (after && owner.state_.hasCustomPatch() && !desired.get()) return false;
	const bool attach = Transition::usesDelay(desired.get());
	const bool previousDelay = Transition::usesDelay(owner.transition_.current());
	const bool needsHandoff = owner.rendered_ && previousDelay != attach;
	const bool pending = owner.handoff_.pending();
	if (pending && needsHandoff && !owner.handoff_.matchesTransition(attach, delayRate, owner.generation_ - 1)) return false;
	if (!registry.pinLocked(owner)) return false;
	registry_ = &registry;
	owner_ = &owner;
	song_ = song;
	membershipEpoch_ = membership;
	before_ = before;
	after_ = after;
	rate_ = delayRate;
	generation_ = owner.generation_;
	rendered_ = owner.rendered_;
	needsScratch_ = after && owner.state_.hasCustomPatch() && !owner.scratch_;
	scratchBytes_ = owner.scratchBytes_;
	neededScratchBytes_ = desired.get() ? (desired.get()->buffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES * sizeof(StereoSample) : 0;
	needsHandoff_ = needsHandoff;
	attachDelay_ = attach;
	previousDelay_ = previousDelay;
	reuseHandoff_ = pending && needsHandoff;
	cancelHandoff_ = pending && !needsHandoff;
	return true;
}

inline Error AudioRoutingOwner::PreparedActivation::prepare() {
	if (!owner_ || attempted_ || preparing_ || ready_ || committed_ || cleaning_) return Error::Busy;
	attempted_ = true;
	preparing_ = true;
	Error result = Error::None;
	if (needsScratch_) {
		if (scratchBytes_ < neededScratchBytes_) result = Error::BufferCapacity;
		else {
			scratch_ = scratchBytes_ ? allocator_.allocate(scratchBytes_) : nullptr;
			if (!scratch_) result = Error::NoMemory;
		}
	}
	if (result == Error::None && needsHandoff_ && !reuseHandoff_) {
		if (attachDelay_ && !rate_) result = Error::Busy;
		else if (!handoff_.prepare(rate_, generation_ - 1, attachDelay_)) result = Error::NoMemory;
		else hasHandoff_ = true;
	}
	ready_ = result == Error::None;
	preparing_ = false;
	return result;
}

inline bool AudioRoutingOwner::PreparedActivation::canCommitLocked(const void* song, bool before, uint32_t delayRate) const {
	if (!ready_ || committed_ || !owner_ || song != song_ || !registry_->ownsLiveLocked(*owner_)
	    || !owner_->membershipCurrentLocked(membershipEpoch_, song)
	    || before != before_ || owner_->generation_ != generation_ || owner_->rendered_ != rendered_
	    || owner_->transition_.stage() != Transition::Stage::Stable || (needsScratch_ && owner_->scratch_)
	    || Transition::usesDelay(owner_->transition_.current()) != previousDelay_
	    || (needsHandoff_ && attachDelay_ && rate_ != delayRate)) return false;
	if (hasHandoff_ && !handoff_.canTransferTo(owner_->handoff_)) return false;
	if (reuseHandoff_ && !owner_->handoff_.matchesTransition(attachDelay_, rate_, generation_ - 1)) return false;
	if (cancelHandoff_ && !owner_->handoff_.pending()) return false;
	return hasHandoff_ || reuseHandoff_ || cancelHandoff_ || !owner_->handoff_.pending();
}

inline Error AudioRoutingOwner::PreparedActivation::commitLocked(const void* song, bool before, uint32_t delayRate) {
	if (!canCommitLocked(song, before, delayRate)) return Error::Busy;
	if (hasHandoff_ && !handoff_.transferReadyTo(owner_->handoff_)) return Error::Busy;
	hasHandoff_ = false;
	if (cancelHandoff_) owner_->handoff_.cancelForPanic();
	if (scratch_) { owner_->scratch_ = scratch_; scratch_ = nullptr; }
	committed_ = true;
	return Error::None;
}

inline bool AudioRoutingOwner::PreparedActivation::discard() {
	if (preparing_ || cleaning_) return false;
	cleaning_ = true;
	if (hasHandoff_) { handoff_.cancelPrepared(); hasHandoff_ = false; }
	if (scratch_) { void* scratch = scratch_; scratch_ = nullptr; allocator_.release(scratch); }
	if (owner_) {
		ENTER_CRITICAL_SECTION();
		registry_->unpinLocked(*owner_);
		EXIT_CRITICAL_SECTION();
	}
	auto release = allocator_.release;
	this->~PreparedActivation();
	release(this);
	return true;
}
} // namespace deluge::fx_routing
