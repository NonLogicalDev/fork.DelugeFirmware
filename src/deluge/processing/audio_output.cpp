/*
 * Copyright © 2019-2023 Synthstrom Audible Limited
 *
 * This file is part of The Synthstrom Audible Deluge Firmware.
 *
 * The Synthstrom Audible Deluge Firmware is free software: you can redistribute it and/or modify it under the
 * terms of the GNU General Public License as published by the Free Software Foundation,
 * either version 3 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
 * without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program.
 * If not, see <https://www.gnu.org/licenses/>.
 */

#include "processing/audio_output.h"
#include "definitions.h"
#include "definitions_cxx.hpp"
#include "dsp/stereo_sample.h"
#include "gui/views/view.h"
#include "memory/general_memory_allocator.h"
#include "model/clip/audio_clip.h"
#include "model/fx_routing/render_context.h"
#include "model/model_stack.h"
#include "model/settings/runtime_feature_settings.h"
#include "model/song/song.h"
#include "modulation/params/param_manager.h"
#include "modulation/params/param_set.h"
#include "playback/mode/arrangement.h"
#include "playback/mode/playback_mode.h"
#include "playback/playback_handler.h"
#include "processing/engines/audio_engine.h"
#include "storage/audio/audio_file.h"
#include "storage/fx_routing_codec.h"
#include "storage/storage_manager.h"
#include "util/lookuptables/lookuptables.h"
#include "OSLikeStuff/timers_interrupts/timers_interrupts.h"
#include <algorithm>
#include <new>
#include <ranges>

extern "C" {
#include "drivers/ssi/ssi.h"
}

namespace params = deluge::modulation::params;
static uint64_t nextAudioOutputIdentity = 1;
static deluge::fx_routing::RoutingRetirementList retiredRouting;
static deluge::fx_routing::AudioRoutingRegistry audioRoutingOwners;

deluge::fx_routing::AudioRoutingRegistry& AudioOutput::routingOwnerRegistry() { return audioRoutingOwners; }

bool AudioOutput::attachRoutingOwnerLocked(deluge::fx_routing::AudioRoutingOwner* owner, Song* song) {
	// Only move from the legacy default state here. A previously published
	// custom graph needs its own explicit migration of leases and handoffs.
	if (!owner || routingOwner_ || routingMembershipInvalid_
	    || (song ? routingSong_ != song || routingMembershipEpoch_ == UINT32_MAX : routingSong_ != nullptr)
	    || fxRouting.hasCustomPatch() || fxDelayHandoff_.pending()
	    || fxTransition_.stage() != deluge::fx_routing::Transition::Stage::Stable
	    || (fxTransition_.current() && !fxTransition_.current()->defaultRoute)
	    || (fxRendered_ && owner->state().hasCustomPatch())) return false;
	const bool attached = song ? owner->attachInSongLocked(audioRoutingOwners, this, song)
	                           : owner->attachOfflineLocked(audioRoutingOwners, this);
	if (!attached) return false;
	owner->rendered() = fxRendered_;
	routingOwner_ = owner;
	return true;
}

bool AudioOutput::routingOwnerJoinSongLocked(Song* song) {
	if (!song || routingMembershipInvalid_ || routingSong_) return false;
	if (routingOwner_ && !audioRoutingOwners.joinSongLocked(*routingOwner_, song, this)) return false;
	routingSong_ = song;
	if (routingMembershipEpoch_ != UINT32_MAX) ++routingMembershipEpoch_;
	return true;
}

bool AudioOutput::routingOwnerLeaveSongLocked(Song* song) {
	if (!song || routingMembershipInvalid_ || routingSong_ != song) return false;
	if (routingOwner_ && !audioRoutingOwners.leaveSongLocked(*routingOwner_, song)) return false;
	routingSong_ = nullptr;
	if (routingMembershipEpoch_ != UINT32_MAX) ++routingMembershipEpoch_;
	return true;
}

void AudioOutput::routingOwnerInvalidateMembershipLocked() {
	routingSong_ = nullptr;
	routingMembershipInvalid_ = true;
	routingMembershipEpoch_ = UINT32_MAX;
	if (routingOwner_) audioRoutingOwners.invalidateMembershipLocked(*routingOwner_);
}

namespace {
bool selectedAudioTargetLocked(Song* song, Clip* clip, AudioOutput* output, uint64_t identity) {
	// The current Clip and its Output are direct references, so validation is
	// bounded and never follows a saved Output pointer before checking it.
	return song && currentSong == song && clip && song->getCurrentClip() == clip
	       && clip->output == output && output && output->type == OutputType::AUDIO
	       && output->fxIdentity_ == identity
	       && output->routingMembershipCurrentLocked(output->routingMembershipSnapshotLocked(), song);
}
}

deluge::fx_routing::AudioRoutingOwner* AudioOutput::pinSelectedRoutingOwnerLocked(
    Song* song, Clip* clip, AudioOutput* output, uint64_t identity) {
	if (!selectedAudioTargetLocked(song, clip, output, identity)) return nullptr;
	auto* owner = output->routingOwner_;
	return owner && owner->targetInSongLocked(song) == output && audioRoutingOwners.pinLocked(*owner) ? owner : nullptr;
}

bool AudioOutput::attachSelectedRoutingOwnerLocked(Song* song, Clip* clip, AudioOutput* output,
	                                                   uint64_t identity, uint32_t membership,
	                                                   deluge::fx_routing::AudioRoutingOwner* owner) {
	return selectedAudioTargetLocked(song, clip, output, identity)
	       && output->routingMembershipCurrentLocked(membership, song) && output->attachRoutingOwnerLocked(owner, song);
}

deluge::fx_routing::Error AudioOutput::prepareUnpublishedRoutingOwner(
    const deluge::fx_routing::Patch& patch, bool enabled, deluge::fx_routing::AudioRoutingOwner*& result) {
	using namespace deluge::fx_routing;
	result = nullptr;
	AudioRoutingOwner::Allocator allocator{
	    [](size_t size) { return GeneralMemoryAllocator::get().allocExternal(size); },
	    [](void* memory) { delugeDealloc(memory); }};
	constexpr size_t scratchBytes = 7 * SSI_TX_BUFFER_NUM_SAMPLES * sizeof(StereoSample);
	auto* initial = AudioRoutingOwner::InitialPreparation::create(allocator);
	if (!initial) return deluge::fx_routing::Error::NoMemory;
	// The caller provides a detached patch, so allocation above cannot
	// invalidate the source. No target pointer is retained by the candidate.
	initial->snapshotLocked(patch);
	auto* candidate = AudioRoutingOwner::create(allocator, scratchBytes);
	if (!candidate) { initial->discard(); return deluge::fx_routing::Error::NoMemory; }
	auto error = candidate->prepareInitial(*initial, enabled);
	initial->discard();
	if (error != deluge::fx_routing::Error::None) { candidate->discardUnattached(); return error; }
	result = candidate;
	return deluge::fx_routing::Error::None;
}

