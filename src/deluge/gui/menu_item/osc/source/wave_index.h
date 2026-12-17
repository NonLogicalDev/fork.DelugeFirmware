/*
 * Copyright (c) 2014-2023 Synthstrom Audible Limited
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
#pragma once
#include "gui/menu_item/osc/drum_control.h"
#include "processing/sound/sound.h"

namespace deluge::gui::menu_item::osc::source {
class WaveIndex final : public DrumWaveIndex {
public:
	WaveIndex(l10n::String name, l10n::String title_format_str, int32_t newP, uint8_t source_id)
	    : DrumWaveIndex(name, title_format_str, newP, source_id, l10n::String::STRING_FOR_DRUM_PUNCH) {}

	std::string_view stackLabel() const {
		if (!soundEditor.currentSound) return {};
		auto type = soundEditor.currentSound->sources[source_id_].oscType;
		if (type == OscType::JP_SUPERSAW) return "Detune";
		if (type == OscType::SUPERSAW) return "Spread";
		return {};
	}
	std::string_view getName() const override { return stackLabel().empty() ? DrumWaveIndex::getName() : stackLabel(); }
	std::string_view getTitle() const override { return stackLabel().empty() ? DrumWaveIndex::getTitle() : stackLabel(); }

	bool isRelevant(ModControllableAudio* modControllable, int32_t whichThing) const override {
		const auto sound = static_cast<Sound*>(modControllable);
		auto& source = sound->sources[source_id_];
		if (isDrumOsc(source.oscType)) {
			return true;
		}
		return sound->getSynthMode() != SynthMode::FM && (isSawStack(source.oscType)
		       || (source.oscType == OscType::WAVETABLE && source.hasAtLeastOneAudioFileLoaded()));
	}

	[[nodiscard]] RenderingStyle getRenderingStyle() const override { return SLIDER; }
};
} // namespace deluge::gui::menu_item::osc::source
