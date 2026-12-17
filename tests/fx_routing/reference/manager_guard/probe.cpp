#define main playbackReferenceMain
#include "../clip_playback/render.cpp"
#undef main
#include "model/action/routing_param_epoch.h"

extern void (*fxDuringArrayInsert)();
extern void (*fxDuringArrayDelete)();
namespace AudioEngine { void (*fxDuringManagerRoutine)() = nullptr; }
namespace AudioEngine { void logAudioAction(char const*, char const*, int) {} }
static Song* testSong;
static AudioOutput* testOutput;
static bool rejectedDuringInsert;
static bool rejectedDuringDelete;

static void duringInsert() {
	int32_t value = 0;
	ENTER_CRITICAL_SECTION();
	rejectedDuringInsert = !testSong->snapshotBackedUpDelayRateLocked(testOutput, value);
	EXIT_CRITICAL_SECTION();
}
static void duringDelete() {
	int32_t value = 0;
	ENTER_CRITICAL_SECTION();
	rejectedDuringDelete = !testSong->snapshotBackedUpDelayRateLocked(testOutput, value);
	EXIT_CRITICAL_SECTION();
}

int main() {
	testSong = new Song;
	testOutput = new AudioOutput;
	currentSong = testSong;
	testSong->addOutput(testOutput, false);
	if (testOutput->routingOwnerLocked()) return 1; // Newly created ownerless output.
	ParamManagerForTimeline manager;
	if (manager.setupUnpatched() != Error::NONE) return 2;
	constexpr int32_t expected = 123456789;
	manager.getUnpatchedParamSet()->params[deluge::modulation::params::UNPATCHED_DELAY_RATE].setCurrentValueBasicForSetup(expected);
	fxDuringArrayInsert = &duringInsert;
	testSong->backUpParamManager(testOutput, nullptr, &manager, true);
	fxDuringArrayInsert = nullptr;
	if (!rejectedDuringInsert) return 3;
	int32_t actual = 0;
	ENTER_CRITICAL_SECTION();
	const bool found = testSong->snapshotBackedUpDelayRateLocked(testOutput, actual);
	EXIT_CRITICAL_SECTION();
	if (!found || actual != expected) return 4;
	{
		ScopedRoutingSnapshotMutation clipOrSongMutation;
		ENTER_CRITICAL_SECTION();
		const bool improperlyAllowed = testSong->snapshotBackedUpDelayRateLocked(testOutput, actual);
		EXIT_CRITICAL_SECTION();
		if (improperlyAllowed) return 18;
	}
	{
		ScopedRoutingParamMutation outer;
		ScopedRoutingParamMutation inner;
		ENTER_CRITICAL_SECTION();
		const bool improperlyAllowed = testSong->snapshotBackedUpDelayRateLocked(testOutput, actual);
		EXIT_CRITICAL_SECTION();
		if (improperlyAllowed) return 5;
	}
	ENTER_CRITICAL_SECTION();
	const bool recovered = testSong->snapshotBackedUpDelayRateLocked(testOutput, actual);
	EXIT_CRITICAL_SECTION();
	if (!recovered || actual != expected) return 6;
	ParamManagerForTimeline stolen;
	fxDuringArrayDelete = &duringDelete;
	if (testSong->getBackedUpParamManagerPreferablyWithClip(testOutput, nullptr, &stolen) != &stolen) return 9;
	fxDuringArrayDelete = nullptr;
	if (!rejectedDuringDelete || stolen.getUnpatchedParamSet()->getValue(deluge::modulation::params::UNPATCHED_DELAY_RATE) != expected) return 10;
	ENTER_CRITICAL_SECTION();
	const bool foundAfterSteal = testSong->snapshotBackedUpDelayRateLocked(testOutput, actual);
	EXIT_CRITICAL_SECTION();
	if (foundAfterSteal) return 11;
	testSong->backUpParamManager(testOutput, nullptr, &stolen, true);
	rejectedDuringDelete = false;
	fxDuringArrayDelete = &duringDelete;
	testSong->deleteBackedUpParamManagersForModControllable(testOutput);
	fxDuringArrayDelete = nullptr;
	if (!rejectedDuringDelete) return 12;
	ENTER_CRITICAL_SECTION();
	const bool foundAfterDelete = testSong->snapshotBackedUpDelayRateLocked(testOutput, actual);
	EXIT_CRITICAL_SECTION();
	if (foundAfterDelete) return 13;
	// Re-entry at the real explicit audio-service yield is blocked throughout
	// clip-associated backup conversion and bulk deletion.
	auto* backupClip = new AudioClip;
	ParamManagerForTimeline withClip;
	if (withClip.setupUnpatched() != Error::NONE) return 14;
	withClip.getUnpatchedParamSet()->params[deluge::modulation::params::UNPATCHED_DELAY_RATE].setCurrentValueBasicForSetup(expected);
	testSong->backUpParamManager(testOutput, backupClip, &withClip, true);
	rejectedDuringDelete = false;
	AudioEngine::fxDuringManagerRoutine = &duringDelete;
	testSong->deleteBackedUpParamManagersForClip(backupClip);
	AudioEngine::fxDuringManagerRoutine = nullptr;
	if (!rejectedDuringDelete) return 15;
	ENTER_CRITICAL_SECTION();
	const bool foundAfterClipConversion = testSong->snapshotBackedUpDelayRateLocked(testOutput, actual);
	EXIT_CRITICAL_SECTION();
	if (!foundAfterClipConversion || actual != expected) return 16;
	RoutingSnapshotEpoch saturated(UINT32_MAX - 1);
	if (!saturated.beginLocked()) return 7;
	saturated.endLocked();
	if (saturated.currentLocked(saturated.snapshotLocked())) return 8;
	std::puts("Backed-up Delay snapshot rejects insert, steal, delete, audio-service and nested reentry; saturation fails closed");
	return 0;
}
