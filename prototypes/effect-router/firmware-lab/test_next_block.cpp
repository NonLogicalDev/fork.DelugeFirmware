#define main shared_reference_main
#include "shared_stage/render.cpp"
#undef main
#include "prepared_modfx.h"
#include <cassert>
#include <cstdlib>
#include <vector>

static void* alloc(void*, size_t bytes) { return std::malloc(bytes); }
static void* failAlloc(void*, size_t) { return nullptr; }
static void release(void*, void* memory) { std::free(memory); }
static void testFailedPreparation() {
	using namespace deluge::fx_routing;
	using namespace deluge::modulation::params;
	TestTrack track; track.continuous = true; track.modFXType_ = ModFXType::PHASER;
	ParamManager params;
	assert(params.setupUnpatched() == ::Error::NONE);
	GlobalEffectable::initParams(&params);
	params.getUnpatchedParamSet()->params[UNPATCHED_REVERB_SEND_AMOUNT].setCurrentValueBasicForSetup(0);
	RoutingState::Storage storage{}; RoutingState state(storage); Transition transition;
	transition.panic(state, true, 1);
	GainRamps gains; DelayHandoff handoff; const Plan* previous = nullptr;
	std::array<StereoSample, (kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES> scratch{};
	RenderContext routing{&transition, &gains, &previous, &handoff, 0, scratch};
	PreparedModFX prepared({nullptr, failAlloc, release});
	assert(!prepared.prepare(ModFXType::CHORUS));
	std::array<StereoSample, 128> output{}; std::array<int32_t, 128> verb{};
	SampleRecorder recorder{}; captured.clear(); captureValid = true; routing.reverbBuffer = verb.data();
	track.renderOutput(nullptr, &params, output, verb.data(), 1 << 27, 0, false, true, OutputType::AUDIO, &recorder, &routing);
	assert(transition.stage() == Transition::Stage::Stable && transition.processorGeneration() == 1);
	assert(track.modFXType_ == ModFXType::PHASER && track.modfx.modFXBuffer == nullptr && captured.size() == output.size());
	bool outputHeard = false, reverbHeard = false, recordingHeard = false;
	for (size_t i = 0; i < output.size(); ++i) {
		outputHeard |= output[i].l || output[i].r; reverbHeard |= verb[i] != 0;
		recordingHeard |= captured[i].l || captured[i].r;
	}
	assert(outputHeard && reverbHeard && recordingHeard);
}
static void test(size_t firstBlock, size_t secondBlock, int recorderKind, bool accept) {
	using namespace deluge::fx_routing;
	using namespace deluge::modulation::params;
	TestTrack track;
	track.continuous = true;
	track.modFXType_ = ModFXType::PHASER;
	ParamManager params;
	assert(params.setupUnpatched() == ::Error::NONE);
	GlobalEffectable::initParams(&params);
	auto* values = params.getUnpatchedParamSet();
	values->params[UNPATCHED_DELAY_AMOUNT].setCurrentValueBasicForSetup(0);
	values->params[UNPATCHED_REVERB_SEND_AMOUNT].setCurrentValueBasicForSetup(0);
	track.delay.syncLevel = SYNC_LEVEL_NONE;
	RoutingState::Storage storage{};
	RoutingState state(storage);
	if (recorderKind) {
		auto patch = RoutingState::defaultPatch();
		patch.cables[14].gainMilliDb = -1; patch.cables[15].gainMilliDb = -1;
		if (recorderKind == 2) {
			uint8_t count = 0;
			for (uint8_t i = 0; i < patch.cableCount; ++i)
				if (patch.cables[i].to.module != kRecorderId) patch.cables[count++] = patch.cables[i];
			patch.cableCount = count;
		}
		assert(state.setPatch(patch) == deluge::fx_routing::Error::None);
	}
	Transition transition;
	transition.panic(state, true, 1);
	GainRamps gains;
	DelayHandoff handoff;
	const Plan* previous = nullptr;
	std::array<StereoSample, (kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES> scratch{};
	RenderContext routing{&transition, &gains, &previous, &handoff, 0, scratch};
	SampleRecorder recorder{};
	ModFXResourceFactory factory{nullptr, alloc, release};
	PreparedModFX prepared(factory);
	assert(prepared.prepare(ModFXType::CHORUS));
	transition.poll(state, true, 2);
	captured.clear(); captureValid = true;
	std::vector<StereoSample> out(firstBlock + secondBlock);
	std::vector<int32_t> verb(out.size());
	auto render = [&](size_t offset, size_t count) {
		routing.reverbBuffer = verb.data() + offset;
		track.renderOutput(nullptr, &params, std::span(out).subspan(offset, count), verb.data() + offset,
		                   1 << 27, 0, false, true, OutputType::AUDIO, &recorder, &routing);
	};
	render(0, firstBlock);
	render(firstBlock, secondBlock);
	assert(transition.atSwitch());
	assert(track.modFXType_ == ModFXType::PHASER && track.modfx.modFXBuffer == nullptr);
	const size_t fadeEnd = Transition::kFadeFrames;
	assert(out.size() >= fadeEnd && captured.size() == out.size());
	bool heardOutput = false, heardRecorder = false, heardReverb = false;
	for (size_t i = 0; i < fadeEnd; ++i) {
		heardOutput |= out[i].l || out[i].r;
		heardRecorder |= captured[i].l || captured[i].r;
		heardReverb |= verb[i] != 0;
	}
	assert(heardOutput && heardReverb && heardRecorder == (recorderKind != 2));
	for (size_t i = fadeEnd; i < out.size(); ++i) {
		assert(out[i].l == 0 && out[i].r == 0);
		assert(captured[i].l == 0 && captured[i].r == 0);
		assert(verb[i] == 0);
	}
	if (accept) {
		DetachedModFX next{};
		assert(prepared.take(next));
		track.modfx.modFXBuffer = next.buffer;
		track.modFXType_ = next.type;
		assert(transition.finishSegment());
		assert(transition.processorGeneration() == 2);
	}
	else {
		transition.rejectSwitch();
		assert(track.modFXType_ == ModFXType::PHASER && track.modfx.modFXBuffer == nullptr);
	}
	// The real renderer must advance again on the next block after commit or
	// rejection; this fixture does not expose the exchange to another thread.
	std::array<StereoSample, 64> last{};
	std::array<int32_t, 64> lastVerb{};
	routing.reverbBuffer = lastVerb.data();
	track.renderOutput(nullptr, &params, last, lastVerb.data(), 1 << 27, 0, false, true,
	                   OutputType::AUDIO, &recorder, &routing);
	assert(transition.stage() == Transition::Stage::FadeIn);
	assert(captured.size() == out.size() + last.size());
	bool resumed = false;
	for (auto sample : last) resumed |= sample.l || sample.r;
	assert(resumed);
}
int main() {
	functionsInit();
	testFailedPreparation();
	for (int recorderKind : {0, 1, 2}) for (bool accept : {false, true}) {
		test(64, 64, recorderKind, accept); // 40 held-silent frames
		test(78, 13, recorderKind, accept); // 3 held-silent frames
		test(87, 128, recorderKind, accept); // worst case: 127 frames
	}
}
