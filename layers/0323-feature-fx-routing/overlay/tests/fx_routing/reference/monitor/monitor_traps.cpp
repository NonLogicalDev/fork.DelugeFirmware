// Fail closed on every service outside the exercised monitoring path.
#include <cstdio>
#include <cstdlib>
extern "C" [[noreturn]] void monitor_fail_0() __asm__("__Z15lpfTypeToString10FilterMode");
extern "C" [[noreturn]] void monitor_fail_0() { std::fputs("unexpected service: __Z15lpfTypeToString10FilterMode\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_1() __asm__("__Z19filterRouteToString11FilterRoute");
extern "C" [[noreturn]] void monitor_fail_1() { std::fputs("unexpected service: __Z19filterRouteToString11FilterRoute\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_2() __asm__("__Z8intToHexjPci");
extern "C" [[noreturn]] void monitor_fail_2() { std::fputs("unexpected service: __Z8intToHexjPci\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_3() __asm__("__ZN10Serializer28writeAbsoluteSyncLevelToFileEP4SongPKc9SyncLevelb");
extern "C" [[noreturn]] void monitor_fail_3() { std::fputs("unexpected service: __ZN10Serializer28writeAbsoluteSyncLevelToFileEP4SongPKc9SyncLevelb\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_4() __asm__("__ZN11Arrangement10getLivePosEPj");
extern "C" [[noreturn]] void monitor_fail_4() { std::fputs("unexpected service: __ZN11Arrangement10getLivePosEPj\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_5() __asm__("__ZN11AudioEngine14logAudioActionEPKcS1_i");
extern "C" [[noreturn]] void monitor_fail_5() { std::fputs("unexpected service: __ZN11AudioEngine14logAudioActionEPKcS1_i\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_6() __asm__("__ZN11AudioEngine25routineWithClusterLoadingEb");
extern "C" [[noreturn]] void monitor_fail_6() { std::fputs("unexpected service: __ZN11AudioEngine25routineWithClusterLoadingEb\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_7() __asm__("__ZN12ActionLogger28recordUnautomatedParamChangeEPK23ModelStackWithAutoParam10ActionType");
extern "C" [[noreturn]] void monitor_fail_7() { std::fputs("unexpected service: __ZN12ActionLogger28recordUnautomatedParamChangeEPK23ModelStackWithAutoParam10ActionType\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_8() __asm__("__ZN12MidiTakeover16calculateKnobPosER9MIDICableiiP8MIDIKnobbib");
extern "C" [[noreturn]] void monitor_fail_8() { std::fputs("unexpected service: __ZN12MidiTakeover16calculateKnobPosER9MIDICableiiP8MIDIKnobbib\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_9() __asm__("__ZN13NoteRowVector10getElementEi");
extern "C" [[noreturn]] void monitor_fail_9() { std::fputs("unexpected service: __ZN13NoteRowVector10getElementEi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_10() __asm__("__ZN14AutomationView35possiblyRefreshAutomationEditorGridEP4ClipN6deluge10modulation6params4KindEi");
extern "C" [[noreturn]] void monitor_fail_10() { std::fputs("unexpected service: __ZN14AutomationView35possiblyRefreshAutomationEditorGridEP4ClipN6deluge10modulation6params4KindEi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_11() __asm__("__ZN14InstrumentClip12getNoteRowIdEP7NoteRowi");
extern "C" [[noreturn]] void monitor_fail_11() { std::fputs("unexpected service: __ZN14InstrumentClip12getNoteRowIdEP7NoteRowi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_12() __asm__("__ZN14SampleRecorder5abortEv");
extern "C" [[noreturn]] void monitor_fail_12() { std::fputs("unexpected service: __ZN14SampleRecorder5abortEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_13() __asm__("__ZN15PlaybackHandler11expectEventEv");
extern "C" [[noreturn]] void monitor_fail_13() { std::fputs("unexpected service: __ZN15PlaybackHandler11expectEventEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_14() __asm__("__ZN15PlaybackHandler29getActualArrangementRecordPosEv");
extern "C" [[noreturn]] void monitor_fail_14() { std::fputs("unexpected service: __ZN15PlaybackHandler29getActualArrangementRecordPosEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_15() __asm__("__ZN15PlaybackHandler46getArrangementRecordPosAtLastActionedSwungTickEv");
extern "C" [[noreturn]] void monitor_fail_15() { std::fputs("unexpected service: __ZN15PlaybackHandler46getArrangementRecordPosAtLastActionedSwungTickEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_16() __asm__("__ZN16ClipIteratorBaseppEv");
extern "C" [[noreturn]] void monitor_fail_16() { std::fputs("unexpected service: __ZN16ClipIteratorBaseppEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_17() __asm__("__ZN29ModelStackWithThreeMainThings27getUnpatchedAutoParamFromIdEi");
extern "C" [[noreturn]] void monitor_fail_17() { std::fputs("unexpected service: __ZN29ModelStackWithThreeMainThings27getUnpatchedAutoParamFromIdEi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_18() __asm__("__ZN6deluge10modulation6params16paramNameForFileENS1_4KindEhb");
extern "C" [[noreturn]] void monitor_fail_18() { std::fputs("unexpected service: __ZN6deluge10modulation6params16paramNameForFileENS1_4KindEhb\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_19() __asm__("__ZN8AllClips10everywhereEP4Song");
extern "C" [[noreturn]] void monitor_fail_19() { std::fputs("unexpected service: __ZN8AllClips10everywhereEP4Song\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_20() __asm__("__ZN8AllClips3endEv");
extern "C" [[noreturn]] void monitor_fail_20() { std::fputs("unexpected service: __ZN8AllClips3endEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_21() __asm__("__ZN8AllClips5beginEv");
extern "C" [[noreturn]] void monitor_fail_21() { std::fputs("unexpected service: __ZN8AllClips5beginEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_22() __asm__("__ZN9AudioClip14abortRecordingEv");
extern "C" [[noreturn]] void monitor_fail_22() { std::fputs("unexpected service: __ZN9AudioClip14abortRecordingEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_23() __asm__("__ZN9AudioClip19unassignVoiceSampleEb");
extern "C" [[noreturn]] void monitor_fail_23() { std::fputs("unexpected service: __ZN9AudioClip19unassignVoiceSampleEb\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_24() __asm__("__ZN9AudioClip6renderEP29ModelStackWithTimelineCounterNSt3__14spanIiLm18446744073709551615EEEiii");
extern "C" [[noreturn]] void monitor_fail_24() { std::fputs("unexpected service: __ZN9AudioClip6renderEP29ModelStackWithTimelineCounterNSt3__14spanIiLm18446744073709551615EEEiii\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_25() __asm__("__ZN9AudioClip7isEmptyEb");
extern "C" [[noreturn]] void monitor_fail_25() { std::fputs("unexpected service: __ZN9AudioClip7isEmptyEb\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_26() __asm__("__ZN9AudioClip9setOutputEP29ModelStackWithTimelineCounterP6OutputPS_");
extern "C" [[noreturn]] void monitor_fail_26() { std::fputs("unexpected service: __ZN9AudioClip9setOutputEP29ModelStackWithTimelineCounterP6OutputPS_\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_27() __asm__("__ZN9AudioClipC1Ev");
extern "C" [[noreturn]] void monitor_fail_27() { std::fputs("unexpected service: __ZN9AudioClipC1Ev\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_28() __asm__("__ZN9AudioClipD1Ev");
extern "C" [[noreturn]] void monitor_fail_28() { std::fputs("unexpected service: __ZN9AudioClipD1Ev\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_29() __asm__("__ZN9ClipArray14getClipAtIndexEi");
extern "C" [[noreturn]] void monitor_fail_29() { std::fputs("unexpected service: __ZN9ClipArray14getClipAtIndexEi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_30() __asm__("__ZN9MIDICable20writeReferenceToFileER10SerializerPKc");
extern "C" [[noreturn]] void monitor_fail_30() { std::fputs("unexpected service: __ZN9MIDICable20writeReferenceToFileER10SerializerPKc\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_31() __asm__("__ZNK21ModelStackWithNoteRow10getLivePosEv");
extern "C" [[noreturn]] void monitor_fail_31() { std::fputs("unexpected service: __ZNK21ModelStackWithNoteRow10getLivePosEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void monitor_fail_32() __asm__("__ZNK21ModelStackWithNoteRow26isCurrentlyPlayingReversedEv");
extern "C" [[noreturn]] void monitor_fail_32() { std::fputs("unexpected service: __ZNK21ModelStackWithNoteRow26isCurrentlyPlayingReversedEv\n", stderr); std::abort(); }
