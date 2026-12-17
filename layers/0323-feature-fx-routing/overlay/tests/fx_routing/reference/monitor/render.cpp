#include "model/model_stack.h"
#include "model/song/song.h"
#include "processing/audio_output.h"
#include "processing/engines/audio_engine.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>

namespace AudioEngine {
uintptr_t i2sRXBufferPos = 0;
bool inputMonitoringWarmedUp = true;
bool audioRoutineLocked = false;
q31_t getInputMonitoringGain(uint32_t) { return INT32_MAX; }
}
static std::array<int32_t, SSI_RX_BUFFER_NUM_SAMPLES * NUM_MONO_INPUT_CHANNELS> input{};
extern "C" void testForbiddenService() __asm__("__Z15lpfTypeToString10FilterMode");
extern "C" unsigned char testProtectedVtable[] __asm__("__ZTV10Instrument");
extern "C" int32_t* getRxBufferEnd() { return input.data() + input.size(); }

int main(int argc, char** argv) {
	if (argc == 3 && !std::strcmp(argv[2], "trap")) testForbiddenService();
	if (argc == 3 && !std::strcmp(argv[2], "guard")) return *static_cast<volatile unsigned char*>(testProtectedVtable);
	if (argc != 2) return 1;
	functionsInit();
	Song* song = new Song;
	AudioOutput* output = new AudioOutput;
	ModelStackWithTimelineCounter context{};
	context.song = song;
	for (size_t i = 0; i < input.size(); i += NUM_MONO_INPUT_CHANNELS) {
		input[i] = 1 << 24;
		input[i + 1] = -(1 << 23);
	}
	std::ofstream result(argv[1], std::ios::binary);
	for (auto mode : {AudioOutputMode::looper, AudioOutputMode::player, AudioOutputMode::sampler}) {
		for (auto channel : {AudioInputChannel::STEREO, AudioInputChannel::LEFT, AudioInputChannel::RIGHT,
		                     AudioInputChannel::BALANCED, AudioInputChannel::NONE}) {
			output->mode = mode;
			output->inputChannel = channel;
			AudioEngine::i2sRXBufferPos = reinterpret_cast<uintptr_t>(input.data());
			std::array<StereoSample, 64> samples{};
			bool rendered = output->renderGlobalEffectableForClip(&context, samples, nullptr, nullptr, 0, 0, false,
			                                                     false, 0, 1 << 27, 1 << 27);
			if (rendered != (mode == AudioOutputMode::looper)) return 2;
			for (auto sample : samples) {
				int32_t l = 0, r = 0;
				if (mode == AudioOutputMode::looper) {
					switch (channel) {
					case AudioInputChannel::STEREO: l = 2097152; r = -1048576; break;
					case AudioInputChannel::LEFT: l = r = 2097152; break;
					case AudioInputChannel::RIGHT: l = r = -1048576; break;
					case AudioInputChannel::BALANCED: l = r = 1572864; break;
					default: l = r = 524288; break;
					}
				}
				if (sample.l != l || sample.r != r) return 3;
			}
			result.write(reinterpret_cast<const char*>(samples.data()), sizeof(samples));
		}
	}
	return result ? 0 : 3;
}
