// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "dsp/drum_engine.h"
#include "gui/menu_item/formatted_title.h"
#include "gui/menu_item/source/patched_param.h"
#include "gui/menu_item/osc/drum_decay_value.h"
#include "hid/buttons.h"
#include "hid/display/oled.h"
#include "modulation/params/param_set.h"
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
			case DrumEngine::Model::Kickall: return STRING_FOR_PITCH_BEND;
			case DrumEngine::Model::SynthSnare:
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
			case DrumEngine::Model::Kickall: return STRING_FOR_SHAPE;
			case DrumEngine::Model::SynthKick:
			case DrumEngine::Model::Kick: return STRING_FOR_DRUM_TONE;
			case DrumEngine::Model::SynthSnare:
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

// Kickall uses the same bipolar range as Decay. Other models and wavetables retain integer steps.
class DrumWaveIndex : public DrumControl {
	int32_t bendRaw_ = 0;
	bool editingBend() const {
		return editingDrum() && soundEditor.currentSound->sources[0].drumModel == uint8_t(DrumEngine::Model::Kickall);
	}

public:
	using DrumControl::DrumControl;
	int32_t getMaxValue() const override { return editingBend() ? 5000 : DrumControl::getMaxValue(); }
	int32_t getFinalValue() override { return editingBend() ? bendRaw_ : DrumControl::getFinalValue(); }
	void readCurrentValue() override {
		if (!editingBend()) return DrumControl::readCurrentValue();
		bendRaw_ = soundEditor.currentParamManager->getPatchedParamSet()->getValue(getP());
		setValue(drumDecayHundredths(bendRaw_));
	}
	void selectEncoderAction(int32_t offset) override {
		if (!editingBend()) return DrumControl::selectEncoderAction(offset);
		if (!offset) return;
		const bool fine = Buttons::isButtonPressed(hid::button::SELECT_ENC);
		if (fine) Buttons::selectButtonPressUsedUp = true;
		const auto next = stepDrumDecay(bendRaw_, offset, fine);
		if (next == bendRaw_) return;
		bendRaw_ = next;
		setValue(drumDecayHundredths(next));
		Number::selectEncoderAction(offset);
	}
	void getNotificationValue(StringBuf& value) override {
		if (!editingBend()) return DrumControl::getNotificationValue(value);
		value.appendFloat(getValue() / 100.f, 2, 2);
	}
	void drawValue() override {
		if (!editingBend()) return DrumControl::drawValue();
		DEF_STACK_STRING_BUF(value, 12);
		getNotificationValue(value);
		display->setText(value, true, shouldDrawDotOnName());
	}
	void drawPixelsForOled() override {
		if (!editingBend()) return DrumControl::drawPixelsForOled();
		DEF_STACK_STRING_BUF(value, 12);
		getNotificationValue(value);
		hid::display::OLED::main.drawStringCentred(value.c_str(), OLED_MAIN_TOPMOST_PIXEL + 15, kTextSpacingX, kTextSpacingY);
	}
};

} // namespace deluge::gui::menu_item::osc
