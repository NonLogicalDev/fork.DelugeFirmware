#include "model/global_effectable/global_effectable_for_clip.h"
#include "modulation/params/param_manager.h"
#include "modulation/params/param_set.h"
#include "processing/fx_routing/output_level.h"
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#ifdef RECORD_PROBE
#include <vector>
extern std::vector<StereoSample> captured;
extern bool captureValid;
#endif
#ifdef ROUTING_PROBE
#include "model/fx_routing/render_context.h"
#endif

class TestTrack final : public GlobalEffectableForClip {
public:
	Output* toOutput() override { return nullptr; }
	using GlobalEffectableForClip::renderOutput;
	bool renderGlobalEffectableForClip(ModelStackWithTimelineCounter*, std::span<StereoSample> block, int32_t*, int32_t*,
	                                   int32_t, int32_t, bool, bool, int32_t, int32_t, int32_t) override {
		if (continuous) {
			for (size_t i = 0; i < block.size(); ++i) {
				const int32_t x = (((position + i) / 32) & 1) ? (1 << 23) : -(1 << 23);
				block[i] = {x, x / 2};
			}
		}
		else if (position == 1024) block[0] = {1 << 24, -(1 << 23)};
		position += block.size();
		return true;
	}
	size_t position{};
	bool continuous{};
};

