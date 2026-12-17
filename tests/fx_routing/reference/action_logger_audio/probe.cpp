// Production AudioOutput, Song, editor, ActionLogger and routing consequence;
// display and unrelated device services are scoped host substitutes.
#define main playbackReferenceMain
#include "../clip_playback/render.cpp"
#undef main
#include "gui/ui/fx_routing_editor.h"
#include "model/action/action_logger.h"
#include "model/consequence/consequence_fx_routing.h"

extern bool fxFixtureCleanupReentryEnabled;
extern unsigned fxFixtureCleanupReentryCount;
extern int fxFixtureAllocationCountdown;
extern void (*fxFixtureAllocationCallback)();
extern void* fxFixtureRetainAction;
extern void* fxFixtureRetainConsequence;
extern void* fxFixtureHeldAction;
extern void* fxFixtureHeldConsequence;
extern bool fxFixtureRetainEnabled;
extern bool fxFixtureReuseEnabled;

static void deleteHistoryDuringAllocation() { actionLogger.deleteAllLogs(); }
static bool undoPinHeldAction;
static void deletePinnedHistoryDuringAllocation() {
	Action* action = actionLogger.firstAction[BEFORE];
	fxFixtureRetainAction = action;
	fxFixtureRetainConsequence = action->firstConsequence;
	fxFixtureHeldAction = fxFixtureHeldConsequence = nullptr;
	fxFixtureRetainEnabled = true;
	actionLogger.deleteAllLogs();
	fxFixtureRetainEnabled = false;
	undoPinHeldAction = !fxFixtureHeldAction && !fxFixtureHeldConsequence;
}
static Song* fixtureSong;
static deluge::fx_routing::AudioRoutingOwner* fixtureOwner;
static Action* recycledAction;
static ConsequenceFxRouting* recycledConsequence;
static bool recycledAtSameAddresses;

static void replaceHistoryAtSameAddresses() {
	Action* oldAction = actionLogger.firstAction[BEFORE];
	auto* oldConsequence = static_cast<ConsequenceFxRouting*>(oldAction->firstConsequence);
	const auto current = fixtureOwner->state().patch();
	fxFixtureRetainAction = oldAction;
	fxFixtureRetainConsequence = oldConsequence;
	fxFixtureRetainEnabled = true;
	actionLogger.deleteAllLogs();
	fxFixtureRetainEnabled = false;
	if (!fxFixtureHeldAction || !fxFixtureHeldConsequence) return;
	fxFixtureReuseEnabled = true;
	void* memory = GeneralMemoryAllocator::get().allocExternal(sizeof(ConsequenceFxRouting));
	if (!memory) return;
	recycledConsequence = new (memory) ConsequenceFxRouting(fixtureSong, fixtureOwner, current, current);
	recycledAction = actionLogger.prepareRoutingAction(recycledConsequence);
	fxFixtureReuseEnabled = false;
	if (!recycledAction) return;
	recycledAtSameAddresses = recycledAction == oldAction && recycledConsequence == oldConsequence;
	actionLogger.commitRoutingAction(recycledAction);
}

