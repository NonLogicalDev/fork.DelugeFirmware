// Audio-side routing transitions and cable gain interpolation.
#pragma once
#include "model/fx_routing/routing_state.h"
#include <algorithm>
#include <cstdint>

namespace deluge::fx_routing {
class Transition {
public:
	static constexpr int32_t kUnity = 65536;
	static constexpr unsigned kFadeFrames = 88;
	enum class Stage : uint8_t { Stable, FadeOut, FadeIn };
	struct FadeCursor {
		Stage stage;
		unsigned remaining;
		int32_t gain;
		int32_t nextGain() { return Transition::advanceGain(stage, remaining, gain); }
	};

	// Use only under the same publication exclusion as the edit. During fade-out
	// the next route is pinned but unheard. Release that lease for the transaction
	// and reacquire the published route on either commit or rollback. Never move
	// the playing lease or reset the fade cursor. During fade-in, poll picks up
	// the latest publication after the fade completes.
	class EditDestination {
	public:
		EditDestination(Transition& transition, RoutingState& state)
		    : state_(state), destination_(transition.stage_ == Stage::FadeOut && transition.pendingGraphMode_
		                                     ? &transition.pending_ : nullptr) {
			if (destination_) *destination_ = {};
		}
		EditDestination(const EditDestination&) = delete;
		EditDestination& operator=(const EditDestination&) = delete;
		~EditDestination() {
			if (destination_) *destination_ = state_.acquirePlan();
		}

	private:
		RoutingState& state_;
		RoutingState::Lease* destination_;
	};

	void poll(RoutingState& state, bool enabled) {
		auto next = enabled ? state.acquirePlan() : RoutingState::Lease{};
		if (enabled && state.hasPublishedPlan() && !next.get()) return;
		const Plan* desired = next.get();
		const Plan* target = pendingValid_ ? pending_.get() : current_.get();
		const bool targetMode = pendingValid_ ? pendingGraphMode_ : currentGraphMode_;
		if (desired == target && enabled == targetMode) return;
		if (enabled == targetMode && sameTopology(target, desired, state.domain())) {
			if (pendingValid_) pending_ = std::move(next);
			else current_ = std::move(next);
			return;
		}
		pending_ = std::move(next);
		pendingGraphMode_ = enabled;
		pendingValid_ = true;
		stage_ = Stage::FadeOut;
		remaining_ = kFadeFrames;
	}

	const Plan* current() const { return current_.get(); }
	const Plan* pending() const { return pending_.get(); }
	bool graphMode() const { return currentGraphMode_; }
	bool atSwitch() const { return stage_ == Stage::FadeOut && remaining_ == 0; }
	static bool usesDelay(const Plan* plan) {
		return !plan || plan->defaultRoute || plan->delayRoute != TailRoute::Absent;
	}
	static bool feedsDelay(const Plan* plan) {
		return !plan || plan->defaultRoute || plan->delayRoute == TailRoute::Fed;
	}