int main(int argc, char** argv) {
	if (argc < 2 || argc > 3) return 1;
	const char* mode = argc == 3 ? argv[2] : "";
	if (!std::strcmp(mode, "ramp-probe")) {
		for (int32_t pan : {0, 1 << 29, -(1 << 29)}) for (int32_t previous : {1 << 25, 1 << 27}) for (size_t split : {size_t{1}, size_t{13}, size_t{63}}) {
			TestTrack track;
			track.postReverbVolumeLastTime = previous;
			std::array<StereoSample, 64> native{}, segmented{};
			for (size_t i = 0; i < native.size(); ++i) native[i] = {int32_t((i + 1) << 18), -int32_t((i + 2) << 17)};
			segmented = native;
			const int32_t volume = 1 << 26, current = 1 << 27;
			track.processReverbSendAndVolume(native, nullptr, volume, current, 0, pan, true);
			deluge::fx_routing::processOutputLevel({segmented.data(), split}, volume, current, previous, pan, true, 0, 64);
			deluge::fx_routing::processOutputLevel({segmented.data() + split, 64 - split}, volume, current, previous, pan, true, split, 64);
			if (std::memcmp(native.data(), segmented.data(), sizeof native) != 0) return 20;
		}
		return 0;
	}
	const bool kit = std::strncmp(mode, "kit", 3) == 0;
	const bool fixed = std::strstr(mode, "fixed") != nullptr;
	const bool overdub = std::strstr(mode, "overdub") != nullptr;
	const bool custom = std::strstr(mode, "custom") || std::strstr(mode, "attenuated");
	std::ofstream out(argv[1], std::ios::binary);
	if (!out) return 2;
	functionsInit();
	TestTrack track;
	track.continuous = std::strstr(mode, "continuous") != nullptr;
#ifdef RECORD_PROBE
	SampleRecorder recorder{};
	recorder.recordingOwnClip = overdub;
#endif
	ParamManager params;
	if (params.setupUnpatched() != Error::NONE) return 3;
	GlobalEffectable::initParams(&params);
	auto* controls = params.getUnpatchedParamSet();
	controls->params[deluge::modulation::params::UNPATCHED_BASS].setCurrentValueBasicForSetup(1 << 29);
	controls->params[deluge::modulation::params::UNPATCHED_TREBLE].setCurrentValueBasicForSetup(-(1 << 28));
	controls->params[deluge::modulation::params::UNPATCHED_DELAY_AMOUNT].setCurrentValueBasicForSetup(0);
	controls->params[deluge::modulation::params::UNPATCHED_REVERB_SEND_AMOUNT].setCurrentValueBasicForSetup(0);
	if (std::strstr(mode, "pan"))
		controls->params[deluge::modulation::params::UNPATCHED_PAN].setCurrentValueBasicForSetup(1 << 30);
	if (std::strstr(mode, "volume"))
		controls->params[deluge::modulation::params::UNPATCHED_VOLUME].setCurrentValueBasicForSetup(-(1 << 30));
	if (std::strstr(mode, "comp"))
		controls->params[deluge::modulation::params::UNPATCHED_COMPRESSOR_THRESHOLD].setCurrentValueBasicForSetup(0x70000000);
	track.delay.syncLevel = SYNC_LEVEL_NONE;
#ifdef ROUTING_PROBE
	deluge::fx_routing::RoutingState::Storage routeStorage{};
	deluge::fx_routing::RoutingState routeState(routeStorage);
	deluge::fx_routing::Transition transition;
	deluge::fx_routing::GainRamps gains;
	deluge::fx_routing::DelayHandoff handoff;
	const deluge::fx_routing::Plan* previous = nullptr;
	std::array<StereoSample, (deluge::fx_routing::kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES> scratch{};
	deluge::fx_routing::RenderContext routing{&transition, &gains, &previous, &handoff, 0, scratch};
	if (std::strstr(mode, "null-graph")) transition.panic(routeState, true);
	if (custom) {
		auto patch = deluge::fx_routing::RoutingState::defaultPatch();
		// The last pair in the dry chain connects Stutter to the output.
		const int gain = std::strstr(mode, "switch") || std::strstr(mode, "exact") || std::strstr(mode, "no-rec")
		                 || std::strstr(mode, "disconnected") || std::strstr(mode, "output-rec") ? 0
		                 : std::strstr(mode, "attenuated") ? -6000 : -1;
		patch.cables[14].gainMilliDb = gain;
		patch.cables[15].gainMilliDb = gain;
		if (std::strstr(mode, "no-rec") || std::strstr(mode, "disconnected")) {
			uint8_t count = 0;
			for (uint8_t i = 0; i < patch.cableCount; ++i)
				if (patch.cables[i].to.module != deluge::fx_routing::kRecorderId) patch.cables[count++] = patch.cables[i];
			patch.cableCount = count;
			if (std::strstr(mode, "no-rec")) {
				count = 0;
				for (uint8_t i = 0; i < patch.moduleCount; ++i)
					if (patch.modules[i].id != deluge::fx_routing::kRecorderId) patch.modules[count++] = patch.modules[i];
				patch.moduleCount = count;
			}
		}
		if (std::strstr(mode, "output-rec"))
			for (uint8_t i = 0; i < patch.cableCount; ++i)
				if (patch.cables[i].to.module == deluge::fx_routing::kRecorderId)
					patch.cables[i].from.module = deluge::fx_routing::kCompressorId;
		if (std::strstr(mode, "post-send"))
			for (uint8_t i = 0; i < patch.cableCount; ++i)
				if (patch.cables[i].to.module == deluge::fx_routing::kReverbSendId)
					patch.cables[i].from.module = deluge::fx_routing::kLevelPanId;
		if (routeState.setPatch(patch) != deluge::fx_routing::Error::None) return 7;
		transition.panic(routeState, true);
	}
#endif
	bool heardOutput = false, heardReverb = false;
	bool faded = false;
	for (size_t pos = 0; pos < 8192; pos += 64) {
		std::array<StereoSample, 64> output{};
		std::array<int32_t, 64> reverb{};
#ifdef ROUTING_PROBE
		if (pos == 4096 && std::strstr(mode, "switch")) {
			if (std::strstr(mode, "ramp")) track.postReverbVolumeLastTime = 1 << 25;
			auto patch = deluge::fx_routing::RoutingState::defaultPatch();
			if (std::strstr(mode, "reject")) {
				using namespace deluge::fx_routing;
				patch = {};
				patch.moduleCount = 2;
				patch.modules[0] = {kInputId, ModuleType::Input};
				patch.modules[1] = {kOutputId, ModuleType::Output, 0, 14, 0};
				patch.cableCount = 2;
				patch.cables[0] = {{kInputId, Port::LeftOutput}, {kOutputId, Port::LeftInput}};
				patch.cables[1] = {{kInputId, Port::RightOutput}, {kOutputId, Port::RightInput}};
			}
			else {
				patch.cables[14].gainMilliDb = -1;
				patch.cables[15].gainMilliDb = -1;
			}
			if (routeState.setPatch(patch) != deluge::fx_routing::Error::None) return 8;
			transition.poll(routeState, true);
			faded = transition.stage() == deluge::fx_routing::Transition::Stage::FadeOut;
		}
		if (custom) routing.reverbBuffer = reverb.data();
#endif
		const size_t renderSize = std::strstr(mode, "split-1-") ? 1 : std::strstr(mode, "split-13-") ? 13
		                          : std::strstr(mode, "split-63-") ? 63 : 64;
		for (size_t begin = 0; begin < output.size(); begin += renderSize) {
			const size_t count = std::min(renderSize, output.size() - begin);
			track.renderOutput(nullptr, &params, std::span(output).subspan(begin, count), reverb.data() + begin, 1 << 27, 0, false, true,
		                   kit ? OutputType::KIT : OutputType::AUDIO,
#ifdef RECORD_PROBE
		                   &recorder
#else
		                   nullptr
#endif
#ifdef ROUTING_PROBE
		                   , fixed ? nullptr : &routing
#endif
			);
		}
		for (auto sample : output) heardOutput |= sample.l != 0 || sample.r != 0;
		for (auto sample : reverb) heardReverb |= sample != 0;
		out.write(reinterpret_cast<const char*>(output.data()), sizeof(output));
		out.write(reinterpret_cast<const char*>(reverb.data()), sizeof(reverb));
	}
	if (!heardOutput || !heardReverb) { std::fprintf(stderr, "silent output=%d reverb=%d\n", !heardOutput, !heardReverb); return 5; }
	if (std::strstr(mode, "switch") && (!faded || transition.stage() != deluge::fx_routing::Transition::Stage::Stable)) return 9;
	if (std::strstr(mode, "reject") && (!transition.graphMode() || transition.current() != nullptr)) return 10;
#ifdef RECORD_PROBE
	bool heardCapture = false;
	for (auto sample : captured) heardCapture |= sample.l || sample.r;
	if (!captureValid || captured.size() != 8192 || (heardCapture == (std::strstr(mode, "disconnected") != nullptr))) return 6;
	out.write(reinterpret_cast<const char*>(captured.data()), captured.size() * sizeof(StereoSample));
#endif
	return out ? 0 : 4;
}
