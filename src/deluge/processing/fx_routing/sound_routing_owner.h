// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "model/fx_routing/render_context.h"
#include "processing/fx_routing/control_runtime.h"
#include "model/fx_routing/control_identity.h"
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <new>

namespace deluge::fx_routing {

static_assert(std::atomic<uint32_t>::is_always_lock_free);
static_assert(std::atomic<bool>::is_always_lock_free);

// Allocated only for a Sound with custom routing. Control-side operations are
// serialized by the caller; publication and retirement require audio exclusion.
class SoundRoutingOwner {
public:
	struct Allocator { void* (*allocate)(size_t); void (*release)(void*); };
	class PreparedEdit {
	public:
		PreparedEdit() = default;
		PreparedEdit(const PreparedEdit&) = delete;
		PreparedEdit& operator=(const PreparedEdit&) = delete;
		~PreparedEdit() { cancel(); }
		void cancel();
		bool canCommit() const;
		Error commit();
	private:
		friend class SoundRoutingOwner;
		SoundRoutingOwner* owner_{};
		Patch patch_{};
		Plan plan_{};
		RoutingState::Storage* storage_{};
		void* scratch_{};
		ControlRuntime* control_{};
		DelayHandoff handoff_{};
		uint32_t generation_{};
		bool pendingDelay_{}, attachDelay_{};
		bool rendered_{}, hasHandoff_{}, previousDelay_{}, cancelling_{};
	};
	class PreparedActivation {
	public:
		PreparedActivation() = default;
		PreparedActivation(const PreparedActivation&) = delete;
		PreparedActivation& operator=(const PreparedActivation&) = delete;
		~PreparedActivation() { cancel(); }
		void cancel();
		bool canCommit() const;
		Error commit();
	private:
		friend class SoundRoutingOwner;
		SoundRoutingOwner* owner_{};
		void* scratch_{};
		DelayHandoff handoff_{};
		uint32_t generation_{}, rate_{};
		bool rendered_{}, hasHandoff_{}, reuseHandoff_{}, cancelHandoff_{}, attachDelay_{}, previousDelay_{}, cancelling_{};
	};

	static SoundRoutingOwner* create(Allocator allocator, size_t scratchBytes) {
		if (!allocator.allocate || !allocator.release) return nullptr;
		uint32_t identity = nextIdentity_.load(std::memory_order_relaxed);
		do {
			// A stale editor reference must never identify a later owner.
			if (identity == UINT32_MAX) return nullptr;
		} while (!nextIdentity_.compare_exchange_weak(identity, identity + 1, std::memory_order_relaxed));
		void* memory = allocator.allocate(sizeof(SoundRoutingOwner));
		return memory ? new (memory) SoundRoutingOwner(allocator, scratchBytes, identity) : nullptr;
	}
	// Prepare everything before publication. Failure leaves result null and releases all resources.
	static Error createPreparedForLive(Allocator allocator, size_t scratchBytes, const Patch& patch,
	                                   SoundRoutingOwner*& result);
	SoundRoutingOwner(const SoundRoutingOwner&) = delete;
	SoundRoutingOwner& operator=(const SoundRoutingOwner&) = delete;
	const Patch& patch() const { return state_.patch(); }
	bool hasCustomPatch() const { return state_.hasCustomPatch(); }
	bool hasScratch() const { return scratch_ != nullptr; }
	uint32_t generation() const { return generation_; }
	uint32_t identity() const { return identity_; }
	// Call before preparing a route for an already-live Sound. Its fixed path
	// can own Delay even though this newly allocated owner has never rendered.
	bool primeForLiveSound() {
		if (retired_ || rendered_ || state_.hasCustomPatch() || preparedCount_.load(std::memory_order_acquire)) return false;
		transition_.panic(state_, false);
		rendered_ = true;
		livePrimed_ = true;
		return true;
	}
	bool readyToAttach() const {
		return !retired_ && !attached_ && !renderCalled_
		       && (!state_.hasCustomPatch() || (livePrimed_ && scratch_));
	}
	// Called under audio exclusion by Sound when it takes ownership.
	bool markAttached() {
		if (!readyToAttach()) return false;
		attached_ = true;
		return true;
	}
	// Action history may outlive the Sound. Pin only while audio interrupts are
	// excluded; retirement invalidates the action but cannot free its owner.
	bool pinActionLocked() {
		if (!attached_ || retired_) return false;
		const uint32_t pins = actionPins_.load(std::memory_order_relaxed);
		if (pins == UINT32_MAX) return false;
		actionPins_.store(pins + 1, std::memory_order_release);
		return true;
	}
	void unpinAction() { actionPins_.fetch_sub(1, std::memory_order_acq_rel); }
	bool actionTargetAliveLocked() const { return attached_ && !retired_; }
	// Loading may fail after priming an owner but before a Sound takes it.
	// Only the caller of create() may destroy such an unpublished owner.
	bool discardUnattached() {
		if (attached_ || retired_ || renderCalled_ || preparedCount_.load(std::memory_order_acquire)) return false;
		auto release = allocator_.release;
		this->~SoundRoutingOwner();
		release(this);
		return true;
	}
	Error preparePatch(const Patch& patch, bool enabled, PreparedEdit& edit, uint32_t delayRate = 0);
	Error prepareActivation(bool enabled, PreparedActivation& activation, uint32_t delayRate = 0);

