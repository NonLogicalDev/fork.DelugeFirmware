// SPDX-License-Identifier: GPL-3.0-or-later
// The runner inserts the unmodified snapshot block from action_logger.cpp.
// These stand-ins overallocate the Clip-state buffer and record out-of-range
// writes, so the production indexing behavior is observable without heap UB.
// This diagnostic asserts the current defect and must change when it is fixed.
#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <cstdio>
#include <new>
#include <vector>

struct Clip { int identity; };
struct ClipArray {
	std::vector<Clip*> entries;
	int getNumElements() const { return static_cast<int>(entries.size()); }
};
struct Song { ClipArray sessionClips, arrangementOnlyClips; };
Song* currentSong{};
struct ActionClipState;
static ActionClipState* bufferStart{};
static size_t requestedStates{};
static int outOfBounds{};
static int capturedIdentity{};
struct ActionClipState {
	int identity{};
	void grabFromClip(Clip* clip) {
		if (static_cast<size_t>(this - bufferStart) >= requestedStates) ++outOfBounds;
		identity = clip->identity;
		capturedIdentity = identity;
	}
};
struct Action {
	explicit Action(int) {}
	ActionClipState* clipStates{};
	int numClipStates{};
};
struct AllClips {
	static std::vector<Clip*> everywhere(Song* song) {
		auto result = song->sessionClips.entries;
		result.insert(result.end(), song->arrangementOnlyClips.entries.begin(), song->arrangementOnlyClips.entries.end());
		return result;
	}
};
static void (*duringStateAllocation)(){};
static void (*duringActionAllocation)(){};
struct GeneralMemoryAllocator {
	static GeneralMemoryAllocator& get() { static GeneralMemoryAllocator a; return a; }
	void* allocExternal(size_t bytes) {
		if (bytes == sizeof(Action)) {
			void* result = std::malloc(bytes);
			if (duringActionAllocation) { auto hook = duringActionAllocation; duringActionAllocation = nullptr; hook(); }
			return result;
		}
		requestedStates = bytes / sizeof(ActionClipState);
		bufferStart = static_cast<ActionClipState*>(std::calloc(requestedStates + 4, sizeof(ActionClipState)));
		if (duringStateAllocation) { auto hook = duringStateAllocation; duringStateAllocation = nullptr; hook(); }
		return bufferStart;
	}
	void* allocLowSpeed(size_t bytes) { return allocExternal(bytes); }
};
static void delugeDealloc(void* p) { std::free(p); }
static Clip replacement{2};
static Song* replacementSong{};
static void growPopulation() { currentSong->sessionClips.entries.push_back(&replacement); }
static void replaceSameCount() { currentSong->sessionClips.entries[0] = &replacement; }
static void swapCurrentSong() { currentSong = replacementSong; }
#define D_PRINTLN(...) do {} while (0)

static Action* snapshotProductionBlock() {
	Action* newAction{};
	int newActionType{};
	void* routingConsequence = &newActionType;
	// SNAPSHOT_BODY
	// END_SNAPSHOT_BODY
	return newAction;
}

int main() {
	Clip original{1};
	Song song;
	currentSong = &song;
	song.sessionClips.entries = {&original};
	duringStateAllocation = growPopulation;
	auto* action = snapshotProductionBlock();
	assert(action && action->numClipStates == 1 && outOfBounds == 1);
	std::fputs("growth: one state written beyond the requested count\n", stderr);
	delugeDealloc(action->clipStates);
	action->~Action();
	delugeDealloc(action);

	outOfBounds = capturedIdentity = 0;
	song.sessionClips.entries = {&original};
	duringStateAllocation = replaceSameCount;
	action = snapshotProductionBlock();
	assert(action && action->numClipStates == 1 && !outOfBounds && capturedIdentity == 2);
	std::fputs("same-count replacement: a different Clip was captured\n", stderr);
	delugeDealloc(action->clipStates);
	action->~Action();
	delugeDealloc(action);

	Song newSong;
	newSong.sessionClips.entries = {&replacement};
	replacementSong = &newSong;
	currentSong = &song;
	song.sessionClips.entries = {&original};
	capturedIdentity = 0;
	duringActionAllocation = swapCurrentSong;
	action = snapshotProductionBlock();
	assert(action && action->numClipStates == 1 && capturedIdentity == 2);
	std::fputs("Song replacement: the action captured the replacement Song\n", stderr);
	delugeDealloc(action->clipStates);
	action->~Action();
	delugeDealloc(action);
}
