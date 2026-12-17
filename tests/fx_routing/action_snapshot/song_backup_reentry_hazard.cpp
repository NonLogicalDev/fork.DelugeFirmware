// SPDX-License-Identifier: GPL-3.0-or-later
// Production method inserted by the runner; the callback relocates its array.
#include <cassert>
#include <cstdint>
#include <new>
#include <vector>
#define ALPHA_OR_BETA_VERSION 0
enum class Error { NONE };
constexpr int GREATER_OR_EQUAL = 0;
struct Clip {};
struct ModControllableAudio {};
struct ParamManager { void destructAndForgetParamCollections() {} void stealParamCollectionsFrom(ParamManager*, bool = true) {} };
using ParamManagerForTimeline = ParamManager;
struct BackedUpParamManager { ModControllableAudio* modControllable{}; Clip* clip{}; ParamManager paramManager{}; };
struct Backups {
	std::vector<BackedUpParamManager> entries;
	int32_t getNumElements() const { return static_cast<int32_t>(entries.size()); }
	void* getElementAddress(int32_t i) { return &entries.at(i); }
	void deleteAtIndex(int32_t i, int32_t = 1, bool = true) { entries.erase(entries.begin() + i); }
	int32_t search(uintptr_t, int, int, int) { return 0; }
	Error insertAtIndex(int32_t i) { entries.insert(entries.begin() + i, {}); return Error::NONE; }
};
class Song { public: Backups backedUpParamManagers; void deleteBackedUpParamManagersForClip(Clip*); };
static Song* activeSong;
static std::vector<BackedUpParamManager> displaced;
namespace AudioEngine {
void logAction(const char*) {}
void routineWithClusterLoading() {
	if (displaced.empty()) {
		displaced.swap(activeSong->backedUpParamManagers.entries);
		activeSong->backedUpParamManagers.entries = displaced;
	}
}
}
// SONG_BODY
// END_SONG_BODY
int main() {
	Song song; Clip clip; ModControllableAudio sound; activeSong = &song;
	song.backedUpParamManagers.entries.push_back({&sound, &clip, {}});
	song.deleteBackedUpParamManagersForClip(&clip);
	assert(song.backedUpParamManagers.entries[0].clip == nullptr);
}
