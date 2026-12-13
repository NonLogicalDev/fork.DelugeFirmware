// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gui/menu_item/selection.h"
#include "gui/ui/sound_editor.h"
#include "processing/sound/sound.h"

namespace deluge::gui::menu_item::osc {
class DrumModel final : public Selection {
public:
	using Selection::Selection;
	void readCurrentValue() override {
		setValue(static_cast<int32_t>(soundEditor.currentSound->sources[0].drumModel));
	}
	void writeCurrentValue() override {
		auto& sound = *soundEditor.currentSound;
		auto model = static_cast<decltype(sound.sources[0].drumModel)>(getValue());
		if (sound.sources[0].drumModel != model) {
			sound.killAllVoices();
			sound.sources[0].drumModel = model;
		}
	}
	deluge::vector<std::string_view> getOptions(OptType type = OptType::FULL) override {
		using enum l10n::String;
		deluge::vector<std::string_view> options;
		for (auto label : {STRING_FOR_DRUM_KICK, STRING_FOR_DRUM_SNARE, STRING_FOR_DRUM_CLAP,
		                   STRING_FOR_DRUM_CLOSED_HAT, STRING_FOR_DRUM_OPEN_HAT, STRING_FOR_DRUM_MARACA,
		                   STRING_FOR_DRUM_RIM, STRING_FOR_DRUM_CLAVES, STRING_FOR_DRUM_CRASH,
		                   STRING_FOR_DRUM_COWBELL, STRING_FOR_DRUM_TOM, STRING_FOR_DRUM_CONGA}) {
			options.emplace_back(type == OptType::SHORT ? l10n::getView(l10n::built_in::seven_segment, label)
			                                           : l10n::getView(label));
		}
		return options;
	}
};
}
