#include <cstdio>
#include <cstdlib>
extern "C" [[noreturn]] void clip_trap_1() __asm__("__ZN11AudioEngine20solicitTimeStretcherEv");
extern "C" [[noreturn]] void clip_trap_1() { std::fputs("unexpected clip service: __ZN11AudioEngine20solicitTimeStretcherEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_2() __asm__("__ZN11AudioEngine23timeStretcherUnassignedEP13TimeStretcher");
extern "C" [[noreturn]] void clip_trap_2() { std::fputs("unexpected clip service: __ZN11AudioEngine23timeStretcherUnassignedEP13TimeStretcher\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_3() __asm__("__ZN11SampleCache10getClusterEi");
extern "C" [[noreturn]] void clip_trap_3() { std::fputs("unexpected clip service: __ZN11SampleCache10getClusterEi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_4() __asm__("__ZN11SampleCache15setWriteBytePosEi");
extern "C" [[noreturn]] void clip_trap_4() { std::fputs("unexpected clip service: __ZN11SampleCache15setWriteBytePosEi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_5() __asm__("__ZN11SampleCache15setupNewClusterEi");
extern "C" [[noreturn]] void clip_trap_5() { std::fputs("unexpected clip service: __ZN11SampleCache15setupNewClusterEi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_6() __asm__("__ZN11SampleCacheC1EP6Sampleiiiiib");
extern "C" [[noreturn]] void clip_trap_6() { std::fputs("unexpected clip service: __ZN11SampleCacheC1EP6Sampleiiiiib\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_7() __asm__("__ZN11SampleCacheD1Ev");
extern "C" [[noreturn]] void clip_trap_7() { std::fputs("unexpected clip service: __ZN11SampleCacheD1Ev\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_8() __asm__("__ZN13SampleCluster10getClusterEP6SamplejijP5Error");
extern "C" [[noreturn]] void clip_trap_8() { std::fputs("unexpected clip service: __ZN13SampleCluster10getClusterEP6SamplejijP5Error\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_9() __asm__("__ZN13SampleClusterD1Ev");
extern "C" [[noreturn]] void clip_trap_9() { std::fputs("unexpected clip service: __ZN13SampleClusterD1Ev\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_10() __asm__("__ZN13TimeStretcher12getSamplePosEi");
extern "C" [[noreturn]] void clip_trap_10() { std::fputs("unexpected clip service: __ZN13TimeStretcher12getSamplePosEi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_11() __asm__("__ZN13TimeStretcher14beenUnassignedEv");
extern "C" [[noreturn]] void clip_trap_11() { std::fputs("unexpected clip service: __ZN13TimeStretcher14beenUnassignedEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_12() __asm__("__ZN13TimeStretcher14readFromBufferEPiiiiiiS0_");
extern "C" [[noreturn]] void clip_trap_12() { std::fputs("unexpected clip service: __ZN13TimeStretcher14readFromBufferEPiiiiiiS0_\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_13() __asm__("__ZN13TimeStretcher23setupCrossfadeFromCacheEP11SampleCacheii");
extern "C" [[noreturn]] void clip_trap_13() { std::fputs("unexpected clip service: __ZN13TimeStretcher23setupCrossfadeFromCacheEP11SampleCacheii\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_14() __asm__("__ZN13TimeStretcher24rememberPercCacheClusterEP7Cluster");
extern "C" [[noreturn]] void clip_trap_14() { std::fputs("unexpected clip service: __ZN13TimeStretcher24rememberPercCacheClusterEP7Cluster\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_15() __asm__("__ZN13TimeStretcher30updateClustersForPercLookaheadEP6Sampleji");
extern "C" [[noreturn]] void clip_trap_15() { std::fputs("unexpected clip service: __ZN13TimeStretcher30updateClustersForPercLookaheadEP6Sampleji\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_16() __asm__("__ZN13TimeStretcher34unassignAllReasonsForPercLookaheadEv");
extern "C" [[noreturn]] void clip_trap_16() { std::fputs("unexpected clip service: __ZN13TimeStretcher34unassignAllReasonsForPercLookaheadEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_17() __asm__("__ZN13TimeStretcher4initEP6SampleP11VoiceSampleP19SamplePlaybackGuidexiiiiii8LoopType");
extern "C" [[noreturn]] void clip_trap_17() { std::fputs("unexpected clip service: __ZN13TimeStretcher4initEP6SampleP11VoiceSampleP19SamplePlaybackGuidexiiiiii8LoopType\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_18() __asm__("__ZN13TimeStretcher6hopEndEP19SamplePlaybackGuideP11VoiceSampleP6Sampleiiiyi8LoopTypei");
extern "C" [[noreturn]] void clip_trap_18() { std::fputs("unexpected clip service: __ZN13TimeStretcher6hopEndEP19SamplePlaybackGuideP11VoiceSampleP6Sampleiiiyi8LoopTypei\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_19() __asm__("__ZN13TimeStretcher6reInitExP19SamplePlaybackGuideP11VoiceSampleP6Sampleiiiyi8LoopTypei");
extern "C" [[noreturn]] void clip_trap_19() { std::fputs("unexpected clip service: __ZN13TimeStretcher6reInitExP19SamplePlaybackGuideP11VoiceSampleP6Sampleiiiyi8LoopTypei\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_20() __asm__("__ZN15AudioFileVector20searchForExactObjectEP9AudioFile");
extern "C" [[noreturn]] void clip_trap_20() { std::fputs("unexpected clip service: __ZN15AudioFileVector20searchForExactObjectEP9AudioFile\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_21() __asm__("__ZN15ResizeableArray5emptyEv");
extern "C" [[noreturn]] void clip_trap_21() { std::fputs("unexpected clip service: __ZN15ResizeableArray5emptyEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_22() __asm__("__ZN16AudioFileManager23removeReasonFromClusterER7ClusterPKcb");
extern "C" [[noreturn]] void clip_trap_22() { std::fputs("unexpected clip service: __ZN16AudioFileManager23removeReasonFromClusterER7ClusterPKcb\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_23() __asm__("__ZN16NamedThingVector13removeElementEi");
extern "C" [[noreturn]] void clip_trap_23() { std::fputs("unexpected clip service: __ZN16NamedThingVector13removeElementEi\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_24() __asm__("__ZN19SamplePercCacheZoneC1Ei");
extern "C" [[noreturn]] void clip_trap_24() { std::fputs("unexpected clip service: __ZN19SamplePercCacheZoneC1Ei\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_25() __asm__("__ZN24VoiceSamplePlaybackGuide25shouldObeyLoopEndPointNowEv");
extern "C" [[noreturn]] void clip_trap_25() { std::fputs("unexpected clip service: __ZN24VoiceSamplePlaybackGuide25shouldObeyLoopEndPointNowEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_26() __asm__("__ZN6deluge3dsp12Interpolator11interpolateEmij");
extern "C" [[noreturn]] void clip_trap_26() { std::fputs("unexpected clip service: __ZN6deluge3dsp12Interpolator11interpolateEmij\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_27() __asm__("__ZN6deluge3dsp12Interpolator17interpolateLinearEmj");
extern "C" [[noreturn]] void clip_trap_27() { std::fputs("unexpected clip service: __ZN6deluge3dsp12Interpolator17interpolateLinearEmj\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_28() __asm__("__ZN7Cluster22convertDataIfNecessaryEv");
extern "C" [[noreturn]] void clip_trap_28() { std::fputs("unexpected clip service: __ZN7Cluster22convertDataIfNecessaryEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_29() __asm__("__ZN7Cluster6createENS_4TypeEbPv");
extern "C" [[noreturn]] void clip_trap_29() { std::fputs("unexpected clip service: __ZN7Cluster6createENS_4TypeEbPv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_30() __asm__("__ZN7Cluster7destroyEv");
extern "C" [[noreturn]] void clip_trap_30() { std::fputs("unexpected clip service: __ZN7Cluster7destroyEv\n", stderr); std::abort(); }
extern "C" [[noreturn]] void clip_trap_31() __asm__("__ZN7Cluster9addReasonEv");
extern "C" [[noreturn]] void clip_trap_31() { std::fputs("unexpected clip service: __ZN7Cluster9addReasonEv\n", stderr); std::abort(); }
