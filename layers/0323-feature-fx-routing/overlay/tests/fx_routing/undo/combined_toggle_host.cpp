#include "gui/menu_item/runtime_feature/fx_toggle.h"
#include "memory/general_memory_allocator.h"
#include "model/settings/runtime_feature_settings.h"
#include "model/song/song.h"
#include "processing/engines/audio_engine.h"
#include "processing/sound/sound.h"
#include <cassert>
#include "toggle_fixture.h"

Song* currentSong{};
bool fxUndoAllocationFails{};
Sound* changingSound{};
Song* removingSong{};
AudioOutput* removingAudio{};
void changePopulation() { ++Sound::generation; }
void changeRate() { ++changingSound->rate; }
void removeAudioDuringAllocation() {
	removingSong->firstOutput = nullptr;
	removingAudio->removed = true;
	registry.live->retired = true;
	++registry.generation;
}

int main() {
	using deluge::gui::menu_item::runtime_feature::setNLFXRoutingSafely;
	Song song;
	AudioOutput audio;
	deluge::fx_routing::AudioRoutingOwner audioOwner;
	audioOwner.target = &audio;
	audioOwner.song = &song;
	registry.live = audio.owner = &audioOwner;
	song.firstOutput = &audio;
	currentSong = &song;
	Sound sound;
	Output synth;
	synth.type = OutputType::SYNTH;
	sound.track = &synth;
	deluge::fx_routing::SoundRoutingOwner owner;
	sound.owner = &owner;
	AudioEngine::sounds = {&sound};
	runtimeFeatureSettings.enabled = false;
	for (uint8_t state : {1, 2, 4, 5, 6}) {
		playbackHandler.playbackState = state;
		assert(!setNLFXRoutingSafely(true));
		assert(!runtimeFeatureSettings.enabled && !audioOwner.pins && !owner.actionPins);
	}
	playbackHandler.playbackState = 0;
	fxUndoDuringAllocation = [] { playbackHandler.playbackState = 4; };
	assert(!setNLFXRoutingSafely(true));
	assert(!runtimeFeatureSettings.enabled && !audioOwner.current && !owner.current && !audioOwner.pins);
	playbackHandler.playbackState = 0;
	owner.refusePrepare = true;
	assert(!setNLFXRoutingSafely(true));
	assert(!runtimeFeatureSettings.enabled && audioOwner.current == 0 && owner.current == 0 && owner.actionPins == 0);
	owner.refusePrepare = false;
	assert(setNLFXRoutingSafely(true));
	assert(runtimeFeatureSettings.enabled && audioOwner.current == 1 && owner.current == 1 && owner.actionPins == 0);
	using deluge::gui::menu_item::runtime_feature::setTrackFXRoutingSafely;
	using deluge::fx_routing::RoutingMode;
	playbackHandler.playbackState = 4;
	assert(!setTrackFXRoutingSafely(&audio, false));
	assert(audio.mode == RoutingMode::Graph && audioOwner.current == 1);
	playbackHandler.playbackState = 0;
	assert(setTrackFXRoutingSafely(&audio, false));
	assert(audio.mode == RoutingMode::FixedChain && !audioOwner.current && owner.current == 1);
	assert(runtimeFeatureSettings.enabled && synth.mode == RoutingMode::Graph);
	audioOwner.refusePrepare = true;
	assert(!setTrackFXRoutingSafely(&audio, true));
	assert(audio.mode == RoutingMode::FixedChain && !audioOwner.current && owner.current == 1);
	audioOwner.refusePrepare = false;
	assert(setTrackFXRoutingSafely(&audio, true));
	assert(audio.mode == RoutingMode::Graph && audioOwner.current == 1);
	assert(setNLFXRoutingSafely(false));
	assert(!runtimeFeatureSettings.enabled && audioOwner.current == 0 && owner.current == 0);
	Sound secondSound;
	secondSound.track = &synth;
	deluge::fx_routing::SoundRoutingOwner secondOwner;
	secondOwner.refusePrepare = true;
	secondSound.owner = &secondOwner;
	AudioEngine::sounds.push_back(&secondSound);
	assert(!setNLFXRoutingSafely(true));
	assert(!runtimeFeatureSettings.enabled && audioOwner.current == 0 && owner.current == 0 && secondOwner.current == 0);
	assert(owner.actionPins == 0 && secondOwner.actionPins == 0);
	AudioEngine::sounds.pop_back();
	fxUndoDuringAllocation = changePopulation;
	assert(!setNLFXRoutingSafely(true));
	assert(!runtimeFeatureSettings.enabled && audioOwner.current == 0 && owner.current == 0 && owner.actionPins == 0);
	song.firstOutput = nullptr;
	registry.live = nullptr;
	changingSound = &sound;
	fxUndoDuringAllocation = changeRate;
	assert(!setNLFXRoutingSafely(true));
	assert(!runtimeFeatureSettings.enabled && owner.current == 0 && owner.actionPins == 0);
	currentSong = nullptr;
	assert(setNLFXRoutingSafely(true)); // A live preview Sound still participates without a Song.
	assert(runtimeFeatureSettings.enabled && owner.current == 1 && owner.actionPins == 0);

	// An allocation may run playback, which can remove the Output being prepared.
	// The stand-in remains allocated so the test detects the invalid access without invoking undefined behavior.
	runtimeFeatureSettings.enabled = false;
	AudioEngine::sounds.clear();
	currentSong = &song;
	song.firstOutput = &audio;
	removingSong = &song;
	registry.live = &audioOwner;
	removingAudio = &audio;
	fxUndoDuringAllocation = removeAudioDuringAllocation;
	assert(!setNLFXRoutingSafely(true));
	assert(fxAccessesAfterRemoval == 0);
	assert(!audioOwner.pins && !fxUndoCriticalDepth);
	assert(!runtimeFeatureSettings.enabled);
}
