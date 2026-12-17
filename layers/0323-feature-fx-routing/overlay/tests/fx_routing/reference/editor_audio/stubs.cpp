// The three editor-owned menus are constructed at startup but must not be
// entered by this fixture. Every operation on them fails closed.
#include "gui/menu_item/horizontal_menu.h"
#include "gui/ui/ui.h"
#include "gui/ui/sound_editor.h"
#include "gui/ui/fx_routing_preset.h"
#include "hid/display/display.h"
#include "memory/general_memory_allocator.h"
#include "model/action/action_logger.h"
#include "model/consequence/consequence_fx_routing.h"
#include "processing/sound/sound.h"
#include "storage/flash_storage.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <sys/mman.h>
#undef vsnprintf
#include "model/instrument/kit.h"
deluge::fx_routing::AudioRoutingRegistry& Kit::kitRoutingOwnerRegistry() { std::abort(); }
uint32_t Kit::kitRoutingDelayRateSnapshot(Song*) { std::abort(); }

namespace {
[[noreturn]] void unsupportedMenu() { std::abort(); }
}

UI::UI() : oledShowsUIUnderneath(false) {}
void UI::graphicsRoutine() { unsupportedMenu(); }
void UI::modButtonAction(uint8_t, bool) { unsupportedMenu(); }
void UI::modEncoderAction(int32_t, int32_t) { unsupportedMenu(); }
void UI::modEncoderButtonAction(uint8_t, bool) { unsupportedMenu(); }
void UI::displayOrLanguageChanged() { unsupportedMenu(); }
#ifdef FX_CABLE_HIGHLIGHT_TEST
int fxEditorCloseCount = 0;
void UI::close() { ++fxEditorCloseCount; }
#else
void UI::close() {}
#endif
void changeRootUI(UI*) {}
bool isUIOpen(UI*) { return true; }
void uiNeedsRendering(UI*, uint32_t, uint32_t) {}
void renderUIsForOled() {}

namespace {
class FixtureDisplay final : public deluge::hid::Display {
public:
	FixtureDisplay() : Display(deluge::hid::DisplayType::OLED) {}
	constexpr size_t getNumBrowserAndMenuLines() override { return 4; }
	void displayPopup(const char*, int8_t, bool, uint8_t, int32_t, PopupType) override { ++popups; }
	void popupText(const char*, PopupType) override { ++popups; }
	void popupTextTemporary(const char*, PopupType) override { ++popups; }
	void cancelPopup() override {}
	void freezeWithError(const char*) override { std::abort(); }
	bool isLayerCurrentlyOnTop(NumericLayer*) override { return false; }
	void displayError(Error) override { ++popups; }
	void removeWorkingAnimation() override {}
	void displayLoadingAnimationText(const char*, bool, bool) override { unsupportedMenu(); }
	void removeLoadingAnimation() override { unsupportedMenu(); }
	bool hasPopup() override { return popups != 0; }
	bool hasPopupOfType(PopupType) override { return popups != 0; }
	void consoleText(const char*) override { unsupportedMenu(); }
	void timerRoutine() override { unsupportedMenu(); }
	int popups{};
};
FixtureDisplay fixtureDisplay;
}
deluge::hid::Display* display = &fixtureDisplay;

bool sdRoutineLock = false;
#include "gui/ui_timer_manager.h"
UITimerManager uiTimerManager;
UITimerManager::UITimerManager() = default;
void UITimerManager::setTimer(TimerName which, int32_t ms) {
	if (which != TimerName::UI_SPECIFIC || ms != 300) std::abort();
}
bool fxShiftHeld = false;
int fxTickClears = 0;
namespace PadLEDs { void clearTickSquares(bool) { ++fxTickClears; } }
namespace Buttons { bool isShiftButtonPressed() { return fxShiftHeld; } }
namespace FlashStorage { MenuHighlighting accessibilityMenuHighlighting{}; }
namespace deluge::l10n {
const char* get(String) { return "fixture"; }
std::string_view getView(String) { return "fixture"; }
}
namespace deluge::fx_routing {
bool openRoutingPresetLoad(RoutingState::Domain, ValidatePresetValue, ValidateCompletePreset, AcceptPreset) { unsupportedMenu(); }
bool openRoutingPresetSave(const GraphPreset&, ValidateCompletePreset) { unsupportedMenu(); }
}
ModelStackWithThreeMainThings* SoundEditor::getCurrentModelStack(void*) { unsupportedMenu(); }
bool SoundEditor::editingKitAffectEntire() const { unsupportedMenu(); }
void SoundEditor::renderOLED(deluge::hid::display::oled_canvas::Canvas&) { unsupportedMenu(); }
#ifndef FX_MENU_NAVIGATION_TEST
void SoundEditor::enterSubmenu(MenuItem*, MenuItem*) { unsupportedMenu(); }
void SoundEditor::goUpOneLevel() { unsupportedMenu(); }
MenuItem* SoundEditor::getCurrentMenuItem() { unsupportedMenu(); }
#else
void SoundEditor::enterSubmenu(MenuItem* item, MenuItem*) { menuItemNavigationRecord[++navigationDepth] = item; }
void SoundEditor::goUpOneLevel() { if (!navigationDepth) std::abort(); --navigationDepth; }
MenuItem* SoundEditor::getCurrentMenuItem() { return menuItemNavigationRecord[navigationDepth]; }
#endif
void SoundEditor::selectEncoderAction(int8_t) { unsupportedMenu(); }
ActionResult SoundEditor::verticalEncoderAction(int32_t, bool) { unsupportedMenu(); }
ActionResult SoundEditor::horizontalEncoderAction(int32_t) { unsupportedMenu(); }
bool Sound::attachRoutingOwnerLocked(deluge::fx_routing::SoundRoutingOwner*) { unsupportedMenu(); }
uint32_t Sound::routingRetirementGeneration() { unsupportedMenu(); }
bool Sound::routingRetirementGenerationIsCurrent(uint32_t) { unsupportedMenu(); }
uint32_t Sound::routingDelayRateSnapshot() const { unsupportedMenu(); }

