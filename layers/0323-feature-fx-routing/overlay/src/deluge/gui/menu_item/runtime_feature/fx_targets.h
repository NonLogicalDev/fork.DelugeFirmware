// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "model/clip/clip.h"
#include "model/instrument/kit.h"
#include "processing/sound/sound_drum.h"
#include "processing/sound/sound_instrument.h"
#include "model/action/routing_snapshot_epoch.h"

namespace deluge::gui::menu_item::runtime_feature {
inline Output* selectedTrack(Song* song) {
	auto* clip = song ? song->getCurrentClip() : nullptr;
	return clip ? clip->output : nullptr;
}
inline Output* soundTrack(Song* song, Sound* sound) {
	if (sound->isDrum()) return static_cast<SoundDrum*>(sound)->kit;
	// Preview Sounds are not instruments.
	for (Output* out = song ? song->firstOutput : nullptr; out; out = out->next)
		if (out->type == OutputType::SYNTH && static_cast<SoundInstrument*>(out) == sound) return out;
	return nullptr;
}
}
