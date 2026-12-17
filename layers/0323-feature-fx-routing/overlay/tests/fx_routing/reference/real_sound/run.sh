#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then printf 'Usage: sh real_sound/run.sh OUTPUT_DIRECTORY\n' >&2; exit 2; fi
out=$1
ref=${FX_REFERENCE_DIR:-tests/fx_routing/reference}
routing=${FX_ROUTING_SOURCE_DIR:-src/deluge}
sound=${FX_SOUND_SOURCE_DIR:-src/deluge}
sound_input=${FX_SOUND_INPUT:-$sound/processing/sound/sound.cpp}
mkdir -p "$out"
sed '/^namespace AudioEngine {/,/^} \/\/ namespace AudioEngine/d; /^uint32_t hexToInt(/,/^}/d' tests/spec/json_deserializer_test_support.cpp > "$out/storage-reader-host.cpp"
clang++ -std=c++23 -DIN_UNIT_TESTS -DgetNibble=mockGetNibble -I build/src/deluge -I build/src/deluge/version \
    -I tests/32bit_unit_tests/mocks -I src -I src/deluge -I build/_deps/etl-src/include \
    -c "$out/storage-reader-host.cpp" -o "$out/storage-reader-host.o"
# Only the unrelated 32-bit address cast is widened in the host copy. The
# actual Sound::render body is compiled from the current production source.
sed 's/(uint32_t)(ModControllableAudio\*)this/static_cast<uint32_t>(reinterpret_cast<uintptr_t>(static_cast<ModControllableAudio*>(this)))/' \
    "$sound_input" > "$out/sound-host.cpp"
clang++ -std=c++23 -DSHARED_STAGE_PROBE -include compare -DARM_NEON_SHIM_H -include arm_neon.h \
    -O1 -ffunction-sections -fdata-sections -I "$ref/real_sound/mocks" -I "$ref/real_fx/mocks" \
    -I "$routing" -I "$sound" -I "$sound/.." -I src -I src/deluge -I src/deluge/dsp/oscillators -I src/deluge/model/mod_controllable -I src/OSLikeStuff -I src/NE10/inc \
    -I build/src/deluge -I build/src/deluge/version -I build/_deps/etl-src/include -I build/_deps/argon-src/include \
    -c "$out/sound-host.cpp" -o "$out/sound-host.o"
sed 's/(uint32_t)dotAddress - (uint32_t)fileName/static_cast<int32_t>(dotAddress - fileName)/' \
    src/deluge/util/functions.cpp > "$out/functions-host.cpp"
sed 's/(uint32_t)memory/reinterpret_cast<uintptr_t>(memory)/' \
    src/deluge/util/algorithm/quick_sorter.cpp > "$out/quick-sorter-host.cpp"
sed 's/^PLACE_INTERNAL_FRUNK int32_t spareRenderingBuffer/int32_t spareRenderingBuffer/' \
    src/deluge/model/voice/voice.cpp > "$out/voice-host.cpp"
sed 's/^PLACE_INTERNAL_FRUNK int32_t oscSyncRenderingBuffer/int32_t oscSyncRenderingBuffer/' \
    src/deluge/dsp/oscillators/oscillator.cpp > "$out/oscillator-host.cpp"
# Observe Delay inputs without changing its computation, only in the host copy.
sed '/^void Delay::setupWorkingState(Delay::State& workingState, uint32_t timePerInternalTickInverse, bool anySoundComingIn) {/a\
extern void fxObserveDelayRate(int32_t); fxObserveDelayRate(workingState.userDelayRate);' \
    src/deluge/dsp/delay/delay.cpp > "$out/delay-host.cpp"
clang++ -std=c++23 -DSHARED_STAGE_PROBE -include compare -DARM_NEON_SHIM_H -include arm_neon.h \
    -O1 -ffunction-sections -fdata-sections -I "$ref/real_sound/mocks" -I "$ref/real_fx/mocks" \
    -I "$routing" -I "$sound" -I "$sound/.." -I src -I src/deluge -I src/deluge/dsp/oscillators -I src/deluge/model/mod_controllable -I src/OSLikeStuff -I src/NE10/inc \
    -I build/src/deluge -I build/src/deluge/version -I build/_deps/etl-src/include -I build/_deps/argon-src/include \
    -c "$out/voice-host.cpp" -o "$out/voice-host.o"
