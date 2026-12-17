#include "model/model_stack.h"
#include "model/song/song.h"
#include "processing/audio_output.h"
#include "processing/engines/audio_engine.h"
#include "modulation/params/param_manager.h"
#include "modulation/params/param_set.h"
#ifdef ROUTING_PROBE
#include "model/fx_routing/render_context.h"
#endif
#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <vector>

extern std::vector<StereoSample> captured;
extern bool captureValid;
namespace AudioEngine {
uintptr_t i2sRXBufferPos = 0;
bool inputMonitoringWarmedUp = true;
bool audioRoutineLocked = false;
q31_t getInputMonitoringGain(uint32_t) { return INT32_MAX; }
}
static std::array<int32_t, SSI_RX_BUFFER_NUM_SAMPLES * NUM_MONO_INPUT_CHANNELS> input{};
extern "C" int32_t* getRxBufferEnd() { return input.data() + input.size(); }

// Expose the inherited protected member as a base-class member pointer; no object is cast to this helper type.
struct SharedRenderAccess : GlobalEffectableForClip {
	static auto member() { return &SharedRenderAccess::renderOutput; }
};

int main(int argc, char** argv) {
	if (argc < 2 || argc > 3) return 1;
	functionsInit();
	Song* song = new Song;
	AudioOutput* output = new AudioOutput;
	output->mode = AudioOutputMode::looper;
	output->inputChannel = AudioInputChannel::STEREO;
	output->delay.syncLevel = SYNC_LEVEL_NONE;
	ModelStackWithTimelineCounter context{};
	context.song = song;
	ParamManager params;
	if (params.setupUnpatched() != Error::NONE) return 2;
	GlobalEffectable::initParams(&params);
	auto* controls = params.getUnpatchedParamSet();
	controls->params[deluge::modulation::params::UNPATCHED_BASS].setCurrentValueBasicForSetup(1 << 29);
	controls->params[deluge::modulation::params::UNPATCHED_DELAY_AMOUNT].setCurrentValueBasicForSetup(0);
	controls->params[deluge::modulation::params::UNPATCHED_REVERB_SEND_AMOUNT].setCurrentValueBasicForSetup(0);
	SampleRecorder recorder{};
	recorder.recordingOwnClip = argc == 3;
#ifdef ROUTING_PROBE
	deluge::fx_routing::Transition transition;
	deluge::fx_routing::GainRamps gains;
	deluge::fx_routing::DelayHandoff handoff;
	const deluge::fx_routing::Plan* previous = nullptr;
	std::array<StereoSample, (deluge::fx_routing::kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES> scratch{};
	deluge::fx_routing::RenderContext routing{&transition, &gains, &previous, &handoff, 0, scratch};
#endif
	for (size_t i = 0; i < input.size(); i += NUM_MONO_INPUT_CHANNELS) {
		input[i] = 1 << 24;
		input[i + 1] = -(1 << 23);
	}
	std::ofstream result(argv[1], std::ios::binary);
	bool heardOutput = false, heardReverb = false;
	for (unsigned block = 0; block < 128; ++block) {
		AudioEngine::i2sRXBufferPos = reinterpret_cast<uintptr_t>(input.data());
		std::array<StereoSample, 64> samples{};
		std::array<int32_t, 64> reverb{};
#ifdef ROUTING_PROBE
		using Fn = void (GlobalEffectableForClip::*)(ModelStackWithTimelineCounter*, ParamManager*, std::span<StereoSample>,
		                                              int32_t*, int32_t, int32_t, bool, bool, OutputType, SampleRecorder*,
		                                              const deluge::fx_routing::RenderContext*);
		(static_cast<GlobalEffectableForClip*>(output)->*static_cast<Fn>(SharedRenderAccess::member()))(
		    &context, &params, samples, reverb.data(), 1 << 27, 0, false, false, OutputType::AUDIO, &recorder, &routing);
#else
		using Fn = void (GlobalEffectableForClip::*)(ModelStackWithTimelineCounter*, ParamManager*, std::span<StereoSample>,
		                                              int32_t*, int32_t, int32_t, bool, bool, OutputType, SampleRecorder*);
		(static_cast<GlobalEffectableForClip*>(output)->*static_cast<Fn>(SharedRenderAccess::member()))(
		    &context, &params, samples, reverb.data(), 1 << 27, 0, false, false, OutputType::AUDIO, &recorder);
#endif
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