deluge::fx_routing::Error AudioOutput::applyPinnedRoutingPatch(
    Song* expectedSong, deluge::fx_routing::AudioRoutingOwner& owner, const deluge::fx_routing::Patch& patch) {
	using namespace deluge::fx_routing;
	AudioRoutingOwner::Allocator allocator{
	    [](size_t size) { return GeneralMemoryAllocator::get().allocExternal(size); },
	    [](void* memory) { delugeDealloc(memory); }};
	// The caller's pin is already held before allocation. A preparation adds
	// its own pin only after the live target is validated under exclusion.
	auto* edit = AudioRoutingOwner::PreparedEdit::create(allocator);
	if (!edit) return deluge::fx_routing::Error::NoMemory;
	ENTER_CRITICAL_SECTION();
	auto* output = static_cast<AudioOutput*>(owner.targetInSongLocked(expectedSong));
	const bool alive = expectedSong && currentSong == expectedSong && !AudioEngine::audioRoutineLocked
	                   && output && output->routingOwner_ == &owner;
	const bool enabled = runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting);
	const uint32_t rate = alive ? output->routingDelayRateSnapshot() : 0;
	const bool captured = alive && edit->snapshotLocked(audioRoutingOwners, owner, expectedSong, patch, enabled, rate);
	EXIT_CRITICAL_SECTION();
	auto error = captured ? edit->prepare() : deluge::fx_routing::Error::Busy;
	if (error == deluge::fx_routing::Error::None) {
		ENTER_CRITICAL_SECTION();
		output = static_cast<AudioOutput*>(owner.targetInSongLocked(expectedSong));
		const bool valid = currentSong == expectedSong && !AudioEngine::audioRoutineLocked
		                   && output && output->routingOwner_ == &owner;
		const bool enabledNow = runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting);
		const uint32_t rateNow = valid ? output->routingDelayRateSnapshot() : 0;
		error = valid ? edit->commitLocked(expectedSong, enabledNow, rateNow) : deluge::fx_routing::Error::Busy;
		EXIT_CRITICAL_SECTION();
	}
	edit->discard();
	return error;
}

deluge::fx_routing::Error AudioOutput::copyPinnedRoutingPatch(
    Song* expectedSong, deluge::fx_routing::AudioRoutingOwner& source,
    deluge::fx_routing::AudioRoutingOwner& destination) {
	using namespace deluge::fx_routing;
	if (&source == &destination) {
		ENTER_CRITICAL_SECTION();
		auto* output = static_cast<AudioOutput*>(source.targetInSongLocked(expectedSong));
		const bool valid = expectedSong && currentSong == expectedSong && !AudioEngine::audioRoutineLocked
		                   && audioRoutingOwners.ownsLiveLocked(source) && output && output->routingOwner_ == &source;
		EXIT_CRITICAL_SECTION();
		return valid ? deluge::fx_routing::Error::None : deluge::fx_routing::Error::Busy;
	}
	struct CopySnapshot { Patch patch{}; uint32_t sourceGeneration{}, sourceMembership{}; };
	AudioRoutingOwner::Allocator allocator{
	    [](size_t size) { return GeneralMemoryAllocator::get().allocExternal(size); },
	    [](void* memory) { delugeDealloc(memory); }};
	void* memory = allocator.allocate(sizeof(CopySnapshot));
	if (!memory) return deluge::fx_routing::Error::NoMemory;
	auto* snapshot = new (memory) CopySnapshot;
	auto* edit = AudioRoutingOwner::PreparedEdit::create(allocator);
	if (!edit) { snapshot->~CopySnapshot(); allocator.release(snapshot); return deluge::fx_routing::Error::NoMemory; }
	ENTER_CRITICAL_SECTION();
	auto* sourceOutput = static_cast<AudioOutput*>(source.targetInSongLocked(expectedSong));
	auto* targetOutput = static_cast<AudioOutput*>(destination.targetInSongLocked(expectedSong));
	const bool valid = expectedSong && currentSong == expectedSong && !AudioEngine::audioRoutineLocked
	                   && audioRoutingOwners.ownsLiveLocked(source) && sourceOutput && sourceOutput->routingOwner_ == &source
	                   && audioRoutingOwners.ownsLiveLocked(destination) && targetOutput
	                   && targetOutput->routingOwner_ == &destination;
	const bool enabled = runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting);
	uint32_t rate = 0;
	bool captured = false;
	if (valid) {
		snapshot->patch = source.state().patch();
		snapshot->sourceGeneration = source.generation();
		snapshot->sourceMembership = source.membershipSnapshotLocked();
		rate = targetOutput->routingDelayRateSnapshot();
		captured = source.membershipCurrentLocked(snapshot->sourceMembership, expectedSong)
		           && edit->snapshotLocked(audioRoutingOwners, destination, expectedSong, snapshot->patch, enabled, rate);
	}
	EXIT_CRITICAL_SECTION();
	auto error = captured ? edit->prepare() : deluge::fx_routing::Error::Busy;
	if (error == deluge::fx_routing::Error::None) {
		ENTER_CRITICAL_SECTION();
		sourceOutput = static_cast<AudioOutput*>(source.targetInSongLocked(expectedSong));
		targetOutput = static_cast<AudioOutput*>(destination.targetInSongLocked(expectedSong));
		const bool stillValid = currentSong == expectedSong && !AudioEngine::audioRoutineLocked
		                        && audioRoutingOwners.ownsLiveLocked(source) && sourceOutput
		                        && sourceOutput->routingOwner_ == &source && source.generation() == snapshot->sourceGeneration
		                        && source.membershipCurrentLocked(snapshot->sourceMembership, expectedSong)
		                        && audioRoutingOwners.ownsLiveLocked(destination) && targetOutput
		                        && targetOutput->routingOwner_ == &destination;
		const bool enabledNow = runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting);
		const uint32_t rateNow = stillValid ? targetOutput->routingDelayRateSnapshot() : 0;
		error = stillValid ? edit->commitLocked(expectedSong, enabledNow, rateNow) : deluge::fx_routing::Error::Busy;
		EXIT_CRITICAL_SECTION();
	}
	edit->discard();
	snapshot->~CopySnapshot();
	allocator.release(snapshot);
	return error;
}

bool AudioOutput::graphPlaybackEnabled() const {
	return deluge::fx_routing::graphEnabled(fxRoutingMode(), runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting));
}