# This service is provided by the real Sound object.
sed '/fail_service_3()/d; /fail_service_11()/d; /fail_service_12()/d; /fail_service_14()/d; /fail_service_15()/d; /fail_service_25()/d; /fail_service_29()/d' \
    "$ref/real_fx/host_traps.cpp" > "$out/host-traps.cpp"
sed '/track_fail_3()/d; /track_fail_14()/d' "$ref/shared_stage/host_traps.cpp" > "$out/shared-host-traps.cpp"
sed '/^int32_t spareRenderingBuffer\[/d' "$ref/real_fx/runtime.cpp" > "$out/runtime-host.cpp"
clang++ -std=c++23 -DSHARED_STAGE_PROBE -include compare -DARM_NEON_SHIM_H -include arm_neon.h \
    -O1 -ffunction-sections -fdata-sections -I "$ref/real_sound/mocks" -I "$ref/real_fx/mocks" \
    -I "$routing" -I "$sound" -I "$sound/.." -I src -I src/deluge -I src/deluge/dsp/oscillators -I src/deluge/model/mod_controllable -I src/OSLikeStuff -I src/NE10/inc \
    -I build/src/deluge -I build/src/deluge/version -I build/_deps/etl-src/include -I build/_deps/argon-src/include \
    "$ref/real_sound/probe.cpp" "$ref/real_sound/services.cpp" "$ref/real_sound/storage_services.cpp" "$out/storage-reader-host.o" "$out/sound-host.o" \
    "$out/runtime-host.cpp" "$ref/real_fx/services.cpp" "$out/host-traps.cpp" \
    "$ref/shared_stage/host.cpp" "$out/shared-host-traps.cpp" "$ref/shared_stage/recorder_capture.cpp" "$out/functions-host.cpp" \
    "$sound/model/mod_controllable/mod_controllable_audio.cpp" src/deluge/model/mod_controllable/mod_controllable.cpp \
    src/deluge/model/mod_controllable/ModFXProcessor.cpp "$sound/model/fx/stutterer.cpp" \
    "$routing/model/fx_routing/compile.cpp" "$out/delay-host.cpp" src/deluge/dsp/delay/delay_buffer.cpp \
    "$sound/dsp/compressor/rms_feedback.cpp" src/deluge/modulation/params/param_manager.cpp \
    src/deluge/modulation/params/param_set.cpp src/deluge/modulation/params/param_collection.cpp \
    src/deluge/modulation/params/param_node_vector.cpp src/deluge/modulation/automation/auto_param.cpp \
    src/deluge/modulation/sidechain/sidechain.cpp src/deluge/util/container/array/ordered_resizeable_array.cpp \
    src/deluge/processing/source.cpp src/deluge/util/phase_increment_fine_tuner.cpp \
    src/deluge/modulation/patch/patch_cable_set.cpp src/deluge/modulation/patch/patcher.cpp \
    src/deluge/modulation/patch/patch_cable.cpp src/deluge/storage/multi_range/multi_range_array.cpp \
    src/deluge/model/sample/sample_controls.cpp src/deluge/model/sample/sample_holder_for_voice.cpp \
    src/deluge/model/sample/sample_playback_guide.cpp src/deluge/model/voice/voice_sample_playback_guide.cpp \
    "$out/voice-host.o" src/deluge/model/voice/voice_unison_part_source.cpp \
    src/deluge/modulation/envelope.cpp \
    src/deluge/modulation/lfo.cpp "$out/oscillator-host.cpp" \
    src/deluge/dsp/oscillators/basic_waves.cpp src/deluge/dsp/oscillators/sine_osc.cpp \
    src/deluge/dsp/filter/filter.cpp src/deluge/dsp/filter/filter_set.cpp \
    src/deluge/dsp/filter/lpladder.cpp src/deluge/dsp/filter/hpladder.cpp src/deluge/dsp/filter/svf.cpp \
    src/deluge/storage/Serializer.cpp src/deluge/storage/Deserializer.cpp src/deluge/util/firmware_version.cpp src/deluge/util/semver.cpp src/deluge/util/d_stringbuf.cpp \
    "$sound/modulation/params/param.cpp" \
    "$out/quick-sorter-host.cpp" \
    src/deluge/util/lookuptables/lookuptables.cpp src/deluge/util/lookuptables/saw.cpp \
    src/deluge/util/lookuptables/square.cpp src/deluge/util/lookuptables/analog_square.cpp \
    src/deluge/util/lookuptables/mystery_synth_a_saw.cpp src/deluge/util/lookuptables/mystery_synth_b_saw.cpp \
    -Wl,-dead_strip -o "$out/probe"
"$out/probe"
