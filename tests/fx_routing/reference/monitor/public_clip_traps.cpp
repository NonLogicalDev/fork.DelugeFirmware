// Fail on unimplemented sample playback or UI services in the inactive-Clip probe.
#include <cstdio>
#include <cstdlib>
extern "C" [[noreturn]] void public_fail_0() __asm__("__ZN11AudioEngine14getNewRecorderEi20AudioRecordingFolder17AudioInputChannelbbibP6Output14RecorderConfig");
extern "C" [[noreturn]] void public_fail_0() { std::fputs("unexpected service: __ZN11AudioEngine14getNewRecorderEi20AudioRecordingFolder17AudioInputChannelbbibP6Output14RecorderConfig\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_1() __asm__("__ZN11AudioEngine18solicitVoiceSampleEv");
extern "C" [[noreturn]] void public_fail_1() { std::fputs("unexpected service: __ZN11AudioEngine18solicitVoiceSampleEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_2() __asm__("__ZN11AudioEngine21voiceSampleUnassignedEP11VoiceSample");
extern "C" [[noreturn]] void public_fail_2() { std::fputs("unexpected service: __ZN11AudioEngine21voiceSampleUnassignedEP11VoiceSample\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_3() __asm__("__ZN11VoiceSample13getPlaySampleEP6SampleP19SamplePlaybackGuide");
extern "C" [[noreturn]] void public_fail_3() { std::fputs("unexpected service: __ZN11VoiceSample13getPlaySampleEP6SampleP19SamplePlaybackGuide\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_4() __asm__("__ZN11VoiceSample14beenUnassignedEb");
extern "C" [[noreturn]] void public_fail_4() { std::fputs("unexpected service: __ZN11VoiceSample14beenUnassignedEb\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_5() __asm__("__ZN11VoiceSample14stopUsingCacheEP19SamplePlaybackGuideP6Sampleib");
extern "C" [[noreturn]] void public_fail_5() { std::fputs("unexpected service: __ZN11VoiceSample14stopUsingCacheEP19SamplePlaybackGuideP6Sampleib\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_6() __asm__("__ZN11VoiceSample17endTimeStretchingEv");
extern "C" [[noreturn]] void public_fail_6() { std::fputs("unexpected service: __ZN11VoiceSample17endTimeStretchingEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_7() __asm__("__ZN11VoiceSample17sampleZoneChangedEP19SamplePlaybackGuideP6Sampleb10MarkerType8LoopTypeib");
extern "C" [[noreturn]] void public_fail_7() { std::fputs("unexpected service: __ZN11VoiceSample17sampleZoneChangedEP19SamplePlaybackGuideP6Sampleb10MarkerType8LoopTypeib\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_8() __asm__("__ZN11VoiceSample18possiblySetUpCacheEP14SampleControlsP19SamplePlaybackGuideiii8LoopType");
extern "C" [[noreturn]] void public_fail_8() { std::fputs("unexpected service: __ZN11VoiceSample18possiblySetUpCacheEP14SampleControlsP19SamplePlaybackGuideiii8LoopType\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_9() __asm__("__ZN11VoiceSample22attemptLateSampleStartEP19SamplePlaybackGuideP6Samplexi");
extern "C" [[noreturn]] void public_fail_9() { std::fputs("unexpected service: __ZN11VoiceSample22attemptLateSampleStartEP19SamplePlaybackGuideP6Samplexi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_10() __asm__("__ZN11VoiceSample31fudgeTimeStretchingToAvoidClickEP6SampleP19SamplePlaybackGuideiiii");
extern "C" [[noreturn]] void public_fail_10() { std::fputs("unexpected service: __ZN11VoiceSample31fudgeTimeStretchingToAvoidClickEP6SampleP19SamplePlaybackGuideiiii\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_11() __asm__("__ZN11VoiceSample6noteOnEP19SamplePlaybackGuideji");
extern "C" [[noreturn]] void public_fail_11() { std::fputs("unexpected service: __ZN11VoiceSample6noteOnEP19SamplePlaybackGuideji\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_12() __asm__("__ZN11VoiceSample6renderEP19SamplePlaybackGuidePiiP6Samplei8LoopTypeiiiii17InterpolationModei");
extern "C" [[noreturn]] void public_fail_12() { std::fputs("unexpected service: __ZN11VoiceSample6renderEP19SamplePlaybackGuidePiiP6Samplei8LoopTypeiiiii17InterpolationModei\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_13() __asm__("__ZN12ActionLogger26notifyClipRecordingAbortedEP4Clip");
extern "C" [[noreturn]] void public_fail_13() { std::fputs("unexpected service: __ZN12ActionLogger26notifyClipRecordingAbortedEP4Clip\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_14() __asm__("__ZN12TimelineView15isSquareDefinedEiij");
extern "C" [[noreturn]] void public_fail_14() { std::fputs("unexpected service: __ZN12TimelineView15isSquareDefinedEiij\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_15() __asm__("__ZN12TimelineView16getSquareFromPosEiPbij");
extern "C" [[noreturn]] void public_fail_15() { std::fputs("unexpected service: __ZN12TimelineView16getSquareFromPosEiPbij\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_16() __asm__("__ZN13AudioClipView13renderSidebarEjPA18_3RGBPA18_h");
extern "C" [[noreturn]] void public_fail_16() { std::fputs("unexpected service: __ZN13AudioClipView13renderSidebarEjPA18_3RGBPA18_h\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_17() __asm__("__ZN13SampleCluster10getClusterEP6SamplejijP5Error");
extern "C" [[noreturn]] void public_fail_17() { std::fputs("unexpected service: __ZN13SampleCluster10getClusterEP6SamplejijP5Error\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_18() __asm__("__ZN14SampleRecorder18endSyncedRecordingEi");
extern "C" [[noreturn]] void public_fail_18() { std::fputs("unexpected service: __ZN14SampleRecorder18endSyncedRecordingEi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_19() __asm__("__ZN15FxRoutingEditor14invalidateClipEPK4Clip");
extern "C" [[noreturn]] void public_fail_19() { std::fputs("unexpected service: __ZN15FxRoutingEditor14invalidateClipEPK4Clip\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_20() __asm__("__ZN15PlaybackHandler19getInternalTickTimeEx");
extern "C" [[noreturn]] void public_fail_20() { std::fputs("unexpected service: __ZN15PlaybackHandler19getInternalTickTimeEx\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_21() __asm__("__ZN15PlaybackHandler25getTimePerInternalTickBigEv");
extern "C" [[noreturn]] void public_fail_21() { std::fputs("unexpected service: __ZN15PlaybackHandler25getTimePerInternalTickBigEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_22() __asm__("__ZN15PlaybackHandler27getCurrentInternalTickCountEPj");
extern "C" [[noreturn]] void public_fail_22() { std::fputs("unexpected service: __ZN15PlaybackHandler27getCurrentInternalTickCountEPj\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_23() __asm__("__ZN15PlaybackHandler27getTimePerInternalTickFloatEv");
extern "C" [[noreturn]] void public_fail_23() { std::fputs("unexpected service: __ZN15PlaybackHandler27getTimePerInternalTickFloatEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_24() __asm__("__ZN15PlaybackHandler44getNumSwungTicksInSinceLastActionedSwungTickEPj");
extern "C" [[noreturn]] void public_fail_24() { std::fputs("unexpected service: __ZN15PlaybackHandler44getNumSwungTicksInSinceLastActionedSwungTickEPj\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_25() __asm__("__ZN15ResizeableArray13swapStateWithEPS_");
extern "C" [[noreturn]] void public_fail_25() { std::fputs("unexpected service: __ZN15ResizeableArray13swapStateWithEPS_\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_26() __asm__("__ZN16AudioFileManager23removeReasonFromClusterER7ClusterPKcb");
extern "C" [[noreturn]] void public_fail_26() { std::fputs("unexpected service: __ZN16AudioFileManager23removeReasonFromClusterER7ClusterPKcb\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_27() __asm__("__ZN16WaveformRenderer17renderAsSingleRowEP6SamplexyP3RGBP18WaveformRenderDataP14SampleRecorderS2_bii");
extern "C" [[noreturn]] void public_fail_27() { std::fputs("unexpected service: __ZN16WaveformRenderer17renderAsSingleRowEP6SamplexyP3RGBP18WaveformRenderDataP14SampleRecorderS2_bii\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_28() __asm__("__ZN18SampleClusterArray10getElementEi");
extern "C" [[noreturn]] void public_fail_28() { std::fputs("unexpected service: __ZN18SampleClusterArray10getElementEi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_29() __asm__("__ZN20SampleLowLevelReader26setupClusersForInitialPlayEP19SamplePlaybackGuideP6Sampleibi");
extern "C" [[noreturn]] void public_fail_29() { std::fputs("unexpected service: __ZN20SampleLowLevelReader26setupClusersForInitialPlayEP19SamplePlaybackGuideP6Sampleibi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_30() __asm__("__ZN3RGB13fromHuePastelEi");
extern "C" [[noreturn]] void public_fail_30() { std::fputs("unexpected service: __ZN3RGB13fromHuePastelEi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_31() __asm__("__ZN6Action22recordClipLengthChangeEP4Clipi");
extern "C" [[noreturn]] void public_fail_31() { std::fputs("unexpected service: __ZN6Action22recordClipLengthChangeEP4Clipi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_32() __asm__("__ZN6Action27recordAudioClipSampleChangeEP9AudioClip");
extern "C" [[noreturn]] void public_fail_32() { std::fputs("unexpected service: __ZN6Action27recordAudioClipSampleChangeEP9AudioClip\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_33() __asm__("__ZN6Sample33getFirstClusterIndexWithAudioDataEv");
extern "C" [[noreturn]] void public_fail_33() { std::fputs("unexpected service: __ZN6Sample33getFirstClusterIndexWithAudioDataEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_34() __asm__("__ZN6Sample35getFirstClusterIndexWithNoAudioDataEv");
extern "C" [[noreturn]] void public_fail_34() { std::fputs("unexpected service: __ZN6Sample35getFirstClusterIndexWithNoAudioDataEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_35() __asm__("__ZN6String14concatenateIntEii");
extern "C" [[noreturn]] void public_fail_35() { std::fputs("unexpected service: __ZN6String14concatenateIntEii\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_36() __asm__("__ZN6String3setEPKS_");
extern "C" [[noreturn]] void public_fail_36() { std::fputs("unexpected service: __ZN6String3setEPKS_\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_37() __asm__("__ZN6String5clearEb");
extern "C" [[noreturn]] void public_fail_37() { std::fputs("unexpected service: __ZN6String5clearEb\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_38() __asm__("__ZN6deluge6string14caselessEqualsENSt3__117basic_string_viewIcNS1_11char_traitsIcEEEES5_");
extern "C" [[noreturn]] void public_fail_38() { std::fputs("unexpected service: __ZN6deluge6string14caselessEqualsENSt3__117basic_string_viewIcNS1_11char_traitsIcEEEES5_\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_39() __asm__("__ZN7Session30justAbortedSomeLinearRecordingEv");
extern "C" [[noreturn]] void public_fail_39() { std::fputs("unexpected service: __ZN7Session30justAbortedSomeLinearRecordingEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_40() __asm__("__ZN9AudioFile12removeReasonEPKc");
extern "C" [[noreturn]] void public_fail_40() { std::fputs("unexpected service: __ZN9AudioFile12removeReasonEPKc\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_41() __asm__("__ZN9AudioFile9addReasonEv");
extern "C" [[noreturn]] void public_fail_41() { std::fputs("unexpected service: __ZN9AudioFile9addReasonEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void public_fail_42() __asm__("__ZN9ClipArray17insertClipAtIndexEP4Clipi");
extern "C" [[noreturn]] void public_fail_42() { std::fputs("unexpected service: __ZN9ClipArray17insertClipAtIndexEP4Clipi\n", stderr); std::abort(); }
