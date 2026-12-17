// SPDX-License-Identifier: GPL-3.0-or-later
// This calls the production coordinator with the existing lightweight mocks.
// A detached-owner Audio Output has its route in owner, not legacy fxRouting.
#include "OSLikeStuff/timers_interrupts/timers_interrupts.h"
#include "gui/menu_item/runtime_feature/fx_toggle.h"
#include "memory/general_memory_allocator.h"
#include "model/settings/runtime_feature_settings.h"
#include "model/song/song.h"
#include "processing/engines/audio_engine.h"
#include "processing/fx_routing/audio_routing_owner.h"
#include "processing/sound/sound.h"
#include <cassert>
#include <cstdio>
#include "../undo/toggle_fixture.h"

Song* currentSong{};
bool fxUndoAllocationFails{};

int main() {
	Song song;
	AudioOutput audio;
	deluge::fx_routing::AudioRoutingOwner owner;
	owner.target = &audio;
	owner.song = &song;
	owner.refusePrepare = true;
	audio.owner = &owner;
	registry.live = &owner;
	assert(!audio.fxRouting.hasCustomPatch()); // The actual attach path requires this.
	song.firstOutput = &audio;
	currentSong = &song;
	runtimeFeatureSettings.enabled = false;
	Sound sound;
	Output synth;
	synth.type = OutputType::SYNTH;
	sound.track = &synth;
	deluge::fx_routing::SoundRoutingOwner soundOwner;
	sound.owner = &soundOwner;
	AudioEngine::sounds = {&sound};

	// An owner that cannot prepare must prevent the global flag from changing.
	const bool switched = deluge::gui::menu_item::runtime_feature::setNLFXRoutingSafely(true);
	std::fprintf(stderr, "switched=%d flag=%d audio=%d sound=%d\n", switched,
	             runtimeFeatureSettings.enabled, owner.current, soundOwner.current);
	assert(!switched);
	assert(!runtimeFeatureSettings.enabled && owner.current == 0 && soundOwner.current == 0);
	assert(owner.pins == 0 && soundOwner.actionPins == 0);
}