void AudioOutput::servicePinnedRoutingOwner(deluge::fx_routing::AudioRoutingOwner& owner) {
	using namespace deluge::fx_routing;
	if (AudioEngine::audioRoutineLocked) return;
	owner.servicePinned();
	ENTER_CRITICAL_SECTION();
	Song* song = currentSong;
	const uint32_t membership = owner.membershipSnapshotLocked();
	const bool live = audioRoutingOwners.ownsLiveLocked(owner) && owner.membershipCurrentLocked(membership, song);
	auto graphActive = [&owner, song] {
		auto* output = static_cast<AudioOutput*>(owner.targetInSongLocked(song));
		return output && output->graphPlaybackEnabled();
	};
	const bool enabled = graphActive();
	const uint32_t generation = owner.generation();
	const bool current = live && owner.hasMatchingOverdubOwnerLocked(song, generation, enabled);
	// Stale candidates enter the same deferred queue as retired owners; a plan
	// lease can delay destruction without leaking them or blocking audio.
	const bool cleared = !live || current || owner.deferOverdubOwnerLocked(audioRoutingOwners);
	const bool needsReserve = live && !current && cleared && owner.state().hasCustomPatch();
	EXIT_CRITICAL_SECTION();
	if (!needsReserve) return;

	AudioRoutingOwner::Allocator allocator{
	    [](size_t size) { return GeneralMemoryAllocator::get().allocExternal(size); },
	    [](void* memory) { delugeDealloc(memory); }};
	auto* initial = AudioRoutingOwner::InitialPreparation::create(allocator);
	if (!initial) return;
	ENTER_CRITICAL_SECTION();
	const bool valid = currentSong == song && audioRoutingOwners.ownsLiveLocked(owner)
	                   && owner.membershipCurrentLocked(membership, song)
	                   && owner.generation() == generation
	                   && graphActive() == enabled;
	const bool captured = valid && initial->snapshotLocked(owner.state().patch());
	EXIT_CRITICAL_SECTION();
	if (!captured) { initial->discard(); return; }
	auto* candidate = AudioRoutingOwner::create(allocator, 7 * SSI_TX_BUFFER_NUM_SAMPLES * sizeof(StereoSample));
	if (!candidate) { initial->discard(); return; }
	const auto error = candidate->prepareInitial(*initial, enabled);
	initial->discard();
	bool installed = false;
	if (error == deluge::fx_routing::Error::None) {
		ENTER_CRITICAL_SECTION();
		if (currentSong == song && audioRoutingOwners.ownsLiveLocked(owner)
		    && owner.membershipCurrentLocked(membership, song)
		    && graphActive() == enabled)
			installed = owner.installOverdubOwnerLocked(candidate, song, generation, enabled);
		EXIT_CRITICAL_SECTION();
	}
	if (!installed && !candidate->discardUnattached()) {
		ENTER_CRITICAL_SECTION();
		if (!candidate->retireUnpublishedLocked(audioRoutingOwners)) FREEZE_WITH_ERROR("FXOS");
		EXIT_CRITICAL_SECTION();
	}
}

static void freeOverdubReservation(deluge::fx_routing::OverdubReservation* reservation) {
	if (!reservation) return;
	if (reservation->scratch) delugeDealloc(reservation->scratch);
	if (reservation->storage) { reservation->storage->~Storage(); delugeDealloc(reservation->storage); }
	if (reservation->retirement) {
		reservation->retirement->~RoutingRetirement();
		delugeDealloc(reservation->retirement);
	}
	reservation->~OverdubReservation();
	delugeDealloc(reservation);
}
EnumStringMap<AudioOutputMode, kNumAudioOutputModes> aoModeStringMap({{
    {AudioOutputMode::player, "Player"},
    {AudioOutputMode::sampler, "Sampler"},
    {AudioOutputMode::looper, "Looper/FX"},
}});
AudioOutputMode stringToAOMode(char const* string) {
	return aoModeStringMap(string);
}
char const* aoModeToString(AudioOutputMode mode) {
	return aoModeStringMap(mode);
}
AudioOutput::AudioOutput() : Output(OutputType::AUDIO) {
	// The scheduler can re-enter only at explicit yield points. This short
	// section has none, and IRQs cannot interleave another construction.
	ENTER_CRITICAL_SECTION();
	// Never reuse an identity, even if this counter is exhausted.
	if (nextAudioOutputIdentity == UINT64_MAX) FREEZE_WITH_ERROR("FXID");
	fxIdentity_ = nextAudioOutputIdentity++;
	EXIT_CRITICAL_SECTION();
	(void)deluge::fx_routing::canonicalPlan();
	fxGainRamps_.resetToDefault();
	modKnobMode = 0;
	inputChannel = AudioInputChannel::LEFT;
	mode = AudioOutputMode::player;
}

AudioOutput::~AudioOutput() {
	// Invalidate target lookup before base cleanup can yield. The owner keeps
	// its own routing resources and transferred Delay buffers until its pins end.
	ENTER_CRITICAL_SECTION();
	if (routingOwner_) {
		auto* owner = routingOwner_;
		routingOwner_ = nullptr;
		if (!owner->retireLocked(audioRoutingOwners, delay)) FREEZE_WITH_ERROR("FXOW");
	}
	EXIT_CRITICAL_SECTION();
	releaseMonitoringClaim();
	fxTransition_.clear();
	const bool hadStorage = fxRouting.hasStorage();
	auto* storage = fxRouting.takeStorage();
	if (hadStorage && !storage) FREEZE_WITH_ERROR("FXPN");
	if (AudioEngine::audioRoutineLocked && storage && !fxRetirement_) FREEZE_WITH_ERROR("FXRT");
	if (AudioEngine::audioRoutineLocked && fxRetirement_) {
		auto* node = fxRetirement_;
		if (!node->capture(delay, fxDelayHandoff_, fxRoutingScratch_, storage, fxOverdubReserve_.release(), fxConsumedReserve_))
			FREEZE_WITH_ERROR("FXRT");
		ENTER_CRITICAL_SECTION();
		retiredRouting.push(node);
		EXIT_CRITICAL_SECTION();
		fxRoutingScratch_ = nullptr;
		fxConsumedReserve_ = nullptr;
		fxRetirement_ = nullptr;
	}
	else {
		if (fxRoutingScratch_) delugeDealloc(fxRoutingScratch_);
		if (storage) { storage->~Storage(); delugeDealloc(storage); }
		freeOverdubReservation(fxOverdubReserve_.release());
		freeOverdubReservation(fxConsumedReserve_);
		if (fxRetirement_) { fxRetirement_->~RoutingRetirement(); delugeDealloc(fxRetirement_); }
	}
}

void AudioOutput::reclaimRetiredRoutingResources() {
	if (AudioEngine::audioRoutineLocked) return;
	ENTER_CRITICAL_SECTION();
	auto* node = retiredRouting.takeAll();
	const size_t ownerAttempts = audioRoutingOwners.readyCountLocked();
	EXIT_CRITICAL_SECTION();
	while (node) {
		auto* next = node->next;
		if (node->scratch) delugeDealloc(node->scratch);
		if (node->storage) { node->storage->~Storage(); delugeDealloc(node->storage); }
		freeOverdubReservation(node->standby);
		freeOverdubReservation(node->consumed);
		node->~RoutingRetirement();
		delugeDealloc(node);
		node = next;
	}
	// Claim only the owners ready at the beginning of this pass. A plan lease
	// may delay destruction; requeue it without starving subsequent owners.
	for (size_t i = 0; i < ownerAttempts; ++i) {
		ENTER_CRITICAL_SECTION();
		auto* lifetime = audioRoutingOwners.claimReclaimLocked();
		EXIT_CRITICAL_SECTION();
		if (!lifetime) break;
		auto* owner = static_cast<deluge::fx_routing::AudioRoutingOwner*>(lifetime);
		if (!owner->destroyClaimed()) {
			ENTER_CRITICAL_SECTION();
			if (!audioRoutingOwners.requeueClaimedLocked(*owner)) FREEZE_WITH_ERROR("FXRQ");
			EXIT_CRITICAL_SECTION();
		}
	}
}

