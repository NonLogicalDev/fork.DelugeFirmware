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
#include "definitions_cxx.hpp"
#include "dsp/oscillators/supersaw.h"
#include "gui/menu_item/osc/drum_control.h"
#include "gui/menu_item/osc/drum_decay_value.h"
#include "gui/menu_item/osc/pulse_width_value.h"
#include "modulation/params/param_set.h"
#include "processing/sound/sound.h"
#include "hid/buttons.h"
#include "hid/display/oled.h"
#include <algorithm>
#include <cstdint>

namespace deluge::gui::menu_item::osc {
class PulseWidth final : public DrumControl {
public:
	PulseWidth(l10n::String name, l10n::String title_format_str, int32_t newP, uint8_t source_id)
	    : DrumControl(name, title_format_str, newP, source_id, l10n::String::STRING_FOR_DECAY) {}

	bool controlsMix() const {
		return soundEditor.currentSound && soundEditor.currentSound->sources[source_id_].oscType == OscType::JP_SUPERSAW;
	}
	bool controlsSaws() const {
		return soundEditor.currentSound && soundEditor.currentSound->sources[source_id_].oscType == OscType::SUPERSAW;
	}
	std::string_view getName() const override { return controlsMix() ? "Mix" : controlsSaws() ? "Saws" : DrumControl::getName(); }
	std::string_view getTitle() const override { return controlsMix() ? "Mix" : controlsSaws() ? "Saws" : DrumControl::getTitle(); }
	int32_t getMinValue() const override { return controlsSaws() ? 1 : 0; }
	int32_t getFinalValue() override { return rawValue_; }
	[[nodiscard]] int32_t getMaxValue() const override { return controlsSaws() ? 7 : 5000; }

	void readCurrentValue() override {
		rawValue_ = soundEditor.currentParamManager->getPatchedParamSet()->getValue(getP());
		updateDisplayValue();
	}

	void selectEncoderAction(int32_t offset) override {
		if (!offset) return;
		const bool fine = Buttons::isButtonPressed(hid::button::SELECT_ENC);
		if (fine) Buttons::selectButtonPressUsedUp = true;
		if (controlsSaws()) {
			const int32_t count = std::clamp<int32_t>(getValue() + offset, 1, 7);
			if (count == getValue()) return;
			rawValue_ = dsp::Supersaw::widthForCount(count);
			setValue(count);
			return Number::selectEncoderAction(offset);
		}
		const int32_t next = (editingDrum() || controlsMix()) ? stepDrumDecay(rawValue_, offset, fine)
		                                   : stepPulseWidth(rawValue_, offset, fine);
		if (next == rawValue_) return;
		rawValue_ = next;
		updateDisplayValue();
		Number::selectEncoderAction(offset);
	}

	void getNotificationValue(StringBuf& value) override {
		if (controlsSaws()) value.appendInt(getValue());
		else value.appendFloat(getValue() / 100.f, 2, 2);
	}
	void drawValue() override {
		DEF_STACK_STRING_BUF(value, 12);
		getNotificationValue(value);
		display->setText(value, true, shouldDrawDotOnName());
	}
	void drawPixelsForOled() override {
		DEF_STACK_STRING_BUF(value, 12);
		getNotificationValue(value);
		OLED::main.drawStringCentred(value.c_str(), OLED_MAIN_TOPMOST_PIXEL + 15, kTextSpacingX, kTextSpacingY);
	}

	bool isRelevant(ModControllableAudio* modControllable, int32_t whichThing) const override {
		const auto sound = static_cast<Sound*>(modControllable);
		if (sound->getSynthMode() == SynthMode::FM) {
			return false;
		}

		const OscType oscType = sound->sources[source_id_].oscType;
		if (oscType == OscType::WAVETABLE) {
			auto& source = sound->sources[source_id_];
			return source.hasAtLeastOneAudioFileLoaded();
		}

		return oscType != OscType::SAMPLE && oscType != OscType::INPUT_L && oscType != OscType::INPUT_R
		       && oscType != OscType::INPUT_STEREO;
	}

	void renderInHorizontalMenu(const SlotPosition& slot) override {
		if (controlsSaws()) {
			DEF_STACK_STRING_BUF(value, 8);
			getNotificationValue(value);
			return OLED::main.drawStringCentered(value, slot.start_x, slot.start_y + kHorizontalMenuSlotYOffset,
			                                    kTextSmallSpacingX, kTextSmallSizeY, slot.width);
		}
		if (editingDrum() || controlsMix()) return drawSlider(slot);
		oled_canvas::Canvas& image = OLED::main;

		const float norm = getValue() / 5000.0f;

		constexpr int32_t x_padding = 4;
		const uint8_t width = slot.width - x_padding * 2;

		int32_t start_x = slot.start_x + x_padding;
		int32_t end_x = start_x + width - 1;
		int32_t start_y = slot.start_y + kHorizontalMenuSlotYOffset;
		int32_t end_y = slot.start_y + slot.height - 6;

		int32_t pw_min_x = start_x + 2;
		int32_t pw_max_x = start_x + width / 2;
		int32_t pw_width = pw_max_x - pw_min_x;
		int32_t pw_x = pw_max_x - pw_width * norm;

		image.drawVerticalLine(start_x, start_y, end_y);
		image.drawHorizontalLine(start_y, start_x, pw_x);
		image.drawVerticalLine(pw_x, start_y, end_y);
		image.drawHorizontalLine(end_y, pw_x, end_x);
	}

private:
	void updateDisplayValue() {
		if (controlsSaws()) {
			setValue(dsp::Supersaw::numSawsFromPulseWidth(rawValue_));
			return;
		}
		setValue((editingDrum() || controlsMix()) ? drumDecayHundredths(rawValue_) : pulseWidthHundredths(rawValue_));
	}
	int32_t rawValue_ = 0;
};

} // namespace deluge::gui::menu_item::osc
