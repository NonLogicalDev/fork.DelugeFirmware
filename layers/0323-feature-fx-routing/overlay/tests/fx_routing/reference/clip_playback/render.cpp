#include "model/model_stack.h"
#include "model/song/song.h"
#include "model/clip/audio_clip.h"
#include "processing/audio_output.h"
#include "processing/engines/audio_engine.h"
#include "model/sample/sample.h"
#include "model/voice/voice_sample.h"
#include "model/fx/stutterer.h"
#include "storage/cluster/cluster.h"
#include "modulation/params/param_set.h"
#include "memory/general_memory_allocator.h"
#include "OSLikeStuff/timers_interrupts/timers_interrupts.h"
#include "playback/playback_handler.h"
#ifdef ROUTING_PROBE
#include "model/settings/runtime_feature_settings.h"
#include "gui/ui/fx_routing_editor_state.h"
#endif
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <new>
#include <csignal>
#include <unistd.h>
#include <execinfo.h>
#include <vector>

extern std::vector<StereoSample> captured;
extern bool captureValid;
extern uint32_t fx_test_allocations;
extern uint32_t fx_test_deallocations;
#ifdef FX_AUDIO_OWNER_PROBE
static int fxOwnerAllocationCountdown = -1;
static void (*fxOwnerAllocationAction)() = nullptr;
void fxOwnerBeforeAllocation() {
	if (fxOwnerAllocationCountdown > 0 && --fxOwnerAllocationCountdown == 0) {
		fxOwnerAllocationCountdown = -1;
		auto action = fxOwnerAllocationAction;
		fxOwnerAllocationAction = nullptr;
		if (action) action();
	}
}
#else
void fxOwnerBeforeAllocation() {}
#endif
extern "C" void testForbiddenService() __asm__("__ZN11AudioEngine18solicitVoiceSampleEv");
extern "C" unsigned char testProtectedEditor[] __asm__("_fxRoutingEditor");
namespace AudioEngine {
uintptr_t i2sRXBufferPos = 0;
bool inputMonitoringWarmedUp = true;
bool audioRoutineLocked = false;
q31_t getInputMonitoringGain(uint32_t) { return INT32_MAX; }
#ifdef FX_REAL_GRAIN
int32_t* grainReverbTarget = nullptr;
unsigned grainReverbNonzero = 0;
void feedReverbBackdoorForGrain(int index, q31_t value) {
	if (!grainReverbTarget || index < 0 || index >= 64) std::abort();
	grainReverbTarget[index] += value;
	grainReverbNonzero += value != 0;
}
#endif
}
static std::array<int32_t, SSI_RX_BUFFER_NUM_SAMPLES * NUM_MONO_INPUT_CHANNELS> input{};
extern "C" int32_t* getRxBufferEnd() { return input.data() + input.size(); }
struct OutputAccess : Output {
	using Output::activeClip;
	using Output::recorder;
};

#ifdef ROUTING_PROBE
#ifdef FX_AUDIO_OWNER_PROBE
static AudioOutput* copyOutputToDelete;
static deluge::fx_routing::AudioRoutingOwner* copySourceToChange;
static void deleteCopyOutput() {
	AudioEngine::audioRoutineLocked = true;
	delete copyOutputToDelete;
	copyOutputToDelete = nullptr;
	AudioEngine::audioRoutineLocked = false;
}
static void changeCopyGeneration() {
	ENTER_CRITICAL_SECTION();
	++copySourceToChange->generation();
	EXIT_CRITICAL_SECTION();
}

