#define main playbackReferenceMain
#include "../clip_playback/render.cpp"
#undef main
#include "gui/views/session_view.h"

extern bool fxFailClipInsert;
extern void (*fxDuringFailedClipInsert)();
static Song* fixtureSong;
static AudioOutput* existingTrack;
static AudioOutput* claimedTrack;
static AudioClip* claimingClip;
static bool claimCallbackRan;
static Output* unlinkedTrack;
static bool removalCallbackRan;
static bool accessedAfterUnlink;
static constexpr int32_t kSavedDelayRate = 123456789;

static bool existingBackupPreserved() {
	int32_t rate = 0;
	ENTER_CRITICAL_SECTION();
	const bool found = fixtureSong->snapshotBackedUpDelayRateLocked(existingTrack, rate);
	EXIT_CRITICAL_SECTION();
	return found && rate == kSavedDelayRate;
}

void fxObserveOutputAccess(Output* output) {
	if (output && output == unlinkedTrack) accessedAfterUnlink = true;
}

static void unlinkNewTrack() {
	removalCallbackRan = true;
	fxDuringFailedClipInsert = nullptr;
	auto* target = fixtureSong->firstOutput;
	if (!target || target == existingTrack || target->type != OutputType::AUDIO) std::abort();
	unlinkedTrack = target;
	if (fixtureSong->removeOutputFromMainList(target, false) < 0) std::abort();
	// Keep the object alive. The observation hook identifies the stale use
	// without dereferencing a freed object.
}

static void claimNewTrack() {
	claimCallbackRan = true;
	fxDuringFailedClipInsert = nullptr;
	auto* target = fixtureSong->firstOutput;
	if (!target || target == existingTrack || target->type != OutputType::AUDIO || !target->getActiveClip()) std::abort();
	claimedTrack = static_cast<AudioOutput*>(target);
	claimingClip = new AudioClip;
	if (claimingClip->paramManager.setupUnpatched() != Error::NONE) std::abort();
	claimingClip->output = claimedTrack;
	fxFailClipInsert = false;
	if (fixtureSong->sessionClips.insertClipAtIndex(claimingClip, 0) != Error::NONE) std::abort();
	fxFailClipInsert = true;
}

int main() {
	auto* song = new Song;
	fixtureSong = song;
	currentSong = song;
	fxFailClipInsert = true;
	auto* clip = sessionView.createNewAudioClip(0);
	if (clip || song->firstOutput || song->sessionClips.getNumElements()) return 1;
	std::puts("Row new-Clip insertion failure removed the unused new Output");
	fxFailClipInsert = false;
	auto* existingOutput = new AudioOutput;
	existingTrack = existingOutput;
	auto* source = new AudioClip;
	if (source->paramManager.setupUnpatched() != Error::NONE) return 2;
	source->output = existingOutput;
	song->addOutput(existingOutput, false);
	ParamManagerForTimeline savedBackup;
	if (savedBackup.setupUnpatched() != Error::NONE) return 8;
	savedBackup.getUnpatchedParamSet()->params[deluge::modulation::params::UNPATCHED_DELAY_RATE].setCurrentValueBasicForSetup(kSavedDelayRate);
	song->backUpParamManager(existingOutput, nullptr, &savedBackup, true);
	if (song->sessionClips.insertClipAtIndex(source, 0) != Error::NONE) return 3;
	static_cast<Output*>(existingOutput)->*static_cast<Clip* Output::*>(&OutputAccess::activeClip) = source;
	fxFailClipInsert = true;
	auto* gridClip = sessionView.gridCreateClip(0, existingOutput, source);
	if (gridClip || song->firstOutput != existingOutput || existingOutput->getActiveClip() != source
	    || song->sessionClips.getNumElements() != 1 || !existingBackupPreserved()) return 4;
	std::puts("Grid clone insertion failure preserved the existing Output and active Clip");
	song->sessionLayout = SessionLayoutType::SessionLayoutTypeGrid;
	sessionView.gridFirstPressedX = 1;
	auto* freshGridClip = sessionView.gridCreateClip(1, nullptr, nullptr);
	if (freshGridClip || song->firstOutput != existingOutput || existingOutput->next
	    || existingOutput->getActiveClip() != source || song->sessionClips.getNumElements() != 1
	    || !existingBackupPreserved()) return 5;
	std::puts("Grid new-track insertion failure removed only the new Output");
	if (std::getenv("FX_SESSION_REMOVE")) {
		fxDuringFailedClipInsert = &unlinkNewTrack;
		auto* removedResult = sessionView.gridCreateClip(1, nullptr, nullptr);
		if (removedResult || !removalCallbackRan || accessedAfterUnlink || !unlinkedTrack->getActiveClip()
		    || song->firstOutput != existingOutput || !existingBackupPreserved()) return 7;
		std::puts("Cleanup skipped the removed Output and preserved the existing track");
		return 0;
	}
	fxDuringFailedClipInsert = &claimNewTrack;
	auto* claimedResult = sessionView.gridCreateClip(1, nullptr, nullptr);
	if (!claimCallbackRan || claimedResult || !claimedTrack || song->firstOutput != claimedTrack
	    || claimedTrack->next != existingOutput || claimedTrack->getActiveClip() != claimingClip
	    || song->sessionClips.getNumElements() != 2 || !existingBackupPreserved()) return 6;
	std::puts("Reentrant Clip claim preserved the new Output and selected the claiming Clip");
	return 0;
}