#include "hid/display/oled.h"
deluge::hid::display::oled_canvas::Canvas deluge::hid::display::OLED::main;
namespace deluge::hid::display::oled_canvas {
void Canvas::drawScreenTitle(std::string_view, bool) { unsupportedMenu(); }
void Canvas::drawString(std::string_view, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, bool) { unsupportedMenu(); }
void Canvas::drawVerticalLine(int32_t, int32_t, int32_t) { unsupportedMenu(); }
void Canvas::drawHorizontalLine(int32_t, int32_t, int32_t) { unsupportedMenu(); }
void Canvas::invertAreaRounded(int32_t, int32_t, int32_t, int32_t, BorderRadius) { unsupportedMenu(); }
void Canvas::drawStringCentered(const char*, int32_t, int32_t, int32_t, int32_t, int32_t) { unsupportedMenu(); }
}

extern "C" int snprintf_(char* buffer, size_t size, const char* format, ...) {
	va_list args;
	va_start(args, format);
	const int result = std::vsnprintf(buffer, size, format, args);
	va_end(args);
	return result;
}

// The editor takes these addresses but Audio-only tests never enter the menus
// or Sound editor. Inaccessible pages trap accidental use instead of silently
// emulating unrelated firmware objects.
#define GUARDED_OBJECT(name) \
	alignas(16384) unsigned char guard_##name[16384] __asm__("_" #name) = {}; \
	__attribute__((constructor)) static void protect_##name() { \
		if (mprotect(guard_##name, sizeof(guard_##name), PROT_NONE)) std::abort(); \
	}
extern "C" {
GUARDED_OBJECT(bassFreqMenu) GUARDED_OBJECT(bassMenu) GUARDED_OBJECT(bitcrushMenu)
GUARDED_OBJECT(clippingMenu) GUARDED_OBJECT(delayFeedbackMenu) GUARDED_OBJECT(delayMenu)
GUARDED_OBJECT(delayRateMenu)
GUARDED_OBJECT(audioCompMenu) GUARDED_OBJECT(globalLevelMenu) GUARDED_OBJECT(globalPanMenu)
GUARDED_OBJECT(threshold) GUARDED_OBJECT(volumeMenu) GUARDED_OBJECT(panMenu)
#ifndef FX_MENU_NAVIGATION_TEST
GUARDED_OBJECT(eqMenu)
#endif
GUARDED_OBJECT(globalDelayFeedbackMenu)
GUARDED_OBJECT(globalDelayMenu) GUARDED_OBJECT(globalDelayRateMenu) GUARDED_OBJECT(globalHPFFreqMenu)
GUARDED_OBJECT(globalHPFMorphMenu) GUARDED_OBJECT(globalHPFResMenu) GUARDED_OBJECT(globalLPFFreqMenu)
GUARDED_OBJECT(globalLPFMorphMenu) GUARDED_OBJECT(globalLPFResMenu) GUARDED_OBJECT(globalModFXDepthMenu)
GUARDED_OBJECT(globalModFXMenu) GUARDED_OBJECT(globalModFXRateMenu) GUARDED_OBJECT(globalReverbMenu)
GUARDED_OBJECT(globalReverbSendAmountMenu) GUARDED_OBJECT(hpfModeMenu) GUARDED_OBJECT(lpfModeMenu)
GUARDED_OBJECT(modFXDepthMenu) GUARDED_OBJECT(modFXFeedbackMenu) GUARDED_OBJECT(modFXMenu)
GUARDED_OBJECT(modFXOffsetMenu) GUARDED_OBJECT(modFXRateMenu) GUARDED_OBJECT(reverbAmountMenu)
GUARDED_OBJECT(reverbMenu) GUARDED_OBJECT(sessionView)
#ifndef FX_MENU_NAVIGATION_TEST
GUARDED_OBJECT(soundEditor)
#endif
GUARDED_OBJECT(srrMenu) GUARDED_OBJECT(stutterMenu) GUARDED_OBJECT(stutterRateMenu)
GUARDED_OBJECT(trebleFreqMenu) GUARDED_OBJECT(trebleMenu)
}
#undef GUARDED_OBJECT

#ifdef FX_MENU_NAVIGATION_TEST
SoundEditor soundEditor;
bool fxMenuAllowed = true;
deluge::gui::menu_item::HorizontalMenu eqMenu{deluge::l10n::String::STRING_FOR_EQ, {},
                                              deluge::gui::menu_item::HorizontalMenu::FIXED};
SoundEditor::SoundEditor() : UI() { navigationDepth = 0; }
bool SoundEditor::opened() { unsupportedMenu(); }
void SoundEditor::focusRegained() { unsupportedMenu(); }
void SoundEditor::displayOrLanguageChanged() { unsupportedMenu(); }
bool SoundEditor::getGreyoutColsAndRows(uint32_t*, uint32_t*) { unsupportedMenu(); }
ActionResult SoundEditor::buttonAction(deluge::hid::Button, bool, bool) { unsupportedMenu(); }
ActionResult SoundEditor::padAction(int32_t, int32_t, int32_t) { unsupportedMenu(); }
void SoundEditor::modEncoderAction(int32_t, int32_t) { unsupportedMenu(); }
void SoundEditor::modEncoderButtonAction(uint8_t, bool) { unsupportedMenu(); }
void SoundEditor::scrollFinished() { unsupportedMenu(); }
bool SoundEditor::renderMainPads(uint32_t, RGB (*)[kDisplayWidth + kSideBarWidth],
                                 uint8_t (*)[kDisplayWidth + kSideBarWidth], bool) { unsupportedMenu(); }
ActionResult SoundEditor::timerCallback() { unsupportedMenu(); }
ActionResult SoundEditor::exitCompletely() { unsupportedMenu(); }
bool SoundEditor::pcReceivedForMidiLearn(MIDICable&, int32_t, int32_t) { unsupportedMenu(); }
bool SoundEditor::noteOnReceivedForMidiLearn(MIDICable&, int32_t, int32_t, int32_t) { unsupportedMenu(); }
#endif

// This is deliberately not the firmware ActionLogger. It only models the
// editor's detached-action contract and one Undo/Redo pair.
ActionLogger actionLogger;
ActionLogger::ActionLogger() : firstAction{} {}
Action::Action(ActionType actionType)
    : type(actionType), openForAdditions(false), nextAction(nullptr), firstConsequence(nullptr),
      firstParamConsequence(nullptr), clipStates(nullptr) {}
Action* ActionLogger::prepareRoutingAction(Consequence* consequence) {
	void* memory = GeneralMemoryAllocator::get().allocExternal(sizeof(Action));
	if (!memory) return nullptr;
	auto* action = new (memory) Action(ActionType::PARAM_UNAUTOMATED_VALUE_CHANGE);
	action->firstConsequence = consequence;
	return action;
}
void ActionLogger::commitRoutingAction(Action* action) {
	action->nextAction = firstAction[BEFORE];
	firstAction[BEFORE] = action;
}
void ActionLogger::updateAction(Action*) {}
void Action::prepareForDestruction(int32_t, Song*) {
	if (firstConsequence) {
		auto* consequence = static_cast<ConsequenceFxRouting*>(firstConsequence);
		consequence->~ConsequenceFxRouting();
		delugeDealloc(consequence);
		firstConsequence = nullptr;
	}
}
static bool applyHistory(ConsequenceFxRouting& route, TimeType time) {
	if (route.prepareReversion(time) != Error::NONE) return false;
	ENTER_CRITICAL_SECTION();
	const auto result = route.commitPreparedReversionLocked();
	EXIT_CRITICAL_SECTION();
	if (result == Error::NONE) route.publishPresetValues(time);
	route.discardPreparedReversion();
	if (result != Error::NONE) return false;
	if (route.revert(time, nullptr) != Error::NONE) std::abort();
	return true;
}
void ActionLogger::undo() {
	auto* action = firstAction[BEFORE];
	if (!action) return;
	auto* consequence = static_cast<ConsequenceFxRouting*>(action->firstConsequence);
	if (!applyHistory(*consequence, BEFORE)) return;
	firstAction[BEFORE] = action->nextAction;
	action->nextAction = firstAction[AFTER];
	firstAction[AFTER] = action;
}
void ActionLogger::redo() {
	auto* action = firstAction[AFTER];
	if (!action) return;
	auto* consequence = static_cast<ConsequenceFxRouting*>(action->firstConsequence);
	if (!applyHistory(*consequence, AFTER)) return;
	firstAction[AFTER] = action->nextAction;
	action->nextAction = firstAction[BEFORE];
	firstAction[BEFORE] = action;
}

MenuPermission MenuItem::checkPermissionToBeginSession(ModControllableAudio*, int32_t, MultiRange**) {
#ifdef FX_MENU_NAVIGATION_TEST
	return fxMenuAllowed ? MenuPermission::YES : MenuPermission::NO;
#else
	unsupportedMenu();
#endif
}
void MenuItem::endSession() { unsupportedMenu(); }
void MenuItem::learnCC(MIDICable&, int32_t, int32_t, int32_t) { unsupportedMenu(); }
void MenuItem::renderOLED() { unsupportedMenu(); }
void MenuItem::drawName() { unsupportedMenu(); }
void MenuItem::renderSubmenuItemTypeForOled(int32_t) { unsupportedMenu(); }
void MenuItem::updatePadLights() { unsupportedMenu(); }

namespace deluge::gui::menu_item {
void Submenu::beginSession(MenuItem*) { unsupportedMenu(); }
void Submenu::updateDisplay() { unsupportedMenu(); }
void Submenu::selectEncoderAction(int32_t) { unsupportedMenu(); }
MenuItem* Submenu::selectButtonPress() {
#ifdef FX_MENU_NAVIGATION_TEST
	return nullptr;
#else
	unsupportedMenu();
#endif
}
ActionResult Submenu::buttonAction(hid::Button, bool, bool) { unsupportedMenu(); }
void Submenu::unlearnAction() { unsupportedMenu(); }
bool Submenu::usesAffectEntire() { unsupportedMenu(); }
bool Submenu::allowsLearnMode() { unsupportedMenu(); }
void Submenu::learnKnob(MIDICable*, int32_t, int32_t, int32_t) { unsupportedMenu(); }
void Submenu::learnProgramChange(MIDICable&, int32_t, int32_t) { unsupportedMenu(); }
bool Submenu::learnNoteOn(MIDICable&, int32_t, int32_t) { unsupportedMenu(); }
void Submenu::renderInHorizontalMenu(const SlotPosition&) { unsupportedMenu(); }
void Submenu::drawPixelsForOled() { unsupportedMenu(); }
bool Submenu::focusChild(const MenuItem*) { unsupportedMenu(); }
void Submenu::updatePadLights() { unsupportedMenu(); }
MenuItem* Submenu::patchingSourceShortcutPress(PatchSource, bool) { unsupportedMenu(); }
PatchingSourceShortcutTarget Submenu::getPatchingSourceShortcutTarget(bool) const { unsupportedMenu(); }
deluge::modulation::params::Kind Submenu::getParamKind() { unsupportedMenu(); }
uint32_t Submenu::getParamIndex() { unsupportedMenu(); }

Submenu::RenderingStyle HorizontalMenu::renderingStyle() const { unsupportedMenu(); }
ActionResult HorizontalMenu::buttonAction(hid::Button, bool, bool) { unsupportedMenu(); }
void HorizontalMenu::selectEncoderAction(int32_t) { unsupportedMenu(); }
void HorizontalMenu::renderOLED() { unsupportedMenu(); }
void HorizontalMenu::beginSession(MenuItem*) { unsupportedMenu(); }
void HorizontalMenu::endSession() { unsupportedMenu(); }
bool HorizontalMenu::focusChild(const MenuItem*) {
#ifdef FX_MENU_NAVIGATION_TEST
	return true;
#else
	unsupportedMenu();
#endif
}
bool HorizontalMenu::hasItem(const MenuItem*) { unsupportedMenu(); }
bool HorizontalMenu::selectEncoderActionEditsInstrument() { unsupportedMenu(); }
void HorizontalMenu::renderMenuItems(std::span<MenuItem*>, const MenuItem*) { unsupportedMenu(); }
HorizontalMenu::Paging& HorizontalMenu::preparePaging(std::span<MenuItem*>, const MenuItem*) { unsupportedMenu(); }
void HorizontalMenu::handleInstrumentButtonPress(std::span<MenuItem*>, const MenuItem*, int32_t) { unsupportedMenu(); }
void HorizontalMenu::selectMenuItem(int32_t, int32_t) { unsupportedMenu(); }
void HorizontalMenu::switchVisiblePage(int32_t) { unsupportedMenu(); }
void HorizontalMenu::switchHorizontalMenu(int32_t, std::span<HorizontalMenu* const>) { unsupportedMenu(); }
}