static int testOwnerCopy(bool retireSource) {
	using namespace deluge::fx_routing;
	runtimeFeatureSettings.set(RuntimeFeatureSettingType::NLFXRouting, RuntimeFeatureStateToggle::On);
	auto* song = new Song;
	currentSong = song;
	auto patch = RoutingState::fixedRenderPatch();
	patch.cables[0].gainMilliDb = -12000;
	AudioOutput* source = new AudioOutput;
	AudioOutput* target = new AudioOutput;
	AudioOutput* retiringTarget = new AudioOutput;
	AudioRoutingOwner* sourceOwner = nullptr;
	AudioRoutingOwner* targetOwner = nullptr;
	AudioRoutingOwner* retiringOwner = nullptr;
	if (AudioOutput::prepareUnpublishedRoutingOwner(patch, true, sourceOwner) != deluge::fx_routing::Error::None
	    || AudioOutput::prepareUnpublishedRoutingOwner(RoutingState::defaultPatch(), true, targetOwner)
	           != deluge::fx_routing::Error::None
	    || AudioOutput::prepareUnpublishedRoutingOwner(RoutingState::defaultPatch(), true, retiringOwner)
	           != deluge::fx_routing::Error::None) return 51;
	auto& registry = AudioOutput::routingOwnerRegistry();
	ENTER_CRITICAL_SECTION();
	const bool attached = source->attachRoutingOwnerLocked(sourceOwner) && target->attachRoutingOwnerLocked(targetOwner)
	                      && retiringTarget->attachRoutingOwnerLocked(retiringOwner) && registry.pinLocked(*sourceOwner)
	                      && registry.pinLocked(*targetOwner) && registry.pinLocked(*retiringOwner);
	EXIT_CRITICAL_SECTION();
	if (!attached) return 52;
	const auto beforeNoop = fx_test_allocations;
	if (AudioOutput::copyPinnedRoutingPatch(song, *sourceOwner, *sourceOwner) != deluge::fx_routing::Error::None
	    || fx_test_allocations != beforeNoop) return 53;
	for (unsigned failure = 1; failure <= 4; ++failure) {
		fx_test_fail_allocation = fx_test_allocations + failure;
		const auto result = AudioOutput::copyPinnedRoutingPatch(song, *sourceOwner, *targetOwner);
		fx_test_fail_allocation = -1;
		if (result == deluge::fx_routing::Error::None || targetOwner->state().hasCustomPatch()) return 54;
	}
	copySourceToChange = sourceOwner;
	fxOwnerAllocationAction = changeCopyGeneration;
	fxOwnerAllocationCountdown = 3; // After both contexts and the source snapshot, during destination preparation.
	if (AudioOutput::copyPinnedRoutingPatch(song, *sourceOwner, *targetOwner) == deluge::fx_routing::Error::None
	    || fxOwnerAllocationCountdown != -1 || targetOwner->state().hasCustomPatch()) return 55;
	if (AudioOutput::copyPinnedRoutingPatch(song, *sourceOwner, *targetOwner) != deluge::fx_routing::Error::None
	    || !targetOwner->state().hasCustomPatch() || targetOwner->state().patch().cables[0].gainMilliDb != -12000) return 56;
	copyOutputToDelete = retireSource ? source : retiringTarget;
	fxOwnerAllocationAction = deleteCopyOutput;
	fxOwnerAllocationCountdown = 3;
	if (AudioOutput::copyPinnedRoutingPatch(song, *sourceOwner, *retiringOwner) == deluge::fx_routing::Error::None
	    || fxOwnerAllocationCountdown != -1 || retiringOwner->state().hasCustomPatch()) return 57;
	if (retireSource) source = nullptr;
	else retiringTarget = nullptr;
	AudioEngine::audioRoutineLocked = true;
	delete source;
	delete target;
	delete retiringTarget;
	AudioEngine::audioRoutineLocked = false;
	ENTER_CRITICAL_SECTION();
	const bool unpinned = registry.unpinLocked(*sourceOwner) && registry.unpinLocked(*targetOwner)
	                      && registry.unpinLocked(*retiringOwner);
	EXIT_CRITICAL_SECTION();
	if (!unpinned) return 58;
	AudioOutput::reclaimRetiredRoutingResources();
	currentSong = nullptr;
	return 0;
}

// Exercise the real AudioOutput owner, reservation and teardown methods. Song,
// allocator and device services are host stand-ins, not a full playback test.
static int testDetachedOverdub(bool enabled) {
	using namespace deluge::fx_routing;
	auto flag = [](bool value) {
		runtimeFeatureSettings.set(RuntimeFeatureSettingType::NLFXRouting,
		                           value ? RuntimeFeatureStateToggle::On : RuntimeFeatureStateToggle::Off);
	};
	flag(enabled);
	auto patch = RoutingState::fixedRenderPatch();
	patch.cables[0].gainMilliDb = -12000;
	auto* source = new AudioOutput;
	auto* target = new AudioOutput;
	auto* occupied = new AudioOutput;
	AudioRoutingOwner* sourceOwner = nullptr;
	AudioRoutingOwner* occupiedOwner = nullptr;
	if (AudioOutput::prepareUnpublishedRoutingOwner(patch, enabled, sourceOwner) != deluge::fx_routing::Error::None) return 31;
	if (AudioOutput::prepareUnpublishedRoutingOwner(RoutingState::defaultPatch(), enabled, occupiedOwner) != deluge::fx_routing::Error::None) return 32;
	auto& registry = AudioOutput::routingOwnerRegistry();
	ENTER_CRITICAL_SECTION();
	const bool attached = source->attachRoutingOwnerLocked(sourceOwner) && occupied->attachRoutingOwnerLocked(occupiedOwner)
	                      && registry.pinLocked(*sourceOwner);
	EXIT_CRITICAL_SECTION();
	if (!attached) return 33;

	const auto beforeLaunchAlloc = fx_test_allocations;
	const auto beforeLaunchFree = fx_test_deallocations;
	AudioEngine::audioRoutineLocked = true;
	if (target->takeOverdubRouting(*source)) return 34; // No reservation must not silently copy a default graph.
	if (fx_test_allocations != beforeLaunchAlloc || fx_test_deallocations != beforeLaunchFree) return 35;
	AudioEngine::audioRoutineLocked = false;
	AudioOutput::servicePinnedRoutingOwner(*sourceOwner);
	const auto afterReserveAlloc = fx_test_allocations;
	if (afterReserveAlloc <= beforeLaunchAlloc) return 36;
	AudioOutput::servicePinnedRoutingOwner(*sourceOwner);
	if (fx_test_allocations != afterReserveAlloc) return 37; // Matching reservation must be reused.

	AudioEngine::audioRoutineLocked = true;
	const auto beforeTransfersFree = fx_test_deallocations;
	if (occupied->takeOverdubRouting(*source)) return 38; // Failed attach must return the reservation.
	flag(!enabled);
	if (target->takeOverdubRouting(*source)) return 39; // A changed feature flag cannot use the old reserve.
	flag(enabled);
	if (!target->takeOverdubRouting(*source)) return 40;
	ENTER_CRITICAL_SECTION();
	auto* copied = target->routingOwnerLocked();
	const bool copiedCorrectly = copied && copied != sourceOwner && copied->state().hasCustomPatch()
	                             && copied->state().patch().cables[0].gainMilliDb == -12000
	                             && copied->hasScratch() == enabled;
	EXIT_CRITICAL_SECTION();
	if (!copiedCorrectly) return 41;
	if (fx_test_allocations != afterReserveAlloc || fx_test_deallocations != beforeTransfersFree) return 42;
	delete target;
	delete occupied;
	delete source;
	if (fx_test_allocations != afterReserveAlloc || fx_test_deallocations != beforeTransfersFree) return 43;
	ENTER_CRITICAL_SECTION();
	const bool retired = !sourceOwner->targetLocked() && registry.unpinLocked(*sourceOwner);
	EXIT_CRITICAL_SECTION();
	if (!retired) return 44;
	AudioEngine::audioRoutineLocked = false;
	AudioOutput::reclaimRetiredRoutingResources();
	if (fx_test_deallocations <= beforeTransfersFree) return 45;
	return 0;
}
#endif

