// Typed host services required to construct Sound. DSP under test remains real.
#include "processing/engines/audio_engine.h"
#include "processing/sound/sound.h"
#include "model/model_stack.h"
#include "modulation/arpeggiator.h"
#include "modulation/patch/patch_cable.h"
#include "storage/flash_storage.h"
#include "util/container/array/resizeable_array.h"
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <sys/mman.h>

namespace AudioEngine {
deluge::fast_vector<Sound*> sounds;
bool audioRoutineLocked = false;
uint32_t timeLastSideChainHit = 0;
int32_t sizeLastSideChainHit = 0;
bool micPluggedIn = false;
bool lineInPluggedIn = false;
uint32_t i2sRXBufferPos = 0;
uint32_t nextVoiceState = 0;
bool mustUpdateReverbParamsBeforeNextRender = false;
extern bool fxAllowStorageLog;
void logAudioAction(char const*, char const*, int) { if (!fxAllowStorageLog) std::abort(); }
void routineWithClusterLoading(bool) { std::abort(); }
}
namespace FlashStorage { Polarity defaultPatchCablePolarity = Polarity::BIPOLAR; uint8_t defaultBendRange[2]{}; }
int32_t fxObservedDelayRates[16]{};
unsigned fxObservedDelayRateCount = 0;
void fxObserveDelayRate(int32_t rate) {
	if (fxObservedDelayRateCount >= 16) std::abort();
	fxObservedDelayRates[fxObservedDelayRateCount++] = rate;
}
void copyModelStack(void* destination, void const* source, int32_t size) { std::memcpy(destination, source, size); }
// Same Sound-flag cache behavior as the target ModelStack; no audio is mocked.
bool ModelStackWithSoundFlags::checkSourceEverActiveDisregardingMissingSample(int32_t s) {
	int32_t value = soundFlags[SOUND_FLAG_SOURCE_0_ACTIVE_DISREGARDING_MISSING_SAMPLE + s];
	if (value == FLAG_TBD) {
		value = static_cast<Sound*>(modControllable)->isSourceActiveEverDisregardingMissingSample(s, static_cast<ParamManagerForTimeline*>(paramManager));
		soundFlags[SOUND_FLAG_SOURCE_0_ACTIVE_DISREGARDING_MISSING_SAMPLE + s] = value;
	}
	return value;
}
bool ModelStackWithSoundFlags::checkSourceEverActive(int32_t s) {
	int32_t value = soundFlags[SOUND_FLAG_SOURCE_0_ACTIVE + s];
	if (value == FLAG_TBD) {
		value = checkSourceEverActiveDisregardingMissingSample(s);
		if (value) {
			auto* sound = static_cast<Sound*>(modControllable);
			value = sound->synthMode == SynthMode::FM || (sound->sources[s].oscType != OscType::SAMPLE
			        && sound->sources[s].oscType != OscType::WAVETABLE) || sound->sources[s].hasAtLeastOneAudioFileLoaded();
		}
		soundFlags[SOUND_FLAG_SOURCE_0_ACTIVE + s] = value;
	}
	return value;
}
// Host-only contiguous storage for the small automation-node fixture.
ResizeableArray::ResizeableArray(int32_t size, int32_t empty, int32_t extra)
    : elementSize(size), maxNumEmptySpacesToKeep(empty), numExtraSpacesToAllocate(extra) {
	emptyingShouldFreeMemory = true;
	staticMemoryAllocationSize = 0;
	numElements = 0;
	memory = nullptr;
	memoryAllocationStart = nullptr;
	memorySize = 0;
	memoryStart = 0;
}
ResizeableArray::~ResizeableArray() { std::free(memoryAllocationStart); }
Error ResizeableArray::insertAtIndex(int32_t index, int32_t count, void*) {
	if (index < 0 || count <= 0 || index > numElements || memoryStart != 0) std::abort();
	const size_t bytes = static_cast<size_t>(numElements + count) * elementSize;
	void* grown = std::realloc(memoryAllocationStart, bytes);
	if (!grown) return Error::INSUFFICIENT_RAM;
	memoryAllocationStart = memory = grown;
	std::memmove(static_cast<char*>(memory) + (index + count) * elementSize,
	             static_cast<char*>(memory) + index * elementSize, (numElements - index) * elementSize);
	std::memset(static_cast<char*>(memory) + index * elementSize, 0, count * elementSize);
	numElements += count;
	memorySize = numElements;
	return Error::NONE;
}
bool ResizeableArray::ensureEnoughSpaceAllocated(int32_t count) {
	if (count < 0 || memoryStart != 0) std::abort();
	if (memorySize >= numElements + count) return true;
	const int32_t size = numElements + count;
	void* grown = std::realloc(memoryAllocationStart, static_cast<size_t>(size) * elementSize);
	if (!grown) return false;
	memoryAllocationStart = memory = grown;
	memorySize = size;
	return true;
}

// Any use of MIDI in this audio-only fixture is a test failure.
extern "C" { alignas(16384) unsigned char midiEngine[65536]{}; }
__attribute__((constructor)) static void protectMidi() {
	if (mprotect(midiEngine, sizeof(midiEngine), PROT_NONE)) std::abort();
}

#define TRAP(name, symbol) \
	extern "C" [[noreturn]] void name() __asm__(symbol); \
	extern "C" [[noreturn]] void name() { std::fputs("Unexpected Sound service: " symbol "\n", stderr); std::abort(); }