	// Audio callback only. Resources and any Delay handoff were prepared earlier.
	RenderContext beginRender(bool enabled) {
		renderCalled_ = true;
		if (!rendered_) transition_.panic(state_, enabled && (!state_.hasCustomPatch() || scratch_));
		else if (transition_.stage() == Transition::Stage::Stable) {
			// A feature toggle can arrive before all owners have been prepared.
			// Keep the playing route until any required Delay handoff exists.
			auto desired = enabled ? state_.acquirePlan() : RoutingState::Lease{};
			const bool unavailable = enabled && ((state_.hasPublishedPlan() && !desired.get())
			                                      || (state_.hasCustomPatch() && !scratch_));
			if (!unavailable && (Transition::usesDelay(transition_.current()) == Transition::usesDelay(desired.get())
			                     || handoff_.pending())) transition_.poll(state_, enabled);
		}
		rendered_ = true;
		RenderContext context{&transition_, &gains_, &gainPlan_, &handoff_,
		                      generation_ - (handoff_.pending() ? 1u : 0u),
		                      scratch_ ? std::span(static_cast<StereoSample*>(scratch_), scratchBytes_ / sizeof(StereoSample))
		                               : std::span<StereoSample>{}};
		context.domain = RoutingState::Domain::Sound;
		context.control = control_;
		return context;
	}
	void service() {
		if (servicingHandoff_.test_and_set(std::memory_order_acquire)) return;
		handoff_.reclaim();
		servicingHandoff_.clear(std::memory_order_release);
	}
	void panic(bool enabled) {
		handoff_.cancelForPanic();
		transition_.panic(state_, enabled && (!state_.hasCustomPatch() || scratch_));
		gains_.resetToDefault();
		gainPlan_ = nullptr;
	}
	void panicCurrentMode() { panic(transition_.graphMode()); }

	// The caller must detach the owner from its Sound under the same exclusion
	// used by retireLocked. Reclamation never frees under that exclusion.
	class RetirementQueue {
	public:
		RetirementQueue(bool (*audioBusy)(), void (*enter)(), void (*leave)())
		    : audioBusy_(audioBusy), enter_(enter), leave_(leave) {}
		bool retire(SoundRoutingOwner& owner, Delay* delay = nullptr) {
			if (!enter_ || !leave_) return false;
			enter_();
			const bool retired = retireLocked(owner, delay);
			leave_();
			return retired;
		}
		bool retireLocked(SoundRoutingOwner& owner, Delay* delay = nullptr) {
			if (owner.retired_) return true;
			if (owner.rendered_ && !delay) return false;
			if (delay && (!owner.retiredPrimary_.takeFrom(delay->primaryBuffer)
			              || !owner.retiredSecondary_.takeFrom(delay->secondaryBuffer))) return false;
			owner.retired_ = true;
			owner.next_ = head_;
			head_ = &owner;
			return true;
		}
		void reclaimQuiescent();
		bool empty() const {
			if (!enter_ || !leave_) return false;
			enter_();
			const bool result = head_ == nullptr && !reclaiming_;
			leave_();
			return result;
		}
	private:
		SoundRoutingOwner* head_{};
		bool reclaiming_{};
		bool (*audioBusy_)();
		void (*enter_)();
		void (*leave_)();
	};

