# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
"""Exercise the foundation's actual action-creation method with failing allocators.

Run from a firmware projection containing the action-history foundation. This
handles the Audio Clip feature's later internal-method extension too. Firmware UI
and device behavior need their own tests; dependencies are replaced with stubs.
"""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
source = (root / 'src/deluge/model/action/action_logger.cpp').read_text()
extended = 'Action* ActionLogger::getNewActionInternal(' in source
start = source.index('Action* ActionLogger::getNewActionInternal(' if extended else 'Action* ActionLogger::getNewAction(')
end = source.index('\nvoid ActionLogger::updateAction(', start)
method = source[start:end]

preamble = r'''
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <vector>
#define D_PRINTLN(...) ((void)0)
enum { BEFORE, AFTER };
enum { NAVIGATION_CLIP, NAVIGATION_ARRANGEMENT };
enum class ActionType { EXAMPLE, ARRANGEMENT_RECORD, SWING_CHANGE, TEMPO_CHANGE };
enum class ActionAddition { NOT_ALLOWED, ALLOWED, ALLOWED_ONLY_IF_NO_TIME_PASSED };
enum class RecordingMode { NONE, ARRANGEMENT };
struct UI {};
struct Editor : UI { bool inNoteEditor() { return false; } bool inNoteRowEditor() { return false; } };
UI rootUI, otherUI, loadPatternUI, scaleMenu;
UI* activeUI = &rootUI;
Editor soundEditor;
UI* getCurrentUI() { return activeUI; }
UI* getRootUI() { return &rootUI; }
struct Clip { int loopLength = 0; };
Clip clip;
Clip* getCurrentClip() { return &clip; }
struct ClipList { int getNumElements() { return 1; } };
struct Song {
    ClipList sessionClips, arrangementOnlyClips;
    int xScroll[2]{}, xZoom[2]{}, arrangementYScroll{}, affectEntire{}, tripletsOn{}, tripletsLevel{};
    struct { int modeNotes{}; } key;
    int getYScrollSongViewWithoutPendingOverdubs() { return 0; }
} song;
Song* currentSong = &song;
struct PlaybackHandler { RecordingMode recording = RecordingMode::NONE; } playbackHandler;
struct AudioEngine { static int audioSampleTimer; };
int AudioEngine::audioSampleTimer = 0;
struct ActionClipState { void grabFromClip(Clip*) {} };
struct AllClips { static std::vector<Clip*> everywhere(Song*) { return {}; } };
struct ConsequenceClipLength {
    bool recordMarkerValueForReversion(uint64_t*, uint64_t) { return true; }
};
struct Action {
    explicit Action(ActionType t) : type(t) {}
    ActionType type;
    bool openForAdditions = true;
    UI* view = &rootUI;
    Clip* currentClip = nullptr;
    int creationTime = 0;
    Action* nextAction = nullptr;
    ActionClipState* clipStates = nullptr;
    int numClipStates = 0;
    int yScrollSongView[2]{}, xScrollClip[2]{}, xZoomClip[2]{};
    int yScrollArranger[2]{}, xScrollArranger[2]{}, xZoomArranger[2]{}, modeNotes[2]{};
    int tripletsOn{}, tripletsLevel{}, affectEntireSongView{};
    ConsequenceClipLength* recordClipLengthChange(Clip*, int) { return nullptr; }
    void prepareForDestruction(int, Song*) {}
};
struct GeneralMemoryAllocator {
    int calls = 0, failAt = 0;
    static GeneralMemoryAllocator& get() { static GeneralMemoryAllocator allocator; return allocator; }
    void* allocLowSpeed(size_t n) { return ++calls == failAt ? nullptr : std::malloc(n ? n : 1); }
};
void delugeDealloc(void* memory) { std::free(memory); }
class ActionLogger {
public:
    Action* firstAction[2]{};
    int deletes = 0, updates = 0;
    Action* getNewAction(ActionType, ActionAddition);
    Action* getNewActionInternal(ActionType, ActionAddition, Clip*, uint64_t*);
    void deleteLastActionIfEmpty() {}
    void deleteLog(int queue) { ++deletes; firstAction[queue] = nullptr; }
    void updateAction(Action*) { ++updates; }
};
'''

