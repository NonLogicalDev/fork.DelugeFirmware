#include "gui/ui/scale_menu.h"
#include "extern.h"

#include "gui/menu_item/horizontal_menu.h"
#include "gui/ui/keyboard/keyboard_screen.h"
#include "gui/ui/root_ui.h"
#include "gui/views/arranger_view.h"
#include "gui/views/automation_view.h"
#include "gui/views/instrument_clip_view.h"
#include "gui/views/performance_view.h"
#include "gui/views/session_view.h"
#include "hid/buttons.h"
#include "hid/display/display.h"
#include "hid/display/oled.h"
#include "hid/led/indicator_leds.h"
#include "hid/matrix/matrix_driver.h"
#include "io/midi/device_specific/specific_midi_device.h"
#include "model/action/action_logger.h"
#include "model/clip/clip.h"
#include "model/output.h"
#include "model/song/song.h"

ScaleMenu scaleMenu;

namespace {
constexpr const char* rootNames[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
constexpr const char* filterNames[] = {"ALL", "MODES", "OTHER 7", "6 NOTE", "5 NOTE", "USER"};

// Reuse the standard horizontal menu's slots and accessibility highlighting without
// entering SoundEditor, which would take over the current view's pad handling.
class ScaleMenuItem final : public MenuItem {
public:
	ScaleMenuItem(const char* label) : label_(label) {}
	void getColumnLabel(StringBuf& label) override { label.append(label_); }
	void renderInHorizontalMenu(const SlotPosition& slot) override {
		deluge::hid::display::OLED::main.drawStringCentered(
		    value_, slot.start_x, slot.start_y + kHorizontalMenuSlotYOffset, kTextSpacingX, kTextSpacingY, slot.width);
	}
	void setValue(const char* value) { value_ = value; }

private:
	const char* label_;
	const char* value_ = "";
};

class ScaleHorizontalMenu final : public deluge::gui::menu_item::HorizontalMenu {
public:
	ScaleHorizontalMenu() : HorizontalMenu(deluge::l10n::String::EMPTY_STRING, {}, FIXED) {}
	void render(std::span<MenuItem*> items, int32_t selected) { renderMenuItems(items, items[selected]); }
};

int32_t pitchClass(int32_t note) {
	return (note % 12 + 12) % 12;
}
} // namespace

bool ScaleMenu::canOpen(bool otherButtonHeld) {
	UI* ui = getCurrentUI();
	if (!currentSong || ui != getRootUI() || currentUIMode != UI_MODE_NONE || otherButtonHeld
	    || !Buttons::isShiftButtonPressed()) {
		return false;
	}
	for (int32_t x = 0; x < kDisplayWidth + kSideBarWidth; ++x) {
		for (int32_t y = 0; y < kDisplayHeight; ++y) {
			if (matrixDriver.isPadPressed(x, y)) {
				return false;
			}
		}
	}
	if (ui == &sessionView || ui == &arrangerView || ui == &performanceView
	    || (ui == &automationView && automationView.onArrangerView)) {
		return true;
	}
	if (ui != &instrumentClipView && ui != &keyboardScreen && ui != &automationView) {
		return false;
	}
	Clip* clip = getCurrentClip();
	return clip && clip->type == ClipType::INSTRUMENT && clip->output && clip->output->type != OutputType::KIT;
}

ActionResult ScaleMenu::handleScaleButton(bool on, bool inCardRoutine, bool otherButtonHeld) {
	using Result = ScaleMenuGesture::Result;
	switch (gesture_.handle(on, canOpen(otherButtonHeld), inCardRoutine)) {
	case Result::PASS:
		return ActionResult::NOT_DEALT_WITH;
	case Result::DEFER:
		return ActionResult::REMIND_ME_OUTSIDE_CARD_ROUTINE;
	case Result::OPEN:
		// Do not replay the gesture into a different UI if opening fails.
		openUI(this);
		[[fallthrough]];
	case Result::CONSUME:
		return ActionResult::DEALT_WITH;
	}
	return ActionResult::NOT_DEALT_WITH;
}

bool ScaleMenu::opened() {
	// Scale is handled before the native Clip view sees it; dismiss its Shift shortcut colors explicitly.
	UI* root = getRootUI();
	if (root == &instrumentClipView) {
		instrumentClipView.stopShortcutOverview();
	}
	else if (root == &automationView) {
		automationView.stopShortcutOverview();
	}
	row_ = 0;
	keyboardLayoutChanged_ = false;
	focusRegained();
	return true;
}

void ScaleMenu::focusRegained() {
	indicator_leds::blinkLed(IndicatorLED::BACK);
	refresh();
}

void ScaleMenu::displayOrLanguageChanged() {
	refresh();
}

bool ScaleMenu::getGreyoutColsAndRows(uint32_t* cols, uint32_t* rows) {
	*cols = 0;
	*rows = 0;
	return true;
}

ActionResult ScaleMenu::padAction(int32_t x, int32_t y, int32_t velocity) {
	ActionResult result = getRootUI()->padAction(x, y, velocity);
	// The native gesture may open another UI. Never replace its display with this menu.
	if (getCurrentUI() == this && result != ActionResult::REMIND_ME_OUTSIDE_CARD_ROUTINE) {
		display->cancelPopup();
		refresh();
	}
	return result;
}

ActionResult ScaleMenu::verticalEncoderAction(int32_t offset, bool inCardRoutine) {
	ActionResult result = getRootUI()->verticalEncoderAction(offset, inCardRoutine);
	if (getCurrentUI() == this && result != ActionResult::REMIND_ME_OUTSIDE_CARD_ROUTINE) {
		display->cancelPopup();
		refresh();
	}
	return result;
}

void ScaleMenu::refresh() {
	indicator_leds::setLedState(IndicatorLED::SYNTH, row_ == 0);
	indicator_leds::setLedState(IndicatorLED::KIT, row_ == 1);
	indicator_leds::setLedState(IndicatorLED::MIDI, row_ == 2);
	indicator_leds::setLedState(IndicatorLED::CV, false);
	if (display->have7SEG()) {
		const char* text = row_ == 0   ? rootNames[pitchClass(currentSong->key.rootNote)]
		                   : row_ == 1 ? getScaleName(currentSong->getCurrentScale())
		                               : filterNames[static_cast<int>(filter_)];
		display->setScrollingText(text);
	}
	renderUIsForOled();
}

ActionResult ScaleMenu::buttonAction(deluge::hid::Button b, bool on, bool inCardRoutine) {
	using namespace deluge::hid::button;
	if (b == SYNTH || b == KIT || b == MIDI) {
		if (on) {
			if (inCardRoutine)
				return ActionResult::REMIND_ME_OUTSIDE_CARD_ROUTINE;
			row_ = b == SYNTH ? 0 : b == KIT ? 1 : 2;
			refresh();
		}
		return ActionResult::DEALT_WITH;
	}
	if (b == SELECT_ENC || b == BACK) {
		if (on) {
			if (inCardRoutine) {
				return ActionResult::REMIND_ME_OUTSIDE_CARD_ROUTINE;
			}
			if (b == BACK) {
				close();
			}
		}
		return ActionResult::DEALT_WITH;
	}
	// Keep ordinary transport and Shift lifecycle, but do not forward sound-editing controls.
	return b == SHIFT || b == PLAY || b == RECORD ? ActionResult::NOT_DEALT_WITH : ActionResult::DEALT_WITH;
}

void ScaleMenu::changeMode(int8_t offset) {
	NoteSet present = currentSong->notesInScaleModeClips();
	present.add(0);
	std::bitset<NUM_ALL_SCALES> available;
	for (int i = 0; i < NUM_ALL_SCALES; ++i) {
		bool enabled = i == USER_SCALE ? currentSong->hasUserScale() : !currentSong->disabledPresetScales[i];
		const NoteSet& notes = i == USER_SCALE ? currentSong->getUserScaleNotes() : presetScaleNotes[i];
		available[i] = enabled && present.scaleSize() <= notes.scaleSize()
		               && scaleMenuFilterIncludes(filter_, static_cast<Scale>(i));
	}
	if (available.none()) {
		display->displayPopup("No scales");
		return;
	}
	Scale candidate = stepScaleMenuMode(currentSong->getCurrentScale(), offset, available);
	if (candidate >= NUM_ALL_SCALES || !available[candidate]) {
		return;
	}
	// setScale can reject a request; preserve history until a genuine mutation succeeds.
	const NoteSet& target = candidate == USER_SCALE ? currentSong->getUserScaleNotes() : presetScaleNotes[candidate];
	if (target != currentSong->key.modeNotes && currentSong->setScale(candidate) != NO_SCALE) {
		actionLogger.deleteAllLogs();
		notifyScaleChanged();
	}
}

void ScaleMenu::notifyScaleChanged() {
	UI* root = getRootUI();
	if (root == &instrumentClipView || (root == &automationView && !automationView.onArrangerView)) {
		instrumentClipView.recalculateColours();
	}
	if (root == &keyboardScreen) {
		keyboardLayoutChanged_ |= keyboardScreen.refreshScaleMapping(true);
	}
	uiNeedsRendering(root);
	iterateAndCallSpecificDeviceHook(MIDICableUSBHosted::Hook::HOOK_ON_CHANGE_SCALE);
}

void ScaleMenu::selectEncoderAction(int8_t offset) {
	if (!offset || sdRoutineLock) {
		return;
	}
	if (scaleMenuNeedsReleasedPads(row_)) {
		// Native audition releases resolve against the current key. Do not remap it during a held gesture.
		bool gestureActive = currentUIMode != UI_MODE_NONE;
		for (int32_t x = 0; x < kDisplayWidth + kSideBarWidth && !gestureActive; ++x) {
			for (int32_t y = 0; y < kDisplayHeight; ++y) {
				gestureActive |= matrixDriver.isPadPressed(x, y);
			}
		}
		if (gestureActive) {
			display->displayPopup("Release pads");
			return;
		}
	}
	if (row_ == 0) {
		int32_t root = pitchClass(currentSong->key.rootNote + offset);
		if (root != pitchClass(currentSong->key.rootNote)) {
			actionLogger.deleteAllLogs();
			// Existing root selection preserves absolute notes and may infer a different mode.
			currentSong->setRootNote(root);
			notifyScaleChanged();
			// Root selection can change both the root and inferred mode on connected controllers.
			iterateAndCallSpecificDeviceHook(MIDICableUSBHosted::Hook::HOOK_ON_CHANGE_ROOT_NOTE);
		}
	}
	else if (row_ == 1) {
		changeMode(offset);
	}
	else {
		filter_ = stepScaleMenuFilter(filter_, offset);
	}
	refresh();
}

void ScaleMenu::renderOLED(deluge::hid::display::oled_canvas::Canvas& canvas) {
	canvas.clear();
	const char* title = row_ == 1                ? getScaleName(currentSong->getCurrentScale())
	                    : keyboardLayoutChanged_ ? "Song scale: In Key"
	                                             : "Song scale";
	canvas.drawScreenTitle(title, false);
	static ScaleMenuItem root("ROOT"), mode("MODE"), filter("FILT");
	static ScaleHorizontalMenu menu;
	root.setValue(rootNames[pitchClass(currentSong->key.rootNote)]);
	mode.setValue(getScaleName(currentSong->getCurrentScale()));
	filter.setValue(filterNames[static_cast<int>(filter_)]);
	MenuItem* items[] = {&root, &mode, &filter};
	menu.render(items, row_);
}
