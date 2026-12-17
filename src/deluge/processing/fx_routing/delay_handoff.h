// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "dsp/delay/delay.h"
#include "OSLikeStuff/timers_interrupts/timers_interrupts.h"
#include <atomic>
#include <cstdint>

namespace deluge::fx_routing {
// One control-side producer and one render-side consumer. The slot remains
// occupied until the control side has reclaimed all detached buffers.
class DelayHandoff {
public:
	enum class Result : uint8_t { Applied, NotReady, Stale };

	// An idle track may not have evaluated its Delay parameter yet. Start a
	// fresh buffer at the neutral size. The first block supplies the live rate.
	bool prepareEdit(uint32_t rate, uint32_t generation, bool attach) {
		return prepare(attach && !rate ? kMaxSampleValue : rate, generation, attach);
	}

	// Control side only. Prepare a detached buffer before publishing a graph.
	bool prepare(uint32_t rate, uint32_t outputGeneration, bool attachDelay) {
		if (state_.load(std::memory_order_acquire) != State::Empty || (attachDelay && rate == 0)) return false;
		rate_ = rate;
		generation_ = outputGeneration;
		attach_ = attachDelay;
		if (attachDelay && prepared_.init(rate, 0, true, false) != ::Error::NONE) return false;
		state_.store(State::Ready, std::memory_order_release);
		return true;
	}

	// Only for an unpublished graph: the render side cannot have adopted it.
	bool cancelPrepared() {
		State expected = State::Ready;
		if (!state_.compare_exchange_strong(expected, State::Retired, std::memory_order_acq_rel)) return false;
		return reclaim();
	}
	// Render-safe cancellation. The control side reclaims on its next service.
	void cancelForPanic() {
		State expected = State::Ready;
		state_.compare_exchange_strong(expected, State::Retired, std::memory_order_acq_rel);
	}
	bool matches(uint32_t rate, uint32_t outputGeneration) const {
		return state_.load(std::memory_order_acquire) == State::Ready && generation_ == outputGeneration
		       && (!attach_ || rate_ == rate);
	}
	// A published buffer may wait indefinitely on an idle track. Its native
	// rate is fixed, but Delay resamples it at the live rate on first render.
	// A later graph edit can keep that buffer if direction and owner still match.
	bool canRetainForEdit(bool attachDelay, uint32_t outputGeneration) const {
		return pending() && generation_ == outputGeneration && attach_ == attachDelay;
	}
	bool matchesTransition(bool attachDelay, uint32_t rate, uint32_t outputGeneration) const {
		return attach_ == attachDelay && matches(rate, outputGeneration);
	}
	// A newer edit supersedes a route that has not rendered yet. Only the owner may
	// retag the same transition, under publication exclusion and before the fade starts.
	void supersedeLocked(uint32_t generation, bool stillNeeded) {
		if (stillNeeded) generation_ = generation;
		else cancelForPanic();
	}
	bool pending() const { return state_.load(std::memory_order_acquire) == State::Ready; }
	bool needsReclaim() const { return state_.load(std::memory_order_acquire) == State::Retired; }
	bool canTransferTo(const DelayHandoff& destination) const {
		// Check every condition that the subsequent transfer depends on while
		// both slots are protected by the caller's publication exclusion.
		return this != &destination && state_.load(std::memory_order_acquire) == State::Ready
		       && destination.state_.load(std::memory_order_acquire) == State::Empty
		       && !destination.prepared_.isActive() && !destination.retiredPrimary_.isActive()
		       && !destination.retiredSecondary_.isActive();
	}

	// Control side only, before either slot is published to rendering.
	bool transferReadyTo(DelayHandoff& destination) {
		if (!canTransferTo(destination)) return false;
		if (!destination.prepared_.takeFrom(prepared_)) return false;
		destination.rate_ = rate_;
		destination.generation_ = generation_;
		destination.attach_ = attach_;
		destination.state_.store(State::Ready, std::memory_order_release);
		state_.store(State::Empty, std::memory_order_release);
		return true;
	}

	// Output destruction can occur from a launch callback. Move every owned
	// buffer to its preallocated retirement node without freeing in that callback.
	bool transferAllTo(DelayHandoff& destination) {
		if (destination.state_.load(std::memory_order_acquire) != State::Empty || destination.prepared_.isActive()
		    || destination.retiredPrimary_.isActive() || destination.retiredSecondary_.isActive()) return false;
		const State state = state_.load(std::memory_order_acquire);
		if (!destination.prepared_.takeFrom(prepared_) || !destination.retiredPrimary_.takeFrom(retiredPrimary_)
		    || !destination.retiredSecondary_.takeFrom(retiredSecondary_)) return false;
		destination.rate_ = rate_;
		destination.generation_ = generation_;
		destination.attach_ = attach_;
		destination.state_.store(state, std::memory_order_release);
		state_.store(State::Empty, std::memory_order_release);
		return true;
	}

	// Render side only, at a silent routing transition. No allocation or free.
	Result adopt(Delay& delay, uint32_t outputGeneration, bool activate = true) {
		if (state_.load(std::memory_order_acquire) != State::Ready) return Result::NotReady;
		if (generation_ != outputGeneration) {
			state_.store(State::Retired, std::memory_order_release);
			return Result::Stale;
		}
		// Retired destinations are empty until the control side reclaims the slot.
		retiredPrimary_.takeFrom(delay.primaryBuffer);
		retiredSecondary_.takeFrom(delay.secondaryBuffer);
		if (attach_ && activate) delay.secondaryBuffer.takeFrom(prepared_);
		delay.routingPreparedBuffer = attach_ && activate;
		delay.sizeLeftUntilBufferSwap = attach_ && activate ? delay.secondaryBuffer.size() : 0;
		delay.postLPFL = 0;
		delay.postLPFR = 0;
		delay.ir_processor = ImpulseResponseProcessor{};
		delay.prevFeedback = 0;
		delay.repeatsUntilAbandon = 0;
		delay.countCyclesWithoutChange = 0;
		delay.userRateLastTime = 0;
		state_.store(State::Retired, std::memory_order_release);
		return Result::Applied;
	}

	// Control side only, after acknowledgement; never called in rendering.
	bool reclaim() {
		DelayBuffer prepared, primary, secondary;
		ENTER_CRITICAL_SECTION();
		if (state_.load(std::memory_order_acquire) != State::Retired) {
			EXIT_CRITICAL_SECTION();
			return false;
		}
		// Detach before any free can yield to Output destruction or nested service.
		if (prepared_.isActive()) prepared.takeFrom(prepared_);
		if (retiredPrimary_.isActive()) primary.takeFrom(retiredPrimary_);
		if (retiredSecondary_.isActive()) secondary.takeFrom(retiredSecondary_);
		state_.store(State::Empty, std::memory_order_release);
		EXIT_CRITICAL_SECTION();
		// Do not touch this slot after leaving exclusion: its owner may be destroyed
		// while the detached buffers are being freed.
		return true;
	}

private:
	enum class State : uint8_t { Empty, Ready, Retired };
	std::atomic<State> state_{State::Empty};
	DelayBuffer prepared_{};
	DelayBuffer retiredPrimary_{};
	DelayBuffer retiredSecondary_{};
	uint32_t rate_{};
	uint32_t generation_{};
	bool attach_{};
};
} // namespace deluge::fx_routing
