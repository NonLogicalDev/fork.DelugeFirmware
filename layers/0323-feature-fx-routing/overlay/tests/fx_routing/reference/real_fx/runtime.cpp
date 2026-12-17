#include "definitions_cxx.hpp"
#include <cstdlib>
#include <cstdint>

// Host-only services. Samples and the Delay/DelayBuffer implementation are not mocked.
void* allocLowSpeed(uint32_t n, void*) { return std::calloc(1, n); }
uint32_t fx_test_deallocations = 0;
extern "C" void delugeDealloc(void* p) { ++fx_test_deallocations; std::free(p); }
namespace AudioEngine { bool renderInStereo = true; }
int32_t spareRenderingBuffer[4][SSI_TX_BUFFER_NUM_SAMPLES]{};
