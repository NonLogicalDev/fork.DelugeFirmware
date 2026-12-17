// Inactive UI globals are inaccessible: any test access must fail immediately.
#include <cstdint>
#include <cstdlib>
#include <sys/mman.h>
std::uint32_t fx_test_allocations = 0;
extern "C" {
alignas(16384) std::uint8_t actionLogger[65536]{};
alignas(16384) std::uint8_t playbackHandler[65536]{};
alignas(16384) std::uint8_t view[65536]{};
}
__attribute__((constructor)) static void protectInactiveServices() {
	if (mprotect(actionLogger, sizeof(actionLogger), PROT_NONE)
	    || mprotect(playbackHandler, sizeof(playbackHandler), PROT_NONE)
	    || mprotect(view, sizeof(view), PROT_NONE)) std::abort();
}
