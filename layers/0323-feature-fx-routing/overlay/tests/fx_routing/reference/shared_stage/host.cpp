#include "playback/playback_handler.h"
#include <cstdint>
#include <cstdlib>
#include <sys/mman.h>
std::uint32_t fx_test_allocations = 0;
extern "C" {
alignas(16384) std::uint8_t actionLogger[65536]{};
alignas(16384) std::uint8_t view[65536]{};
alignas(16384) std::uint8_t display[65536]{};
alignas(16384) std::uint8_t performanceView[65536]{};
alignas(16384) std::uint8_t runtimeFeatureSettings[65536]{};
}
__attribute__((constructor)) static void protectInactiveServices() {
	if (mprotect(actionLogger, sizeof(actionLogger), PROT_NONE)
	    || mprotect(view, sizeof(view), PROT_NONE)
	    || mprotect(display, sizeof(display), PROT_NONE)
	    || mprotect(performanceView, sizeof(performanceView), PROT_NONE)
	    || mprotect(runtimeFeatureSettings, sizeof(runtimeFeatureSettings), PROT_NONE)) std::abort();
}
PlaybackHandler::PlaybackHandler() : playbackState(0) {}
std::uint32_t PlaybackHandler::getTimePerInternalTickInverse(bool) { return 1u << 24; }
PlaybackHandler playbackHandler;
namespace AudioEngine { std::uint32_t timeThereWasLastSomeReverb = 0; std::int32_t cpuDireness = 0; }
