// Production-linked Sound fixture. Host services must fail closed when unused.
#include "processing/sound/sound.h"
#include "modulation/arpeggiator.h"
#include "model/model_stack.h"
#include "model/sample/sample_recorder.h"
#include "storage/storage_manager.h"
#include "modulation/params/param_manager.h"
#include "modulation/params/param.h"
#include "modulation/params/param_node.h"
#include "model/fx_routing/render_context.h"
#include "model/fx_routing/routing_state.h"
#include "util/functions.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <utility>
#include <vector>
#include <string>

extern std::vector<StereoSample> captured;
extern bool captureValid;
namespace AudioEngine { bool fxAllowStorageLog = false; }

class XMLMemoryReader : public XMLDeserializer {
public:
	void use(std::string& text) {
		reset();
		memoryBased = true;
		fileClusterBuffer = text.data();
		fileReadBufferCurrentPos = 0;
		currentReadBufferEndPos = text.size();
	}
};

extern int32_t fxObservedDelayRates[16];
extern unsigned fxObservedDelayRateCount;

class FixtureArpeggiator final : public ArpeggiatorBase {
public:
	void noteOn(ArpeggiatorSettings*, int32_t, int32_t, ArpReturnInstruction*, int32_t, const int16_t*) override {}
	void noteOff(ArpeggiatorSettings*, int32_t, ArpReturnInstruction*) override {}
	bool hasAnyInputNotesActive() override { return false; }
	void reset() override {}
	ArpType getArpType() override { return ArpType::DRUM; }
protected:
	void switchNoteOn(ArpeggiatorSettings*, ArpReturnInstruction*, bool) override {}
};

class FixtureSound final : public Sound {
public:
	ArpeggiatorSettings* getArpSettings(InstrumentClip* = nullptr) override { return nullptr; }
	bool readTagFromFile(Deserializer&, char const*) override { return false; }
	ArpeggiatorBase* getArp() override { return &arp_; }
private:
	FixtureArpeggiator arp_;
};

