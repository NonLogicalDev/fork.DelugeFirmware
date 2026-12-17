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
class Feedback final : public DrumControl {
public:
	Feedback(l10n::String name, l10n::String title_format_str, int32_t newP, uint8_t source_id)
	    : DrumControl(name, title_format_str, newP, source_id, l10n::String::STRING_FOR_DRUM_COLOR) {}
	[[nodiscard]] RenderingStyle getRenderingStyle() const override { return BAR; }

	bool isRelevant(ModControllableAudio* modControllable, int32_t whichThing) const override {
		Sound* sound = static_cast<Sound*>(modControllable);
		const auto type = sound->sources[source_id_].oscType;
		return sound->getSynthMode() == SynthMode::FM || type == OscType::DX7 || isDrumOsc(type);
	}
};

} // namespace deluge::gui::menu_item::osc::source