void AudioOutput::serviceRoutingResources() {
	using namespace deluge::fx_routing;
	fxDelayHandoff_.reclaim();
	if (fxConsumedReserve_) {
		freeOverdubReservation(fxConsumedReserve_);
		fxConsumedReserve_ = nullptr;
	}
	const bool enabled = runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting);
	auto* existing = fxOverdubReserve_.get();
	if (existing && (!fxRouting.hasCustomPatch() || existing->generation != fxRoutingGeneration_
	                 || existing->enabled != enabled)) {
		fxOverdubReserve_.release();
		freeOverdubReservation(existing);
	}
	if (!fxRouting.hasCustomPatch() || !fxRetirement_ || fxOverdubReserve_.get()) return;
	fxOverdubReserve_.prepare(fxRouting.patch(), fxRoutingGeneration_, enabled,
	    [](size_t size) { return GeneralMemoryAllocator::get().allocExternal(size); },
	    [](void* pointer) { delugeDealloc(pointer); });
}

bool AudioOutput::takeOverdubRouting(AudioOutput& source) {
	using namespace deluge::fx_routing;
	if (source.routingOwner_) {
		ENTER_CRITICAL_SECTION();
		auto* owner = source.routingOwner_;
		if (!owner->targetInSongLocked(currentSong)) { EXIT_CRITICAL_SECTION(); return false; }
		if (!owner->state().hasCustomPatch()) { EXIT_CRITICAL_SECTION(); return true; }
		const uint32_t generation = owner->generation();
		const bool enabled = source.graphPlaybackEnabled();
		auto* candidate = owner->takeOverdubOwnerLocked(currentSong, generation, enabled);
		const bool attached = candidate && currentSong && attachRoutingOwnerLocked(candidate, currentSong);
		if (candidate && !attached && !owner->installOverdubOwnerLocked(candidate, currentSong, generation, enabled)
		    && !candidate->retireUnpublishedLocked(audioRoutingOwners)) FREEZE_WITH_ERROR("FXOR");
		EXIT_CRITICAL_SECTION();
		return attached;
	}
	// Keep the old graph's large preparation object out of the detached-owner
	// audio callback path; that path already has a complete prebuilt owner.
	return takeLegacyOverdubRouting(source);
}

bool AudioOutput::takeLegacyOverdubRouting(AudioOutput& source) {
	using namespace deluge::fx_routing;
	if (!source.fxRouting.hasCustomPatch()) return true;
	auto* reserve = source.fxOverdubReserve_.take(source.fxRoutingGeneration_,
	    runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting));
	if (!reserve) return false;
	RoutingState::Prepared prepared;
	if (fxRouting.prepareValidated(reserve->patch, reserve->plan, prepared, reserve->storage) != deluge::fx_routing::Error::None) {
		source.fxOverdubReserve_.install(reserve);
		return false;
	}
	fxRoutingScratch_ = reserve->scratch;
	reserve->scratch = nullptr;
	fxRetirement_ = reserve->retirement;
	reserve->retirement = nullptr;
	prepared.commit();
	reserve->storage = nullptr;
	++fxRoutingGeneration_;
	fxConsumedReserve_ = reserve;
	return true;
}

namespace {
bool routingOutputInSong(Song* song, const AudioOutput* output) {
	if (!song || currentSong != song) return false;
	for (Output* item = song->firstOutput; item; item = item->next)
		if (item == output) return true;
	return false;
}
}

AudioOutput::PreparedRoutingEdit::~PreparedRoutingEdit() {
	if (scratch_) delugeDealloc(scratch_);
	if (storage_) { storage_->~Storage(); delugeDealloc(storage_); }
	if (retirement_) { retirement_->~RoutingRetirement(); delugeDealloc(retirement_); }
}

deluge::fx_routing::Error AudioOutput::setRoutingPatch(const deluge::fx_routing::Patch& patch, bool unpublished) {
	// Detached owners must use the pinned transaction API; otherwise this
	// legacy method would update an unused embedded graph and report success.
	if (routingOwner_) return deluge::fx_routing::Error::Busy;
	if (deluge::fx_routing::RoutingState::isCanonical(patch) && !fxRouting.hasCustomPatch())
		return deluge::fx_routing::Error::None;
	if (AudioEngine::audioRoutineLocked) return deluge::fx_routing::Error::Busy;
	const auto detachedPatch = patch;
	Song* song = currentSong;
	const bool live = routingOutputInSong(song, this);
	void* memory = GeneralMemoryAllocator::get().allocExternal(sizeof(PreparedRoutingEdit));
	if (!memory) return deluge::fx_routing::Error::NoMemory;
	if (live && !routingOutputInSong(song, this)) {
		delugeDealloc(memory);
		return deluge::fx_routing::Error::Busy;
	}
	auto* prepared = new (memory) PreparedRoutingEdit;
	auto result = prepareRoutingPatch(detachedPatch, *prepared, unpublished);
	if (result == deluge::fx_routing::Error::None) result = prepared->commit();
	prepared->~PreparedRoutingEdit();
	delugeDealloc(memory);
	return result;
}

deluge::fx_routing::Error AudioOutput::prepareRoutingPatch(const deluge::fx_routing::Patch& patch,
	                                                          PreparedRoutingEdit& prepared, bool unpublished) {
	using namespace deluge::fx_routing;
	if (routingOwner_ || AudioEngine::audioRoutineLocked || prepared.owner_ || fxDelayHandoff_.pending())
		return deluge::fx_routing::Error::Busy;
	if (auto error = compile(patch, prepared.plan_); error != deluge::fx_routing::Error::None) return error;
	if (!routingLayoutValid(patch)) return deluge::fx_routing::Error::InvalidModule;
	Plan old{};
	if (auto error = compile(fxRouting.patch(), old); error != deluge::fx_routing::Error::None) return error;
	prepared.patch_ = patch;
	prepared.song_ = currentSong;
	prepared.live_ = routingOutputInSong(currentSong, this);
	prepared.unpublished_ = unpublished;
	if ((!prepared.live_ && !unpublished) || (unpublished && (prepared.live_ || fxRendered_)))
		return deluge::fx_routing::Error::Busy;
	prepared.clip_ = activeClip;
	prepared.generation_ = fxRoutingGeneration_;
	prepared.identity_ = fxIdentity_;
	prepared.rendered_ = fxRendered_;
	const bool needsScratch = !RoutingState::isCanonical(patch) && !fxRoutingScratch_
	                          && (prepared.activation_ ? prepared.enable_
	                                                   : runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting));
	const bool needsStorage = !RoutingState::isCanonical(patch) && !fxRouting.hasStorage();
	const Plan* previous = prepared.activation_ ? fxTransition_.current() : &old;
	const Plan* target = prepared.activation_ && !prepared.enable_ ? nullptr : &prepared.plan_;
	const bool audibleRouting = prepared.activation_ || runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting);
	const bool handoff = audibleRouting && prepared.rendered_
	                     && Transition::usesDelay(previous) != Transition::usesDelay(target);
	const bool attach = Transition::usesDelay(target);
	const uint32_t rate = handoff && attach ? routingDelayRateSnapshot() : 0;
	if (handoff && attach && !rate) return deluge::fx_routing::Error::Busy;
	const bool needsRetirement = (needsStorage || needsScratch || handoff) && !fxRetirement_;
	if (handoff) fxDelayHandoff_.reclaim();
	if (needsRetirement) {
		void* memory = GeneralMemoryAllocator::get().allocExternal(sizeof(RoutingRetirement));
		if (!memory) return deluge::fx_routing::Error::NoMemory;
		prepared.retirement_ = new (memory) RoutingRetirement;
	}
	if (needsStorage) {
		void* memory = GeneralMemoryAllocator::get().allocExternal(sizeof(RoutingState::Storage));
		if (!memory) return deluge::fx_routing::Error::NoMemory;
		prepared.storage_ = new (memory) RoutingState::Storage;
	}
	if (needsScratch && (!prepared.activation_ || prepared.enable_)) {
		prepared.scratch_ = static_cast<StereoSample*>(
		    GeneralMemoryAllocator::get().allocExternal(sizeof(StereoSample) * 7 * SSI_TX_BUFFER_NUM_SAMPLES));
		if (!prepared.scratch_) return deluge::fx_routing::Error::NoMemory;
	}
	if (handoff && !prepared.handoffSlot_.prepare(rate, prepared.generation_, attach))
		return deluge::fx_routing::Error::NoMemory;
	prepared.handoff_ = handoff;
	prepared.rate_ = rate;
	prepared.owner_ = this;
	return deluge::fx_routing::Error::None;
}