static int testRoutingStorage(bool enabled) {
	using namespace deluge::fx_routing;
	runtimeFeatureSettings.set(RuntimeFeatureSettingType::NLFXRouting,
	                           enabled ? RuntimeFeatureStateToggle::On : RuntimeFeatureStateToggle::Off);
	auto* source = new AudioOutput;
	auto* target = new AudioOutput;
	auto patch = RoutingState::fixedRenderPatch();
	patch.cables[0].gainMilliDb = -12000;
	for (unsigned failAt = 1; failAt <= (enabled ? 4u : 3u); ++failAt) {
		const auto beforeAlloc = fx_test_allocations;
		const auto beforeFree = fx_test_deallocations;
		fx_test_fail_allocation = beforeAlloc + failAt;
		if (source->setRoutingPatch(patch, true) != deluge::fx_routing::Error::NoMemory
		    || source->fxRouting.hasStorage() || source->fxRouting.hasCustomPatch() || source->fxRetirement_
		    || fx_test_deallocations - beforeFree != failAt - 1) return 16;
	}
	fx_test_fail_allocation = -1;
	if (source->setRoutingPatch(patch, true) != deluge::fx_routing::Error::None
	    || !source->fxRouting.hasStorage() || !source->fxRetirement_) return 10;
	auto allocate = [](size_t size) { return std::malloc(size); };
	auto release = [](void* memory) { std::free(memory); };
	if (source->fxOverdubReserve_.prepare(patch, source->fxRoutingGeneration_, enabled, allocate, release)
	    != OverdubReservationSlot::PrepareResult::Ready) return 11;
	const auto allocations = fx_test_allocations;
	const auto deallocations = fx_test_deallocations;
	AudioEngine::audioRoutineLocked = true;
	if (!target->takeOverdubRouting(*source) || !target->fxRouting.hasStorage()
	    || !target->fxRouting.hasCustomPatch() || target->fxRouting.patch().cables[0].gainMilliDb != -12000
	    || !target->fxRetirement_ || (target->fxRoutingScratch_ != nullptr) != enabled) return 12;
	AudioOutput::PreparedRoutingEdit blocked;
	if (source->setRoutingPatch(patch, true) != deluge::fx_routing::Error::Busy
	    || source->prepareRoutingPatch(patch, blocked, true) != deluge::fx_routing::Error::Busy) return 17;
	if (fx_test_allocations != allocations) return 13;
	delete target;
	delete source;
	if (fx_test_allocations != allocations || fx_test_deallocations != deallocations) return 14;
	AudioEngine::audioRoutineLocked = false;
	AudioOutput::reclaimRetiredRoutingResources();
	if (fx_test_deallocations == deallocations) return 15;
	return 0;
}
#endif

