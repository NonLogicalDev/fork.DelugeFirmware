#include "model/model_stack.h"
#include "model/song/song.h"
#include "model/clip/audio_clip.h"
#include "processing/audio_output.h"
#include "processing/engines/audio_engine.h"
#include "modulation/params/param_set.h"
#ifdef ROUTING_PROBE
#include "model/settings/runtime_feature_settings.h"
#endif
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <vector>

extern std::vector<StereoSample> captured;
extern bool captureValid;
extern "C" void testForbiddenService() __asm__("__ZN11AudioEngine18solicitVoiceSampleEv");
extern "C" unsigned char testProtectedEditor[] __asm__("_fxRoutingEditor");
namespace AudioEngine {
uintptr_t i2sRXBufferPos = 0;
bool inputMonitoringWarmedUp = true;
bool audioRoutineLocked = false;
q31_t getInputMonitoringGain(uint32_t) { return INT32_MAX; }
}
static std::array<int32_t, SSI_RX_BUFFER_NUM_SAMPLES * NUM_MONO_INPUT_CHANNELS> input{};
extern "C" int32_t* getRxBufferEnd() { return input.data() + input.size(); }
struct OutputAccess : Output {
	using Output::activeClip;
	using Output::recorder;
};

int main(int argc, char** argv) {
	if (argc == 3 && !std::strcmp(argv[2], "trap")) testForbiddenService();
	if (argc == 3 && !std::strcmp(argv[2], "guard")) return *static_cast<volatile unsigned char*>(testProtectedEditor);
	if (argc < 2 || argc > 3) return 1;
	functionsInit();
	Song* song = new Song;
	AudioOutput* output = new AudioOutput;
	AudioClip* clip = new AudioClip;
	static_cast<Output*>(output)->*static_cast<Clip* Output::*>(&OutputAccess::activeClip) = clip;
	output->mode = AudioOutputMode::looper;
	output->inputChannel = AudioInputChannel::STEREO;
	output->delay.syncLevel = SYNC_LEVEL_NONE;
	if (clip->paramManager.setupUnpatched() != Error::NONE) return 2;
	GlobalEffectable::initParams(&clip->paramManager);
	auto* controls = clip->paramManager.getUnpatchedParamSet();
	controls->params[deluge::modulation::params::UNPATCHED_BASS].setCurrentValueBasicForSetup(1 << 29);
	controls->params[deluge::modulation::params::UNPATCHED_DELAY_AMOUNT].setCurrentValueBasicForSetup(0);
	controls->params[deluge::modulation::params::UNPATCHED_REVERB_SEND_AMOUNT].setCurrentValueBasicForSetup(0);
	SampleRecorder recorder{};
	recorder.recordingOwnClip = argc == 3;
	static_cast<Output*>(output)->*static_cast<SampleRecorder* Output::*>(&OutputAccess::recorder) = &recorder;
#ifdef ROUTING_PROBE
	runtimeFeatureSettings.set(RuntimeFeatureSettingType::NLFXRouting,
	                           std::getenv("FX_FLAG_OFF") ? RuntimeFeatureStateToggle::Off : RuntimeFeatureStateToggle::On);
	std::array<StereoSample, (deluge::fx_routing::kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES> scratch{};
	output->fxRoutingScratch_ = scratch.data();
#endif
	for (size_t i = 0; i < input.size(); i += NUM_MONO_INPUT_CHANNELS) {
		input[i] = 1 << 24;
		input[i + 1] = -(1 << 23);
	}
	alignas(16) std::array<std::byte, MODEL_STACK_MAX_SIZE> stack{};
	ModelStack* context = setupModelStackWithSong(stack.data(), song);
	std::ofstream result(argv[1], std::ios::binary);
	bool heardOutput = false, heardReverb = false;
	for (unsigned block = 0; block < 128; ++block) {
		AudioEngine::i2sRXBufferPos = reinterpret_cast<uintptr_t>(input.data());
		std::array<StereoSample, 64> samples{};
		std::array<int32_t, 64> reverb{};
		output->renderOutput(context, samples, reverb.data(), 1 << 27, 0, false, false);
		for (auto s : samples) heardOutput |= s.l || s.r;
		for (auto s : reverb) heardReverb |= s != 0;
		result.write(reinterpret_cast<const char*>(samples.data()), sizeof(samples));
		result.write(reinterpret_cast<const char*>(reverb.data()), sizeof(reverb));
	}
	bool heardCapture = false;
	for (auto s : captured) heardCapture |= s.l || s.r;
	if (!heardOutput || !heardReverb || !heardCapture || !captureValid || captured.size() != 8192) return 3;
	result.write(reinterpret_cast<const char*>(captured.data()), captured.size() * sizeof(StereoSample));
	return result ? 0 : 4;
}