deluge::fx_routing::Error AudioOutput::prepareRoutingActivation(bool enabled, PreparedRoutingEdit& prepared) {
	if (routingOwner_ || fxTransition_.stage() != deluge::fx_routing::Transition::Stage::Stable)
		return deluge::fx_routing::Error::Busy;
	prepared.activation_ = true;
	prepared.enable_ = enabled;
	return prepareRoutingPatch(fxRouting.patch(), prepared);
}


bool AudioOutput::PreparedRoutingEdit::canCommit() const {
	if (!owner_ || (AudioEngine::audioRoutineLocked && !unpublished_) || (live_ && !routingOutputInSong(song_, owner_))
	    || (!live_ && !unpublished_) || owner_->fxIdentity_ != identity_
	    || owner_->fxRoutingGeneration_ != generation_ || owner_->activeClip != clip_
	    || owner_->fxRendered_ != rendered_ || (handoff_ && rate_ && owner_->routingDelayRateSnapshot() != rate_))
		return false;
	return !handoff_ || handoffSlot_.canTransferTo(owner_->fxDelayHandoff_);
}

deluge::fx_routing::Error AudioOutput::PreparedRoutingEdit::commit() {
	using namespace deluge::fx_routing;
	ENTER_CRITICAL_SECTION();
	if (!canCommit()) {
		EXIT_CRITICAL_SECTION();
		return deluge::fx_routing::Error::Busy;
	}
	RoutingState::Prepared graph;
	if (!activation_) {
		auto error = owner_->fxRouting.prepareValidated(patch_, plan_, graph, storage_);
		if (error != deluge::fx_routing::Error::None) { EXIT_CRITICAL_SECTION(); return error; }
	}
	if (handoff_ && !handoffSlot_.transferReadyTo(owner_->fxDelayHandoff_)) {
		EXIT_CRITICAL_SECTION();
		return deluge::fx_routing::Error::Busy;
	}
	if (scratch_) {
		owner_->fxRoutingScratch_ = scratch_;
		scratch_ = nullptr;
	}
	if (retirement_) {
		owner_->fxRetirement_ = retirement_;
		retirement_ = nullptr;
	}
	if (!activation_) { graph.commit(); storage_ = nullptr; }
	++owner_->fxRoutingGeneration_;
	AudioOutput* committedOwner = owner_;
	owner_ = nullptr;
	EXIT_CRITICAL_SECTION();
	if (live_ && !activation_ && !AudioEngine::audioRoutineLocked) committedOwner->serviceRoutingResources();
	return deluge::fx_routing::Error::None;
}

uint32_t AudioOutput::routingDelayRateSnapshot() {
	ParamManager* manager = activeClip ? &activeClip->paramManager : nullptr;
	if (!manager && currentSong)
		manager = currentSong->getBackedUpParamManagerPreferablyWithClip(this, nullptr);
	if (!manager || !manager->containsAnyMainParamCollections()) return 0;
	int32_t rawRate = getFinalParameterValueExp(paramNeutralValues[params::GLOBAL_DELAY_RATE],
	    cableToExpParamShortcut(manager->getUnpatchedParamSet()->getValue(params::UNPATCHED_DELAY_RATE)));
	return delay.effectiveRate(rawRate, playbackHandler.getTimePerInternalTickInverse(true));
}

std::span<StereoSample> AudioOutput::routingScratch() {
	return fxRoutingScratch_ ? std::span(fxRoutingScratch_, 7 * SSI_TX_BUFFER_NUM_SAMPLES) : std::span<StereoSample>{};
}

void AudioOutput::clearRuntimeFXState() {
	GlobalEffectableForClip::clearRuntimeFXState();
	if (routingOwner_) {
		auto& owner = *routingOwner_;
		owner.handoff().cancelForPanic();
		const bool ready = !owner.state().hasCustomPatch() || owner.hasScratch();
		owner.transition().panic(owner.state(), ready && graphPlaybackEnabled());
		owner.gains().resetToDefault();
		owner.gainPlan() = nullptr;
		return;
	}
	fxDelayHandoff_.cancelForPanic();
	fxTransition_.panic(fxRouting, graphPlaybackEnabled());
	fxGainRamps_.resetToDefault();
	fxGainPlan_ = nullptr;
}

deluge::project_compatibility::LocalSaveSchema AudioOutput::requiredSaveSchema() const {
	return (fxRoutingMode() == deluge::fx_routing::RoutingMode::Graph ||
	        (routingOwner_ ? routingOwner_->state().hasCustomPatch() : fxRouting.hasCustomPatch()))
	           ? deluge::project_compatibility::LocalSaveSchema::FX_ROUTING
	                                  : deluge::project_compatibility::LocalSaveSchema::NONE;
}

void AudioOutput::cloneFrom(ModControllableAudio* other) {
	GlobalEffectableForClip::cloneFrom(other);
	auto ao = ((AudioOutput*)other);
	setFxRoutingModeLocked(ao->fxRoutingMode());
	inputChannel = ao->inputChannel;

	auto modeInt = util::to_underlying(ao->mode);

	mode = static_cast<AudioOutputMode>(std::clamp<int>(modeInt, 0, kNumAudioOutputModes - 1));
	outputRecordingFrom = nullptr;
	// old style cloning overdubs
	if (mode == AudioOutputMode::looper || mode == AudioOutputMode::sampler) {
		// if the original track hasn't been recorded into then we'll just be a player. Avoids doubling monitoring
		if (ao->isEmpty()) {
			mode = AudioOutputMode::player;
		}
		else {
			// otherwise we'll become the new sampler/looper and the og will become a player
			ao->mode = AudioOutputMode::player;
		}
	}

	if (inputChannel == AudioInputChannel::SPECIFIC_OUTPUT) {
		outputRecordingFrom = ao->outputRecordingFrom;
		// now steal the monitoring of the original track if necessary (i.e. we're a looper or sampler)
		updateMonitoringClaim();
	}
}

