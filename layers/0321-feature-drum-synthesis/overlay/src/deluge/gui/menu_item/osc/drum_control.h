// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "dsp/drum_engine.h"
#include "gui/menu_item/formatted_title.h"
#include "gui/menu_item/source/patched_param.h"
#include "gui/ui/sound_editor.h"
#include "processing/sound/sound.h"

namespace deluge::gui::menu_item::osc {

// Keep the original shortcut, automation lane and patch cables when a drum
// assigns a different musical role to an existing oscillator control.
class DrumControl : public menu_item::source::PatchedParam, public FormattedTitle {
public:
	DrumControl(l10n::String name, l10n::String title, int32_t param, uint8_t sourceId, l10n::String drumName)
	    : PatchedParam(name, param, sourceId), FormattedTitle(title, sourceId + 1), drumName_(drumName) {}

	[[nodiscard]] std::string_view getName() const override {
		return editingDrum() ? l10n::getView(drumLabel()) : MenuItem::getName();
	}

	[[nodiscard]] std::string_view getTitle() const override {
		return editingDrum() ? l10n::getView(drumLabel()) : FormattedTitle::title();
	}

protected:
	bool editingDrum() const {
		return source_id_ == 0 && soundEditor.currentSound && isDrumOsc(soundEditor.currentSound->sources[0].oscType);
	}

private:
	l10n::String drumLabel() const {
		using enum l10n::String;
		const auto model = static_cast<DrumEngine::Model>(soundEditor.currentSound->sources[0].drumModel);
		if (drumName_ == STRING_FOR_DRUM_PUNCH) {
			switch (model) {
			case DrumEngine::Model::Snare: return STRING_FOR_DRUM_SNAP;
			case DrumEngine::Model::Clap: return STRING_FOR_DRUM_BURST;
			case DrumEngine::Model::ClosedHat:
			case DrumEngine::Model::OpenHat:
			case DrumEngine::Model::Maraca:
			case DrumEngine::Model::Crash:
			case DrumEngine::Model::Cowbell: return STRING_FOR_ATTACK;
			default: return drumName_;
			}
		}
		if (drumName_ == STRING_FOR_DRUM_COLOR) {
			switch (model) {
			case DrumEngine::Model::Kick: return STRING_FOR_DRIVE;
			case DrumEngine::Model::Snare: return STRING_FOR_DRUM_NOISE;
			case DrumEngine::Model::Clap: return STRING_FOR_DRUM_BRIGHT;
			case DrumEngine::Model::ClosedHat:
			case DrumEngine::Model::OpenHat:
			case DrumEngine::Model::Crash:
			case DrumEngine::Model::Cowbell: return STRING_FOR_DRUM_METAL;
			default: return drumName_;
			}
		}
		return drumName_;
	}
	l10n::String drumName_;
};

} // namespace deluge::gui::menu_item::osc
