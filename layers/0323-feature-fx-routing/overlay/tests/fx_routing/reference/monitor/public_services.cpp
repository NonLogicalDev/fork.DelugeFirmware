// Initial host wiring for the monitoring probe. Not a complete firmware runtime.
#include "storage/flash_storage.h"
#include "util/d_string.h"
#include "storage/cluster/cluster.h"
#include <cstdlib>
#include <sys/mman.h>

// Fail on use of unrelated objects; symbol addresses can still satisfy unused vtables.
extern "C" {
alignas(16384) unsigned char hostInstrumentVtable[16384] __asm__("__ZTV10Instrument") = {};
alignas(16384) unsigned char hostArpVtable[16384] __asm__("__ZTV11Arpeggiator") = {};
alignas(16384) unsigned char hostMelodicVtable[16384] __asm__("__ZTV17MelodicInstrument") = {};
alignas(16384) unsigned char arrangement[16384] = {};
alignas(16384) unsigned char automationView[16384] = {};
alignas(16384) unsigned char currentPlaybackMode[16384] = {};
alignas(16384) unsigned char audioClipView[16384] = {};
alignas(16384) unsigned char fxRoutingEditor[16384] = {};
alignas(16384) unsigned char session[16384] = {};
alignas(16384) unsigned char waveformRenderer[16384] = {};
alignas(16384) unsigned char audioFileManager[16384] = {};
alignas(16384) unsigned char sampleBrowser[16384] = {};
}
__attribute__((constructor)) static void protectUnrelatedObjects() {
	if (mprotect(hostInstrumentVtable, 16384, PROT_NONE) || mprotect(hostArpVtable, 16384, PROT_NONE)
	    || mprotect(hostMelodicVtable, 16384, PROT_NONE) || mprotect(arrangement, 16384, PROT_NONE)
	    || mprotect(automationView, 16384, PROT_NONE) || mprotect(currentPlaybackMode, 16384, PROT_NONE)
	    || mprotect(audioClipView, 16384, PROT_NONE) || mprotect(fxRoutingEditor, 16384, PROT_NONE)
	    || mprotect(session, 16384, PROT_NONE) || mprotect(waveformRenderer, 16384, PROT_NONE)
	    || mprotect(audioFileManager, 16384, PROT_NONE) || mprotect(sampleBrowser, 16384, PROT_NONE)) std::abort();
}

namespace AudioEngine { bool mustUpdateReverbParamsBeforeNextRender = false; uint32_t nextVoiceState = 1; }
size_t Cluster::size_magnitude = 15;
namespace FlashStorage {
bool audioClipRecordMargins = true;
SessionLayoutType defaultSessionLayout{};
uint8_t defaultSwingInterval = 0;
std::bitset<NUM_PRESET_SCALES> defaultDisabledPresetScales{};
ThresholdRecordingMode defaultThresholdRecordingMode{};
}
const char nothing = 0;
Error String::set(char const*, int32_t) { return Error::NONE; }
String::~String() { if (!isEmpty()) std::abort(); }
extern "C" void ENTER_CRITICAL_SECTION() {}
extern "C" void EXIT_CRITICAL_SECTION() {}
