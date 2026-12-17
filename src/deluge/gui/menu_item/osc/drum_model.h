// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "dsp/drum_detail.h"
#include "gui/menu_item/osc/drum_defaults.h"
#include "gui/menu_item/unpatched_param.h"
#include "gui/menu_item/value_scaling.h"
#include "modulation/params/drum_params.h"
#include "gui/menu_item/selection.h"
#include "hid/display/oled.h"
#include "modulation/params/param_set.h"
#include "gui/ui/sound_editor.h"
#include "processing/sound/sound.h"
#include "model/model_stack.h"
#include "modulation/automation/auto_param.h"

namespace deluge::gui::menu_item::osc {
class DrumDetail : public UnpatchedParam {
	using Model = DrumEngine::Model;
	std::string_view label;

public:
	DrumDetail(int id, std::string_view name)
	    : UnpatchedParam(l10n::String::EMPTY_STRING, id), label(name) {}
	bool isRelevant(ModControllableAudio*, int32_t) const override {
		if (!soundEditor.currentSound) return false;
		auto m = static_cast<Model>(soundEditor.currentSound->sources[0].drumModel);
		return dr1::detailApplies(m, getP());
	}
	std::string_view getName() const override { return label; }
	std::string_view getTitle() const override { return getName(); }
	bool usesAffectEntire() override { return false; }
};

class DrumPitch final : public DrumDetail {
	int32_t tuneRaw_ = 0;
	bool isTune() const { return getP() == deluge::modulation::params::UNPATCHED_DR1_KICKALL_TUNE; }

public:
	using DrumDetail::DrumDetail;
	int32_t getMinValue() const override { return -48; }
	int32_t getMaxValue() const override { return 48; }
	void readCurrentValue() override {
		const auto raw = soundEditor.currentParamManager->getUnpatchedParamSet()->getValue(getP());
		tuneRaw_ = raw;
		setValue(dr1::pitchDetent(raw));
	}
	void selectEncoderAction(int32_t offset) override {
		if (!isTune()) return DrumDetail::selectEncoderAction(offset);
		const auto next = dr1::stepKickallTune(tuneRaw_, offset);
		if (next == tuneRaw_) return;
		tuneRaw_ = next;
		setValue(dr1::pitchDetent(next));
		Number::selectEncoderAction(offset);
	}
	int32_t getFinalValue() override { return isTune() ? tuneRaw_ : dr1::pitchRaw(getValue()); }
	void getNotificationValue(StringBuf& value) override {
		if (isTune()) {
			const auto raw = soundEditor.currentParamManager->getUnpatchedParamSet()->getValue(getP());
			value.appendFloat(dr1::Kickall::tuneHz(raw * 0x1p-31f), 1, 1);
		}
		else value.appendInt(getValue());
	}
	void drawValue() override {
		DEF_STACK_STRING_BUF(value, 12);
		getNotificationValue(value);
		display->setText(value, true, shouldDrawDotOnName());
	}
	void drawPixelsForOled() override {
		DEF_STACK_STRING_BUF(value, 12);
		getNotificationValue(value);
		hid::display::OLED::main.drawStringCentred(value.c_str(), OLED_MAIN_TOPMOST_PIXEL + 15, kTextSpacingX, kTextSpacingY);
	}
	void renderInHorizontalMenu(const SlotPosition& slot) override {
		DEF_STACK_STRING_BUF(value, 12);
		getNotificationValue(value);
		hid::display::OLED::main.drawStringCentered(value, slot.start_x, slot.start_y + kHorizontalMenuSlotYOffset,
		                              kTextSmallSpacingX, kTextSmallSizeY, slot.width);
	}
};

class DrumInit final : public MenuItem {
public:
	bool isRelevant(ModControllableAudio*, int32_t) const override {
		return soundEditor.currentSound != nullptr;
	}
	std::string_view getName() const override { return "Init"; }
	std::string_view getTitle() const override { return "Init drum"; }
	// In list mode Select must run the action, not open an empty menu.
	bool shouldEnterSubmenu() override { return false; }
	bool showNotification() const override { return false; }
	MenuItem* selectButtonPress() override {
		using namespace deluge::modulation::params;
		const auto model = static_cast<DrumEngine::Model>(soundEditor.currentSound->sources[0].drumModel);
		bool skipped = false;
		bool failed = false;
		auto set = [&](Kind kind, int id, int32_t value) {
			char memory[MODEL_STACK_MAX_SIZE];
			auto* row = soundEditor.getCurrentModelStack(memory);
			auto* stack = kind == Kind::PATCHED ? row->getPatchedAutoParamFromId(id) : row->getUnpatchedAutoParamFromId(id);
			if (!stack || !stack->autoParam) {
				failed = true;
				return;
			}
			auto* param = stack->autoParam;
			if (param->isAutomated()) {
				skipped = true;
				return;
			}
			if (param->getCurrentValue() != value) {
				param->setCurrentValueInResponseToUserInput(value, stack);
				failed |= param->getCurrentValue() != value;
			}
		};
		applyDrumDefaults(model, set);
		renderUIsForOled();
		display->displayPopup(failed ? "Init failed" : skipped ? "Kept automation" : "Drum reset");
		return NO_NAVIGATION;
	}
};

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
		options.emplace_back(type == OptType::SHORT ? "SKIK" : "Synth Kick");
		options.emplace_back(type == OptType::SHORT ? "SSNR" : "Synth Snare");
		options.emplace_back(type == OptType::SHORT ? "KALL" : "Kickall");
		return options;
	}
};
}