TRAP(sound_trap_1, "__ZN10MidiEngine21sendChannelAftertouchE10MIDISourceiii")
TRAP(sound_trap_2, "__ZN10MidiEngine24sendPolyphonicAftertouchE10MIDISourceiihi")
TRAP(sound_trap_3, "__ZN19ArpeggiatorSettings17getPhaseIncrementEi")
TRAP(sound_trap_4, "__ZN4Song54ensureInaccessibleParamPresetValuesWithoutKnobsAreZeroEP5Sound")
TRAP(sound_trap_8, "__ZN4Clip16isActiveOnOutputEv")
TRAP(sound_trap_10, "__ZN10MidiEngine15sendAllNotesOffE10MIDISourceii")
TRAP(sound_trap_11, "__ZN10MidiEngine8sendNoteE10MIDISourcebihhi")
TRAP(sound_trap_12, "__ZN11AudioEngine18solicitVoiceSampleEv")
TRAP(sound_trap_13, "__ZN11AudioEngine19allowedToStartVoiceEv")
TRAP(sound_trap_14, "__ZN11AudioEngine20registerSideChainHitEi")
TRAP(sound_trap_15, "__ZN11AudioEngine26getOrCreateLiveInputBufferE7OscTypeb")
TRAP(sound_trap_16, "__ZN11VoiceSample18possiblySetUpCacheEP14SampleControlsP19SamplePlaybackGuideiii8LoopType")
TRAP(sound_trap_17, "__ZN11VoiceSample22attemptLateSampleStartEP19SamplePlaybackGuideP6Samplexi")
TRAP(sound_trap_18, "__ZN11VoiceSample29noteOffWhenLoopEndPointExistsEP5VoiceP24VoiceSamplePlaybackGuide")
TRAP(sound_trap_19, "__ZN11VoiceSample6renderEP19SamplePlaybackGuidePiiP6Samplei8LoopTypeiiiii17InterpolationModei")
TRAP(sound_trap_20, "__ZN16LivePitchShifter24mayBeRemovedWithoutClickEv")
TRAP(sound_trap_21, "__ZN16LivePitchShifter6renderEPiiiiii")
TRAP(sound_trap_22, "__ZN16LivePitchShifterC1E7OscTypei")
TRAP(sound_trap_23, "__ZN16LivePitchShifterD1Ev")
TRAP(sound_trap_24, "__ZN19ArpeggiatorSettings33updateParamsFromUnpatchedParamSetEP17UnpatchedParamSet")
TRAP(sound_trap_25, "__ZN20SampleLowLevelReader19getPlayByteLowLevelEP6SampleP19SamplePlaybackGuideb")
TRAP(sound_trap_27, "__ZN7DxPatch10computeLfoEi")
TRAP(sound_trap_28, "__ZN7DxVoice5keyupEv")
TRAP(sound_trap_29, "__ZN7DxVoice6updateER7DxPatchi")
TRAP(sound_trap_30, "__ZN7DxVoice7computeEPiiiPK7DxPatchPK11DxVoiceCtrl")
TRAP(sound_trap_31, "__Z11getDxEnginev")
TRAP(sound_trap_32, "__ZN11AudioEngine21voiceSampleUnassignedEP11VoiceSample")
TRAP(sound_trap_33, "__ZN11VoiceSample14beenUnassignedEb")
TRAP(sound_trap_34, "__ZN11VoiceSample6noteOnEP19SamplePlaybackGuideji")
TRAP(sound_trap_35, "__ZN12SampleHolder36getLengthInSamplesAtSystemSampleRateEb")
TRAP(sound_trap_36, "__ZN15PlaybackHandler25getTimePerInternalTickBigEv")
TRAP(sound_trap_37, "__ZN20SampleLowLevelReader26setupClusersForInitialPlayEP19SamplePlaybackGuideP6Sampleibi")
TRAP(sound_trap_38, "__ZN7DxVoice4initER7DxPatchii")
TRAP(sound_trap_39, "__ZN8DxEngine14solicitDxVoiceEv")
TRAP(sound_trap_40, "__ZN8DxEngine17dxVoiceUnassignedEP7DxVoice")
TRAP(sound_trap_41, "_getRxBufferEnd")
TRAP(sound_trap_42, "__ZN11VoiceSample13getPlaySampleEP6SampleP19SamplePlaybackGuide")
TRAP(sound_trap_43, "__ZN12SampleHolder20getDurationInSamplesEb")
TRAP(sound_trap_44, "__ZN12SampleHolder9getEndPosEb")
TRAP(sound_trap_45, "__ZN15PlaybackHandler27getCurrentInternalTickCountEPj")
TRAP(sound_trap_46, "__ZN8DxEngine8newPatchEv")
TRAP(sound_trap_47, "__ZN9WaveTable6renderEPiijjbjjijii")

extern "C" void ENTER_CRITICAL_SECTION() {}
extern "C" void EXIT_CRITICAL_SECTION() {}

bool ArpeggiatorBase::handlePendingNotes(ArpeggiatorSettings*, ArpReturnInstruction*) { return false; }
bool ArpeggiatorBase::hasPendingNotes(ArpeggiatorSettings*) { return false; }
void ArpeggiatorBase::render(ArpeggiatorSettings*, ArpReturnInstruction*, int32_t, uint32_t, uint32_t) { std::abort(); }
