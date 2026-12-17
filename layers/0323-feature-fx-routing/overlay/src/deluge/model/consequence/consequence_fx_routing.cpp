// SPDX-License-Identifier: GPL-3.0-or-later
#include "model/consequence/consequence_fx_routing.h"
#include "model/action/routing_history_epoch.h"
#include "model/fx_routing/routing_mode.h"
#include "memory/general_memory_allocator.h"
#include "model/song/song.h"
#include "model/settings/runtime_feature_settings.h"
#include "OSLikeStuff/timers_interrupts/timers_interrupts.h"
#include "processing/audio_output.h"
#include "processing/engines/audio_engine.h"
#include "processing/fx_routing/audio_routing_owner.h"
#include "processing/fx_routing/bus.h"
#include "processing/fx_routing/sound_routing_owner.h"
#include "processing/sound/sound.h"
#include <new>

ConsequenceFxRouting::ConsequenceFxRouting(Song* song, deluge::fx_routing::AudioRoutingOwner* owner,
                                           const deluge::fx_routing::Patch& before,
                                           const deluge::fx_routing::Patch& after, bool kitBus)
    : song_(song), kitBus_(kitBus), before_(before), after_(after) {
	type = FX_ROUTING_CHANGE;
	ENTER_CRITICAL_SECTION();
	auto& registry = deluge::fx_routing::RoutingBus{kitBus_}.registry();
	if (song && currentSong == song && owner && owner->targetInSongLocked(song) && registry.pinLocked(*owner))
		audioOwner_ = owner;
	EXIT_CRITICAL_SECTION();
}

ConsequenceFxRouting::ConsequenceFxRouting(Song* song, Output* output, Sound* sound,
                                           deluge::fx_routing::SoundRoutingOwner* owner,
                                           const deluge::fx_routing::Patch& before,
                                           const deluge::fx_routing::Patch& after)
    : song_(song), instrumentOutput_(output), sound_(sound), before_(before), after_(after) {
	type = FX_ROUTING_CHANGE;
	ENTER_CRITICAL_SECTION();
	if (song && output && sound && owner && owner->pinActionLocked()) soundOwner_ = owner;
	EXIT_CRITICAL_SECTION();
}

ConsequenceFxRouting::~ConsequenceFxRouting() {
	if (preset) preset->destroy();
	discardPreparedReversion();
	if (soundOwner_) soundOwner_->unpinAction();
	if (audioOwner_) {
		ENTER_CRITICAL_SECTION();
		deluge::fx_routing::RoutingBus{kitBus_}.registry().unpinLocked(*audioOwner_);
		EXIT_CRITICAL_SECTION();
	}
}

void ConsequenceFxRouting::setAfter(const deluge::fx_routing::Patch& after) {
	ScopedRoutingHistoryMutation mutation;
	after_ = after;
}

struct ConsequenceFxRouting::PreparedReversion {
	deluge::fx_routing::SoundRoutingOwner::PreparedEdit* sound{};
	deluge::fx_routing::AudioRoutingOwner::PreparedEdit* audio{};
	uint32_t rate{}, membership{};
	bool enabled{};
	deluge::fx_routing::Patch patch{};
};

