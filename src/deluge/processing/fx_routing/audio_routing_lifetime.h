// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <cstddef>
#include <limits>

namespace deluge::fx_routing {

class AudioRoutingRegistry;

// Embed this in, or derive a separately allocated routing owner from, this node.
// A pin protects the owner, not the Output. targetLocked() is valid only while
// the caller holds audio exclusion; never retain the returned pointer across a
// yield. Output destruction retires the node before destroying the Output.
class AudioRoutingLifetime {
public:
	AudioRoutingLifetime() = default;
	AudioRoutingLifetime(const AudioRoutingLifetime&) = delete;
	AudioRoutingLifetime& operator=(const AudioRoutingLifetime&) = delete;

	void* targetLocked() const { return state_ == State::Live && !membershipInvalid_ ? target_ : nullptr; }
	void* targetInSongLocked(const void* song) const {
		return state_ == State::Live && !membershipInvalid_ && song && song_ == song ? target_ : nullptr;
	}
	uint32_t membershipSnapshotLocked() const { return membershipEpoch_; }
	bool membershipCurrentLocked(uint32_t snapshot, const void* song) const {
		return snapshot != UINT32_MAX && snapshot == membershipEpoch_ && targetInSongLocked(song);
	}
	bool isLiveLocked() const { return state_ == State::Live; }
	bool isOfflineLocked() const { return state_ == State::Offline; }
	bool isUnpublishedLocked() const { return state_ == State::New; }
	bool isClaimedLocked() const { return state_ == State::Claimed; }
	uint32_t pinsLocked() const { return pins_; }

private:
	friend class AudioRoutingRegistry;
	friend struct AudioRoutingLifetimeTestAccess;
	enum class State : uint8_t { New, Offline, Live, Retired, Ready, Claimed };
	AudioRoutingLifetime* next_{};
	AudioRoutingLifetime* previous_{};
	AudioRoutingRegistry* registry_{};
	void* target_{};
	const void* song_{};
	uint32_t membershipEpoch_{};
	uint32_t pins_{};
	bool membershipInvalid_{};
	State state_{State::New};
};

// All methods require the same external audio exclusion. They do bounded work
// and do not allocate or free; callers release claimed owners on the control
// side after leaving exclusion. This registry does not publish a global switch.
class AudioRoutingRegistry {
public:
	using Node = AudioRoutingLifetime;
	using Generation = uint32_t;
	enum class WalkStatus : uint8_t { Item, End, Changed, PinOverflow };
	struct Walk { Node* node; WalkStatus status; };
	static constexpr Generation kExhausted = std::numeric_limits<Generation>::max();

	// A nonzero starting value is useful for exercising exhaustion in tests.
	explicit AudioRoutingRegistry(Generation initial = 0) : generation_(initial) {}
	AudioRoutingRegistry(const AudioRoutingRegistry&) = delete;
	AudioRoutingRegistry& operator=(const AudioRoutingRegistry&) = delete;

	Generation snapshotLocked() const { return generation_; }
	bool currentLocked(Generation snapshot) const {
		return !membershipFault_ && snapshot != kExhausted && snapshot == generation_;
	}
	bool ownsLiveLocked(const Node& node) const { return node.registry_ == this && node.state_ == Node::State::Live; }
	bool ownsAttachedLocked(const Node& node) const {
		return node.registry_ == this && (node.state_ == Node::State::Live || node.state_ == Node::State::Offline);
	}

	bool attachOfflineLocked(Node& node, void* target) {
		if (!target || node.state_ != Node::State::New || node.membershipInvalid_) return false;
		node.registry_ = this;
		node.target_ = target;
		node.state_ = Node::State::Offline;
		++attachedCount_;
		return true;
	}
	bool attachInSongLocked(Node& node, void* target, const void* song) {
		if (!target || !song || node.state_ != Node::State::New || node.membershipInvalid_) return false;
		// All checks for join are satisfied before attaching; neither can fail
		// because of epoch exhaustion, so failure leaves the node unpublished.
		(void)attachOfflineLocked(node, target);
		return joinSongLocked(node, song, target);
	}
	bool joinSongLocked(Node& node, const void* song, void* target) {
		if (node.registry_ != this || node.state_ != Node::State::Offline || !song || node.target_ != target) return false;
		advance(node.membershipEpoch_);
		advance(generation_);
		node.song_ = song;
		node.state_ = Node::State::Live;
		node.next_ = live_;
		if (live_) live_->previous_ = &node;
		live_ = &node;
		return true;
	}
	bool leaveSongLocked(Node& node, const void* song) {
		if (node.registry_ != this || node.state_ != Node::State::Live || !song || node.song_ != song) return false;
		unlinkLiveLocked(node);
		advance(node.membershipEpoch_);
		advance(generation_);
		node.song_ = nullptr;
		node.state_ = Node::State::Offline;
		return true;
	}

