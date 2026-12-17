#include "definitions_cxx.hpp"
#include <cstdlib>
#include <cstdint>
#include <cassert>

// Host-only services. Samples and the Delay/DelayBuffer implementation are not mocked.
static bool fx_test_interrupts_excluded = false;
extern "C" void ENTER_CRITICAL_SECTION() { assert(!fx_test_interrupts_excluded); fx_test_interrupts_excluded = true; }
extern "C" void EXIT_CRITICAL_SECTION() { assert(fx_test_interrupts_excluded); fx_test_interrupts_excluded = false; }
uint32_t fx_test_allocations = 0;
uint32_t fx_test_deallocations = 0;
void (*fx_test_before_deallocate)() = nullptr;
void* allocLowSpeed(uint32_t n, void*) { assert(!fx_test_interrupts_excluded); ++fx_test_allocations; return std::calloc(1, n); }
extern "C" void delugeDealloc(void* p) {
	assert(!fx_test_interrupts_excluded);
	if (p) {
		++fx_test_deallocations;
		if (fx_test_before_deallocate) {
			auto callback = fx_test_before_deallocate;
			fx_test_before_deallocate = nullptr;
			callback();
		}
	}
	std::free(p);
}
namespace AudioEngine { bool renderInStereo = true; }
int32_t spareRenderingBuffer[4][SSI_TX_BUFFER_NUM_SAMPLES]{};