checks = r'''
int main() {
    Action undo(ActionType::EXAMPLE), redo(ActionType::EXAMPLE);
    for (int fail : {1, 2}) {
        ActionLogger log;
        log.firstAction[BEFORE] = &undo;
        log.firstAction[AFTER] = &redo;
        auto& allocator = GeneralMemoryAllocator::get();
        allocator.calls = 0; allocator.failAt = fail;
        undo.openForAdditions = true;
        assert(GET_ACTION(log, ActionType::EXAMPLE, ActionAddition::NOT_ALLOWED) == nullptr);
        assert(log.firstAction[BEFORE] == &undo && log.firstAction[AFTER] == &redo);
        assert(undo.openForAdditions && log.deletes == 0 && log.updates == 0);
    }
    auto& allocator = GeneralMemoryAllocator::get();
    allocator.calls = 0; allocator.failAt = 0;
    ActionLogger rejected;
    rejected.firstAction[BEFORE] = &undo; rejected.firstAction[AFTER] = &redo;
    activeUI = &otherUI;
    assert(!GET_ACTION(rejected, ActionType::EXAMPLE, ActionAddition::NOT_ALLOWED));
    assert(rejected.firstAction[BEFORE] == &undo && rejected.firstAction[AFTER] == &redo);
    assert(rejected.deletes == 0 && allocator.calls == 0);
    activeUI = &rootUI;
    playbackHandler.recording = RecordingMode::ARRANGEMENT;
    assert(!GET_ACTION(rejected, ActionType::EXAMPLE, ActionAddition::NOT_ALLOWED));
    assert(rejected.firstAction[BEFORE] == &undo && rejected.firstAction[AFTER] == &redo);
    assert(rejected.deletes == 0 && allocator.calls == 0);
    playbackHandler.recording = RecordingMode::NONE;
    ActionLogger success;
    success.firstAction[BEFORE] = &undo; success.firstAction[AFTER] = &redo;
    Action* result = GET_ACTION(success, ActionType::EXAMPLE, ActionAddition::NOT_ALLOWED);
    assert(result && success.firstAction[BEFORE] == result && result->nextAction == &undo);
    assert(!undo.openForAdditions && success.firstAction[AFTER] == nullptr);
    assert(success.deletes == 1 && success.updates == 1);
    delugeDealloc(result->clipStates); result->~Action(); delugeDealloc(result);
    undo.openForAdditions = true;
    ActionLogger reuse;
    reuse.firstAction[BEFORE] = &undo; reuse.firstAction[AFTER] = &redo;
    assert(GET_ACTION(reuse, ActionType::EXAMPLE, ActionAddition::ALLOWED) == &undo);
    assert(reuse.firstAction[BEFORE] == &undo && reuse.firstAction[AFTER] == nullptr);
    assert(reuse.deletes == 1 && reuse.updates == 1);
}
'''

with tempfile.TemporaryDirectory(prefix='deluge-action-history-test-') as tmp:
    binary = Path(tmp) / 'test'
    subprocess.run(['c++', '-std=c++20', '-O2', '-Wall', '-Wextra', '-Werror', '-x', 'c++', '-', '-o', str(binary)],
                   input=preamble + method + ('\n#define GET_ACTION(log, type, addition) ((log).getNewActionInternal(type, addition, nullptr, nullptr))\n' if extended else '\n#define GET_ACTION(log, type, addition) ((log).getNewAction(type, addition))\n') + checks, text=True, check=True)
    subprocess.run([str(binary)], check=True)
print('PASS: action creation preserves history on allocation and context failures')
