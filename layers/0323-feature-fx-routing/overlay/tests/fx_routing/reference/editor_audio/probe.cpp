// Host probe for the real routing editor. The playback harness supplies its
// audio fixtures; its own entry point is not used here.
#define main playbackReferenceMain
#include "../clip_playback/render.cpp"
#undef main
#include "gui/ui/fx_routing_editor.h"
#include "gui/ui/sound_editor.h"
#include "hid/buttons.h"
#include "model/action/action_logger.h"
#ifdef FX_MENU_NAVIGATION_TEST
extern bool fxMenuAllowed;
#endif
#ifdef FX_CABLE_HIGHLIGHT_TEST
extern int fxEditorCloseCount;
extern bool fxShiftHeld;
extern int fxTickClears;
#endif
#ifdef FX_PAD_MOVEMENT_TEST
struct FxEditorPadProbe {
	static uint8_t page() { return fxRoutingEditor.page_; }
	static bool held() { return fxRoutingEditor.padSelection_.held(); }
	static bool pending() { return fxRoutingEditor.connectionPending(); }
	static int browse() { return fxRoutingEditor.browsedCable(); }
	static int selected() { return fxRoutingEditor.state_.selectedCable(); }
	static int cableCount() { return fxRoutingEditor.state_.draft().cableCount; }
	static bool cableActions() { return fxRoutingEditor.mode_ == FxRoutingEditor::Mode::CableActions; }
};
#endif
#ifdef FX_CATEGORY_NAVIGATION_TEST
struct FxEditorCategoryProbe {
	static bool open(const deluge::fx_routing::Patch& patch) { return fxRoutingEditor.state_.open(patch); }
	static uint8_t category() { return fxRoutingEditor.category_; }
	static uint16_t firstModule() { return fxRoutingEditor.availableModule(0); }
};
#endif