	// Audio only enqueues the owner's intrusive node. The slow routine does
	// all buffer destruction, and the queued flag pins the owner until done.
	class ServiceQueue {
	public:
		ServiceQueue(bool (*audioBusy)(), void (*enter)(), void (*leave)())
		    : audioBusy_(audioBusy), enter_(enter), leave_(leave) {}
		void enqueue(SoundRoutingOwner& owner) {
			if (!owner.handoff_.needsReclaim() || !enter_ || !leave_) return;
			enter_();
			if (!owner.retired_ && owner.handoff_.needsReclaim()
			    && !owner.serviceQueued_.load(std::memory_order_relaxed)) {
				owner.serviceQueued_.store(true, std::memory_order_release);
				owner.serviceNext_ = head_;
				head_ = &owner;
			}
			leave_();
		}
		void serviceQuiescent();
	private:
		SoundRoutingOwner* head_{};
		bool servicing_{};
		bool (*audioBusy_)();
		void (*enter_)();
		void (*leave_)();
	};

private:
	SoundRoutingOwner(Allocator allocator, size_t scratchBytes, uint32_t identity)
	    : allocator_(allocator), scratchBytes_(scratchBytes), identity_(identity) {
		gains_.resetToDefault();
	}
	~SoundRoutingOwner() {
		transition_.clear();
		if (auto* storage = state_.takeStorage()) { storage->~Storage(); allocator_.release(storage); }
		if (scratch_) allocator_.release(scratch_);
		if (control_) { control_->~ControlRuntime(); allocator_.release(control_); }
	}
	Allocator allocator_;
	size_t scratchBytes_;
	inline static std::atomic<uint32_t> nextIdentity_{1};
	const uint32_t identity_;
	RoutingState state_{RoutingState::Domain::Sound};
	ControlRuntime* control_{};
	Transition transition_{};
	GainRamps gains_{};
	const Plan* gainPlan_{};
	DelayHandoff handoff_{};
	DelayBuffer retiredPrimary_{}, retiredSecondary_{};
	void* scratch_{};
	SoundRoutingOwner* next_{};
	SoundRoutingOwner* serviceNext_{};
	uint32_t generation_{};
	std::atomic<uint32_t> preparedCount_{};
	std::atomic<uint32_t> actionPins_{};
	std::atomic<bool> serviceQueued_{};
	std::atomic_flag servicingHandoff_ = ATOMIC_FLAG_INIT;
	bool retired_{}, rendered_{}, livePrimed_{}, attached_{}, renderCalled_{};
};

inline Error SoundRoutingOwner::preparePatch(const Patch& patch, bool enabled, PreparedEdit& edit, uint32_t delayRate) {
	edit.cancel();
	if (edit.cancelling_) return Error::Busy;
	// The source can belong to another owner that disappears while allocation yields.
	edit.patch_ = patch;
	if (!assignControlIdentities(edit.patch_)) return Error::Capacity;
	if (!RoutingState::supportsPatch(RoutingState::Domain::Sound, edit.patch_)) return Error::InvalidModule;
	if (!routingLayoutValid(edit.patch_)) return Error::InvalidModule;
	Plan& plan = edit.plan_;
	if (auto error = compileInto(edit.patch_, plan); error != Error::None) return error;
	const bool custom = !RoutingState::isCanonical(edit.patch_, RoutingState::Domain::Sound);
	if (enabled && custom && scratchBytes_ < (plan.buffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES * sizeof(StereoSample))
		return Error::BufferCapacity;
	ENTER_CRITICAL_SECTION();
	if (retired_ || generation_ == UINT32_MAX) {
		EXIT_CRITICAL_SECTION();
		return Error::Busy;
	}
	edit.owner_ = this;
	edit.generation_ = generation_;
	edit.rendered_ = rendered_;
	edit.pendingDelay_ = handoff_.pending();
	const bool needStorage = custom && !state_.hasStorage();
	const bool needScratch = custom && enabled && !scratch_;
	const bool needControl = plan.hasControl && !control_;
	preparedCount_.fetch_add(1, std::memory_order_acq_rel); // Allocation may yield to retirement.
	EXIT_CRITICAL_SECTION();
	service();
	if (needStorage) {
		void* memory = allocator_.allocate(sizeof(RoutingState::Storage));
		if (!memory) { edit.cancel(); return Error::NoMemory; }
		edit.storage_ = new (memory) RoutingState::Storage;
	}
	if (needScratch) {
		if (!scratchBytes_) { edit.cancel(); return Error::NoMemory; }
		edit.scratch_ = allocator_.allocate(scratchBytes_);
		if (!edit.scratch_) { edit.cancel(); return Error::NoMemory; }
	}
	if (needControl) {
		void* memory = allocator_.allocate(sizeof(ControlRuntime));
		if (!memory) { edit.cancel(); return Error::NoMemory; }
		edit.control_ = new (memory) ControlRuntime;
	}
	ENTER_CRITICAL_SECTION();
	const bool valid = !retired_ && generation_ == edit.generation_ && rendered_ == edit.rendered_
	                   && handoff_.pending() == edit.pendingDelay_;
	if (valid) edit.previousDelay_ = Transition::usesDelay(transition_.current());
	EXIT_CRITICAL_SECTION();
	if (!valid) { edit.cancel(); return Error::Busy; }
	const Plan* target = enabled && custom ? &plan : nullptr;
	edit.attachDelay_ = Transition::usesDelay(target);
	if (edit.rendered_ && !edit.pendingDelay_ && edit.previousDelay_ != edit.attachDelay_) {
		const bool attach = Transition::usesDelay(target);
		if (!edit.handoff_.prepareEdit(delayRate, generation_, attach)) {
			edit.cancel();
			return Error::NoMemory;
		}
		edit.hasHandoff_ = true;
	}
	ENTER_CRITICAL_SECTION();
	const bool stillValid = !retired_ && generation_ == edit.generation_ && rendered_ == edit.rendered_
	                        && handoff_.pending() == edit.pendingDelay_
	                        && Transition::usesDelay(transition_.current()) == edit.previousDelay_;
	EXIT_CRITICAL_SECTION();
	if (!stillValid) { edit.cancel(); return Error::Busy; }
	return Error::None;
}

inline Error SoundRoutingOwner::prepareActivation(bool enabled, PreparedActivation& activation, uint32_t delayRate) {
	activation.cancel();
	if (activation.cancelling_) return Error::Busy;
	ENTER_CRITICAL_SECTION();
	if (retired_ || transition_.stage() != Transition::Stage::Stable) {
		EXIT_CRITICAL_SECTION();
		return Error::Busy;
	}
	activation.owner_ = this;
	activation.generation_ = generation_;
	activation.rendered_ = rendered_;
	activation.rate_ = delayRate;
	preparedCount_.fetch_add(1, std::memory_order_acq_rel);
	EXIT_CRITICAL_SECTION();
	service();
	RoutingState::Lease desired;
	ENTER_CRITICAL_SECTION();
	const bool valid = !retired_ && generation_ == activation.generation_ && rendered_ == activation.rendered_
	                   && transition_.stage() == Transition::Stage::Stable;
	if (valid && enabled) desired = state_.acquirePlan();
	const bool missingPlan = valid && enabled && state_.hasCustomPatch() && !desired.get();
	const bool needScratch = valid && enabled && state_.hasCustomPatch() && !scratch_;
	EXIT_CRITICAL_SECTION();
	if (!valid || missingPlan) { activation.cancel(); return Error::Busy; }
	if (needScratch) {
		if (!scratchBytes_) { activation.cancel(); return Error::NoMemory; }
		if (desired.get() && scratchBytes_ < (desired.get()->buffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES * sizeof(StereoSample)) {
			activation.cancel();
			return Error::BufferCapacity;
		}
		activation.scratch_ = allocator_.allocate(scratchBytes_);
		if (!activation.scratch_) { activation.cancel(); return Error::NoMemory; }
	}
	ENTER_CRITICAL_SECTION();
	const bool stillValid = !retired_ && generation_ == activation.generation_ && rendered_ == activation.rendered_
	                        && transition_.stage() == Transition::Stage::Stable;
	const bool fromDelay = stillValid && Transition::usesDelay(transition_.current());
	const bool toDelay = Transition::usesDelay(desired.get());
	const bool needsHandoff = activation.rendered_ && fromDelay != toDelay;
	activation.previousDelay_ = fromDelay;
	activation.attachDelay_ = toDelay;
	bool incompatiblePending = false;
	if (stillValid && handoff_.pending()) {
		if (!needsHandoff) activation.cancelHandoff_ = true;
		else if (activation.generation_ && handoff_.matchesTransition(toDelay, delayRate, activation.generation_ - 1))
			activation.reuseHandoff_ = true;
		else incompatiblePending = true;
	}
	EXIT_CRITICAL_SECTION();
	if (!stillValid || incompatiblePending) { activation.cancel(); return Error::Busy; }
	if (!activation.reuseHandoff_ && !activation.cancelHandoff_ && needsHandoff) {
		if (!activation.generation_ || (toDelay && !delayRate)
		    || !activation.handoff_.prepare(delayRate, activation.generation_ - 1, toDelay)) {
			activation.cancel();
			return toDelay && !delayRate ? Error::Busy : Error::NoMemory;
		}
		activation.hasHandoff_ = true;
	}
	ENTER_CRITICAL_SECTION();
	const bool ready = !retired_ && generation_ == activation.generation_ && rendered_ == activation.rendered_
	                   && transition_.stage() == Transition::Stage::Stable
	                   && Transition::usesDelay(transition_.current()) == activation.previousDelay_;
	EXIT_CRITICAL_SECTION();
	if (!ready) { activation.cancel(); return Error::Busy; }
	return Error::None;
}

inline void SoundRoutingOwner::PreparedActivation::cancel() {
	if (!owner_ || cancelling_) return;
	cancelling_ = true;
	auto* owner = owner_;
	owner_ = nullptr;
	const bool hadHandoff = hasHandoff_;
	hasHandoff_ = reuseHandoff_ = cancelHandoff_ = attachDelay_ = false;
	void* scratch = scratch_; scratch_ = nullptr;
	if (hadHandoff) handoff_.cancelPrepared();
	if (scratch) owner->allocator_.release(scratch);
	owner->preparedCount_.fetch_sub(1, std::memory_order_release);
	cancelling_ = false;
}

inline bool SoundRoutingOwner::PreparedActivation::canCommit() const {
	if (!owner_ || owner_->retired_ || owner_->generation_ != generation_ || owner_->rendered_ != rendered_
	    || owner_->transition_.stage() != Transition::Stage::Stable
	    || Transition::usesDelay(owner_->transition_.current()) != previousDelay_) return false;
	if (hasHandoff_ && !handoff_.canTransferTo(owner_->handoff_)) return false;
	if (reuseHandoff_ && (!generation_ || !owner_->handoff_.matchesTransition(attachDelay_, rate_, generation_ - 1)))
		return false;
	if (cancelHandoff_ && !owner_->handoff_.pending()) return false;
	return true;
}

inline Error SoundRoutingOwner::PreparedActivation::commit() {
	if (!canCommit()) return Error::Busy;
	if (hasHandoff_) {
		if (!handoff_.transferReadyTo(owner_->handoff_)) return Error::Busy;
		hasHandoff_ = false;
	}
	if (cancelHandoff_) owner_->handoff_.cancelForPanic();
	if (scratch_) { owner_->scratch_ = scratch_; scratch_ = nullptr; }
	cancel();
	return Error::None;
}

inline void SoundRoutingOwner::PreparedEdit::cancel() {
	if (!owner_ || cancelling_) return;
	cancelling_ = true;
	auto* owner = owner_;
	owner_ = nullptr;
	const bool hadHandoff = hasHandoff_; hasHandoff_ = false;
	void* scratch = scratch_; scratch_ = nullptr;
	auto* storage = storage_; storage_ = nullptr;
	auto* control = control_; control_ = nullptr;
	if (hadHandoff) handoff_.cancelPrepared();
	if (scratch) owner->allocator_.release(scratch);
	if (storage) { storage->~Storage(); owner->allocator_.release(storage); }
	if (control) { control->~ControlRuntime(); owner->allocator_.release(control); }
	owner->preparedCount_.fetch_sub(1, std::memory_order_release);
	cancelling_ = false;
}

inline bool SoundRoutingOwner::PreparedEdit::canCommit() const {
	return owner_ && !owner_->retired_ && owner_->generation_ == generation_ && owner_->rendered_ == rendered_
	       && Transition::usesDelay(owner_->transition_.current()) == previousDelay_
	       && pendingDelay_ == owner_->handoff_.pending()
	       && (!pendingDelay_ || previousDelay_ == attachDelay_
	           || (generation_ && owner_->handoff_.canRetainForEdit(attachDelay_, generation_ - 1)))
	       && (!hasHandoff_ || handoff_.canTransferTo(owner_->handoff_));
}

inline Error SoundRoutingOwner::PreparedEdit::commit() {
	if (!canCommit()) return Error::Busy;
	Transition::EditDestination destination(owner_->transition_, owner_->state_);
	RoutingState::Prepared reservation;
	if (auto error = owner_->state_.prepareValidated(patch_, plan_, reservation, storage_, true); error != Error::None) return error;
	if (hasHandoff_) {
		if (!handoff_.transferReadyTo(owner_->handoff_)) return Error::Busy;
		hasHandoff_ = false;
	}
	if (scratch_) { owner_->scratch_ = scratch_; scratch_ = nullptr; }
	if (control_) { owner_->control_ = control_; control_ = nullptr; }
	if (pendingDelay_) owner_->handoff_.supersedeLocked(generation_, previousDelay_ != attachDelay_);
	reservation.commit();
	if (storage_ && owner_->state_.hasStorage()) storage_ = nullptr;
	++owner_->generation_;
	cancel();
	return Error::None;
}

inline Error SoundRoutingOwner::createPreparedForLive(Allocator allocator, size_t scratchBytes, const Patch& patch,
                                                       SoundRoutingOwner*& result) {
	result = nullptr;
	auto* owner = create(allocator, scratchBytes);
	if (!owner) return Error::NoMemory;
	void* memory = allocator.allocate(sizeof(PreparedEdit));
	if (!memory) {
		owner->discardUnattached();
		return Error::NoMemory;
	}
	auto* edit = new (memory) PreparedEdit;
	Error error = owner->primeForLiveSound() ? owner->preparePatch(patch, true, *edit) : Error::Busy;
	if (error == Error::None) error = edit->commit();
	edit->~PreparedEdit();
	allocator.release(memory);
	if (error != Error::None) {
		owner->discardUnattached();
		return error;
	}
	result = owner;
	return Error::None;
}

inline void SoundRoutingOwner::ServiceQueue::serviceQuiescent() {
	if (!audioBusy_ || !enter_ || !leave_) return;
	enter_();
	if (servicing_ || audioBusy_()) { leave_(); return; }
	servicing_ = true;
	auto* pending = head_;
	head_ = nullptr;
	leave_();
	while (pending) {
		auto* owner = pending;
		pending = owner->serviceNext_;
		owner->service();
		enter_();
		owner->serviceQueued_.store(false, std::memory_order_release);
		if (owner->handoff_.needsReclaim()) {
			owner->serviceQueued_.store(true, std::memory_order_release);
			owner->serviceNext_ = head_;
			head_ = owner;
		}
		leave_();
	}
	enter_();
	servicing_ = false;
	leave_();
}

inline void SoundRoutingOwner::RetirementQueue::reclaimQuiescent() {
	if (!audioBusy_ || !enter_ || !leave_) return;
	enter_();
	if (reclaiming_ || audioBusy_()) { leave_(); return; }
	reclaiming_ = true;
	auto* pending = head_;
	head_ = nullptr;
	leave_();
	while (pending) {
		auto* owner = pending;
		pending = owner->next_;
		if (owner->preparedCount_.load(std::memory_order_acquire)
		    || owner->actionPins_.load(std::memory_order_acquire)
		    || owner->serviceQueued_.load(std::memory_order_acquire)) {
			enter_();
			owner->next_ = head_;
			head_ = owner;
			leave_();
			continue;
		}
		auto release = owner->allocator_.release;
		owner->~SoundRoutingOwner();
		release(owner);
	}
	enter_();
	reclaiming_ = false;
	leave_();
}

} // namespace deluge::fx_routing