void AudioOutput::renderOutput(ModelStack* modelStack, std::span<StereoSample> output, int32_t* reverbBuffer,
                               int32_t reverbAmountAdjust, int32_t sideChainHitPending, bool shouldLimitDelayFeedback,
                               bool isClipActive) {

	ParamManager* paramManager = getParamManager(modelStack->song);

	ModelStackWithTimelineCounter* modelStackWithTimelineCounter = modelStack->addTimelineCounter(activeClip);
	const bool routingEnabled = graphPlaybackEnabled();
	if (routingOwner_) {
		auto& owner = *routingOwner_;
		if (!owner.rendered()) {
			const bool ready = !owner.state().hasCustomPatch() || owner.hasScratch();
			owner.transition().panic(owner.state(), routingEnabled && ready);
		}
		else if (owner.transition().stage() == deluge::fx_routing::Transition::Stage::Stable) {
			auto desired = routingEnabled ? owner.state().acquirePlan() : deluge::fx_routing::RoutingState::Lease{};
			const bool unavailable = routingEnabled && ((owner.state().hasPublishedPlan() && !desired.get())
			                                              || (owner.state().hasCustomPatch() && !owner.hasScratch()));
			if (!unavailable && (deluge::fx_routing::Transition::usesDelay(owner.transition().current())
			                         == deluge::fx_routing::Transition::usesDelay(desired.get())
			                     || owner.handoff().pending())) owner.transition().poll(owner.state(), routingEnabled);
		}
		auto routing = owner.renderContext(reverbBuffer);
		const bool graphWasActive = owner.transition().current() != nullptr;
		const bool fading = owner.transition().stage() != deluge::fx_routing::Transition::Stage::Stable;
		owner.rendered() = true;
		const bool transitioning = graphWasActive || fading;

		GlobalEffectableForClip::renderOutput(modelStackWithTimelineCounter, paramManager, output, reverbBuffer,
		                                      reverbAmountAdjust, sideChainHitPending, shouldLimitDelayFeedback,
		                                      isClipActive, OutputType::AUDIO, recorder,
		                                      (routingEnabled || transitioning) ? &routing : nullptr);
		return;
	}
	if (!fxRendered_) fxTransition_.panic(fxRouting, routingEnabled);
	else fxTransition_.poll(fxRouting, routingEnabled);
	deluge::fx_routing::RenderContext routing{&fxTransition_, &fxGainRamps_, &fxGainPlan_, &fxDelayHandoff_,
	                                            fxRoutingGeneration_ - (fxDelayHandoff_.pending() ? 1u : 0u),
	                                            routingScratch(), reverbBuffer};
	fxRendered_ = true;

	const bool transitioning = fxTransition_.current() || fxTransition_.stage() != deluge::fx_routing::Transition::Stage::Stable;
	GlobalEffectableForClip::renderOutput(modelStackWithTimelineCounter, paramManager, output, reverbBuffer,
	                                      reverbAmountAdjust, sideChainHitPending, shouldLimitDelayFeedback,
	                                      isClipActive, OutputType::AUDIO, recorder,
	                                      (routingEnabled || transitioning) ? &routing : nullptr);
}

void AudioOutput::resetEnvelope() {
	if (activeClip) {
		AudioClip* activeAudioClip = (AudioClip*)activeClip;

		bool directlyToDecay = (activeAudioClip->attack == -2147483648);
		envelope.noteOn(directlyToDecay, 2147483647);
	}
	amplitudeLastTime = 0;
	overrideAmplitudeEnvelopeReleaseRate = 0;
}

bool AudioOutput::modeAllowsMonitoring() const {
	if (mode == AudioOutputMode::player) {
		return false;
	}
	if (mode == AudioOutputMode::sampler) {
		// Reachable with a null activeClip via the SPECIFIC_OUTPUT branch, which renders a record-source output
		// directly and so bypasses the inValidState guard in Song::renderAudio.
		if (!activeClip) {
			return false;
		}
		auto& activeAudioClip = static_cast<AudioClip&>(*activeClip);
		return activeAudioClip.isEmpty();
	}
	if (mode == AudioOutputMode::looper) {
		return true;
	}
	return false;
}