Error ConsequenceFxRouting::prepareReversion(TimeType time) {
	if (preparingReversion_ || preparedReversion_ || isPrepared_) return Error::BUG;
	preparingReversion_ = true;
	uint32_t audioMembership = 0;
	if (audioOwner_) {
		ENTER_CRITICAL_SECTION();
		audioMembership = audioOwner_->membershipSnapshotLocked();
		EXIT_CRITICAL_SECTION();
	}
	void* memory = GeneralMemoryAllocator::get().allocExternal(sizeof(PreparedReversion));
	if (!memory) { preparingReversion_ = false; return Error::INSUFFICIENT_RAM; }
	auto* prepared = new (memory) PreparedReversion;
	preparedReversion_ = prepared;
	ENTER_CRITICAL_SECTION();
	prepared->patch = time == BEFORE ? before_ : after_;
	EXIT_CRITICAL_SECTION();
	Error failure = Error::BUG;
	if (instrumentOutput_) {
		void* editMemory = GeneralMemoryAllocator::get().allocExternal(sizeof(deluge::fx_routing::SoundRoutingOwner::PreparedEdit));
		if (editMemory) {
			prepared->sound = new (editMemory) deluge::fx_routing::SoundRoutingOwner::PreparedEdit;
			ENTER_CRITICAL_SECTION();
			const bool alive = soundOwner_ && currentSong == song_ && !AudioEngine::audioRoutineLocked
			                   && soundOwner_->actionTargetAliveLocked();
			prepared->enabled = alive && deluge::fx_routing::graphEnabled(
			    instrumentOutput_->fxRoutingMode(), runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting));
			prepared->rate = alive ? sound_->routingDelayRateSnapshot() : 0;
			EXIT_CRITICAL_SECTION();
			const auto result = alive ? soundOwner_->preparePatch(prepared->patch, prepared->enabled,
			                                                         *prepared->sound, prepared->rate)
			                          : deluge::fx_routing::Error::Busy;
			if (result == deluge::fx_routing::Error::None) failure = Error::NONE;
			else if (result == deluge::fx_routing::Error::NoMemory) failure = Error::INSUFFICIENT_RAM;
		}
		else failure = Error::INSUFFICIENT_RAM;
	}
	else if (audioOwner_) {
		using AudioOwner = deluge::fx_routing::AudioRoutingOwner;
		AudioOwner::Allocator allocator{
		    [](size_t size) { return GeneralMemoryAllocator::get().allocExternal(size); },
		    [](void* ptr) { delugeDealloc(ptr); }};
		prepared->audio = AudioOwner::PreparedEdit::create(allocator);
		if (prepared->audio) {
			const deluge::fx_routing::RoutingBus bus{kitBus_};
			auto& registry = bus.registry();
			ENTER_CRITICAL_SECTION();
			prepared->membership = audioMembership;
			auto* output = bus.targetLocked(*audioOwner_, song_);
			const bool alive = currentSong == song_ && !AudioEngine::audioRoutineLocked && output
			                   && audioOwner_->membershipCurrentLocked(prepared->membership, song_);
			prepared->enabled = alive && deluge::fx_routing::graphEnabled(
			    output->fxRoutingMode(), runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting));
			prepared->rate = alive ? bus.rateLocked(output, song_) : 0;
			const bool captured = alive && prepared->audio->snapshotLocked(registry, *audioOwner_, song_,
			                    prepared->patch, prepared->enabled, prepared->rate);
			EXIT_CRITICAL_SECTION();
			const auto result = captured ? prepared->audio->prepare() : deluge::fx_routing::Error::Busy;
			if (result == deluge::fx_routing::Error::None) failure = Error::NONE;
			else if (result == deluge::fx_routing::Error::NoMemory) failure = Error::INSUFFICIENT_RAM;
		}
		else failure = Error::INSUFFICIENT_RAM;
	}
	if (failure == Error::NONE && preset && !preset->ready(time == AFTER)) failure = Error::BUG;
	preparingReversion_ = false;
	if (failure != Error::NONE) discardPreparedReversion();
	return failure;
}

Error ConsequenceFxRouting::commitPreparedReversionLocked() {
	auto* prepared = preparedReversion_;
	if (preset && !preset->currentLocked()) return Error::BUG;
	if (!prepared || preparingReversion_ || currentSong != song_ || AudioEngine::audioRoutineLocked) return Error::BUG;
	const bool flag = runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting);
	deluge::fx_routing::Error result = deluge::fx_routing::Error::Busy;
	if (prepared->sound) {
		if (soundOwner_ && soundOwner_->actionTargetAliveLocked()
		    && deluge::fx_routing::graphEnabled(instrumentOutput_->fxRoutingMode(), flag) == prepared->enabled
		    && sound_->routingDelayRateSnapshot() == prepared->rate && prepared->sound->canCommit())
			result = prepared->sound->commit();
	}
	else if (prepared->audio) {
		const deluge::fx_routing::RoutingBus bus{kitBus_};
		auto* output = bus.targetLocked(*audioOwner_, song_);
		if (output && audioOwner_->membershipCurrentLocked(prepared->membership, song_)
		    && deluge::fx_routing::graphEnabled(output->fxRoutingMode(), flag) == prepared->enabled)
			result = prepared->audio->commitLocked(song_, prepared->enabled, bus.rateLocked(output, song_));
	}
	if (result != deluge::fx_routing::Error::None) return Error::BUG;
	isPrepared_ = true;
	return Error::NONE;
}

void ConsequenceFxRouting::discardPreparedReversion() {
	if (preparingReversion_) return;
	auto* prepared = preparedReversion_;
	preparedReversion_ = nullptr; // Cleanup may re-enter.
	if (!prepared) return;
	if (prepared->sound) {
		prepared->sound->~PreparedEdit();
		delugeDealloc(prepared->sound);
	}
	if (prepared->audio) prepared->audio->discard();
	prepared->~PreparedReversion();
	delugeDealloc(prepared);
}

Error ConsequenceFxRouting::revert(TimeType, ModelStack*) {
	if (!isPrepared_) return Error::BUG;
	isPrepared_ = false;
	return Error::NONE;
}
