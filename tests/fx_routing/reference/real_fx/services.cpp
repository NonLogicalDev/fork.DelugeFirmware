#include <cstdint>
#include <cstdlib>

class Song;
Song* currentSong = nullptr;
Song* preLoadedSong = nullptr;
namespace FlashStorage { int8_t defaultMagnitude = 2; }
namespace AudioEngine { uint32_t audioSampleTimer = 0; }
namespace MIDIDeviceManager { bool differentiatingInputsByDevice = true; }
uint32_t jcong = 380116160;

extern "C" void* delugeAlloc(uint32_t size, bool) { return std::malloc(size); }