int main() {
	using namespace deluge::fx_routing;
	runtimeFeatureSettings.set(RuntimeFeatureSettingType::NLFXRouting, RuntimeFeatureStateToggle::On);
	auto* song = new Song;
	auto* output = new AudioOutput;
	auto* clip = new AudioClip;
	song->addOutput(output, false);
	clip->output = output;
	if (song->sessionClips.insertClipAtIndex(clip, 0) != ::Error::NONE) return 1;
	song->setCurrentClip(clip);
	currentSong = song;
	if (!fxRoutingEditor.opened()) return 2;
	ENTER_CRITICAL_SECTION();
	auto* owner = output->routingOwnerLocked();
	auto before = owner->state().patch();
	EXIT_CRITICAL_SECTION();
	fixtureSong = song;
	fixtureOwner = owner;
	auto after = before;
	after.cables[0].gainMilliDb = -6000;
	if (!fxRoutingEditor.loadPreset(after) || !actionLogger.firstAction[BEFORE]) return 3;
	auto* originalAction = actionLogger.firstAction[BEFORE];
	auto failedPatch = after;
	failedPatch.cables[0].gainMilliDb = -12000;
	for (unsigned failAt = 1; failAt <= 3; ++failAt) {
		fx_test_fail_allocation = fx_test_allocations + failAt;
		const bool applied = fxRoutingEditor.loadPreset(failedPatch);
		fx_test_fail_allocation = -1;
		ENTER_CRITICAL_SECTION();
		const bool unchanged = owner->state().patch().cables[0].gainMilliDb == -6000;
		EXIT_CRITICAL_SECTION();
		if (applied || !unchanged || actionLogger.firstAction[BEFORE] != originalAction) return 11;
	}
	for (unsigned failAt = 1; failAt <= 2; ++failAt) {
		fx_test_fail_allocation = fx_test_allocations + failAt;
		const bool undone = actionLogger.revert(BEFORE, false, false);
		fx_test_fail_allocation = -1;
		ENTER_CRITICAL_SECTION();
		const bool unchanged = owner->state().patch().cables[0].gainMilliDb == -6000;
		EXIT_CRITICAL_SECTION();
		if (undone || !unchanged || actionLogger.firstAction[BEFORE] != originalAction) return 15;
	}
	auto* otherSong = new Song;
	currentSong = otherSong;
	if (actionLogger.revert(BEFORE, false, false) || actionLogger.firstAction[BEFORE] != originalAction) return 12;
	currentSong = song;
	song->sessionClips.deleteAtIndex(0);
	if (actionLogger.revert(BEFORE, false, false) || actionLogger.firstAction[BEFORE] != originalAction) return 8;
	ENTER_CRITICAL_SECTION();
	const bool unchangedWhenMissing = owner->state().patch().cables[0].gainMilliDb == -6000;
	EXIT_CRITICAL_SECTION();
	if (!unchangedWhenMissing || song->sessionClips.insertClipAtIndex(clip, 0) != ::Error::NONE) return 9;
	auto* otherClip = new AudioClip;
	song->sessionClips.setPointerAtIndex(otherClip, 0);
	if (actionLogger.revert(BEFORE, false, false) || actionLogger.firstAction[BEFORE] != originalAction) return 10;
	song->sessionClips.setPointerAtIndex(clip, 0);
	if (!actionLogger.revert(BEFORE, false, false)) return 4;
	ENTER_CRITICAL_SECTION();
	const bool undone = owner->state().patch().cables[0].gainMilliDb == before.cables[0].gainMilliDb;
	EXIT_CRITICAL_SECTION();
	if (!undone) return 5;
	if (!actionLogger.revert(AFTER, false, false)) return 6;
	ENTER_CRITICAL_SECTION();
	const bool redone = owner->state().patch().cables[0].gainMilliDb == -6000;
	EXIT_CRITICAL_SECTION();
	if (!redone) return 7;
	if (!actionLogger.revert(BEFORE, false, false) || !actionLogger.firstAction[AFTER]) return 13;
	fxRoutingEditor.routingChangedByUndo();
	auto replacementPatch = before;
	replacementPatch.cables[0].gainMilliDb = -9000;
	fxFixtureCleanupReentryEnabled = true;
	const bool replaced = fxRoutingEditor.loadPreset(replacementPatch);
	fxFixtureCleanupReentryEnabled = false;
	if (!replaced || !fxFixtureCleanupReentryCount || actionLogger.firstAction[BEFORE]
	    || actionLogger.firstAction[AFTER]) return 14;
	// Delete the pinned history action during its Undo preparation allocation.
	auto nextPatch = replacementPatch;
	nextPatch.cables[0].gainMilliDb = -6000;
	if (!fxRoutingEditor.loadPreset(nextPatch) || !actionLogger.firstAction[BEFORE]) return 16;
	fxFixtureCleanupReentryCount = 1;
	fxFixtureCleanupReentryEnabled = true;
	fxFixtureAllocationCallback = deletePinnedHistoryDuringAllocation;
	fxFixtureAllocationCountdown = 1;
	const bool staleUndone = actionLogger.revert(BEFORE, false, false);
	fxFixtureCleanupReentryEnabled = false;
	ENTER_CRITICAL_SECTION();
	const bool stableAfterDeletion = owner->state().patch().cables[0].gainMilliDb == -6000;
	EXIT_CRITICAL_SECTION();
	if (staleUndone || !stableAfterDeletion || !undoPinHeldAction || fxFixtureAllocationCountdown != -1
	    || actionLogger.firstAction[BEFORE] || actionLogger.firstAction[AFTER]) return 17;
	// A history reset between two gain turns must prevent coalescing with the
	// deleted Action; Undo must restore only the second turn.
	fxRoutingEditor.routingChangedByUndo();
	fxRoutingEditor.padAction(0, 7, 127);
	fxRoutingEditor.padAction(1, 6, 127);
	fxRoutingEditor.padAction(0, 7, 0);
	fxRoutingEditor.padAction(1, 6, 0);
	fxRoutingEditor.selectEncoderAction(1);
	if (!actionLogger.firstAction[BEFORE]) return 18;
	ENTER_CRITICAL_SECTION();
	const int32_t afterFirstTurn = owner->state().patch().cables[0].gainMilliDb;
	EXIT_CRITICAL_SECTION();
	fxFixtureCleanupReentryCount = 1;
	fxFixtureCleanupReentryEnabled = true;
	actionLogger.deleteAllLogs();
	fxFixtureCleanupReentryEnabled = false;
	fxRoutingEditor.selectEncoderAction(1);
	ENTER_CRITICAL_SECTION();
	const int32_t afterSecondTurn = owner->state().patch().cables[0].gainMilliDb;
	EXIT_CRITICAL_SECTION();
	if (!actionLogger.firstAction[BEFORE] || afterSecondTurn == afterFirstTurn) return 19;
	if (!actionLogger.revert(BEFORE, false, false)) return 20;
	ENTER_CRITICAL_SECTION();
	const bool secondTurnUndone = owner->state().patch().cables[0].gainMilliDb == afterFirstTurn;
	EXIT_CRITICAL_SECTION();
	if (!secondTurnUndone) return 21;
	// Delete the remaining Redo entry inside the next edit's first allocation.
	fxRoutingEditor.routingChangedByUndo();
	auto editPatch = before;
	editPatch.cables[0].gainMilliDb = -18000;
	fxFixtureCleanupReentryCount = 1;
	fxFixtureCleanupReentryEnabled = true;
	fxFixtureAllocationCallback = deleteHistoryDuringAllocation;
	fxFixtureAllocationCountdown = 1;
	const bool editApplied = fxRoutingEditor.loadPreset(editPatch);
	fxFixtureCleanupReentryEnabled = false;
	if (!editApplied || fxFixtureAllocationCountdown != -1 || !actionLogger.firstAction[BEFORE]
	    || actionLogger.firstAction[AFTER]) return 22;
	if (!actionLogger.revert(BEFORE, false, false)) return 23;
	ENTER_CRITICAL_SECTION();
	const bool editUndone = owner->state().patch().cables[0].gainMilliDb == afterFirstTurn;
	EXIT_CRITICAL_SECTION();
	if (!editUndone) return 24;
	// Force the freed gain Action and consequence to be reused at their exact
	// addresses while the second gain turn is preparing its edit.
	fxFixtureCleanupReentryCount = 1;
	fxFixtureCleanupReentryEnabled = true;
	actionLogger.deleteAllLogs();
	fxFixtureCleanupReentryEnabled = false;
	fxRoutingEditor.routingChangedByUndo();
	fxRoutingEditor.padAction(0, 7, 127);
	fxRoutingEditor.padAction(1, 6, 127);
	fxRoutingEditor.padAction(0, 7, 0);
	fxRoutingEditor.padAction(1, 6, 0);
	fxRoutingEditor.selectEncoderAction(1);
	if (!actionLogger.firstAction[BEFORE]) return 25;
	ENTER_CRITICAL_SECTION();
	const int32_t beforeReuse = owner->state().patch().cables[0].gainMilliDb;
	EXIT_CRITICAL_SECTION();
	fxFixtureCleanupReentryCount = 1;
	fxFixtureCleanupReentryEnabled = true;
	fxFixtureAllocationCallback = replaceHistoryAtSameAddresses;
	fxFixtureAllocationCountdown = 2;
	fxRoutingEditor.selectEncoderAction(1);
	fxFixtureCleanupReentryEnabled = false;
	if (fxFixtureAllocationCountdown != -1 || !recycledAtSameAddresses) return 26;
	ENTER_CRITICAL_SECTION();
	const int32_t afterReuse = owner->state().patch().cables[0].gainMilliDb;
	EXIT_CRITICAL_SECTION();
	// The interrupted turn must change neither the graph nor the replacement entry.
	if (afterReuse != beforeReuse || actionLogger.firstAction[BEFORE] != recycledAction
	    || recycledAction->firstConsequence != recycledConsequence) return 27;
	// Two uninterrupted turns must still form one new Undo step.
	fxRoutingEditor.selectEncoderAction(1);
	auto* gainAction = actionLogger.firstAction[BEFORE];
	if (!gainAction || gainAction == recycledAction || gainAction->nextAction != recycledAction) return 28;
	ENTER_CRITICAL_SECTION();
	const int32_t firstGain = owner->state().patch().cables[0].gainMilliDb;
	EXIT_CRITICAL_SECTION();
	fxRoutingEditor.selectEncoderAction(1);
	ENTER_CRITICAL_SECTION();
	const int32_t finalGain = owner->state().patch().cables[0].gainMilliDb;
	EXIT_CRITICAL_SECTION();
	if (firstGain == beforeReuse || finalGain == firstGain || actionLogger.firstAction[BEFORE] != gainAction) return 29;
	if (!actionLogger.revert(BEFORE, false, false) || actionLogger.firstAction[BEFORE] != recycledAction) return 30;
	ENTER_CRITICAL_SECTION();
	const bool gainUndone = owner->state().patch().cables[0].gainMilliDb == beforeReuse;
	EXIT_CRITICAL_SECTION();
	if (!gainUndone || !actionLogger.revert(AFTER, false, false)) return 31;
	ENTER_CRITICAL_SECTION();
	const bool gainRedone = owner->state().patch().cables[0].gainMilliDb == finalGain;
	EXIT_CRITICAL_SECTION();
	if (!gainRedone) return 32;
	std::puts("Real ActionLogger Audio edits, refusals, Clip restore, Undo/Redo and adversarial history deletion passed");
	return 0;
}
