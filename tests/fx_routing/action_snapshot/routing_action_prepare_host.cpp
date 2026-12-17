// SPDX-License-Identifier: GPL-3.0-or-later
// The runner inserts ActionLogger::prepareRoutingAction directly from the
// scratch source. These lightweight stand-ins exercise that production body.
#include "model/action/routing_snapshot_epoch.h"
#include "model/action/routing_history_epoch.h"
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <new>
#include <vector>

static int irqDepth;
static int irqExitCountdown;
static void (*afterIrqExit)(){};
extern "C" void ENTER_CRITICAL_SECTION() { ++irqDepth; }
extern "C" void EXIT_CRITICAL_SECTION() {
	assert(irqDepth > 0);
	--irqDepth;
	if (!irqDepth && afterIrqExit && --irqExitCountdown == 0) {
		auto callback = afterIrqExit;
		afterIrqExit = nullptr;
		callback();
	}
}
enum { BEFORE, AFTER, NAVIGATION_CLIP = 0, NAVIGATION_ARRANGEMENT = 1, kDisplayHeight = 8 };
enum class OutputType { AUDIO, KIT, SYNTH };
enum class ClipType { AUDIO, INSTRUMENT };
enum class RecordingMode { OFF, ARRANGEMENT };
enum class ActionType { MISC };
enum class UIType { CONTEXT_MENU, LOAD_FX_ROUTING_PRESET, SAVE_FX_ROUTING_PRESET };
struct UI {
	UIType type{UIType::CONTEXT_MENU};
	UIType getUIType() const { return type; }
};
static UI fxRoutingEditor, rootView;
static UI loadPreset{UIType::LOAD_FX_ROUTING_PRESET}, savePreset{UIType::SAVE_FX_ROUTING_PRESET};
static UI* currentUI = &fxRoutingEditor;
static UI* rootUI = &rootView;
static UI* getCurrentUI() { return currentUI; }
static UI* getRootUI() { return rootUI; }
struct Drum { Drum* next{}; };
struct Output { OutputType type{OutputType::SYNTH}; };
struct Kit : Output { Drum* selectedDrum{}; Drum* firstDrum{}; Kit() { type = OutputType::KIT; } };
struct Clip {
	ClipType type{ClipType::AUDIO}; Output* output{}; bool isPendingOverdub{};
	uint32_t identity{1};
	uint32_t routingSnapshotIdentity() const { return identity; }
};
struct InstrumentClip : Clip {
	int32_t yScroll{};
	bool affectEntire{}, wrapEditing{};
	uint32_t wrapEditLevel{};
	InstrumentClip() { type = ClipType::INSTRUMENT; }
};
struct ClipArray {
	std::vector<Clip*> entries;
	int32_t getNumElements() const { return static_cast<int32_t>(entries.size()); }
	Clip* getClipAtIndex(int32_t index) { return entries.at(index); }
};
struct Song {
	ClipArray sessionClips, arrangementOnlyClips;
	int32_t songViewYScroll{}, arrangementYScroll{}, xScroll[2]{}, xZoom[2]{};
	struct { int modeNotes{}; } key;
	bool tripletsOn{}, affectEntire{};
	uint32_t tripletsLevel{};
	Clip* currentClip{};
};
static Song* currentSong{};
static Clip* getCurrentClip() { return currentSong->currentClip; }
static struct { RecordingMode recording{RecordingMode::OFF}; } playbackHandler;
struct Consequence { enum { FX_ROUTING_CHANGE = 5 }; int type{FX_ROUTING_CHANGE}; };
struct ConsequenceFxRouting : Consequence {
	const uint32_t* identities{};
	uint32_t count{};
	Song* sourceSong{};
	uint32_t clipEpoch{}, historyEpoch{};
	void setClipIdentities(const uint32_t* value, uint32_t n) { identities = value; count = n; }
	const uint32_t* clipIdentities() const { return identities; }
	uint32_t clipIdentityCount() const { return count; }
	void setInitialEpochs(uint32_t clips, uint32_t history) { clipEpoch = clips; historyEpoch = history; }
	Song* song() const { return sourceSong; }
};
struct ActionClipState {
	int32_t yScrollSessionView[2]{};
	bool affectEntire{}, wrapEditing{};
	uint32_t wrapEditLevel{};
	int32_t selectedDrumIndex{};
};
struct Action {
	explicit Action(ActionType) {}
	ActionClipState* clipStates{};
	int32_t numClipStates{}, yScrollSongView[2]{}, xScrollClip[2]{}, xZoomClip[2]{};
	int32_t yScrollArranger[2]{}, xScrollArranger[2]{}, xZoomArranger[2]{}, modeNotes[2]{};
	bool tripletsOn{}, affectEntireSongView{};
	uint32_t tripletsLevel{};
	UI* view{};
	Clip* currentClip{};
	Consequence* consequence{};
	void addConsequence(Consequence* value) { consequence = value; }
};
static int allocCalls, allocs, frees, failAt;
static void (*duringAllocation)(){};
struct GeneralMemoryAllocator {
	static GeneralMemoryAllocator& get() { static GeneralMemoryAllocator allocator; return allocator; }
	void* allocExternal(size_t size) {
		assert(irqDepth == 0);
		++allocCalls;
		if (duringAllocation) { auto callback = duringAllocation; duringAllocation = nullptr; callback(); }
		if (allocCalls == failAt) return nullptr;
		++allocs;
		return std::malloc(size);
	}
};
static void delugeDealloc(void* p) { assert(!irqDepth); ++frees; std::free(p); }
class ActionLogger { public:
	Action* prepareRoutingAction(Consequence* consequence);
	bool routingClipSnapshotMatches(ConsequenceFxRouting*, Song*, uint32_t, uint32_t);
};

