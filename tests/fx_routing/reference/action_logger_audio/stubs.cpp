// Scoped UI services for the real ActionLogger host fixture.
#include "gui/ui/root_ui.h"
#include "gui/ui/fx_routing_editor.h"
#include "gui/ui/sound_editor.h"
#include "gui/views/arranger_view.h"
#include "gui/views/automation_view.h"
#include "gui/views/instrument_clip_view.h"
#include "gui/views/session_view.h"
#include "gui/views/timeline_view.h"
#include "gui/views/view.h"
#include "model/clip/clip_instance.h"
#include "model/clip/instrument_clip_minder.h"
#include "model/action/action_logger.h"
#include "model/consequence/consequence_audio_clip_set_sample.h"
#include "model/consequence/consequence_clip_instance_existence.h"
#include "model/consequence/consequence_clip_length.h"
#include "model/consequence/consequence_fx_routing.h"
#include "model/consequence/consequence_param_change.h"
#include "model/instrument/kit.h"
#include "playback/mode/arrangement.h"
#include "playback/mode/session.h"
#include "playback/playback_handler.h"
#include <cstdlib>
#include <cstring>
#include <sys/mman.h>

namespace { [[noreturn]] void unexpected() { std::abort(); } }

bool RootUI::getAffectEntire() { std::abort(); }
namespace {
class FixtureRoot final : public RootUI {
public:
	void renderOLED(deluge::hid::display::oled_canvas::Canvas&) override { std::abort(); }
	UIType getUIType() override { return UIType::CONTEXT_MENU; }
};
FixtureRoot fixtureRoot;
}
UI* getCurrentUI() { return &fxRoutingEditor; }
RootUI* getRootUI() { return &fixtureRoot; }
bool isNoUIModeActive() { return true; }

bool fxFixtureCleanupReentryEnabled = false;
unsigned fxFixtureCleanupReentryCount = 0;
int fxFixtureAllocationCountdown = -1;
void (*fxFixtureAllocationCallback)() = nullptr;
void* fxFixtureRetainAction = nullptr;
void* fxFixtureRetainConsequence = nullptr;
void* fxFixtureHeldAction = nullptr;
void* fxFixtureHeldConsequence = nullptr;
bool fxFixtureRetainEnabled = false;
bool fxFixtureReuseEnabled = false;
extern "C" void fxFixtureDealloc(void* memory) {
	if (fxFixtureRetainEnabled && memory && memory == fxFixtureRetainAction) { fxFixtureHeldAction = memory; return; }
	if (fxFixtureRetainEnabled && memory && memory == fxFixtureRetainConsequence) { fxFixtureHeldConsequence = memory; return; }
	std::free(memory);
}
void* fxFixtureAlloc(unsigned int size) {
	void* memory = nullptr;
	if (fxFixtureReuseEnabled && size == sizeof(Action) && fxFixtureHeldAction) {
		memory = fxFixtureHeldAction;
		fxFixtureHeldAction = nullptr;
	}
	else if (fxFixtureReuseEnabled && size == sizeof(ConsequenceFxRouting) && fxFixtureHeldConsequence) {
		memory = fxFixtureHeldConsequence;
		fxFixtureHeldConsequence = nullptr;
	}
	if (!memory) return std::calloc(1, size);
	std::memset(memory, 0, size);
	return memory;
}
void fxFixtureBeforeAllocation() {
	if (fxFixtureAllocationCountdown > 0 && --fxFixtureAllocationCountdown == 0) {
		fxFixtureAllocationCountdown = -1;
		auto callback = fxFixtureAllocationCallback;
		fxFixtureAllocationCallback = nullptr;
		if (!callback) unexpected();
		callback();
	}
}
namespace AudioEngine {
void routineWithClusterLoading(bool) {
	if (!fxFixtureCleanupReentryEnabled) unexpected();
	if (fxFixtureCleanupReentryCount++ == 0) actionLogger.deleteAllLogs();
}
}