	// Count rendered frames, not UI ticks. A suspended track incurs no work.
	struct TailClock {
		static constexpr unsigned grace = 44100;
		unsigned hidden{};
		bool advance(TailRoute route, unsigned frames) {
			if (route != TailRoute::Hidden) { hidden = 0; return false; }
			if (hidden >= grace) return false;
			hidden += frames;
			return hidden >= grace;
		}
		bool asleep() const { return hidden >= grace; }
	};
	TailClock delayTail{}, modTail{}, stutterTail{};
	unsigned combRemaining{};
	void rejectSwitch() {
		pending_ = {};
		pendingValid_ = false;
		stage_ = Stage::FadeIn;
		remaining_ = kFadeFrames;
	}
	Stage stage() const { return stage_; }
	unsigned limit(unsigned requested) const { return stage_ == Stage::Stable ? requested : std::min(requested, remaining_); }
	int32_t nextGain() { return advanceGain(stage_, remaining_, gain_); }
	// A second sink needs the same fade without consuming the dry output's cursor.
	FadeCursor fadeCursor() const { return {stage_, remaining_, gain_}; }
	bool finishSegment() {
		if (remaining_ || stage_ == Stage::Stable) return false;
		if (stage_ == Stage::FadeOut) {
			current_ = std::move(pending_);
			currentGraphMode_ = pendingGraphMode_;
			pendingValid_ = false;
			stage_ = Stage::FadeIn;
			remaining_ = kFadeFrames;
			return true;
		}
		stage_ = Stage::Stable;
		gain_ = kUnity;
		return false;
	}
	void panic(RoutingState& state, bool enabled) {
		delayTail = modTail = stutterTail = {};
		combRemaining = 0;
		pending_ = {};
		pendingValid_ = false;
		current_ = enabled ? state.acquirePlan() : RoutingState::Lease{};
		currentGraphMode_ = enabled;
		stage_ = Stage::Stable;
		remaining_ = 0;
		gain_ = kUnity;
	}
	// Release plan pins before the owning Output retires its storage.
	void clear() {
		pending_ = {};
		current_ = {};
		currentGraphMode_ = false;
		pendingValid_ = false;
		stage_ = Stage::Stable;
		remaining_ = 0;
		gain_ = kUnity;
	}

private:
	static int32_t advanceGain(Stage stage, unsigned& remaining, int32_t& gain) {
		if (stage == Stage::Stable) return kUnity;
		if (stage == Stage::FadeOut) gain -= (gain + static_cast<int32_t>(remaining) - 1) / static_cast<int32_t>(remaining);
		else gain += (kUnity - gain + static_cast<int32_t>(remaining) - 1) / static_cast<int32_t>(remaining);
		--remaining;
		return gain;
	}
	static bool sameTopology(const Plan* a, const Plan* b, RoutingState::Domain domain) {
		if ((!a || a->defaultRoute) && (!b || b->defaultRoute)) return true;
		// The complete, unity-wired graph reproduces the fixed path, including
		// Grain's extra reverb. A layout-only edit must not introduce a fade.
		const auto exactFixedGraph = [domain](const Plan* p) {
			if (!p || !p->explicitReverb || p->hasControl) return false;
			if (domain == RoutingState::Domain::Audio ? !p->legacyPreFXWithBusModFX : !p->legacySoundAtInput)
				return false;
			bool grain = false;
			for (unsigned i = 0; i < p->count; ++i) {
				const auto& op = p->instructions[i];
				if (op.op != Op::Add) continue;
				if (op.muted || op.gainQ27 != (1 << 27)) return false;
				grain |= op.source == Endpoint{kModFxId, Port::GrainReverb}
				         && op.destination == Endpoint{kReverbBusId, Port::MonoInput};
			}
			return grain;
		};
		if ((!a && exactFixedGraph(b)) || (!b && exactFixedGraph(a))) return true;
		// A custom graph may omit an implicit legacy processor even when its
		// visible cable topology looks identical. Fade at that boundary.
		if (!a || !b) return false;
		if (a->delayRoute != b->delayRoute || a->modRoute != b->modRoute || a->stutterRoute != b->stutterRoute)
			return false;
		if (a->explicitReverb != b->explicitReverb) return false;
		if (a->explicitPreFX != b->explicitPreFX) return false;
		if (a->legacyPreFXAtInput != b->legacyPreFXAtInput) return false;
		if (a->legacyPreFXWithBusModFX != b->legacyPreFXWithBusModFX) return false;
		if (a->legacySoundAtInput != b->legacySoundAtInput) return false;
		if (a->legacyModFxAtInput != b->legacyModFxAtInput) return false;
		if (a->count != b->count) return false;
		for (unsigned i = 0; i < a->count; ++i) {
			const Instruction& x = a->instructions[i];
			const Instruction& y = b->instructions[i];
			if (x.op != y.op || x.input != y.input || x.output != y.output || x.wet != y.wet
			    || x.moduleId != y.moduleId || !(x.source == y.source) || !(x.destination == y.destination)) return false;
			if (x.op == Op::Lfo && x.gainQ27 != y.gainQ27) return false;
		}
		return true;
	}
	RoutingState::Lease current_{};
	RoutingState::Lease pending_{};
	bool pendingValid_{};
	bool currentGraphMode_{}, pendingGraphMode_{};
	Stage stage_{Stage::Stable};
	unsigned remaining_{};
	int32_t gain_{kUnity};
};

// One ramp per cable, advanced once per sample independently of block size.
class GainRamps {
public:
	void resetToDefault() {
		entries_ = {};
		const auto defaults = RoutingState::fixedRenderPatch();
		for (uint8_t i = 0; i < defaults.cableCount; ++i)
			entries_[i] = {defaults.cables[i].from, defaults.cables[i].to, 1 << 27, 1 << 27, 0, true};
		index_.fill(kNoBuffer);
	}
	void sync(const Plan& plan) {
		auto previous = entries_;
		entries_ = {};
		index_.fill(kNoBuffer);
		uint8_t count = 0;
		for (uint8_t i = 0; i < plan.count; ++i) {
			const Instruction& op = plan.instructions[i];
			if (op.op != Op::Add || count == kMaxCables) continue;
			auto& entry = entries_[count];
			entry.source = op.source;
			entry.destination = op.destination;
			entry.active = true;
			entry.target = op.muted ? 0 : op.gainQ27;
			entry.current = entry.target;
			for (const auto& old : previous) {
				if (old.active && old.source == entry.source && old.destination == entry.destination) {
					entry.current = old.current;
					if (entry.current != entry.target) entry.remaining = Transition::kFadeFrames;
					break;
				}
			}
			index_[i] = count++;
		}
	}
	int32_t next(uint8_t instruction) {
		if (instruction >= index_.size() || index_[instruction] == kNoBuffer) return 0;
		auto& entry = entries_[index_[instruction]];
		if (entry.remaining) {
			entry.current += static_cast<int32_t>((static_cast<int64_t>(entry.target) - entry.current) / entry.remaining);
			if (!--entry.remaining) entry.current = entry.target;
		}
		return entry.current;
	}
	bool settled() const {
		for (const auto& entry : entries_) if (entry.active && entry.remaining) return false;
		return true;
	}

private:
	struct Entry {
		Endpoint source{}, destination{};
		int32_t current{}, target{};
		unsigned remaining{};
		bool active{};
	};
	std::array<Entry, kMaxCables> entries_{};
	std::array<uint8_t, kMaxInstructions> index_{};
};
} // namespace deluge::fx_routing