// PREPARE_BODY
// END_PREPARE_BODY

static Song* alternateSong;
static Song* editingSong;
static Clip* insertedClip;
static Kit* changingKit;
static Drum* alternateDrum;
static void swapSongDuringAllocation() { currentSong = alternateSong; }
static void swapSongAwayAndBack() {
	{ ScopedRoutingSnapshotMutation mutation; currentSong = alternateSong; }
	{ ScopedRoutingSnapshotMutation mutation; currentSong = editingSong; }
}
static void mutateHistoryDuringAllocation() { ScopedRoutingHistoryMutation mutation; }
static void insertClipDuringAllocation() {
	ScopedRoutingSnapshotMutation mutation;
	editingSong->sessionClips.entries.push_back(insertedClip);
}
static void replaceClipDuringAllocation() {
	ScopedRoutingSnapshotMutation mutation;
	editingSong->sessionClips.entries[0] = insertedClip;
}
static void changeSelectedDrum() { changingKit->selectedDrum = alternateDrum; }
static void mutateKitDuringWalk() {
	ScopedRoutingSnapshotMutation mutation;
	changingKit->firstDrum = alternateDrum;
}
static void dispose(Action* action) {
	if (action->clipStates) delugeDealloc(action->clipStates);
	action->~Action();
	delugeDealloc(action);
}