// Only routing without navigation is in scope. Any invocation of unrelated
// views, playback, Kit, or non-routing consequence services must fail.
void renderingNeededRegardlessOfUI(uint32_t, uint32_t) { unexpected(); }
void Arrangement::endAnyLinearRecording() { unexpected(); }
Error Arrangement::doUniqueCloneOnClipInstance(ClipInstance*, int32_t, bool) { unexpected(); }
void Arrangement::rowEdited(Output*, int32_t, int32_t, Clip*, ClipInstance*) { unexpected(); }
void SessionView::setLedStates() { unexpected(); }
void SessionView::transitionToSessionView() { unexpected(); }
void SessionView::transitionToViewForClip(Clip*) { unexpected(); }
bool SoundEditor::inNoteEditor() { unexpected(); }
bool SoundEditor::inNoteRowEditor() { unexpected(); }
bool ArrangerView::initiateXScroll(int32_t) { unexpected(); }
void ArrangerView::repopulateOutputsOnScreen(bool) { unexpected(); }
void ClipInstance::change(Action*, Output*, int32_t, int32_t, Clip*) { unexpected(); }
void TimelineView::initiateXZoom(int32_t, int32_t, uint32_t) { unexpected(); }
void TimelineView::initiateXScroll(int32_t, int32_t) { unexpected(); }
void TimelineView::setTripletsLEDState() { unexpected(); }
void AutomationView::resetShortcutBlinking() { unexpected(); }
void PlaybackHandler::endPlayback() { unexpected(); }
void PlaybackHandler::setLedStates() { unexpected(); }
void InstrumentClipView::recalculateColours() { unexpected(); }
void InstrumentClipMinder::setLedStates() { unexpected(); }
int32_t Kit::getDrumIndex(Drum*) { unexpected(); }
Drum* Kit::getDrumFromIndex(int32_t) { unexpected(); }
void View::setModLedStates() { unexpected(); }
void View::setKnobIndicatorLevels() { unexpected(); }
void View::setActiveModControllableTimelineCounter(TimelineCounter*, bool) { unexpected(); }
void Session::unsoloClip(Clip*) { unexpected(); }
void Session::toggleClipStatus(Clip*, int32_t*, bool, int32_t) { unexpected(); }
bool Session::deletingClipWhichCouldBeAbandonedOverdub(Clip*) { unexpected(); }

ConsequenceClipLength::ConsequenceClipLength(Clip*, int32_t) { unexpected(); }
bool ConsequenceClipLength::recordMarkerValueForReversion(uint64_t*, uint64_t) { unexpected(); }
Error ConsequenceClipLength::revert(TimeType, ModelStack*) { unexpected(); }
ConsequenceParamChange::ConsequenceParamChange(ModelStackWithAutoParam const*, bool) { unexpected(); }
Error ConsequenceParamChange::revert(TimeType, ModelStack*) { unexpected(); }
ConsequenceAudioClipSetSample::ConsequenceAudioClipSetSample(AudioClip*) { unexpected(); }
Error ConsequenceAudioClipSetSample::revert(TimeType, ModelStack*) { unexpected(); }
ConsequenceClipInstanceExistence::ConsequenceClipInstanceExistence(Output*, ClipInstance*, ExistenceChangeType) { unexpected(); }
Error ConsequenceClipInstanceExistence::revert(TimeType, ModelStack*) { unexpected(); }

#define GUARDED_OBJECT(name) \
	alignas(16384) unsigned char guard_##name[16384] __asm__("_" #name) = {}; \
	__attribute__((constructor)) static void protect_##name() { \
		if (mprotect(guard_##name, sizeof(guard_##name), PROT_NONE)) std::abort(); \
	}
extern "C" {
GUARDED_OBJECT(arrangerView) GUARDED_OBJECT(instrumentClipView) GUARDED_OBJECT(keyboardScreen)
GUARDED_OBJECT(loadPatternUI) GUARDED_OBJECT(scaleMenu)
}
#undef GUARDED_OBJECT