// Beware - unlike usual, modelStack, a ModelStackWithThreeMainThings*,  might have a NULL timelineCounter
bool AudioOutput::renderGlobalEffectableForClip(ModelStackWithTimelineCounter* modelStack,
                                                std::span<StereoSample> render, int32_t* bufferToTransferTo,
                                                int32_t* reverbBuffer, int32_t reverbAmountAdjust,
                                                int32_t sideChainHitPending, bool shouldLimitDelayFeedback,
                                                bool isClipActive, int32_t pitchAdjust, int32_t amplitudeAtStart,
                                                int32_t amplitudeAtEnd) {
	bool rendered = false;
	// audio outputs can have an activeClip while being muted
	if (isClipActive) {
		auto& activeAudioClip = static_cast<AudioClip&>(*activeClip);
		if (activeAudioClip.voiceSample) {

			int32_t attackNeutralValue = paramNeutralValues[params::LOCAL_ENV_0_ATTACK];
			int32_t attack = getExp(attackNeutralValue, -(activeAudioClip.attack / 4));

renderEnvelope:
			int32_t amplitudeLocal =
			    (envelope.render(render.size(), attack, 8388608, 2147483647, 0, decayTableSmall4) >> 1) + 1073741824;

			if (envelope.state >= EnvelopeStage::OFF) {
				if (activeAudioClip.doingLateStart) {
					resetEnvelope();
					goto renderEnvelope;
				}

				else {
					// I think we can only be here for one shot audio clips, so maybe we shouldn't keep it?
					activeAudioClip.unassignVoiceSample(false);
				}
			}

			else {

				if (!amplitudeLastTime && attack > 245632) {
					amplitudeLastTime = amplitudeLocal;
				}

				int32_t amplitudeEffectiveStart =
				    multiply_32x32_rshift32(amplitudeLastTime, amplitudeAtStart); // Reduces amplitude another >>1
				int32_t amplitudeEffectiveEnd =
				    multiply_32x32_rshift32(amplitudeLocal, amplitudeAtEnd); // Reduces amplitude another >>1

				int32_t amplitudeIncrementEffective =
				    static_cast<int32_t>(static_cast<double>(amplitudeEffectiveEnd - amplitudeEffectiveStart)
				                         / static_cast<double>(render.size()));

				std::span render_mono{reinterpret_cast<q31_t*>(render.data()), render.size()};
				activeAudioClip.render(modelStack, render_mono, amplitudeEffectiveStart, amplitudeIncrementEffective,
				                       pitchAdjust);
				rendered = true;
				amplitudeLastTime = amplitudeLocal;

				// If we need to duplicate mono to stereo...
				if (AudioOutput::willRenderAsOneChannelOnlyWhichWillNeedCopying()) {
					// If can write directly into Song buffer...
					if (bufferToTransferTo != nullptr) {
						std::ranges::transform(render_mono, reinterpret_cast<StereoSample*>(bufferToTransferTo),
						                       StereoSample::fromMono);
					}

					// Or, if duplicating within same rendering buffer (cos there's FX to be applied)
					else {
						std::ranges::transform(render_mono.rbegin(), render_mono.rend(), render.rbegin(),
						                       StereoSample::fromMono);
					}
				}
			}
		}
	}

	std::span<StereoSample> output = (bufferToTransferTo != nullptr)
	                                     ? std::span{reinterpret_cast<StereoSample*>(bufferToTransferTo), render.size()}
	                                     : render;

	// add in the monitored audio if in sampler or looper mode. Suppress until the codec ADC has settled after
	// power-on, then fade it in (issue #4517) - otherwise its power-on transient gets passed straight through to the
	// output.
	q31_t const monitoring_gain_end = AudioEngine::getInputMonitoringGain(render.size());
	if (monitoring_gain_end != 0 && modeAllowsMonitoring() && modelStack->song->isOutputActiveInArrangement(this)
	    && inputChannel != AudioInputChannel::SPECIFIC_OUTPUT) {
		rendered = true;
		int32_t const* __restrict__ input_ptr = (int32_t const*)AudioEngine::i2sRXBufferPos;

		AudioInputChannel input_channel = this->inputChannel;
		if (input_channel == AudioInputChannel::STEREO && !AudioEngine::renderInStereo) {
			input_channel = AudioInputChannel::NONE; // 0 means combine channels
		}

		int32_t amplitude_start = amplitudeAtStart;
		int32_t amplitude_end = amplitudeAtEnd;
		if (!AudioEngine::inputMonitoringWarmedUp) {
			amplitude_start = multiply_32x32_rshift32(amplitude_start, AudioEngine::getInputMonitoringGain(0)) << 1;
			amplitude_end = multiply_32x32_rshift32(amplitude_end, monitoring_gain_end) << 1;
		}

		auto amplitude_increment = static_cast<int32_t>((static_cast<double>(amplitude_end - amplitude_start) //
		                                                 / static_cast<double>(render.size())));
		int32_t amplitude = amplitude_start;

		for (StereoSample& output_sample : output) {
			amplitude += amplitude_increment;

			StereoSample input = {
			    .l = multiply_32x32_rshift32(input_ptr[0], amplitude) << 2,
			    .r = multiply_32x32_rshift32(input_ptr[1], amplitude) << 2,
			};

			switch (input_channel) {
			case AudioInputChannel::LEFT:
				output_sample += StereoSample::fromMono(input.l);
				break;

			case AudioInputChannel::RIGHT:
				output_sample += StereoSample::fromMono(input.r);
				break;

			case AudioInputChannel::BALANCED:
				output_sample += StereoSample::fromMono((input.l / 2) - (input.r / 2));
				break;

			case AudioInputChannel::NONE: // Means combine channels
				output_sample += StereoSample::fromMono((input.l / 2) + (input.r / 2));
				break;

			default: // STEREO
				output_sample += input;
				break;
				// Remember, there is no case for echoing out the "output" channel - that function doesn't exist, cos
				// you're obviously already hearing the output channel
			}

			input_ptr += NUM_MONO_INPUT_CHANNELS;
			if (input_ptr >= getRxBufferEnd()) {
				input_ptr -= SSI_RX_BUFFER_NUM_SAMPLES * NUM_MONO_INPUT_CHANNELS;
			}
		}
	}
	// Only render the record-source if it has an active clip: Output::renderOutput is documented to be called only
	// when there's an activeClip, but this branch bypasses the inValidState guard in Song::renderAudio.
	else if (modeAllowsMonitoring() && modelStack->song->isOutputActiveInArrangement(this)
	         && inputChannel == AudioInputChannel::SPECIFIC_OUTPUT && (outputRecordingFrom != nullptr)
	         && (outputRecordingFrom->getActiveClip() != nullptr)) {
		rendered = true;
		std::byte modelStackMemory[MODEL_STACK_MAX_SIZE];
		ModelStack* songModelStack = setupModelStackWithSong(modelStackMemory, currentSong);
		outputRecordingFrom->renderOutput(songModelStack, output, reverbBuffer, reverbAmountAdjust, sideChainHitPending,
		                                  shouldLimitDelayFeedback, isClipActive);
	}
	return rendered;
}

bool AudioOutput::willRenderAsOneChannelOnlyWhichWillNeedCopying() {
	return (activeClip && ((AudioClip*)activeClip)->voiceSample
	        && (((AudioClip*)activeClip)->sampleHolder.audioFile->numChannels == 1 || !AudioEngine::renderInStereo));
}

void AudioOutput::cutAllSound() {
	if (activeClip) {
		((AudioClip*)activeClip)->unassignVoiceSample(false);
		((AudioClip*)activeClip)->abortRecording(); // Needed for when this is being called as part of a song-swap - we
		                                            // can't leave recording happening in such a case.
	}
}

void AudioOutput::getThingWithMostReverb(Sound** soundWithMostReverb,
                                         ParamManagerForTimeline** paramManagerWithMostReverb, Kit** kitWithMostReverb,
                                         int32_t* highestReverbAmountFound) {
}

// Unlike for Instruments, AudioOutputs will only be written as part of a Song, so clipForSavingOutputOnly will always
// be NULL
bool AudioOutput::writeDataToFile(Serializer& writer, Clip* clipForSavingOutputOnly, Song* song) {

	writer.writeAttribute("name", name.get());
	const auto& savedRouting = routingOwner_ ? routingOwner_->state() : fxRouting;
	if (savedRouting.hasCustomPatch() || fxRoutingMode() == deluge::fx_routing::RoutingMode::Graph)
		writer.writeAttribute("fxRoutingMode", fxRoutingMode() == deluge::fx_routing::RoutingMode::Graph ? "graph" : "fixed");

	writer.writeAttribute("mode", aoModeToString(mode));

	writer.writeAttribute("inputChannel", inputChannelToString(inputChannel));
	// getOutputIndex() returns 0 for an output that isn't in the song, which would reload as recording from the first
	// track - possibly one that records from us. Save -1 (no source) instead.
	int32_t outputRecordingIndex = currentSong->getOutputIndex(outputRecordingFrom);
	if (!outputRecordingFrom || currentSong->getOutputFromIndex(outputRecordingIndex) != outputRecordingFrom) {
		outputRecordingIndex = -1;
	}
	writer.writeAttribute("outputRecordingIndex", outputRecordingIndex);
	Output::writeDataToFile(writer, clipForSavingOutputOnly, song);

	GlobalEffectableForClip::writeAttributesToFile(writer, clipForSavingOutputOnly == nullptr);

	writer.writeOpeningTagEnd();

	ParamManager* paramManager = nullptr;
	// If no activeClip, that means no Clip has this Instrument, so there should be a backedUpParamManager that we
	// should use / save
	if (!activeClip) {
		paramManager = song->getBackedUpParamManagerPreferablyWithClip(this, NULL);
	}

	GlobalEffectableForClip::writeTagsToFile(writer, paramManager, true);
	const auto& routingState = routingOwner_ ? routingOwner_->state() : fxRouting;
	if (routingState.hasCustomPatch()) deluge::fx_routing::writeRouting(writer, routingState.patch());

	return true;
}