int main() {
	functionsInit();
	// Exercise an audible legacy fixed-path Delay tail without synthetic voices.
	{
		alignas(FixtureSound) unsigned char fixedMemory[sizeof(FixtureSound)]{};
		FixtureSound& fixed = *new (fixedMemory) FixtureSound;
		ParamManagerForTimeline fixedParams;
		if (fixedParams.setupWithPatching() != Error::NONE) return 10;
		Sound::initParams(&fixedParams);
		fixedParams.getUnpatchedParamSet()->params[deluge::modulation::params::UNPATCHED_COMPRESSOR_THRESHOLD].setCurrentValueBasicForSetup(0x60000000);
		alignas(std::max_align_t) char fixedStackMemory[MODEL_STACK_MAX_SIZE]{};
		auto* fixedStack = setupModelStackWithThreeMainThingsButNoNoteRow(fixedStackMemory, nullptr, &fixed, nullptr, &fixedParams);
		fixed.delay.syncLevel = SYNC_LEVEL_NONE;
		if (fixed.delay.primaryBuffer.init(1 << 24) != Error::NONE) return 11;
		for (int i = 0; i < 128; ++i) {
			fixed.delay.primaryBuffer.writeNative({1 << 28, 1 << 28});
			fixed.delay.primaryBuffer.moveOn();
		}
		for (int i = 0; i < 128; ++i) fixed.delay.primaryBuffer.moveBack();
		fixed.delay.repeatsUntilAbandon = 4;
		using namespace deluge::modulation::params;
		fixed.paramFinalValues[GLOBAL_DELAY_FEEDBACK - FIRST_GLOBAL] = 1 << 28;
		fixed.paramFinalValues[GLOBAL_DELAY_RATE - FIRST_GLOBAL] = 1 << 24;
		fixed.paramFinalValues[GLOBAL_VOLUME_POST_FX - FIRST_GLOBAL] = 1 << 27;
		fixed.paramFinalValues[GLOBAL_VOLUME_POST_REVERB_SEND - FIRST_GLOBAL] = 1 << 27;
		bool heard = false;
		SampleRecorder recorder{};
		captured.clear();
		captureValid = true;
		uint64_t digest = 1469598103934665603ull;
		for (int block = 0; block < 8; ++block) {
			std::array<StereoSample, 64> audio{};
			std::array<int32_t, 64> reverb{};
			fixed.skippingRendering = false;
			fixed.render(fixedStack, audio, reverb.data(), 0, 0, false, 0, &recorder, nullptr);
			for (const auto sample : audio) {
				heard |= sample.l != 0 || sample.r != 0;
				digest = (digest ^ static_cast<uint32_t>(sample.l)) * 1099511628211ull;
				digest = (digest ^ static_cast<uint32_t>(sample.r)) * 1099511628211ull;
			}
		}
		if (!heard) { std::fprintf(stderr, "Fixed-path seeded Delay tail is silent\n"); return 12; }
		std::fprintf(stdout, "Fixed-path seeded Delay tail digest: %llu\n", static_cast<unsigned long long>(digest));
		const auto fixedCapture = captured;
		assert(captureValid && fixedCapture.size() == 8 * 64);
		captured.clear();
		fixed.~FixtureSound();
		alignas(FixtureSound) unsigned char graphMemory[sizeof(FixtureSound)]{};
		FixtureSound& graph = *new (graphMemory) FixtureSound;
		ParamManagerForTimeline graphParams;
		if (graphParams.setupWithPatching() != Error::NONE) return 13;
		Sound::initParams(&graphParams);
		graphParams.getUnpatchedParamSet()->params[deluge::modulation::params::UNPATCHED_COMPRESSOR_THRESHOLD].setCurrentValueBasicForSetup(0x60000000);
		alignas(std::max_align_t) char graphStackMemory[MODEL_STACK_MAX_SIZE]{};
		auto* graphStack = setupModelStackWithThreeMainThingsButNoNoteRow(graphStackMemory, nullptr, &graph, nullptr, &graphParams);
		graph.delay.syncLevel = SYNC_LEVEL_NONE;
		if (graph.delay.primaryBuffer.init(1 << 24) != Error::NONE) return 14;
		for (int i = 0; i < 128; ++i) { graph.delay.primaryBuffer.writeNative({1 << 28, 1 << 28}); graph.delay.primaryBuffer.moveOn(); }
		for (int i = 0; i < 128; ++i) graph.delay.primaryBuffer.moveBack();
		graph.delay.repeatsUntilAbandon = 4;
		graph.paramFinalValues[GLOBAL_DELAY_FEEDBACK - FIRST_GLOBAL] = 1 << 28;
		graph.paramFinalValues[GLOBAL_DELAY_RATE - FIRST_GLOBAL] = 1 << 24;
		graph.paramFinalValues[GLOBAL_VOLUME_POST_FX - FIRST_GLOBAL] = 1 << 27;
		graph.paramFinalValues[GLOBAL_VOLUME_POST_REVERB_SEND - FIRST_GLOBAL] = 1 << 27;
		using namespace deluge::fx_routing;
		RoutingState::Storage graphStorage{};
		RoutingState graphState(graphStorage, RoutingState::Domain::Sound);
		if (graphState.setPatch(RoutingState::defaultPatch(RoutingState::Domain::Sound)) != deluge::fx_routing::Error::None) return 15;
		Transition graphTransition;
		graphTransition.panic(graphState, true);
		GainRamps graphGains;
		DelayHandoff graphHandoff;
		const Plan* graphPrevious = nullptr;
		std::array<StereoSample, (kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES> graphScratch{};
		RenderContext graphRouting{&graphTransition, &graphGains, &graphPrevious, &graphHandoff, 0, graphScratch};
		uint64_t graphDigest = 1469598103934665603ull;
		for (int block = 0; block < 8; ++block) {
			std::array<StereoSample, 64> audio{};
			std::array<int32_t, 64> reverb{};
			graph.skippingRendering = false;
			graph.render(graphStack, audio, reverb.data(), 0, 0, false, 0, &recorder, &graphRouting);
			for (const auto sample : audio) {
				graphDigest = (graphDigest ^ static_cast<uint32_t>(sample.l)) * 1099511628211ull;
				graphDigest = (graphDigest ^ static_cast<uint32_t>(sample.r)) * 1099511628211ull;
			}
		}
		std::fprintf(stderr, "Sound graph output: %llu vs %llu\n", static_cast<unsigned long long>(graphDigest), static_cast<unsigned long long>(digest));
		if (graphDigest != digest) return 16;
		if (!captureValid || captured.size() != fixedCapture.size()
		    || std::memcmp(captured.data(), fixedCapture.data(), captured.size() * sizeof(StereoSample)) != 0) return 18;
		auto* panParam = &graphParams.getUnpatchedParamSet()->params[UNPATCHED_GRAPH_POST_PAN];
		if (panParam->setNodeAtPos(0, 0, false) < 0 || panParam->setNodeAtPos(48, 0x60000000, false) < 0) return 19;
		auto* panStack = graphStack->addParam(graphParams.getUnpatchedParamSet(), graphParams.getUnpatchedParamSetSummary(),
		                                     UNPATCHED_GRAPH_POST_PAN, panParam);
		if (!panParam->grabValueFromPos(48, panStack) || panParam->getCurrentValue() != 0x60000000) return 20;
		XMLSerializer saved;
		saved.writeOpeningTagBeginning("soundParams");
		Sound::writeParamsToFile(saved, &graphParams, true);
		saved.writeClosingTag("soundParams");
		std::string savedText(saved.getBufferPtr(), saved.bytesWritten());
		XMLMemoryReader reader;
		reader.use(savedText);
		AudioEngine::fxAllowStorageLog = true;
		if (std::strcmp(reader.readNextTagOrAttributeName(), "soundParams")) return 21;
		reader.match('{');
		ParamManagerForTimeline restored;
		if (restored.setupWithPatching() != ::Error::NONE) return 22;
		Sound::initParams(&restored);
		bool foundPan = false;
		const char* field;
		while (*(field = reader.readNextTagOrAttributeName())) {
			if (!std::strcmp(field, "fxGraphPostPan")) {
				if (!Sound::readParamTagFromFile(reader, field, &restored, 1024)) return 23;
				foundPan = true;
			}
			else reader.exitTag();
		}
		auto& restoredPan = restored.getUnpatchedParamSet()->params[UNPATCHED_GRAPH_POST_PAN];
		AudioEngine::fxAllowStorageLog = false;
		if (!foundPan || restoredPan.nodes.getNumElements() != 2 || restoredPan.getCurrentValue() != 0x60000000
		    || restoredPan.nodes.getElement(0)->value != 0 || restoredPan.nodes.getElement(0)->pos != 0
		    || restoredPan.nodes.getElement(0)->interpolated || restoredPan.nodes.getElement(1)->interpolated
		    || restoredPan.nodes.getElement(1)->value != 0x60000000 || restoredPan.nodes.getElement(1)->pos != 48) return 24;
		std::fprintf(stderr, "Sound graph pan automation XML round trip passed.\n");
		// Clear the seeded tail so nonzero output must come from the real voice.
		fxObservedDelayRateCount = 0;
		graph.delay.discardBuffers();
		graph.delay.repeatsUntilAbandon = 0;
		int16_t mpe[kNumExpressionDimensions]{};
		graph.noteOnPostArpeggiator(graphStack->addSoundFlags(), 60, 60, 100, mpe, 0, 0, 0, 16);
		if (!graph.hasActiveVoices()) return 25;
		bool heardVoice = false;
		for (int block = 0; block < 8; ++block) {
			std::array<StereoSample, 64> audio{};
			std::array<int32_t, 64> verb{};
			graph.render(graphStack, audio, verb.data(), 0, 0, false, 0, nullptr, &graphRouting);
			for (auto sample : audio) heardVoice |= sample.l != 0 || sample.r != 0;
		}
		if (!heardVoice) return 26;
		std::fprintf(stderr, "Real oscillator voice produced audio through graph.\n");
		auto measure = [&](bool desiredGraph) {
			graph.postReverbVolumeLastTime = 1 << 25;
			for (int i = 0; i < 128; ++i) { graph.delay.primaryBuffer.writeNative({1 << 28, 1 << 28}); graph.delay.primaryBuffer.moveOn(); }
			for (int i = 0; i < 128; ++i) graph.delay.primaryBuffer.moveBack();
			graph.delay.repeatsUntilAbandon = 4;
			graphTransition.poll(graphState, desiredGraph);
			fxObservedDelayRateCount = 0;
			int64_t left = 0, right = 0;
			for (int block = 0; block < 4; ++block) {
				std::array<StereoSample, 64> audio{};
				std::array<int32_t, 64> reverb{};
				graph.skippingRendering = false;
				graph.render(graphStack, audio, reverb.data(), 0, 0, false, 0, nullptr, &graphRouting);
				if (block == 3) for (auto sample : audio) { left += std::abs(int64_t(sample.l)); right += std::abs(int64_t(sample.r)); }
			}
			assert(graphTransition.graphMode() == desiredGraph);
			assert(graphTransition.stage() == Transition::Stage::Stable);
			return std::pair(left, right);
		};
		auto graphBefore = measure(true);
		auto fixedAfter = measure(false);
		auto graphAgain = measure(true);
		std::fprintf(stderr, "Graph/fixed/graph levels: %lld/%lld %lld/%lld %lld/%lld\n",
		             graphBefore.first, graphBefore.second, fixedAfter.first, fixedAfter.second,
		             graphAgain.first, graphAgain.second);
		if (!graphBefore.first || !graphBefore.second || !fixedAfter.first || !fixedAfter.second
		    || !graphAgain.first || !graphAgain.second || graphBefore.first >= graphBefore.second
		    || fixedAfter.first != fixedAfter.second || graphAgain.first >= graphAgain.second) return 17;
		// Keep this host-only instance alive until process exit; the minimal
		// fixture does not supply the production allocator's full teardown.
	}
	fxObservedDelayRateCount = 0;
	FixtureSound sound;
	ParamManagerForTimeline params;
	if (params.setupWithPatching() != Error::NONE) return 1;
	Sound::initParams(&params);
	sound.skippingRendering = false;
	alignas(std::max_align_t) char stackMemory[MODEL_STACK_MAX_SIZE]{};
	auto* stack = setupModelStackWithThreeMainThingsButNoNoteRow(stackMemory, nullptr, &sound, nullptr, &params);
	std::array<StereoSample, 64> output{};
	std::array<int32_t, 64> reverb{};
	sound.render(stack, output, reverb.data(), 0, 0, false, 0, nullptr, nullptr);
	using namespace deluge::fx_routing;
	RoutingState::Storage storage{};
	RoutingState state(storage, RoutingState::Domain::Sound);
	Patch patch{};
	patch.moduleCount = 2;
	patch.modules[0] = {kInputId, ModuleType::Input, 0, 0, 0};
	patch.modules[1] = {kOutputId, ModuleType::Output, 0, 14, 0};
	patch.cableCount = 2;
	patch.cables[0] = {{kInputId, Port::LeftOutput}, {kOutputId, Port::LeftInput}, 0, false};
	patch.cables[1] = {{kInputId, Port::RightOutput}, {kOutputId, Port::RightInput}, 0, false};
	if (state.setPatch(patch) != deluge::fx_routing::Error::None) return 2;
	Transition transition;
	transition.panic(state, true);
	GainRamps gains;
	DelayHandoff handoff;
	const Plan* previous = nullptr;
	std::array<StereoSample, (kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES> scratch{};
	RenderContext routing{&transition, &gains, &previous, &handoff, 0, scratch};
	sound.skippingRendering = false;
	sound.delay.repeatsUntilAbandon = 1;
	sound.paramFinalValues[deluge::modulation::params::GLOBAL_DELAY_FEEDBACK - deluge::modulation::params::FIRST_GLOBAL] = 1 << 28;
	sound.paramFinalValues[deluge::modulation::params::GLOBAL_DELAY_RATE - deluge::modulation::params::FIRST_GLOBAL] = 1 << 24;
	sound.render(stack, output, reverb.data(), 0, 0, false, 0, nullptr, &routing);
	if (sound.delay.isActive()) {
		if (!std::getenv("FX_SKIP_BYPASS_ASSERT")) { std::fprintf(stderr, "Delay activated despite no Delay module\n"); return 3; }
		sound.delay.discardBuffers();
		sound.delay.repeatsUntilAbandon = 1;
	}
	// Fade from the dry custom route to the fixed route with synced Delay.
	// Observe actual setup inputs: the switch must transform the raw rate once.
	const int32_t rawRate = 1 << 24;
	sound.delay.syncLevel = SYNC_LEVEL_16TH;
	const int32_t effective = sound.delay.effectiveRate(rawRate, 1u << 24);
	if (!handoff.prepare(effective, 0, true)) return 4;
	if (state.setPatch(RoutingState::defaultPatch(RoutingState::Domain::Sound)) != deluge::fx_routing::Error::None) return 5;
	transition.poll(state, true);
	fxObservedDelayRateCount = 0;
	for (int block = 0; block < 2; ++block) {
		sound.skippingRendering = false;
		sound.render(stack, output, reverb.data(), 0, 0, false, 0, nullptr, &routing);
	}
	if (fxObservedDelayRateCount != 1 || fxObservedDelayRates[0] != rawRate || !sound.delay.isActive()) {
		std::fprintf(stderr, "Bad synced switch: calls=%u rates=%d,%d,%d expected=%d effective=%d active=%d\n",
		             fxObservedDelayRateCount, fxObservedDelayRates[0], fxObservedDelayRates[1], fxObservedDelayRates[2],
		             rawRate, effective, sound.delay.isActive());
		return 6;
	}
	return 0;
}
