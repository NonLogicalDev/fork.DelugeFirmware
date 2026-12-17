#include "util/d_string.h"
#include "gui/views/session_view.h"
#include "playback/mode/session.h"
#include "scheduler_api.h"
#include <cstdlib>
#include <sys/mman.h>
Error String::concatenateInt(int32_t, int32_t) { return Error::NONE; }
void String::set(String const*) {}
namespace AudioEngine {
void (*fxDuringManagerRoutine)() = nullptr;
void logAudioAction(char const*, char const*, int) {}
}
int32_t ClipNavigationTimelineView::xScrollBeforeFollowingAutoExtendingLinearRecording = -1;
bool SessionView::getGreyoutColsAndRows(uint32_t*, uint32_t*) { std::abort(); }
uint32_t SessionView::getMaxZoom() { std::abort(); }
uint32_t SessionView::getMaxLength() { std::abort(); }
void SessionView::renderOLED(deluge::hid::display::oled_canvas::Canvas&) { std::abort(); }
bool SessionView::setupScroll(int32_t) { std::abort(); }
ActionResult SessionView::buttonAction(deluge::hid::Button, bool, bool) { std::abort(); }
void SessionView::focusRegained() { std::abort(); }
void SessionView::playbackEnded() { std::abort(); }
bool SessionView::renderSidebar(uint32_t, RGB (*)[kDisplayWidth + kSideBarWidth], uint8_t (*)[kDisplayWidth + kSideBarWidth]) { std::abort(); }
ActionResult SessionView::timerCallback() { std::abort(); }
void SessionView::midiLearnFlash() { std::abort(); }
void SessionView::noteRowChanged(InstrumentClip*, NoteRow*) { std::abort(); }
bool SessionView::renderMainPads(uint32_t, RGB (*)[kDisplayWidth + kSideBarWidth], uint8_t (*)[kDisplayWidth + kSideBarWidth], bool) { std::abort(); }
void SessionView::graphicsRoutine() { std::abort(); }
void SessionView::modButtonAction(uint8_t, bool) { std::abort(); }
void SessionView::modEncoderAction(int32_t, int32_t) { std::abort(); }
void SessionView::selectEncoderAction(int8_t) { std::abort(); }
void SessionView::clipNeedsReRendering(Clip*) { std::abort(); }
ActionResult SessionView::verticalEncoderAction(int32_t, bool) { std::abort(); }
void SessionView::modEncoderButtonAction(uint8_t, bool) { std::abort(); }
void SessionView::sampleNeedsReRendering(Sample*) { std::abort(); }
bool SessionView::calculateZoomPinSquares(int32_t, int32_t, uint32_t, uint32_t) { std::abort(); }
ActionResult SessionView::horizontalEncoderAction(int32_t) { std::abort(); }
uint32_t SessionView::getGreyedOutRowsNotRepresentingOutput(Output*) { std::abort(); }
bool SessionView::opened() { std::abort(); }
ActionResult SessionView::padAction(int32_t, int32_t, int32_t) { std::abort(); }
void ClipNavigationTimelineView::focusRegained() { std::abort(); }
ActionResult ClipNavigationTimelineView::horizontalEncoderAction(int32_t) { std::abort(); }
void TimelineView::scrollFinished() { std::abort(); }
void TimelineView::tellMatrixDriverWhichRowsContainSomethingZoomable() { std::abort(); }
bool PlaybackMode::hasPlaybackActive() { std::abort(); }
void Session::reSyncClip(ModelStackWithTimelineCounter*, bool, bool) { std::abort(); }
void SessionView::clipPressEnded() { std::abort(); }
Output* SessionView::gridTrackFromIndex(uint32_t index, uint32_t count) {
	if (index != 0 || count != 1 || !currentSong) std::abort();
	return currentSong->firstOutput;
}
int32_t SessionView::gridTrackIndexFromX(uint32_t x, uint32_t count) {
	if (x != 0 || count != 1) std::abort();
	return 0;
}
Clip* SessionView::createNewInstrumentClip(OutputType, int32_t) { std::abort(); }
bool SessionView::createNewTrackForInstrumentClip(OutputType, InstrumentClip*, bool) { std::abort(); }
void SessionView::gridResetSelectedClipPulseProgress() { std::abort(); }
InstrumentClip* SessionView::gridCreateInstrumentClipWithNewTrack(OutputType) { std::abort(); }
bool openUI(UI*) { std::abort(); }
void SessionView::setupTrackCreation() const { /* Host fixture chooses Audio immediately. */ }
uint32_t currentUIMode = 0;
extern "C" void yield(RunCondition condition) { if (!condition()) std::abort(); }
extern "C" [[noreturn]] void unexpectedInstrumentChange() __asm__("__ZN14InstrumentClip16changeInstrumentEP29ModelStackWithTimelineCounterP10InstrumentP23ParamManagerForTimeline17InstrumentRemovalPS_bb");
extern "C" [[noreturn]] void unexpectedInstrumentChange() { std::abort(); }
extern "C" [[noreturn]] void unexpectedNewClipMenu() __asm__("__ZN6deluge3gui12context_menu13clip_settings11NewClipType25setupAndCheckAvailabilityEv");
extern "C" [[noreturn]] void unexpectedNewClipMenu() { std::abort(); }
extern "C" alignas(16384) unsigned char fakeNewClipMenu[16384] __asm__("__ZN6deluge3gui12context_menu13clip_settings11newClipTypeE");
alignas(16384) unsigned char fakeNewClipMenu[16384]{};
__attribute__((constructor)) static void protectUnusedMenu() { if (mprotect(fakeNewClipMenu, sizeof(fakeNewClipMenu), PROT_NONE)) std::abort(); }