// clip will always be NULL and is of no consequence - see note in parent output.h
Error AudioOutput::readFromFile(Deserializer& reader, Song* song, Clip* clip, int32_t readAutomationUpToPos) {
	char const* tagName;
	bool routingSeen = false;
	bool modeSeen = false;
	auto requestedMode = deluge::fx_routing::RoutingMode::FixedChain;
	struct PendingPatch {
		deluge::fx_routing::Patch* value = nullptr;
		~PendingPatch() { if (value) { value->~Patch(); delugeDealloc(value); } }
	} pending;

	ParamManagerForTimeline paramManager;

	while (*(tagName = reader.readNextTagOrAttributeName())) {

		if (!strcmp(tagName, "fxRoutingMode")) {
			if (modeSeen) return Error::FILE_CORRUPTED;
			modeSeen = true;
			const char* value = reader.readTagOrAttributeValue();
			if (!value || !deluge::fx_routing::parseRoutingMode(value, requestedMode)) return Error::FILE_CORRUPTED;
			reader.exitTag("fxRoutingMode");
		}
		else if (!strcmp(tagName, "echoingInput")) {
			int echoing = reader.readTagOrAttributeValueInt();
			if (echoing) {
				// loopers behave like old monitored clips
				mode = AudioOutputMode::looper;
			}
			reader.exitTag("echoingInput");
		}
		else if (!strcmp(tagName, "mode")) {
			mode = stringToAOMode(reader.readTagOrAttributeValue());
			reader.exitTag("mode");
		}

		else if (!strcmp(tagName, "inputChannel")) {
			inputChannel = stringToInputChannel(reader.readTagOrAttributeValue());
			reader.exitTag("inputChannel");
		}

		else if (!strcmp(tagName, "outputRecordingIndex")) {
			outputRecordingFromIndex = reader.readTagOrAttributeValueInt();
		}
		else if (!strcmp(tagName, "fxRouting")) {
			if (routingSeen) return Error::FILE_CORRUPTED;
			routingSeen = true;
			void* memory = GeneralMemoryAllocator::get().allocExternal(sizeof(deluge::fx_routing::Patch));
			if (!memory) return Error::INSUFFICIENT_RAM;
			pending.value = new (memory) deluge::fx_routing::Patch{};
			if (auto error = deluge::fx_routing::readRouting(reader, *pending.value); error != Error::NONE) return error;
		}

		else if (Output::readTagFromFile(reader, tagName)) {}

		else {

			Error result = GlobalEffectableForClip::readTagFromFile(reader, tagName, &paramManager, 0, nullptr, song);
			if (result == Error::NONE) {}
			else if (result == Error::RESULT_TAG_UNUSED) {
				reader.exitTag();
			}
			else {
				return result;
			}
		}
	}

	if (requestedMode == deluge::fx_routing::RoutingMode::Graph && !pending.value) {
		void* memory = GeneralMemoryAllocator::get().allocExternal(sizeof(deluge::fx_routing::Patch));
		if (!memory) return Error::INSUFFICIENT_RAM;
		pending.value = new (memory) deluge::fx_routing::Patch(deluge::fx_routing::RoutingState::defaultPatch());
	}
	if (pending.value) {
		deluge::fx_routing::AudioRoutingOwner* candidate = nullptr;
		const bool flag = runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting);
		const bool enabled = deluge::fx_routing::graphEnabled(requestedMode, flag);
		auto error = prepareUnpublishedRoutingOwner(*pending.value, enabled, candidate);
		if (error != deluge::fx_routing::Error::None)
			return error == deluge::fx_routing::Error::NoMemory ? Error::INSUFFICIENT_RAM : Error::FILE_CORRUPTED;
		ENTER_CRITICAL_SECTION();
		const bool attached = runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting) == flag
		                      && attachRoutingOwnerLocked(candidate);
		if (attached) setFxRoutingModeLocked(requestedMode);
		EXIT_CRITICAL_SECTION();
		if (!attached) { candidate->discardUnattached(); return Error::UNSPECIFIED; }
	}
	else {
		ENTER_CRITICAL_SECTION();
		setFxRoutingModeLocked(requestedMode);
		EXIT_CRITICAL_SECTION();
	}
	if (paramManager.containsAnyMainParamCollections()) {
		song->backUpParamManager(this, NULL, &paramManager);
	}

	return Error::NONE;
}

void AudioOutput::deleteBackedUpParamManagers(Song* song) {
	song->deleteBackedUpParamManagersForModControllable(this);
}

Clip* AudioOutput::createNewClipForArrangementRecording(ModelStack* modelStack) {

	// Allocate memory for audio clip
	void* clipMemory = GeneralMemoryAllocator::get().allocMaxSpeed(sizeof(AudioClip));
	if (!clipMemory) {
		return nullptr;
	}

	AudioClip* newClip = new (clipMemory) AudioClip();
	Error error = newClip->setOutput(modelStack->addTimelineCounter(newClip), this);

	// A Clip without param collections would crash as soon as its params are accessed. Bail in all builds - the
	// caller handles NULL as insufficient RAM.
	if (error != Error::NONE || !newClip->paramManager.summaries[0].paramCollection) {
		if constexpr (ALPHA_OR_BETA_VERSION) {
			if (error == Error::NONE) {
				FREEZE_WITH_ERROR("E422"); // Trying to diversify Leo's E410
			}
		}
		newClip->~AudioClip();
		delugeDealloc(clipMemory);
		return nullptr;
	}

	return newClip;
}

bool AudioOutput::wantsToBeginArrangementRecording() {
	return (inputChannel > AudioInputChannel::NONE && Output::wantsToBeginArrangementRecording());
}

bool AudioOutput::setActiveClip(ModelStackWithTimelineCounter* modelStack, PgmChangeSend maySendMIDIPGMs) {
	if (activeClip
	    && (!modelStack || activeClip != modelStack->getTimelineCounter()
	        || (playbackHandler.playbackState && currentPlaybackMode == &arrangement))) {
		((AudioClip*)activeClip)->unassignVoiceSample(false);
	}
	bool clipChanged = Output::setActiveClip(modelStack, maySendMIDIPGMs);

	if (clipChanged) {
		AudioEngine::mustUpdateReverbParamsBeforeNextRender = true;
	}

	return clipChanged;
}

bool AudioOutput::isSkippingRendering() {
	return mode == AudioOutputMode::player && (!activeClip || !((AudioClip*)activeClip)->voiceSample);
}

void AudioOutput::getThingWithMostReverb(Sound** soundWithMostReverb, ParamManager** paramManagerWithMostReverb,
                                         GlobalEffectableForClip** globalEffectableWithMostReverb,
                                         int32_t* highestReverbAmountFound) {
	GlobalEffectableForClip::getThingWithMostReverb(activeClip, soundWithMostReverb, paramManagerWithMostReverb,
	                                                globalEffectableWithMostReverb, highestReverbAmountFound);
}

ModelStackWithAutoParam* AudioOutput::getModelStackWithParam(ModelStackWithTimelineCounter* modelStack, Clip* clip,
                                                             int32_t paramID, params::Kind paramKind, bool affectEntire,
                                                             bool useMenuStack) {
	ModelStackWithAutoParam* modelStackWithParam = nullptr;

	ModelStackWithThreeMainThings* modelStackWithThreeMainThings =
	    modelStack->addOtherTwoThingsButNoNoteRow(toModControllable(), &clip->paramManager);

	if (modelStackWithThreeMainThings) {
		modelStackWithParam = modelStackWithThreeMainThings->getUnpatchedAutoParamFromId(paramID);
	}

	return modelStackWithParam;
}
