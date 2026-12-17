// Additional host-only fail-closed UI and recorder stubs.
#include <cstdio>
#include <cstdlib>
extern "C" [[noreturn]] void intToString() { std::fputs("unexpected intToString\n", stderr); std::abort(); }
extern "C" [[noreturn]] void track_fail_0() __asm__("__Z11enterUIModej");
extern "C" [[noreturn]] void track_fail_0() { std::fputs("unexpected service: __Z11enterUIModej\n", stderr); std::abort(); }
extern "C" [[noreturn]] void track_fail_1() __asm__("__Z19isUIModeWithinRangePKj");
extern "C" [[noreturn]] void track_fail_1() { std::fputs("unexpected service: __Z19isUIModeWithinRangePKj\n", stderr); std::abort(); }
extern "C" [[noreturn]] void track_fail_2() __asm__("__Z9getRootUIv");
extern "C" [[noreturn]] void track_fail_2() { std::fputs("unexpected service: __Z9getRootUIv\n", stderr); std::abort(); }
#ifndef RECORD_PROBE
extern "C" [[noreturn]] void track_fail_3() __asm__("__ZN14SampleRecorder9feedAudioENSt3__14spanI12StereoSampleLm18446744073709551615EEEbh");
extern "C" [[noreturn]] void track_fail_3() { std::fputs("unexpected service: __ZN14SampleRecorder9feedAudioENSt3__14spanI12StereoSampleLm18446744073709551615EEEbh\n", stderr); std::abort(); }
#endif
extern "C" [[noreturn]] void track_fail_4() __asm__("__ZN14indicator_leds21setKnobIndicatorLevelEhhb");
extern "C" [[noreturn]] void track_fail_4() { std::fputs("unexpected service: __ZN14indicator_leds21setKnobIndicatorLevelEhhb\n", stderr); std::abort(); }
extern "C" [[noreturn]] void track_fail_5() __asm__("__ZN17GranularProcessor22startSkippingRenderingEv");
extern "C" [[noreturn]] void track_fail_5() { std::fputs("unexpected service: __ZN17GranularProcessor22startSkippingRenderingEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void track_fail_6() __asm__("__ZN4View13isClipContextEv");
extern "C" [[noreturn]] void track_fail_6() { std::fputs("unexpected service: __ZN4View13isClipContextEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void track_fail_7() __asm__("__ZN4View22getCurrentReverbPresetEv");
extern "C" [[noreturn]] void track_fail_7() { std::fputs("unexpected service: __ZN4View22getCurrentReverbPresetEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void track_fail_8() __asm__("__ZN4View25cycleThroughReverbPresetsEv");
extern "C" [[noreturn]] void track_fail_8() { std::fputs("unexpected service: __ZN4View25cycleThroughReverbPresetsEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void track_fail_9() __asm__("__ZN4View26getReverbPresetDisplayNameEi");
extern "C" [[noreturn]] void track_fail_9() { std::fputs("unexpected service: __ZN4View26getReverbPresetDisplayNameEi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void track_fail_10() __asm__("__ZN4View30getParameterNameFromModEncoderEiPc");
extern "C" [[noreturn]] void track_fail_10() { std::fputs("unexpected service: __ZN4View30getParameterNameFromModEncoderEiPc\n", stderr); std::abort(); }
extern "C" [[noreturn]] void track_fail_11() __asm__("__ZN6deluge4l10n3getENS0_6StringE");
extern "C" [[noreturn]] void track_fail_11() { std::fputs("unexpected service: __ZN6deluge4l10n3getENS0_6StringE\n", stderr); std::abort(); }
extern "C" [[noreturn]] void track_fail_12() __asm__("__ZN7Buttons15isButtonPressedEh");
extern "C" [[noreturn]] void track_fail_12() { std::fputs("unexpected service: __ZN7Buttons15isButtonPressedEh\n", stderr); std::abort(); }
extern "C" [[noreturn]] void track_fail_13() __asm__("__ZN7Buttons20isShiftButtonPressedEv");
extern "C" [[noreturn]] void track_fail_13() { std::fputs("unexpected service: __ZN7Buttons20isShiftButtonPressedEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void track_fail_14() __asm__("__ZN9StringBuf6appendENSt3__117basic_string_viewIcNS0_11char_traitsIcEEEE");
extern "C" [[noreturn]] void track_fail_14() { std::fputs("unexpected service: __ZN9StringBuf6appendENSt3__117basic_string_viewIcNS0_11char_traitsIcEEEE\n", stderr); std::abort(); }
extern "C" [[noreturn]] void track_fail_15() __asm__("__ZNK4Song17getNoteLengthNameER9StringBufjPKcb");
extern "C" [[noreturn]] void track_fail_15() { std::fputs("unexpected service: __ZNK4Song17getNoteLengthNameER9StringBufjPKcb\n", stderr); std::abort(); }