int main() {
	using namespace deluge::fx_routing;
	runtimeFeatureSettings.set(RuntimeFeatureSettingType::NLFXRouting, RuntimeFeatureStateToggle::On);
	auto* song = new Song;
	auto* output = new AudioOutput;
	auto* clip = new AudioClip;
	song->addOutput(output, false);
	ENTER_CRITICAL_SECTION();
	output->setFxRoutingModeLocked(RoutingMode::Graph);
	EXIT_CRITICAL_SECTION();
	clip->output = output;
	song->setCurrentClip(clip);
	currentSong = song;
	if (!fxRoutingEditor.opened()) return 1;
#ifdef FX_CABLE_HIGHLIGHT_TEST
	RGB cablePads[kDisplayHeight][kDisplayWidth + kSideBarWidth]{};
	uint8_t cableOccupancy[kDisplayHeight][kDisplayWidth + kSideBarWidth]{};
	auto cableBrightness = [](RGB value) { return int(value.r) + value.g + value.b; };
#ifdef FX_PAD_MOVEMENT_TEST
	auto tap = [](int x, int y, bool shift = false) {
		fxShiftHeld = shift;
		fxRoutingEditor.padAction(x, y, 127);
		fxShiftHeld = false;
		fxRoutingEditor.padAction(x, y, 0);
	};
	auto back = [] { fxRoutingEditor.buttonAction(deluge::hid::button::BACK, true, false); };
	uint32_t cols = ~0u, rows = ~0u;
	if (!fxTickClears || !fxRoutingEditor.getGreyoutColsAndRows(&cols, &rows) || cols || rows) return 112;
	auto button = [](deluge::hid::Button b) {
		fxRoutingEditor.buttonAction(b, true, false);
		fxRoutingEditor.buttonAction(b, false, false);
	};
	const int count = FxEditorPadProbe::cableCount();
	tap(0, 7);
	button(deluge::hid::button::SAVE);
	if (FxEditorPadProbe::cableCount() != count) return 113;
	back();
	for (bool useMenu : {false, true}) {
		fxRoutingEditor.padAction(0, 7, 127);
		fxRoutingEditor.padAction(1, 6, 127);
		if (FxEditorPadProbe::selected() < 0) return 114;
		if (useMenu) {
			button(deluge::hid::button::SELECT_ENC);
			if (!FxEditorPadProbe::cableActions()) return 115;
			button(deluge::hid::button::SELECT_ENC);
		}
		else button(deluge::hid::button::SAVE);
		fxRoutingEditor.padAction(1, 6, 0);
		fxRoutingEditor.padAction(0, 7, 0);
		if (FxEditorPadProbe::cableCount() != count - 1 || FxEditorPadProbe::selected() >= 0) return 116;
		// Opening and cancelling the grid actions must not reset the graph.
		button(deluge::hid::button::SELECT_ENC);
		back();
		if (FxEditorPadProbe::cableCount() != count - 1) return 122;
		fxRoutingEditor.resetGraph(false);
		if (FxEditorPadProbe::cableCount() != count) return 117;
	}
	std::puts("Cursor clear, grid dimming override, second-down cable selection and both delete paths passed");
	auto publishedCount = [&] {
		ENTER_CRITICAL_SECTION();
		auto* owner = output->routingOwnerLocked();
		const int n = owner ? owner->state().patch().cableCount : -1;
		EXIT_CRITICAL_SECTION();
		return n;
	};
	for (int side = 0; side < 2; ++side) {
		tap(side, 7, true);
		tap(side + 1, 6);
		button(deluge::hid::button::SAVE);
		if (publishedCount() != count - side - 1) return 118;
	}
	actionLogger.undo();
	if (publishedCount() != count - 1) return 119;
	actionLogger.redo();
	if (publishedCount() != count - 2) return 120;
	fxRoutingEditor.resetGraph(true);
	if (publishedCount() != 0) return 123;
	actionLogger.undo();
	if (publishedCount() != count - 2) return 124;
	fxRoutingEditor.resetGraph(false);
	if (publishedCount() != count) return 121;
	std::puts("Removing both IN cables published the disconnected graph, Undo/Redo and reset passed");
	tap(0, 7, true);
	if (!FxEditorPadProbe::pending() || FxEditorPadProbe::held()) return 101;
	fxRoutingEditor.timerCallback();
	fxRoutingEditor.renderMainPads(0xff, cablePads, cableOccupancy, false);
	if (cableBrightness(cablePads[7][0]) || !cableBrightness(cablePads[6][1])) return 122;
	fxRoutingEditor.timerCallback();
	fxRoutingEditor.renderMainPads(0xff, cablePads, cableOccupancy, false);
	if (!cableBrightness(cablePads[7][0])) return 123;
	fxRoutingEditor.verticalEncoderAction(1, false);
	fxRoutingEditor.verticalEncoderAction(-1, false);
	tap(1, 6);
	if (FxEditorPadProbe::pending() || FxEditorPadProbe::selected() < 0) return 102;
	back();
	tap(0, 7, true);
	back();
	if (FxEditorPadProbe::pending() || fxEditorCloseCount) return 103;
	tap(9, 3, true);
	tap(kDisplayWidth + 1, 0);
	if (FxEditorPadProbe::page() != 7 || !FxEditorPadProbe::pending()) return 107;
	tap(kDisplayWidth, 4);
	if (FxEditorPadProbe::page() != 7) return 108;
	tap(kDisplayWidth + 1, 6);
	if (FxEditorPadProbe::page() != 1 || !FxEditorPadProbe::pending()) return 109;
	tap(14, 7);
	if (FxEditorPadProbe::selected() < 0) return 104;
	button(deluge::hid::button::SAVE);
	if (publishedCount() != count - 1) return 124;
	tap(14, 7, true);
	tap(kDisplayWidth + 1, 7);
	tap(9, 3);
	if (publishedCount() != count || FxEditorPadProbe::selected() < 0) return 125;
	back();
	tap(kDisplayWidth + 1, 6);
	std::puts("Deleted and reconnected a cable across pages in reverse pad order");
	tap(14, 7);
	int first = FxEditorPadProbe::browse();
	fxRoutingEditor.selectEncoderAction(1);
	if (first < 0 || FxEditorPadProbe::browse() < 0 || FxEditorPadProbe::browse() == first) return 105;
	fxRoutingEditor.selectEncoderAction(-1);
	if (FxEditorPadProbe::browse() != first || FxEditorPadProbe::selected() >= 0) return 106;
	back();
	fxRoutingEditor.verticalEncoderAction(-1, false);
	std::puts("Shift latch, sidebar navigation, cancellation and read-only connection paging passed");
	auto custom = RoutingState::defaultPatch();
	custom.cables[0].gainMilliDb = -6000;
	if (!fxRoutingEditor.loadPreset(custom)) return 110;
	tap(kDisplayWidth + 1, 0);
	// Confirm opens a fresh editor before applying the selected reset.
	if (!fxRoutingEditor.opened()) return 125;
	fxRoutingEditor.resetGraph(false);
	ENTER_CRITICAL_SECTION();
	auto* restored = output->routingOwnerLocked();
	const bool reset = restored && restored->state().patch().cables[0].gainMilliDb == 0;
	EXIT_CRITICAL_SECTION();
	if (!reset || FxEditorPadProbe::page() != 0) return 111;
	std::puts("Reset restored default cable gain and returned to the first grid page");
#endif
	// Select the existing Input L → Saturation L cable with both pads.
	fxRoutingEditor.padAction(0, 7, 127);
	fxRoutingEditor.padAction(1, 6, 127);
	fxRoutingEditor.padAction(0, 7, 0);
	fxRoutingEditor.padAction(1, 6, 0);
#ifndef FX_CABLE_BACK_TEST
	fxRoutingEditor.renderMainPads(0xff, cablePads, cableOccupancy, false);
	if (cableBrightness(cablePads[7][0]) <= cableBrightness(cablePads[7][1])) {
		std::puts("Selected cable source is not highlighted"); return 75;
	}
	if (cableBrightness(cablePads[6][1]) <= cableBrightness(cablePads[6][2])) {
		std::puts("Selected cable destination is not highlighted"); return 76;
	}
	auto peak = [](RGB value) { return std::max({value.r, value.g, value.b}); };
	if (peak(cablePads[7][0]) != 255 || peak(cablePads[6][1]) != 255
	    || peak(cablePads[6][2]) != 48 || peak(cablePads[7][1]) != 48 || peak(cablePads[7][6]) != 0) return 77;
	fxRoutingEditor.renderSidebar(0xff, cablePads, cableOccupancy);
	if (peak(cablePads[7][kDisplayWidth + 1]) != 255 || peak(cablePads[6][kDisplayWidth + 1]) != 48) return 84;
#endif
	// Select again and release the destination before the source.
	fxRoutingEditor.padAction(0, 7, 127);
	fxRoutingEditor.padAction(1, 6, 127);
	fxRoutingEditor.padAction(1, 6, 0);
	fxRoutingEditor.padAction(0, 7, 0);
#ifndef FX_CABLE_BACK_TEST
	fxRoutingEditor.renderMainPads(0xff, cablePads, cableOccupancy, false);
	if (cableBrightness(cablePads[7][0]) <= cableBrightness(cablePads[7][1])
	    || cableBrightness(cablePads[6][1]) <= cableBrightness(cablePads[6][2])) return 78;
#endif
	// Select existing Mod FX Grain → Reverb Bus across pages.
	fxRoutingEditor.padAction(9, 3, 127);
	fxRoutingEditor.padAction(9, 3, 0);
	fxRoutingEditor.verticalEncoderAction(1, false);
	fxRoutingEditor.padAction(14, 7, 127);
	fxRoutingEditor.padAction(14, 7, 0);
#ifndef FX_CABLE_BACK_TEST
	fxRoutingEditor.renderMainPads(0xff, cablePads, cableOccupancy, false);
	if (cableBrightness(cablePads[7][14]) <= cableBrightness(cablePads[6][1])) return 82;
#endif
	fxRoutingEditor.verticalEncoderAction(-1, false);
#ifndef FX_CABLE_BACK_TEST
	fxRoutingEditor.renderMainPads(0xff, cablePads, cableOccupancy, false);
	if (cableBrightness(cablePads[3][9]) <= cableBrightness(cablePads[3][8])) return 83;
#endif
	fxRoutingEditor.buttonAction(deluge::hid::button::BACK, true, false);
	if (fxEditorCloseCount) { std::puts("Back closed routing instead of deselecting the cable"); return 79; }
	fxRoutingEditor.renderMainPads(0xff, cablePads, cableOccupancy, false);
	if (cableBrightness(cablePads[3][9]) != cableBrightness(cablePads[3][8])) return 80;
	fxRoutingEditor.buttonAction(deluge::hid::button::BACK, true, false);
	if (fxEditorCloseCount != 1) return 81;
	std::puts("Selected cable highlights its endpoints and Back returns to the grid");
	return 0;
#endif
#ifdef FX_PAD_MOVEMENT_TEST
	using namespace deluge::hid::button;
	RGB pads[kDisplayHeight][kDisplayWidth + kSideBarWidth]{};
	uint8_t occupancy[kDisplayHeight][kDisplayWidth + kSideBarWidth]{};
	auto brightness = [](RGB value) { return int(value.r) + value.g + value.b; };
	// EQ Bass at x=3, row 5. Hold it and move EQ right twice.
	fxRoutingEditor.padAction(3, 2, 127);
	fxRoutingEditor.horizontalEncoderAction(1);
	fxRoutingEditor.horizontalEncoderAction(1);
	fxRoutingEditor.renderMainPads(0xff, pads, occupancy, false);
	if (brightness(pads[2][5]) <= brightness(pads[2][6])) {
		std::puts("Moved held parameter is not highlighted"); return 60;
	}
	fxRoutingEditor.horizontalEncoderAction(20); // Reject a move beyond the grid.
	fxRoutingEditor.verticalEncoderAction(1, false); // Reject overlap with Mod FX.
	fxRoutingEditor.renderMainPads(0xff, pads, occupancy, false);
	if (brightness(pads[2][5]) <= brightness(pads[2][6]) || FxEditorPadProbe::page() != 0) return 66;
	if (!FxEditorPadProbe::held()) return 61;
	// The physical release remains at the pad that was actually pressed.
	fxRoutingEditor.padAction(3, 2, 0);
	if (FxEditorPadProbe::held()) return 62;
	fxRoutingEditor.renderMainPads(0xff, pads, occupancy, false);
	if (brightness(pads[2][5]) <= brightness(pads[2][6])) return 70;
	// A first touch at the moved location selects; a second opens the menu.
	fxRoutingEditor.padAction(5, 2, 127);
	fxRoutingEditor.padAction(5, 2, 0);
	if (fxRoutingEditor.nativeParameterOpen()) return 63;
	fxRoutingEditor.padAction(5, 2, 127);
	fxRoutingEditor.padAction(5, 2, 0);
	if (!fxRoutingEditor.nativeParameterOpen()) return 64;
	fxRoutingEditor.buttonAction(BACK, true, false);
	// An endpoint follows the same repeated movement and original release.
	fxRoutingEditor.padAction(3, 2, 127);
	fxRoutingEditor.horizontalEncoderAction(1);
	fxRoutingEditor.horizontalEncoderAction(1);
	fxRoutingEditor.renderMainPads(0xff, pads, occupancy, false);
	if (brightness(pads[2][5]) <= brightness(pads[2][6])) return 67;
	fxRoutingEditor.horizontalEncoderAction(20);
	fxRoutingEditor.verticalEncoderAction(1, false);
	fxRoutingEditor.renderMainPads(0xff, pads, occupancy, false);
	if (brightness(pads[2][5]) <= brightness(pads[2][6]) || FxEditorPadProbe::page() != 0) return 68;
	fxRoutingEditor.padAction(3, 2, 0);
	if (FxEditorPadProbe::held()) return 69;
	fxRoutingEditor.renderMainPads(0xff, pads, occupancy, false);
	if (brightness(pads[2][5]) <= brightness(pads[2][6])) return 71;
	fxRoutingEditor.verticalEncoderAction(1, false);
	if (FxEditorPadProbe::page() != 1) return 65;
	std::puts("Moved held parameter stays bright; original release and repeat-tap behavior pass");
	return 0;
#endif
#ifdef FX_CATEGORY_NAVIGATION_TEST
	using namespace deluge::hid::button;
	// Seed only the editor's draft; no route or history is published. Removing
	// the bus makes Audio I/O available; the Sound default also lacks the two
	// pre-voice processors, so Effects is available in the Audio editor.
	auto withoutBus = [](Patch patch) {
		uint8_t n = 0;
		for (uint8_t i = 0; i < patch.moduleCount; ++i)
			if (patch.modules[i].id != kReverbBusId) patch.modules[n++] = patch.modules[i];
		patch.moduleCount = n; n = 0;
		for (uint8_t i = 0; i < patch.cableCount; ++i)
			if (patch.cables[i].from.module != kReverbBusId && patch.cables[i].to.module != kReverbBusId)
				patch.cables[n++] = patch.cables[i];
		patch.cableCount = n;
		return patch;
	};
	auto checkCategory = [&](const Patch& patch, int initialOffset, uint8_t expectedCategory) {
		if (!FxEditorCategoryProbe::open(patch)) { std::puts("Category fixture rejected its draft"); return false; }
		fxRoutingEditor.padAction(12, 0, 127);
		fxRoutingEditor.padAction(12, 0, 0);
		fxRoutingEditor.selectEncoderAction(initialOffset);
		fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
		if (FxEditorCategoryProbe::category() != expectedCategory) { std::puts("Initial category selection failed"); return false; }
		fxRoutingEditor.buttonAction(BACK, true, false);
		fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
		if (FxEditorCategoryProbe::category() != expectedCategory) { std::puts("Back lost the selected category"); return false; }
		const auto expectedModule = expectedCategory == 1 ? kReverbBusId : kSaturationId;
		if (FxEditorCategoryProbe::firstModule() != expectedModule) { std::puts("Restored category opened wrong modules"); return false; }
		fxRoutingEditor.buttonAction(BACK, true, false);
		fxRoutingEditor.buttonAction(BACK, true, false);
		return true;
	};
	if (!checkCategory(withoutBus(RoutingState::defaultPatch(RoutingState::Domain::Sound)), 1, 1)) return 50;
	if (!checkCategory(withoutBus(RoutingState::defaultPatch()), 0, 1)) return 51;
	if (!checkCategory(RoutingState::defaultPatch(RoutingState::Domain::Sound), 0, 0)) return 52;
	// If the old category is filtered out, Back must select the remaining one.
	if (!FxEditorCategoryProbe::open(withoutBus(RoutingState::defaultPatch(RoutingState::Domain::Sound)))) return 53;
	fxRoutingEditor.padAction(12, 0, 127);
	fxRoutingEditor.padAction(12, 0, 0);
	fxRoutingEditor.selectEncoderAction(1);
	fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
	if (FxEditorCategoryProbe::category() != 1) return 54;
	if (!FxEditorCategoryProbe::open(RoutingState::defaultPatch(RoutingState::Domain::Sound))) return 55;
	fxRoutingEditor.buttonAction(BACK, true, false);
	fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
	if (FxEditorCategoryProbe::category() != 0 || FxEditorCategoryProbe::firstModule() != kSaturationId) return 56;
	std::puts("Module browser Back restores the selected available category");
	return 0;
#endif
#ifdef FX_MENU_NAVIGATION_TEST
	using namespace deluge::hid::button;
	// Select EQ's input, then choose Edit from the module actions menu.
	fxRoutingEditor.padAction(1, 2, 127);
	fxRoutingEditor.padAction(1, 2, 0);
	fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
	fxMenuAllowed = false;
	fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
	if (fxRoutingEditor.nativeParameterOpen()) return 39;
	fxMenuAllowed = true; // Refusal must leave Module Actions selected.
	fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
	if (!fxRoutingEditor.nativeParameterOpen()) return 30;
	// Nested native menus remain open until the parent depth is reached.
	++soundEditor.navigationDepth;
	fxRoutingEditor.buttonAction(BACK, true, false);
	if (!fxRoutingEditor.nativeParameterOpen()) return 31;
	fxRoutingEditor.buttonAction(BACK, true, false);
	if (fxRoutingEditor.nativeParameterOpen()) return 32;
	// Select again must reopen Edit: Back returned to Module Actions, not Grid.
	fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
	if (!fxRoutingEditor.nativeParameterOpen()) return 33;
	fxRoutingEditor.buttonAction(SELECT_ENC, false, false); // Native Select closes the menu.
	if (fxRoutingEditor.nativeParameterOpen()) return 37;
	fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
	if (!fxRoutingEditor.nativeParameterOpen()) return 38;
	fxRoutingEditor.buttonAction(BACK, true, false);
	// Cancel a module color preview and return to the Color action.
	fxRoutingEditor.selectEncoderAction(3);
	fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
	fxRoutingEditor.selectEncoderAction(1);
	fxRoutingEditor.buttonAction(BACK, true, false);
	fxRoutingEditor.selectEncoderAction(-3);
	fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
	if (!fxRoutingEditor.nativeParameterOpen()) return 40;
	fxRoutingEditor.buttonAction(BACK, true, false);
	fxRoutingEditor.buttonAction(BACK, true, false); // Return to Grid.
	// Input enters Color directly; cancelling must return to the Grid.
	fxRoutingEditor.padAction(0, 7, 127);
	fxRoutingEditor.padAction(0, 7, 0);
	fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
	fxRoutingEditor.buttonAction(BACK, true, false);
	// Output uses the same direct Color entry and must also return to Grid.
	fxRoutingEditor.padAction(14, 7, 127);
	fxRoutingEditor.padAction(14, 7, 0);
	fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
	fxRoutingEditor.buttonAction(BACK, true, false);
	fxRoutingEditor.padAction(1, 2, 127);
	fxRoutingEditor.padAction(1, 2, 0);
	fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
	fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
	if (!fxRoutingEditor.nativeParameterOpen()) return 41;
	fxRoutingEditor.buttonAction(BACK, true, false);
	fxRoutingEditor.buttonAction(BACK, true, false);
	// Directly double-tapping a parameter must instead return to Grid.
	fxRoutingEditor.padAction(3, 2, 127);
	fxRoutingEditor.padAction(3, 2, 0);
	fxRoutingEditor.padAction(3, 2, 127);
	fxRoutingEditor.padAction(3, 2, 0);
	if (!fxRoutingEditor.nativeParameterOpen()) return 34;
	fxRoutingEditor.buttonAction(BACK, true, false);
	if (fxRoutingEditor.nativeParameterOpen()) return 35;
	fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
	if (fxRoutingEditor.nativeParameterOpen()) return 36;
	fxRoutingEditor.buttonAction(BACK, true, false); // Close Root Actions.
	// Confirm a real color change remains possible after direct Input entry.
	fxRoutingEditor.padAction(0, 7, 127);
	fxRoutingEditor.padAction(0, 7, 0);
	fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
	fxRoutingEditor.selectEncoderAction(1);
	fxRoutingEditor.buttonAction(SELECT_ENC, true, false);
	ENTER_CRITICAL_SECTION();
	auto* checkedOwner = output->routingOwnerLocked();
	const auto color = checkedOwner ? checkedOwner->state().patch().modules[0].color : 0;
	EXIT_CRITICAL_SECTION();
	if (color != 1) return 42;
	std::puts("Native and Color navigation return to their entry points; Input color confirmation succeeds");
	return 0;
#endif
	ENTER_CRITICAL_SECTION();
	auto* owner = output->routingOwnerLocked();
	const bool online = owner && owner->targetInSongLocked(song) == output;
	Patch before = owner ? owner->state().patch() : Patch{};
	EXIT_CRITICAL_SECTION();
	if (!online) return 2;
	auto after = before;
	after.cables[0].gainMilliDb = -6000;
	if (!fxRoutingEditor.loadPreset(after) || !actionLogger.firstAction[BEFORE]) return 3;
	ENTER_CRITICAL_SECTION();
	const bool edited = owner->state().patch().cables[0].gainMilliDb == -6000;
	EXIT_CRITICAL_SECTION();
	if (!edited) return 4;
	// Existing cable: hold INPUT L OUT and SATURATION L IN together.
	fxRoutingEditor.padAction(0, 7, 127);
	fxRoutingEditor.padAction(1, 6, 127);
	fxRoutingEditor.padAction(0, 7, 0);
	fxRoutingEditor.padAction(1, 6, 0);
	fxRoutingEditor.selectEncoderAction(1);
	auto* gainAction = actionLogger.firstAction[BEFORE];
	fxRoutingEditor.selectEncoderAction(1);
	ENTER_CRITICAL_SECTION();
	const int32_t adjustedGain = owner->state().patch().cables[0].gainMilliDb;
	EXIT_CRITICAL_SECTION();
	if (!gainAction || actionLogger.firstAction[BEFORE] != gainAction || adjustedGain == -6000) return 10;
	actionLogger.undo();
	ENTER_CRITICAL_SECTION();
	const bool undone = owner->state().patch().cables[0].gainMilliDb == -6000;
	EXIT_CRITICAL_SECTION();
	if (!undone || !actionLogger.firstAction[AFTER]) return 5;
	actionLogger.redo();
	ENTER_CRITICAL_SECTION();
	const bool redone = owner->state().patch().cables[0].gainMilliDb == adjustedGain;
	EXIT_CRITICAL_SECTION();
	if (!redone) return 6;
	// Resynchronize the view after invoking the mocked logger directly.
	fxRoutingEditor.routingChangedByUndo();
	auto failed = after;
	failed.cables[0].gainMilliDb = -12000;
	fx_test_fail_allocation = fx_test_allocations + 1;
	const bool unexpectedlyApplied = fxRoutingEditor.loadPreset(failed);
	fx_test_fail_allocation = -1;
	ENTER_CRITICAL_SECTION();
	const bool unchanged = owner->state().patch().cables[0].gainMilliDb == adjustedGain;
	EXIT_CRITICAL_SECTION();
	if (unexpectedlyApplied || !unchanged) return 7;
	auto* beforeCancel = actionLogger.firstAction[BEFORE];
	fxRoutingEditor.padAction(13, 0, 127); // Empty pad opens the module browser.
	fxRoutingEditor.padAction(13, 0, 0);
	fxRoutingEditor.buttonAction(deluge::hid::button::BACK, true, false);
	if (actionLogger.firstAction[BEFORE] != beforeCancel) return 11;
	if (song->removeOutputFromMainList(output, false) != 0) return 8;
	if (fxRoutingEditor.loadPreset(failed)) return 9;
	clip->output = nullptr;
	delete output;
	if (fxRoutingEditor.loadPreset(failed)) return 12;
	auto* retainedAction = actionLogger.firstAction[BEFORE];
	actionLogger.undo();
	if (actionLogger.firstAction[BEFORE] != retainedAction) return 13;
	std::puts("Audio editor attach, graph edit, gain coalescing, mocked Undo/Redo, refusal, cancel, unlink and removal passed");
	return 0;
}