int main() {
	Output synth;
	Drum first, second;
	first.next = &second;
	Kit kit; kit.firstDrum = &first; kit.selectedDrum = &second;
	InstrumentClip instrument; instrument.output = &kit; instrument.yScroll = 7;
	instrument.identity = 1;
	instrument.affectEntire = true; instrument.wrapEditing = true; instrument.wrapEditLevel = 4;
	Clip pending; pending.output = &synth; pending.isPendingOverdub = true;
	pending.identity = 2;
	Song song, other;
	song.sessionClips.entries = {&instrument, &pending};
	song.currentClip = &instrument;
	song.songViewYScroll = 2;
	currentSong = &song;
	editingSong = &song;
	alternateSong = &other;
	insertedClip = &pending;
	ConsequenceFxRouting consequence;
	consequence.sourceSong = &song;
	ActionLogger logger;
	auto* action = logger.prepareRoutingAction(&consequence);
	assert(action && action->consequence == &consequence && action->numClipStates == 2);
	assert(action->clipStates[0].yScrollSessionView[BEFORE] == 7);
	assert(action->clipStates[0].selectedDrumIndex == 1 && action->clipStates[0].affectEntire);
	assert(action->clipStates[0].wrapEditing && action->clipStates[0].wrapEditLevel == 4);
	assert(action->yScrollSongView[BEFORE] == 1 && action->currentClip == &instrument && action->view == &rootView);
	const auto historyEpoch = routingHistoryEpoch.snapshotLocked();
	auto songEpoch = routingSnapshotEpoch.snapshotLocked();
	assert(logger.routingClipSnapshotMatches(&consequence, &song, songEpoch, historyEpoch));
	// A replacement at the same address is not the same Clip, even when counts match.
	instrument.identity = 3;
	assert(!logger.routingClipSnapshotMatches(&consequence, &song, songEpoch, historyEpoch));
	instrument.identity = 1;
	// An unlinked Clip that Undo restores retains its identity and becomes valid again.
	{ ScopedRoutingSnapshotMutation mutation; song.sessionClips.entries.erase(song.sessionClips.entries.begin()); }
	{ ScopedRoutingSnapshotMutation mutation; song.sessionClips.entries.insert(song.sessionClips.entries.begin(), &instrument); }
	assert(!logger.routingClipSnapshotMatches(&consequence, &song, songEpoch, historyEpoch));
	songEpoch = routingSnapshotEpoch.snapshotLocked();
	assert(logger.routingClipSnapshotMatches(&consequence, &song, songEpoch, historyEpoch));
	dispose(action);
	assert(allocs == frees && irqDepth == 0);

	// Only the Load browser applies a preset. A switch to Save during allocation cancels the edit.
	currentUI = &loadPreset;
	action = logger.prepareRoutingAction(&consequence);
	assert(action && action->consequence == &consequence && action->view == &rootView);
	dispose(action);
	duringAllocation = [] { currentUI = &savePreset; };
	assert(!logger.prepareRoutingAction(&consequence));
	assert(currentUI == &savePreset && !logger.prepareRoutingAction(&consequence));
	currentUI = nullptr;
	assert(!logger.prepareRoutingAction(&consequence));
	currentUI = &fxRoutingEditor;
	assert(allocs == frees && irqDepth == 0);

	duringAllocation = swapSongDuringAllocation;
	assert(!logger.prepareRoutingAction(&consequence));
	assert(allocs == frees && irqDepth == 0);
	currentSong = &song;
	duringAllocation = swapSongAwayAndBack;
	assert(!logger.prepareRoutingAction(&consequence));
	assert(currentSong == &song && allocs == frees && irqDepth == 0);
	duringAllocation = mutateHistoryDuringAllocation;
	assert(!logger.prepareRoutingAction(&consequence));
	assert(allocs == frees && irqDepth == 0);

	// Trigger growth during the Clip-state allocation, not Action allocation.
	allocCalls = 0;
	failAt = 0;
	// The allocator's first call is Action; a nested hook installs the second.
	duringAllocation = [] { duringAllocation = insertClipDuringAllocation; };
	assert(!logger.prepareRoutingAction(&consequence));
	assert(allocs == frees && irqDepth == 0);
	song.sessionClips.entries.pop_back();

	allocCalls = 0;
	duringAllocation = [] { duringAllocation = replaceClipDuringAllocation; };
	assert(!logger.prepareRoutingAction(&consequence));
	assert(allocs == frees && irqDepth == 0);
	song.sessionClips.entries[0] = &instrument;

	allocCalls = 0; failAt = 2;
	assert(!logger.prepareRoutingAction(&consequence));
	assert(allocs == frees && irqDepth == 0);
	failAt = 0;

	// The selection can change while the bounded linked-list walk yields.
	changingKit = &kit; alternateDrum = &first;
	irqExitCountdown = 3; afterIrqExit = changeSelectedDrum;
	assert(!logger.prepareRoutingAction(&consequence));
	assert(allocs == frees && irqDepth == 0);
	kit.selectedDrum = &second;

	// Remove the non-selected first Drum while the saved cursor points to it.
	// The selected second Drum remains unchanged, so selection checks alone are insufficient.
	alternateDrum = &second;
	irqExitCountdown = 3; afterIrqExit = mutateKitDuringWalk;
	assert(!logger.prepareRoutingAction(&consequence));
	assert(allocs == frees && irqDepth == 0);
	kit.firstDrum = &first;
}