	// Recovery from an inconsistent Song/list hook. Keep the Output alive and
	// its routing state intact, but prevent target access and global snapshots.
	// The fault is cleared only when every attached owner has retired; advancing
	// the generation on both fault and recovery prevents snapshot ABA.
	bool invalidateMembershipLocked(Node& node) {
		membershipFault_ = true;
		advance(generation_);
		node.membershipInvalid_ = true;
		if (!ownsAttachedLocked(node)) {
			if (node.registry_ && node.registry_ != this) {
				node.registry_->membershipFault_ = true;
				advance(node.registry_->generation_);
			}
			return false;
		}
		if (node.state_ == Node::State::Live) unlinkLiveLocked(node);
		advance(node.membershipEpoch_);
		node.song_ = nullptr;
		node.state_ = Node::State::Offline;
		return true;
	}
	bool resetPopulationFaultIfEmptyLocked() {
		if (attachedCount_ != 0 || live_) return false;
		if (membershipFault_) { advance(generation_); membershipFault_ = false; }
		return true;
	}

	bool retireLocked(Node& node) {
		if (!ownsAttachedLocked(node)) return false;
		if (node.state_ == Node::State::Live) {
			unlinkLiveLocked(node);
			advance(generation_);
			advance(node.membershipEpoch_);
		}
		node.target_ = nullptr;
		node.song_ = nullptr;
		node.next_ = node.previous_ = nullptr;
		node.state_ = Node::State::Retired;
		if (node.pins_ == 0) enqueueReadyLocked(node);
		--attachedCount_;
		if (!attachedCount_) (void)resetPopulationFaultIfEmptyLocked();
		return true;
	}

	// A detached, never-published node has no target or live-list membership.
	// Queue it for the same control-side reclamation and bounded retry path
	// without changing the live-population generation.
	bool retireUnpublishedLocked(Node& node) {
		if (node.state_ != Node::State::New || node.registry_ || node.target_ || node.pins_) return false;
		node.registry_ = this;
		node.state_ = Node::State::Retired;
		enqueueReadyLocked(node);
		return true;
	}

	bool pinLocked(Node& node) {
		if (!ownsAttachedLocked(node) || node.pins_ == UINT32_MAX) return false;
		++node.pins_;
		return true;
	}

	bool unpinLocked(Node& node) {
		if (node.registry_ != this || node.pins_ == 0
		    || (node.state_ != Node::State::Live && node.state_ != Node::State::Offline
		        && node.state_ != Node::State::Retired)) return false;
		--node.pins_;
		if (node.state_ == Node::State::Retired && node.pins_ == 0) enqueueReadyLocked(node);
		return true;
	}

	// Hold the current node's pin until after nextPinnedLocked returns.
	Walk firstPinnedLocked(Generation snapshot) {
		if (!currentLocked(snapshot)) return {nullptr, WalkStatus::Changed};
		return pinNextLocked(live_);
	}
	Walk nextPinnedLocked(Node& current, Generation snapshot) {
		if (!currentLocked(snapshot) || current.registry_ != this || current.state_ != Node::State::Live
		    || current.pins_ == 0) return {nullptr, WalkStatus::Changed};
		return pinNextLocked(current.next_);
	}

	Node* claimReclaimLocked() {
		Node* result = ready_;
		if (!result) return nullptr;
		ready_ = result->next_;
		if (!ready_) readyTail_ = nullptr;
		--readyCount_;
		result->next_ = nullptr;
		result->state_ = Node::State::Claimed;
		return result;
	}
	// If reclamation cannot yet free a claimed owner (for example a plan
	// lease is still held), return it to the tail. A reclaimer can snapshot
	// readyCountLocked() and make at most that many attempts per pass, so an
	// unreclaimable owner cannot starve later owners or cause an endless loop.
	bool requeueClaimedLocked(Node& node) {
		if (node.registry_ != this || node.state_ != Node::State::Claimed || node.pins_) return false;
		enqueueReadyLocked(node);
		return true;
	}
	size_t readyCountLocked() const { return readyCount_; }

private:
	static void advance(uint32_t& value) { if (value != kExhausted) ++value; }
	void unlinkLiveLocked(Node& node) {
		if (node.previous_) node.previous_->next_ = node.next_;
		else live_ = node.next_;
		if (node.next_) node.next_->previous_ = node.previous_;
		node.next_ = node.previous_ = nullptr;
	}
	Walk pinNextLocked(Node* node) {
		if (!node) return {nullptr, WalkStatus::End};
		if (!pinLocked(*node)) return {nullptr, WalkStatus::PinOverflow};
		return {node, WalkStatus::Item};
	}
	void enqueueReadyLocked(Node& node) {
		node.state_ = Node::State::Ready;
		node.next_ = nullptr;
		if (readyTail_) readyTail_->next_ = &node;
		else ready_ = &node;
		readyTail_ = &node;
		++readyCount_;
	}
	Node* live_{};
	Node* ready_{};
	Node* readyTail_{};
	size_t readyCount_{};
	size_t attachedCount_{};
	Generation generation_{};
	bool membershipFault_{};
};
} // namespace deluge::fx_routing
