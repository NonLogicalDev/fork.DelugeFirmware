// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "compile.h"
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace deluge::fx_routing {

static_assert(std::atomic<uint8_t>::is_always_lock_free, "render-side plan pins must not take a lock");

// Control-side edits are serialized by the UI/song loader. The render side pins one
// published slot for the duration of a render; it never reads the editable patch.
class RoutingState {
	static constexpr uint8_t kNone = 255;
	static constexpr uint8_t kWriting = 128;
	struct Slot {
		Plan plan{};
		mutable std::atomic<uint8_t> users{0};
	};

public:
	enum class Domain : uint8_t { Audio, Sound };
	// Allocated by the owner before publication; leases pin individual slots.
	struct Storage {
		Slot slots[2]{};
	};
	RoutingState() = default;
	explicit RoutingState(Domain domain) : domain_(domain), patch_(defaultPatch(domain)) {}
	explicit RoutingState(Storage& storage, Domain domain = Domain::Audio)
	    : domain_(domain), patch_(defaultPatch(domain)), storage_(&storage) {}

	class Prepared {
	public:
		Prepared() = default;
		Prepared(const Prepared&) = delete;
		Prepared& operator=(const Prepared&) = delete;
		~Prepared() { cancel(); }
		void cancel() {
			if (owner_ && slot_ != kNone) storage_->slots[slot_].users.store(0, std::memory_order_release);
			replacement_ = nullptr;
			owner_ = nullptr;
			storage_ = nullptr;
			slot_ = kNone;
		}
		void commit() {
			if (!owner_) return;
			owner_->patch_ = patch_;
			owner_->hasCustomPatch_ = slot_ != kNone;
			if (slot_ != kNone) {
				owner_->storage_ = storage_;
				if (replacement_) storage_->slots[slot_].plan = *replacement_;
				replacement_ = nullptr;
				storage_->slots[slot_].users.store(0, std::memory_order_release);
			}
			owner_->active_.store(slot_, std::memory_order_release);
			owner_ = nullptr;
			storage_ = nullptr;
			slot_ = kNone;
		}
	private:
		friend class RoutingState;
		const Plan* replacement_{};
		RoutingState* owner_{};
		Storage* storage_{};
		Patch patch_{};
		uint8_t slot_{kNone};
	};

	class Lease {
	public:
		Lease() = default;
		Lease(const Lease&) = delete;
		Lease& operator=(const Lease&) = delete;
		Lease(Lease&& other) noexcept : slot_(other.slot_) { other.slot_ = nullptr; }
		Lease& operator=(Lease&& other) noexcept {
			if (this != &other) {
				release();
				slot_ = other.slot_;
				other.slot_ = nullptr;
			}
			return *this;
		}
		~Lease() { release(); }
		const Plan* get() const { return slot_ ? &slot_->plan : nullptr; }

	private:
		friend class RoutingState;
		explicit Lease(const Slot* slot) : slot_(slot) {}
		void release() {
			if (slot_) slot_->users.fetch_sub(1, std::memory_order_release);
			slot_ = nullptr;
		}
		const Slot* slot_{};
	};

	// Internal graph used only when the fixed path needs its EQ/Delay fallback.
	static Patch fixedRenderPatch() {
		Patch patch{};
		patch.moduleCount = 4;
		patch.modules = {{{kInputId, ModuleType::Input, 0, 0, 0},
		                  {kEqualizerId, ModuleType::Equalizer, 0, 1, 2},
		                  {kDelayId, ModuleType::Delay, 0, 1, 4},
		                  {kOutputId, ModuleType::Output, 0, 14, 0}}};
		patch.cableCount = 6;
		patch.cables[0] = {{kInputId, Port::LeftOutput}, {kEqualizerId, Port::LeftInput}, 0, false};
		patch.cables[1] = {{kInputId, Port::RightOutput}, {kEqualizerId, Port::RightInput}, 0, false};
		patch.cables[2] = {{kEqualizerId, Port::LeftOutput}, {kDelayId, Port::LeftInput}, 0, false};
		patch.cables[3] = {{kEqualizerId, Port::RightOutput}, {kDelayId, Port::RightInput}, 0, false};
		patch.cables[4] = {{kDelayId, Port::DelayMixLeft}, {kOutputId, Port::LeftInput}, 0, false};
		patch.cables[5] = {{kDelayId, Port::DelayMixRight}, {kOutputId, Port::RightInput}, 0, false};
		return patch;
	}

	static Patch blankPatch() {
		Patch patch{};
		patch.moduleCount = 2;
		patch.modules[0] = {kInputId, ModuleType::Input, 0, 0, 0};
		patch.modules[1] = {kOutputId, ModuleType::Output, 0, 14, 0};
		return patch;
	}

	static Patch defaultPatch(Domain domain = Domain::Audio) {
		Patch patch{};
		patch.moduleCount = 14;
		patch.modules = {{{kInputId, ModuleType::Input, 0, 0, 0},
		                  {kSaturationId, ModuleType::Saturation, 0, 1, 1},
		                  {kFiltersId, ModuleType::Filters, 0, 1, 2},
		                  {kBitReductionId, ModuleType::BitReduction, 0, 1, 3},
		                  {kModFxId, ModuleType::ModFX, 0, 1, 4},
		                  {kEqualizerId, ModuleType::Equalizer, 0, 1, 5},
		                  {kDelayId, ModuleType::Delay, 0, 1, 6},
		                  {kStutterId, ModuleType::Stutter, 0, 1, 7},
		                  {kOutputId, ModuleType::Output, 0, 14, 0},
		                  {kReverbSendId, ModuleType::ReverbSend, 1, 1, 1},
		                  {kReverbBusId, ModuleType::ReverbBus, 1, 14, 0},
		                  {kLevelPanId, ModuleType::LevelPan, 1, 1, 2},
		                  {kCompressorId, ModuleType::Compressor, 1, 1, 3},
		                  {kRecorderId, ModuleType::Recorder, 1, 1, 4}}};
		constexpr uint16_t chain[] = {kInputId, kSaturationId, kFiltersId, kBitReductionId,
		                              kModFxId, kEqualizerId, kDelayId, kStutterId, kLevelPanId,
		                              kCompressorId, kOutputId};
		for (unsigned i = 0; i + 1 < std::size(chain); ++i) {
			for (int channel = 0; channel < 2; ++channel) {
				const Port source = chain[i] == kDelayId ? (channel ? Port::DelayMixRight : Port::DelayMixLeft)
				                    : (channel ? Port::RightOutput : Port::LeftOutput);
				patch.cables[patch.cableCount++] = {{chain[i], source},
				                                    {chain[i + 1], channel ? Port::RightInput : Port::LeftInput}, 0, false};
			}
		}
		patch.cables[patch.cableCount++] = {{kStutterId, Port::LeftOutput}, {kReverbSendId, Port::LeftInput}, 0, false};
		patch.cables[patch.cableCount++] = {{kStutterId, Port::RightOutput}, {kReverbSendId, Port::RightInput}, 0, false};
		patch.cables[patch.cableCount++] = {{kReverbSendId, Port::MonoOutput}, {kReverbBusId, Port::MonoInput}, 0, false};
		patch.cables[patch.cableCount++] = {{kModFxId, Port::GrainReverb}, {kReverbBusId, Port::MonoInput}, 0, false};
		const uint16_t recordingSource = domain == Domain::Sound ? kCompressorId : kStutterId;
		patch.cables[patch.cableCount++] = {{recordingSource, Port::LeftOutput}, {kRecorderId, Port::LeftInput}, 0, false};
		patch.cables[patch.cableCount++] = {{recordingSource, Port::RightOutput}, {kRecorderId, Port::RightInput}, 0, false};
		if (domain == Domain::Sound) {
			// Saturation and filters are per-voice for Sound, before this graph's input.
			uint8_t count = 0;
			for (uint8_t i = 0; i < patch.moduleCount; ++i)
				if (patch.modules[i].id != kSaturationId && patch.modules[i].id != kFiltersId)
					patch.modules[count++] = patch.modules[i];
			patch.moduleCount = count;
			count = 0;
			for (uint8_t i = 0; i < patch.cableCount; ++i) {
				const auto& cable = patch.cables[i];
				if (cable.from.module != kSaturationId && cable.to.module != kSaturationId
				    && cable.from.module != kFiltersId && cable.to.module != kFiltersId)
					patch.cables[count++] = cable;
			}
			patch.cableCount = count;
			patch.cables[patch.cableCount++] = {{kInputId, Port::LeftOutput}, {kBitReductionId, Port::LeftInput}, 0, false};
			patch.cables[patch.cableCount++] = {{kInputId, Port::RightOutput}, {kBitReductionId, Port::RightInput}, 0, false};
		}
		return patch;
	}

	const Patch& patch() const { return patch_; }
	Domain domain() const { return domain_; }
	static bool supportsModule(Domain domain, ModuleType type) {
		return domain != Domain::Sound || (type != ModuleType::Saturation && type != ModuleType::Filters);
	}
	static bool supportsPatch(Domain domain, const Patch& patch) {
		if (patch.moduleCount > kMaxModules) return false;
		for (uint8_t i = 0; i < patch.moduleCount; ++i)
			if (!supportsModule(domain, patch.modules[i].type)) return false;
		return true;
	}
	bool hasCustomPatch() const { return hasCustomPatch_; }
	bool hasPublishedPlan() const { return active_.load(std::memory_order_acquire) != kNone; }
	bool hasStorage() const { return storage_ != nullptr; }
	// The owner must stop rendering and release all leases before taking storage.
	Storage* takeStorage() {
		if (!storage_) return nullptr;
		for (const auto& slot : storage_->slots)
			if (slot.users.load(std::memory_order_acquire)) return nullptr;
		active_.store(kNone, std::memory_order_release);
		auto* result = storage_;
		storage_ = nullptr;
		return result;
	}
	static bool isCanonical(const Patch& patch, Domain domain = Domain::Audio) {
		const Patch original = defaultPatch(domain);
		if (patch.moduleCount != original.moduleCount || patch.cableCount != original.cableCount) return false;
		for (std::size_t i = 0; i < original.moduleCount; ++i) {
			const auto& expected = original.modules[i];
			bool found = false;
			for (std::size_t i = 0; i < patch.moduleCount; ++i) {
				const auto& actual = patch.modules[i];
				found |= actual.id == expected.id && actual.type == expected.type && actual.page == expected.page
				         && actual.column == expected.column && actual.row == expected.row && actual.color == expected.color;
			}
			if (!found) return false;
		}
		for (std::size_t i = 0; i < original.cableCount; ++i) {
			const auto& expected = original.cables[i];
			bool found = false;
			for (std::size_t j = 0; j < patch.cableCount; ++j) {
				const auto& actual = patch.cables[j];
				found |= actual.from == expected.from && actual.to == expected.to
				         && actual.gainMilliDb == 0 && !actual.muted;
			}
			if (!found) return false;
		}
		return true;
	}

	Error preparePatch(const Patch& patch, Prepared& prepared, Storage* spare = nullptr) {
		prepared.cancel();
		Plan candidate{};
		if (auto error = compileInto(patch, candidate); error != Error::None) return error;
		return prepareValidated(patch, candidate, prepared, spare);
	}

	// Candidate must be the result of compile(patch), prepared off the audio path.
	Error prepareValidated(const Patch& patch, const Plan& candidate, Prepared& prepared, Storage* spare = nullptr,
	                       bool immediateLockedCommit = false) {
		prepared.cancel();
		if (patch.moduleCount > kMaxModules) return Error::Capacity;
		// Sound owns saturation and filters per voice, not in its post-mix graph.
		if (!supportsPatch(domain_, patch)) return Error::InvalidModule;
		if (isCanonical(patch, domain_)) {
			prepared.owner_ = this;
			prepared.patch_ = defaultPatch(domain_);
			return Error::None;
		}
		auto* storage = storage_ ? storage_ : spare;
		if (!storage) return Error::NoMemory;
		const uint8_t active = active_.load(std::memory_order_acquire);
		for (uint8_t index = 0; index < 2; ++index) {
			if (index == active) continue;
			uint8_t expected = 0;
			if (!storage->slots[index].users.compare_exchange_strong(expected, kWriting, std::memory_order_acquire)) continue;
			storage->slots[index].plan = candidate;
			prepared.owner_ = this;
			prepared.storage_ = storage;
			prepared.slot_ = index;
			prepared.patch_ = patch;
			return Error::None;
		}
		// An idle renderer can pin the previous slot indefinitely. Under publication exclusion only,
		// reserve the unheard plan instead. Keep it intact until commit, so cancellation is lossless.
		// The edit owns candidate through commit and the writer bit excludes new readers.
		if (immediateLockedCommit && active != kNone) {
			uint8_t expected = 0;
			if (storage->slots[active].users.compare_exchange_strong(expected, kWriting, std::memory_order_acquire)) {
				prepared.owner_ = this;
				prepared.storage_ = storage;
				prepared.slot_ = active;
				prepared.patch_ = patch;
				prepared.replacement_ = &candidate;
				return Error::None;
			}
		}
		return Error::Busy;
	}

	Error setPatch(const Patch& patch, Storage* spare = nullptr) {
		Prepared prepared;
		if (auto error = preparePatch(patch, prepared, spare); error != Error::None) return error;
		prepared.commit();
		return Error::None;
	}

	void reset() {
		active_.store(kNone, std::memory_order_release);
		patch_ = defaultPatch(domain_);
		hasCustomPatch_ = false;
	}

	Lease acquirePlan() const {
		// Never wait in the render callback. A conflicting edit leaves the caller
		// free to retain its previous safe render state.
		const uint8_t index = active_.load(std::memory_order_acquire);
		if (index == kNone) return {};
		auto& slot = storage_->slots[index];
		uint8_t users = slot.users.load(std::memory_order_relaxed);
		if (users < kWriting - 1 && slot.users.compare_exchange_strong(users, users + 1, std::memory_order_acquire)) {
			if (active_.load(std::memory_order_acquire) == index) return Lease(&slot);
			slot.users.fetch_sub(1, std::memory_order_release);
		}
		return {};
	}

private:
	Domain domain_{Domain::Audio};
	Patch patch_{defaultPatch(domain_)};
	bool hasCustomPatch_{};
	Storage* storage_{};
	std::atomic<uint8_t> active_{kNone};
};

} // namespace deluge::fx_routing