static void reportFault(int signal, siginfo_t* info, void*) {
	dprintf(STDERR_FILENO, "clip host signal %d at %p\n", signal, info->si_addr);
	void* frames[32];
	backtrace_symbols_fd(frames, backtrace(frames, 32), STDERR_FILENO);
	std::_Exit(128 + signal);
}
int main(int argc, char** argv) {
	struct sigaction action{};
	action.sa_sigaction = reportFault;
	action.sa_flags = SA_SIGINFO;
	sigaction(SIGBUS, &action, nullptr);
	sigaction(SIGSEGV, &action, nullptr);
	if (argc == 3 && !std::strcmp(argv[2], "trap")) testForbiddenService();
	if (argc == 3 && !std::strcmp(argv[2], "guard")) return *static_cast<volatile unsigned char*>(testProtectedEditor);
#ifdef ROUTING_PROBE
	if (argc == 3 && !std::strcmp(argv[2], "storage-on")) return testRoutingStorage(true);
	if (argc == 3 && !std::strcmp(argv[2], "storage-off")) return testRoutingStorage(false);
#ifdef FX_AUDIO_OWNER_PROBE
	if (argc == 3 && !std::strcmp(argv[2], "owner-overdub-on")) return testDetachedOverdub(true);
	if (argc == 3 && !std::strcmp(argv[2], "owner-overdub-off")) return testDetachedOverdub(false);
	if (argc == 3 && !std::strcmp(argv[2], "owner-copy-retire-source")) return testOwnerCopy(true);
	if (argc == 3 && !std::strcmp(argv[2], "owner-copy-retire-target")) return testOwnerCopy(false);
#endif
#endif
	if (argc < 2 || argc > 3) return 1;
	functionsInit();
	const size_t frameCount = 8192;
	const size_t renderFrames = (std::getenv("FX_STUTTER_REFERENCE") || std::getenv("FX_GRAIN_REFERENCE")
	                             || std::getenv("FX_PREFX_FULL")) ? 131072 : frameCount;
	Song* song = new Song;
	AudioOutput* output = new AudioOutput;
	// Explicitly opt in. A new track otherwise stays in Fixed Chain even with the global flag on.
	if (!std::getenv("FX_FLAG_OFF")) output->setFxRoutingModeLocked(deluge::fx_routing::RoutingMode::Graph);
	AudioClip* clip = new AudioClip;
	static_cast<Output*>(output)->*static_cast<Clip* Output::*>(&OutputAccess::activeClip) = clip;
	output->mode = AudioOutputMode::player;
	clip->output = output;
	clip->loopLength = 1;
	clip->doingLateStart = false;
	auto* sample = new Sample;
	sample->byteDepth = 4;
	sample->numChannels = 2;
	sample->bitMask = UINT32_MAX;
	sample->lengthInSamples = frameCount;
	sample->audioDataLengthBytes = frameCount * 8;
	clip->sampleHolder.audioFile = sample;
	clip->sampleHolder.startPos = 0;
	clip->sampleHolder.endPos = frameCount;
	clip->sampleHolder.neutralPhaseIncrement = kMaxSampleValue;
	clip->guide.playDirection = 1;
	clip->guide.sequenceSyncLengthTicks = 0;
	auto* clusterMemory = std::malloc(sizeof(Cluster) + frameCount * 8);
	if (!clusterMemory) return 5;
	auto* cluster = new (clusterMemory) Cluster;
	// The generated reader retains 32-bit address arithmetic. Do not compare a host buffer that wraps it.
	if ((reinterpret_cast<uintptr_t>(cluster->data) >> 32)
	    != (reinterpret_cast<uintptr_t>(cluster->data + frameCount * 8) >> 32)) return 6;
	for (int i = 0; i < static_cast<int>(frameCount); ++i) {
		int32_t frame[] = {(i % 31 + 1) << 23, -((i % 29 + 1) << 22)};
		std::memcpy(cluster->data + i * 8, frame, sizeof(frame));
	}
	auto* voice = new VoiceSample;
	voice->forAudioClip = true;
	voice->clusters[0] = cluster;
	voice->currentPlayPos = cluster->data;
	voice->clusterStartLocation = cluster->data;
	voice->reassessmentLocation = cluster->data + frameCount * 8;
	clip->voiceSample = voice;
	output->resetEnvelope();
	output->inputChannel = AudioInputChannel::STEREO;
	output->delay.syncLevel = SYNC_LEVEL_NONE;
	if (clip->paramManager.setupUnpatched() != Error::NONE) return 2;
	GlobalEffectable::initParams(&clip->paramManager);
	auto* controls = clip->paramManager.getUnpatchedParamSet();
	controls->params[deluge::modulation::params::UNPATCHED_BASS].setCurrentValueBasicForSetup(1 << 29);
	controls->params[deluge::modulation::params::UNPATCHED_DELAY_AMOUNT].setCurrentValueBasicForSetup(0);
	controls->params[deluge::modulation::params::UNPATCHED_REVERB_SEND_AMOUNT].setCurrentValueBasicForSetup(0);
	if (const char* prefx = std::getenv("FX_PREFX_REFERENCE")) {
		using namespace deluge::modulation::params;
		const bool all = !std::strcmp(prefx, "combined");
		if (all || !std::strcmp(prefx, "saturation")) output->clippingAmount = 6;
		if (all || !std::strcmp(prefx, "filter")) {
			controls->params[UNPATCHED_LPF_FREQ].setCurrentValueBasicForSetup(0);
			controls->params[UNPATCHED_LPF_RES].setCurrentValueBasicForSetup(-(1 << 29));
		}
		if (all || !std::strcmp(prefx, "reduction")) {
			controls->params[UNPATCHED_BITCRUSHING].setCurrentValueBasicForSetup(0);
			controls->params[UNPATCHED_SAMPLE_RATE_REDUCTION].setCurrentValueBasicForSetup(0);
		}
	}
	if (std::getenv("FX_PREFX_FULL")) {
		currentSong = song;
		output->setModFXType(!std::strcmp(std::getenv("FX_PREFX_FULL"), "grain") ? ModFXType::GRAIN : ModFXType::CHORUS);
		controls->params[deluge::modulation::params::UNPATCHED_MOD_FX_DEPTH].setCurrentValueBasicForSetup(1 << 30);
		controls->params[deluge::modulation::params::UNPATCHED_MOD_FX_FEEDBACK].setCurrentValueBasicForSetup(0);
		controls->params[deluge::modulation::params::UNPATCHED_STUTTER_RATE].setCurrentValueBasicForSetup(INT32_MAX);
		StutterConfig config{};
		config.quantized = false;
		if (stutterer.beginStutter(static_cast<ModControllableAudio*>(output), &clip->paramManager, config,
		                          song->getInputTickMagnitude(), playbackHandler.getTimePerInternalTickInverse()) != ::Error::NONE) return 29;
	}
	SampleRecorder recorder{};
	recorder.recordingOwnClip = argc == 3;
	static_cast<Output*>(output)->*static_cast<SampleRecorder* Output::*>(&OutputAccess::recorder) = &recorder;
#ifdef ROUTING_PROBE
	runtimeFeatureSettings.set(RuntimeFeatureSettingType::NLFXRouting,
	                           std::getenv("FX_FLAG_OFF") ? RuntimeFeatureStateToggle::Off : RuntimeFeatureStateToggle::On);
	std::array<StereoSample, (deluge::fx_routing::kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES> scratch{};
	output->fxRoutingScratch_ = scratch.data();
	deluge::fx_routing::Patch transitionPatch{};
	bool transitionDuringPlayback = false;
	size_t transitionAtBlock = 1;
	if (std::getenv("FX_SOUND_GRAPH")) {
		const auto patch = deluge::fx_routing::RoutingState::defaultPatch(deluge::fx_routing::RoutingState::Domain::Sound);
		if (output->setRoutingPatch(patch, true) != deluge::fx_routing::Error::None) return 32;
	}
	if (std::getenv("FX_FULL_DEFAULT")) {
		auto patch = deluge::fx_routing::RoutingState::defaultPatch();
		if (std::getenv("FX_NO_RECORDER")) {
			if (patch.modules[patch.moduleCount - 1].id != deluge::fx_routing::kRecorderId) return 33;
			--patch.moduleCount;
			patch.cableCount -= 2;
		}
		if (output->setRoutingPatch(patch, true)
		    != deluge::fx_routing::Error::None) return 31;
		if (std::getenv("FX_FULL_DEFAULT_MOVE")) {
			patch.modules[1].column = 2;
			transitionPatch = patch;
			transitionDuringPlayback = true;
			transitionAtBlock = std::getenv("FX_GRAIN_REFERENCE") ? 1400 : 1;
			currentSong = song;
			song->firstOutput = output;
		}
	}
	if (const char* mode = std::getenv("FX_PREFX_GRAPH")) {
		using namespace deluge::fx_routing;
		auto patch = RoutingState::fixedRenderPatch();
		patch.modules[patch.moduleCount++] = {kSaturationId, ModuleType::Saturation, 2, 0, 0};
		patch.modules[patch.moduleCount++] = {kFiltersId, ModuleType::Filters, 2, 0, 1};
		patch.modules[patch.moduleCount++] = {kBitReductionId, ModuleType::BitReduction, 2, 0, 2};
		const bool full = !std::strncmp(mode, "serial-full", 11);
		const bool serial = !std::strncmp(mode, "serial", 6);
		if (full) {
			patch.modules[patch.moduleCount++] = {kModFxId, ModuleType::ModFX, 2, 0, 3};
			patch.modules[patch.moduleCount++] = {kStutterId, ModuleType::Stutter, 2, 0, 4};
		}
		patch.cableCount = 0;
		if (std::strcmp(mode, "wet") && std::strcmp(mode, "transition") && std::strncmp(mode, "serial", 6))
			patch.cables[patch.cableCount++] = {{kInputId, Port::Output}, {kOutputId, Port::Input}, 0, false};
		if (std::strcmp(mode, "dry")) {
			patch.cables[patch.cableCount++] = {{kInputId, Port::Output}, {kSaturationId, Port::Input}, 0, false};
			patch.cables[patch.cableCount++] = {{kSaturationId, Port::Output}, {kFiltersId, Port::Input}, 0, false};
			patch.cables[patch.cableCount++] = {{kFiltersId, Port::Output}, {kBitReductionId, Port::Input}, 0, false};
			patch.cables[patch.cableCount++] = {{kBitReductionId, Port::Output}, {full ? kModFxId : serial ? kEqualizerId : kOutputId, Port::Input}, 0, false};
			if (full) patch.cables[patch.cableCount++] = {{kModFxId, Port::Output}, {kEqualizerId, Port::Input}, 0, false};
			if (serial) {
				patch.cables[patch.cableCount++] = {{kEqualizerId, Port::Output}, {kDelayId, Port::Input}, 0, false};
				patch.cables[patch.cableCount++] = {{kDelayId, Port::DelayMix}, {full ? kStutterId : kOutputId, Port::Input}, 0, false};
				if (full) patch.cables[patch.cableCount++] = {{kStutterId, Port::Output}, {kOutputId, Port::Input}, 0, false};
			}
		}
		// These stages used to run outside the graph. A fixed-chain reference now needs them explicitly.
		if (serial) {
			patch.modules[patch.moduleCount++] = {kLevelPanId, ModuleType::LevelPan, 1, 1, 2};
			patch.modules[patch.moduleCount++] = {kCompressorId, ModuleType::Compressor, 1, 1, 3};
			patch.modules[patch.moduleCount++] = {kRecorderId, ModuleType::Recorder, 1, 1, 4};
			patch.cables[patch.cableCount - 1].to = {kLevelPanId, Port::Input};
			patch.cables[patch.cableCount++] = {{kLevelPanId, Port::Output}, {kCompressorId, Port::Input}, 0, false};
			patch.cables[patch.cableCount++] = {{kCompressorId, Port::Output}, {kOutputId, Port::Input}, 0, false};
		}
		if (!std::strcmp(mode, "serial-mono") || !std::strcmp(mode, "serial-full-mono")
		    || !std::strncmp(mode, "serial-full-bus-mono", 20)) {
			const auto stereo = patch;
			patch.cableCount = 0;
			for (unsigned i = 0; i < stereo.cableCount; ++i) {
				for (int channel = 0; channel < 2; ++channel) {
					auto cable = stereo.cables[i];
					cable.from.port = cable.from.module == kDelayId ? (channel ? Port::DelayMixRight : Port::DelayMixLeft)
					                                                   : (channel ? Port::RightOutput : Port::LeftOutput);
					cable.to.port = channel ? Port::RightInput : Port::LeftInput;
					patch.cables[patch.cableCount++] = cable;
				}
			}
		}
		if (serial) {
			patch.cables[patch.cableCount++] = {{full ? kStutterId : kDelayId, full ? Port::LeftOutput : Port::DelayMixLeft}, {kRecorderId, Port::LeftInput}, 0, false};
			patch.cables[patch.cableCount++] = {{full ? kStutterId : kDelayId, full ? Port::RightOutput : Port::DelayMixRight}, {kRecorderId, Port::RightInput}, 0, false};
		}
		if (std::strstr(mode, "-bus")) {
			patch.modules[patch.moduleCount++] = {kReverbSendId, ModuleType::ReverbSend, 3, 0, 0};
			patch.modules[patch.moduleCount++] = {kReverbBusId, ModuleType::ReverbBus, 3, 0, 1};
			patch.cables[patch.cableCount++] = {{full ? kStutterId : kDelayId, full ? Port::LeftOutput : Port::DelayMixLeft}, {kReverbSendId, Port::LeftInput}, 0, false};
			patch.cables[patch.cableCount++] = {{full ? kStutterId : kDelayId, full ? Port::RightOutput : Port::DelayMixRight}, {kReverbSendId, Port::RightInput}, 0, false};
			patch.cables[patch.cableCount++] = {{kReverbSendId, Port::MonoOutput}, {kReverbBusId, Port::MonoInput},
			                                     0, std::strstr(mode, "-bus-muted") != nullptr
			                                         || !std::strcmp(mode, "serial-bus-transition")};
			if (std::strstr(mode, "-grain"))
				patch.cables[patch.cableCount++] = {{kModFxId, Port::GrainReverb}, {kReverbBusId, Port::MonoInput},
				                                     0, std::strstr(mode, "-grain-muted") != nullptr
				                                         || std::strstr(mode, "-grain-transition") != nullptr};
		}
		if (!std::strcmp(mode, "serial-bus-transition") || !std::strcmp(mode, "serial-full-bus-grain-transition")) {
			if (output->setRoutingPatch(patch, true) != deluge::fx_routing::Error::None) return 30;
			patch.cables[patch.cableCount - 1].muted = false;
			transitionPatch = patch;
			transitionDuringPlayback = true;
			if (full) transitionAtBlock = 1400; // Wait until Grain produces wet audio.
			currentSong = song;
			song->firstOutput = output;
		}
		else if (!std::strcmp(mode, "transition")) {
			transitionPatch = patch;
			transitionDuringPlayback = true;
			currentSong = song;
			song->firstOutput = output;
		}
		else if (output->setRoutingPatch(patch, true) != deluge::fx_routing::Error::None) return 28;
	}
	if (const char* mode = std::getenv("FX_REVERB_REFERENCE")) {
		using namespace deluge::fx_routing;
		if (!std::strcmp(mode, "editor")) {
			using Editor = deluge::gui::fx_routing::EditorState;
			Editor editor;
			if (!editor.open(RoutingState::fixedRenderPatch())) return 24;
			auto publish = [&](Editor::Result result) {
				return result == Editor::Result::Changed
				       && output->setRoutingPatch(editor.lastValidPatch(), true) == deluge::fx_routing::Error::None;
			};
			auto connectPads = [&](int x1, int y1, int x2, int y2, int page) {
				if (editor.press(x1, y1, page) != Editor::Result::EndpointSelected) return false;
				const auto result = editor.press(x2, y2, page);
				editor.release(x1, y1, page);
				editor.release(x2, y2, page);
				return publish(result);
			};
			if (!connectPads(0, 0, 14, 0, 0) || !publish(editor.adjustGain(12))
			    || !connectPads(1, 0, 15, 0, 0) || !publish(editor.adjustGain(12))) return 25;
			for (int i = 0; i < 6; ++i)
				if (!editor.selectCable(0) || !publish(editor.disconnect())) return 26;
			if (!publish(editor.addModule(kReverbSendId, 0, 0, 1))
			    || !publish(editor.addModule(kReverbBusId, 4, 0, 1))
			    || !publish(editor.connectAcrossPages({kInputId, Port::LeftOutput}, {kReverbSendId, Port::LeftInput}))
			    || !publish(editor.connectAcrossPages({kInputId, Port::RightOutput}, {kReverbSendId, Port::RightInput}))
			    || !connectPads(3, 0, 4, 0, 1)) return 27;
		}
		else {
		auto patch = RoutingState::fixedRenderPatch();
		patch.cableCount = 0;
		const bool implicit = !std::strcmp(mode, "implicit");
		if (!implicit) {
			patch.modules[patch.moduleCount++] = {kReverbSendId, ModuleType::ReverbSend, 1, 0, 0};
			patch.modules[patch.moduleCount++] = {kReverbBusId, ModuleType::ReverbBus, 1, 4, 0};
		}
		for (auto [from, to] : {std::pair{Port::LeftOutput, Port::LeftInput},
		                        std::pair{Port::RightOutput, Port::RightInput}}) {
			patch.cables[patch.cableCount++] = {{kInputId, from}, {kOutputId, to}, 0, false};
			if (!implicit) patch.cables[patch.cableCount++] = {{kInputId, from}, {kReverbSendId, to}, 0, false};
		}
		if (!implicit)
			patch.cables[patch.cableCount++] = {{kReverbSendId, Port::MonoOutput}, {kReverbBusId, Port::MonoInput},
			                                     0, !std::strcmp(mode, "muted")};
		if (!std::strcmp(mode, "transition")) {
			transitionPatch = patch;
			transitionDuringPlayback = true;
			currentSong = song;
			song->firstOutput = output;
		}
		else if (output->setRoutingPatch(patch, true) != deluge::fx_routing::Error::None) return 22;
		}
	}
	// Fixed-equivalence cases need the editable signal path, including its fader, compressor and taps.
	// Move EQ so that the engine must install an actual plan, not use the canonical shortcut.
	auto serialGraph = [] {
		auto patch = deluge::fx_routing::RoutingState::defaultPatch();
		for (auto& module : patch.modules) if (module.id == deluge::fx_routing::kEqualizerId) ++module.column;
		return patch;
	};
	if (const char* mode = std::getenv("FX_MODFX_REFERENCE")) {
		using namespace deluge::fx_routing;
		const bool enabled = std::strcmp(mode, "dry-off") != 0;
		const bool grainBus = !std::strncmp(mode, "grain-bus", 9);
		const char* type = std::getenv("FX_MODFX_TYPE");
		ModFXType selected = ModFXType::CHORUS;
		if (type && !std::strcmp(type, "flanger")) selected = ModFXType::FLANGER;
		else if (type && !std::strcmp(type, "phaser")) selected = ModFXType::PHASER;
		else if (type && !std::strcmp(type, "stereo")) selected = ModFXType::CHORUS_STEREO;
		else if (type && !std::strcmp(type, "warble")) selected = ModFXType::WARBLE;
		else if (type && !std::strcmp(type, "dimension")) selected = ModFXType::DIMENSION;
#ifdef FX_REAL_GRAIN
		else if (type && !std::strcmp(type, "grain")) {
			selected = ModFXType::GRAIN;
			currentSong = song;
		}
#endif
		output->setModFXType(enabled ? selected : ModFXType::NONE);
		controls->params[deluge::modulation::params::UNPATCHED_BASS].setCurrentValueBasicForSetup(0);
		controls->params[deluge::modulation::params::UNPATCHED_MOD_FX_DEPTH].setCurrentValueBasicForSetup(1 << 30);
		controls->params[deluge::modulation::params::UNPATCHED_MOD_FX_FEEDBACK].setCurrentValueBasicForSetup(0);
		if (std::strcmp(mode, "legacy") && std::strcmp(mode, "default")) {
			auto patch = RoutingState::fixedRenderPatch();
			patch.modules[patch.moduleCount++] = {kModFxId, ModuleType::ModFX, 0, 0, 6};
			if (!std::strcmp(mode, "series") || !std::strcmp(mode, "transition")) {
				patch = serialGraph();
			}
			else {
				patch.cableCount = 0;
				for (auto [in, out] : {std::pair{Port::LeftOutput, Port::LeftInput},
			                       std::pair{Port::RightOutput, Port::RightInput}}) {
					if (std::strcmp(mode, "wet") && std::strcmp(mode, "muted") && !grainBus)
						patch.cables[patch.cableCount++] = {{kInputId, in}, {kOutputId, out}, 0, false};
					if (!std::strcmp(mode, "wet") || !std::strcmp(mode, "parallel") || !std::strcmp(mode, "muted")
					    || grainBus) {
						patch.cables[patch.cableCount++] = {{kInputId, in}, {kModFxId, out}, 0, false};
						patch.cables[patch.cableCount++] = {{kModFxId, in}, {kOutputId, out}, 0, !std::strcmp(mode, "muted")};
					}
				}
				if (grainBus) {
					patch.modules[patch.moduleCount++] = {kReverbBusId, ModuleType::ReverbBus, 1, 4, 0};
					patch.cables[patch.cableCount++] = {{kModFxId, Port::GrainReverb}, {kReverbBusId, Port::MonoInput},
					                                     0, !std::strcmp(mode, "grain-bus-muted")
					                                         || !std::strcmp(mode, "grain-bus-transition")};
				}
#ifdef FX_REAL_GRAIN
				else if (selected == ModFXType::GRAIN && !std::strcmp(mode, "wet"))
					patch.modules[patch.moduleCount++] = {kReverbBusId, ModuleType::ReverbBus, 1, 4, 0};
#endif
			}
			if (!std::strcmp(mode, "grain-bus-transition")) {
				if (output->setRoutingPatch(patch, true) != deluge::fx_routing::Error::None) return 23;
				patch.cables[patch.cableCount - 1].muted = false;
				transitionPatch = patch;
				transitionDuringPlayback = true;
				transitionAtBlock = 1400; // Grain is producing wet audio by this point.
				song->firstOutput = output;
			}
			else if (!std::strcmp(mode, "transition")) {
				transitionPatch = patch;
				transitionDuringPlayback = true;
				currentSong = song;
				song->firstOutput = output;
			}
			else if (output->setRoutingPatch(patch, true) != deluge::fx_routing::Error::None) return 21;
		}
	}
	if (const char* mode = std::getenv("FX_STUTTER_REFERENCE")) {
		using namespace deluge::fx_routing;
		currentSong = song;
		controls->params[deluge::modulation::params::UNPATCHED_STUTTER_RATE].setCurrentValueBasicForSetup(INT32_MAX);
		if (std::strcmp(mode, "legacy")) {
			auto patch = serialGraph();
			if (!std::strcmp(mode, "bypass")) {
				uint8_t kept = 0;
				for (unsigned i = 0; i < patch.cableCount; ++i) {
					auto cable = patch.cables[i];
					if (cable.to.module == kStutterId) continue;
					if (cable.from.module == kStutterId)
						cable.from = {kDelayId, cable.from.port == Port::LeftOutput ? Port::DelayMixLeft : Port::DelayMixRight};
					patch.cables[kept++] = cable;
				}
				patch.cableCount = kept;
				kept = 0;
				for (unsigned i = 0; i < patch.moduleCount; ++i)
					if (patch.modules[i].id != kStutterId) patch.modules[kept++] = patch.modules[i];
				patch.moduleCount = kept;
			}
			if (std::strstr(mode, "-gain")) {
				for (auto& cable : patch.cables)
					if (cable.from == Endpoint{kStutterId, Port::LeftOutput} && cable.to.module == kLevelPanId)
						cable.gainMilliDb = -12000;
			}
			if (!std::strncmp(mode, "transition", 10)) {
				transitionPatch = patch;
				transitionDuringPlayback = true;
				song->firstOutput = output;
			}
			else if (output->setRoutingPatch(patch, true) != deluge::fx_routing::Error::None) return 18;
		}
		StutterConfig config{};
		config.quantized = false;
		if (stutterer.beginStutter(static_cast<ModControllableAudio*>(output), &clip->paramManager, config, song->getInputTickMagnitude(),
		                            playbackHandler.getTimePerInternalTickInverse()) != ::Error::NONE) return 19;
	}
#endif
	for (size_t i = 0; i < input.size(); i += NUM_MONO_INPUT_CHANNELS) {
		input[i] = 1 << 24;
		input[i + 1] = -(1 << 23);
	}
	alignas(16) std::array<std::byte, MODEL_STACK_MAX_SIZE> stack{};
	ModelStack* context = setupModelStackWithSong(stack.data(), song);
	std::ofstream result(argv[1], std::ios::binary);
	bool heardOutput = false, heardReverb = false;
	for (size_t block = 0; block < renderFrames / 64; ++block) {
#ifdef ROUTING_PROBE
		if (transitionDuringPlayback && block == transitionAtBlock
		    && output->setRoutingPatch(transitionPatch) != deluge::fx_routing::Error::None) return 20;
#endif
		// Repeat the prepared sample without invoking the unimplemented host storage loader.
		if (block && block % (frameCount / 64) == 0) voice->currentPlayPos = cluster->data;
		AudioEngine::i2sRXBufferPos = reinterpret_cast<uintptr_t>(input.data());
		std::array<StereoSample, 64> samples{};
		std::array<int32_t, 64> reverb{};
#ifdef FX_REAL_GRAIN
		AudioEngine::grainReverbTarget = reverb.data();
#endif
		output->renderOutput(context, samples, reverb.data(), 1 << 27, 0, false, true);
#ifdef FX_REAL_GRAIN
		AudioEngine::grainReverbTarget = nullptr;
#endif
		for (auto s : samples) heardOutput |= s.l || s.r;
		for (auto s : reverb) heardReverb |= s != 0;
		result.write(reinterpret_cast<const char*>(samples.data()), sizeof(samples));
		result.write(reinterpret_cast<const char*>(reverb.data()), sizeof(reverb));
	}
	bool heardCapture = false;
	for (auto s : captured) heardCapture |= s.l || s.r;
	const char* mode = std::getenv("FX_MODFX_REFERENCE");
	const bool muted = mode && !std::strcmp(mode, "muted");
	const char* reverbMode = std::getenv("FX_REVERB_REFERENCE");
	const char* prefxMode = std::getenv("FX_PREFX_GRAPH");
	const bool noReverbExpected = (reverbMode && !std::strcmp(reverbMode, "muted"))
	    || std::getenv("FX_TEST_NORMAL_REVERB_ZERO")
	    || (prefxMode && std::strstr(prefxMode, "-bus-muted"))
	    || (std::getenv("FX_GRAIN_REFERENCE") && mode && (!std::strcmp(mode, "wet") || !std::strcmp(mode, "grain-bus-muted")));
#ifdef FX_REAL_GRAIN
	if (std::getenv("FX_GRAIN_REFERENCE"))
		std::fprintf(stderr, "Grain backdoor: %u nonzero samples; output=%d reverb=%d capture=%d\n",
		             AudioEngine::grainReverbNonzero, heardOutput, heardReverb, heardCapture);
#endif
	if ((!muted && (!heardOutput || (!noReverbExpected && !heardReverb) || !heardCapture)) || !captureValid || captured.size() != renderFrames
	    || voice->currentPlayPos != cluster->data + frameCount * 8) return 3;
	result.write(reinterpret_cast<const char*>(captured.data()), captured.size() * sizeof(StereoSample));
	return result ? 0 : 4;
}
