// Host-only fail-closed stubs for firmware services outside this probe.
#include <cstdio>
#include <cstdlib>

extern "C" [[noreturn]] void fail_service_0() __asm__("__Z10exitUIModej");
extern "C" [[noreturn]] void fail_service_0() { std::fputs("unexpected host service: __Z10exitUIModej\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_1() __asm__("__Z14isUIModeActivej");
extern "C" [[noreturn]] void fail_service_1() { std::fputs("unexpected host service: __Z14isUIModeActivej\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_2() __asm__("__Z15stringToLPFTypePKc");
extern "C" [[noreturn]] void fail_service_2() { std::fputs("unexpected host service: __Z15stringToLPFTypePKc\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_3() __asm__("__Z19hexToIntFixedLengthPKci");
extern "C" [[noreturn]] void fail_service_3() { std::fputs("unexpected host service: __Z19hexToIntFixedLengthPKci\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_4() __asm__("__Z19stringToFilterRoutePKc");
extern "C" [[noreturn]] void fail_service_4() { std::fputs("unexpected host service: __Z19stringToFilterRoutePKc\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_6() __asm__("__ZN12ActionLogger12getNewActionE10ActionType14ActionAddition");
extern "C" [[noreturn]] void fail_service_6() { std::fputs("unexpected host service: __ZN12ActionLogger12getNewActionE10ActionType14ActionAddition\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_7() __asm__("__ZN15PlaybackHandler20isCurrentlyRecordingEv");
extern "C" [[noreturn]] void fail_service_7() { std::fputs("unexpected host service: __ZN15PlaybackHandler20isCurrentlyRecordingEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_8() __asm__("__ZN15PlaybackHandler22getTimePerInternalTickEv");
extern "C" [[noreturn]] void fail_service_8() { std::fputs("unexpected host service: __ZN15PlaybackHandler22getTimePerInternalTickEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_10() __asm__("__ZN15ResizeableArray13deleteAtIndexEiib");
extern "C" [[noreturn]] void fail_service_10() { std::fputs("unexpected host service: __ZN15ResizeableArray13deleteAtIndexEiib\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_11() __asm__("__ZN15ResizeableArray13insertAtIndexEiiPv");
extern "C" [[noreturn]] void fail_service_11() { std::fputs("unexpected host service: __ZN15ResizeableArray13insertAtIndexEiiPv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_12() __asm__("__ZN15ResizeableArray26ensureEnoughSpaceAllocatedEi");
extern "C" [[noreturn]] void fail_service_12() { std::fputs("unexpected host service: __ZN15ResizeableArray26ensureEnoughSpaceAllocatedEi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_13() __asm__("__ZN15ResizeableArray9cloneFromEPKS_");
extern "C" [[noreturn]] void fail_service_13() { std::fputs("unexpected host service: __ZN15ResizeableArray9cloneFromEPKS_\n", stderr); std::abort(); }
#ifndef FX_REAL_GRAIN
extern "C" [[noreturn]] void fail_service_16() __asm__("__ZN17GranularProcessor14processGrainFXENSt3__14spanI12StereoSampleLm18446744073709551615EEEiiiiPibfi");
extern "C" [[noreturn]] void fail_service_16() { std::fputs("unexpected host service: __ZN17GranularProcessor14processGrainFXENSt3__14spanI12StereoSampleLm18446744073709551615EEEiiiiPibfi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_16_offset() __asm__("__ZN17GranularProcessor14processGrainFXENSt3__14spanI12StereoSampleLm18446744073709551615EEEiiiiPibfijS3_b");
extern "C" [[noreturn]] void fail_service_16_offset() { std::fputs("unexpected host Grain service\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_17() __asm__("__ZN17GranularProcessor18clearGrainFXBufferEv");
extern "C" [[noreturn]] void fail_service_17() { std::fputs("unexpected host service: __ZN17GranularProcessor18clearGrainFXBufferEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_18() __asm__("__ZN17GranularProcessorC1Ev");
extern "C" [[noreturn]] void fail_service_18() { std::fputs("unexpected host service: __ZN17GranularProcessorC1Ev\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_19() __asm__("__ZN17GranularProcessorD1Ev");
extern "C" [[noreturn]] void fail_service_19() { std::fputs("unexpected host service: __ZN17GranularProcessorD1Ev\n", stderr); std::abort(); }
#endif
extern "C" [[noreturn]] void fail_service_20() __asm__("__ZN17MIDIDeviceManager27readDeviceReferenceFromFileER12Deserializer");
extern "C" [[noreturn]] void fail_service_20() { std::fputs("unexpected host service: __ZN17MIDIDeviceManager27readDeviceReferenceFromFileER12Deserializer\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_21() __asm__("__ZN19ArpeggiatorSettings22readCommonTagsFromFileER12DeserializerPKcP4Song");
extern "C" [[noreturn]] void fail_service_21() { std::fputs("unexpected host service: __ZN19ArpeggiatorSettings22readCommonTagsFromFileER12DeserializerPKcP4Song\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_24() __asm__("__ZN4View29notifyParamAutomationOccurredEP12ParamManagerb");
extern "C" [[noreturn]] void fail_service_24() { std::fputs("unexpected host service: __ZN4View29notifyParamAutomationOccurredEP12ParamManagerb\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_25() __asm__("__ZN5Sound28createParamManagerForLoadingEP23ParamManagerForTimeline");
extern "C" [[noreturn]] void fail_service_25() { std::fputs("unexpected host service: __ZN5Sound28createParamManagerForLoadingEP23ParamManagerForTimeline\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_26() __asm__("__ZN6Action27recordParamChangeDefinitelyEPK23ModelStackWithAutoParamb");
extern "C" [[noreturn]] void fail_service_26() { std::fputs("unexpected host service: __ZN6Action27recordParamChangeDefinitelyEPK23ModelStackWithAutoParamb\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_27() __asm__("__ZN6Action30containsConsequenceParamChangeEP15ParamCollectioni");
extern "C" [[noreturn]] void fail_service_27() { std::fputs("unexpected host service: __ZN6Action30containsConsequenceParamChangeEP15ParamCollectioni\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_28() __asm__("__ZN6Action40recordParamChangeIfNotAlreadySnapshottedEPK23ModelStackWithAutoParamb");
extern "C" [[noreturn]] void fail_service_28() { std::fputs("unexpected host service: __ZN6Action40recordParamChangeIfNotAlreadySnapshottedEPK23ModelStackWithAutoParamb\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_29() __asm__("__ZN6deluge10modulation6params17fileStringToParamENS1_4KindEPKcb");
extern "C" [[noreturn]] void fail_service_29() { std::fputs("unexpected host service: __ZN6deluge10modulation6params17fileStringToParamENS1_4KindEPKcb\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_30() __asm__("__ZNK21ModelStackWithNoteRow13getLoopLengthEv");
extern "C" [[noreturn]] void fail_service_30() { std::fputs("unexpected host service: __ZNK21ModelStackWithNoteRow13getLoopLengthEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_31() __asm__("__ZNK21ModelStackWithNoteRow19getLastProcessedPosEv");
extern "C" [[noreturn]] void fail_service_31() { std::fputs("unexpected host service: __ZNK21ModelStackWithNoteRow19getLastProcessedPosEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void fail_service_32() __asm__("__ZNK21ModelStackWithNoteRow28getPosAtWhichPlaybackWillCutEv");
extern "C" [[noreturn]] void fail_service_32() { std::fputs("unexpected host service: __ZNK21ModelStackWithNoteRow28getPosAtWhichPlaybackWillCutEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void freezeWithError() { std::fputs("firmware freeze\n", stderr); std::abort(); }
