#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
  printf 'Usage: sh tests/fx_routing/reference/clip_playback/run.sh OUTPUT_DIRECTORY\n' >&2
  exit 2
fi
out=$1
ref=${FX_REFERENCE_DIR:-tests/fx_routing/reference}
routing=${FX_ROUTING_SOURCE_DIR:-src/deluge}
audio=${FX_AUDIO_SOURCE_DIR:-src/deluge}
processors=${FX_PROCESSOR_SOURCE_DIR:-src/deluge}
grain_flags=
grain_source=
owner_flags=
if [ "${FX_AUDIO_OWNER_REFERENCE:-0}" = 1 ]; then
  owner_flags=-DFX_AUDIO_OWNER_PROBE
fi
if [ "${FX_REFERENCE_GRAIN:-0}" = 1 ]; then
  grain_flags=-DFX_REAL_GRAIN
  grain_source="$processors/dsp/granular/GranularProcessor.cpp"
fi
mkdir -p "$out/mocks/memory" "$out/mocks/processing/engines" "$out/mocks/util/container"
# Keep target DSP unchanged. Convert target 32-bit address casts explicitly in host-only copies.
sed -E -e 's/\(uint32_t\)\&clusters\[0\]->data/static_cast<uint32_t>(reinterpret_cast<uintptr_t>(\&clusters[0]->data))/g' \
  -e 's/\(uint32_t\)clusters\[0\]->data/static_cast<uint32_t>(reinterpret_cast<uintptr_t>(clusters[0]->data))/g' \
  -e 's/\(uint32_t\)(currentPlayPos|reassessmentLocation)/static_cast<uint32_t>(reinterpret_cast<uintptr_t>(\1))/g' \
  -e 's/\(int32_t\)(thisPlayPos|newPlayPos|clusterStartLocation)/static_cast<int32_t>(reinterpret_cast<uintptr_t>(\1))/g' \
  src/deluge/model/sample/sample_low_level_reader.cpp > "$out/reader-host.cpp"
sed 's/(uint32_t)fftInput/(uintptr_t)fftInput/g' src/deluge/model/sample/sample.cpp > "$out/sample-host.cpp"
# The Sound adapter will supply a separate ordinary-reverb amount. Exercise that
# context setting with the real AudioOutput path without changing production code.
sed '/routingScratch(), reverbBuffer};/a\
    if (std::getenv("FX_TEST_NORMAL_REVERB_ZERO")) { static const int32_t zero = 0; routing.normalReverbAmount = &zero; }\
    if (std::getenv("FX_TEST_SOUND_DOMAIN")) routing.domain = deluge::fx_routing::RoutingState::Domain::Sound;
' "$audio/processing/audio_output.cpp" > "$out/audio-output-host.cpp"
sed 's/extern uint32_t i2sRXBufferPos;/extern uintptr_t i2sRXBufferPos;/' \
  src/deluge/processing/engines/audio_engine.h > "$out/mocks/processing/engines/audio_engine.h"
sed 's/static_assert(N == std::size(init),/static_assert(N == N,/' \
  src/deluge/util/container/enum_to_string_map.hpp > "$out/mocks/util/container/enum_to_string_map.hpp"
sed -e '1a\
extern void fxOwnerBeforeAllocation();
' -e 's/++fx_test_allocations;/++fx_test_allocations; fxOwnerBeforeAllocation();/' \
  -e 's/void checkStack(const char\*) {}/template <typename T, typename Q> void putStealableInQueue(T*, Q) { std::abort(); } void checkStack(const char*) {}/' \
  "$ref/real_fx/mocks/memory/general_memory_allocator.h" > "$out/mocks/memory/general_memory_allocator.h"
sed -E -e 's/\(uint32_t\)modControllable([^[:alnum:]_])/static_cast<uint32_t>(reinterpret_cast<uintptr_t>(modControllable))\1/g' \
  -e 's/\(uint32_t\)thisInstance->clip([^[:alnum:]_])/static_cast<uint32_t>(reinterpret_cast<uintptr_t>(thisInstance->clip))\1/g' \
  -e 's/\(uint32_t\)clip([^[:alnum:]_])/static_cast<uint32_t>(reinterpret_cast<uintptr_t>(clip))\1/g' \
  src/deluge/model/song/song.cpp > "$out/song-host.cpp"
sed 's/(uint32_t)dotAddress - (uint32_t)fileName/static_cast<int32_t>(dotAddress - fileName)/' \
  src/deluge/util/functions.cpp > "$out/functions-host.cpp"
clang++ -std=c++23 -include compare -DROUTING_PROBE -DRECORD_PROBE -DDELUGE_TEST_FORCE_GENERAL_FX_DEFAULT $grain_flags $owner_flags \
  -O1 -ffunction-sections -fdata-sections -I "$out/mocks" -I "$ref/real_fx/mocks" -I "$ref/monitor" -I "$routing" -I "$audio" -I "$audio/.." -I build/src/deluge -I build/src/deluge/version \
  -I src -I src/deluge -I src/deluge/model/mod_controllable -I src/OSLikeStuff -I src/NE10/inc -I build/_deps/etl-src/include \
  -I build/_deps/argon-src/include \
  "$ref/clip_playback/render.cpp" "$ref/clip_playback/services.cpp" "$ref/clip_playback/clip_traps.cpp" \
  "$ref/clip_playback/core_services.cpp" "$ref/monitor/public_host.cpp" "$ref/monitor/arrays.cpp" \
  "$ref/monitor/traps.cpp" "$ref/monitor/extra_traps.cpp" "$ref/monitor/public_extra_traps.cpp" \
  "$ref/monitor/recorder_capture.cpp" "$ref/real_fx/runtime.cpp" "$ref/real_fx/services.cpp" \
  src/deluge/model/voice/voice_sample.cpp "$out/reader-host.cpp" "$out/sample-host.cpp" src/deluge/storage/audio/audio_file.cpp \
  "$out/functions-host.cpp" "$out/song-host.cpp" "$out/audio-output-host.cpp" src/deluge/model/output.cpp \
  src/deluge/model/clip/audio_clip.cpp src/deluge/model/clip/clip.cpp src/deluge/model/settings/runtime_feature_settings.cpp \
  src/deluge/model/sample/sample_cluster_array.cpp src/deluge/util/container/list/bidirectional_linked_list.cpp \
  src/deluge/storage/audio/audio_file_holder.cpp src/deluge/model/sample/sample_holder.cpp \
  src/deluge/model/sample/sample_holder_for_clip.cpp src/deluge/model/sample/sample_controls.cpp \
  src/deluge/model/sample/sample_playback_guide.cpp "$processors/model/global_effectable/global_effectable_for_clip.cpp" \
  src/deluge/model/global_effectable/global_effectable.cpp src/deluge/model/global_effectable/global_effectable_for_song.cpp \
  "$processors/model/mod_controllable/mod_controllable_audio.cpp" src/deluge/model/mod_controllable/mod_controllable.cpp \
  src/deluge/model/mod_controllable/ModFXProcessor.cpp "$processors/model/fx/stutterer.cpp" $grain_source \
  "$routing/model/fx_routing/compile.cpp" src/deluge/dsp/delay/delay.cpp src/deluge/dsp/delay/delay_buffer.cpp \
  src/deluge/dsp/filter/filter.cpp src/deluge/dsp/filter/filter_set.cpp src/deluge/dsp/filter/lpladder.cpp \
  src/deluge/dsp/filter/hpladder.cpp src/deluge/dsp/filter/svf.cpp src/deluge/dsp/compressor/rms_feedback.cpp \
  src/deluge/modulation/envelope.cpp src/deluge/model/scale/musical_key.cpp src/deluge/model/scale/note_set.cpp \
  src/deluge/model/scale/preset_scales.cpp src/deluge/model/timeline_counter.cpp \
  src/deluge/model/clip/clip_instance_vector.cpp src/deluge/io/midi/learned_midi.cpp \
  src/deluge/util/container/array/resizeable_pointer_array.cpp \
  src/deluge/util/container/array/ordered_resizeable_array_with_multi_word_key.cpp \
  src/deluge/modulation/params/param_manager.cpp src/deluge/modulation/params/param_set.cpp \
  src/deluge/modulation/params/param_collection.cpp src/deluge/modulation/params/param_node_vector.cpp \
  src/deluge/modulation/automation/auto_param.cpp src/deluge/modulation/sidechain/sidechain.cpp \
  src/deluge/util/container/array/ordered_resizeable_array.cpp src/deluge/util/lookuptables/lookuptables.cpp \
  "$ref/clip_playback/playback_traps.cpp" -Wl,-dead_strip -o "$out/clip-public-play"

# Both guards must fail before the render can count as evidence.
set +e
"$out/clip-public-play" unused trap > "$out/guard-function.log" 2>&1
function_status=$?
"$out/clip-public-play" unused guard > "$out/guard-memory.log" 2>&1
memory_status=$?
set -e
if [ "$function_status" -ne 134 ] || [ "$memory_status" -ne 138 ] \
    || ! grep -Fq 'unexpected service:' "$out/guard-function.log"; then
  printf 'Clip playback guards failed: function=%s memory=%s\n' "$function_status" "$memory_status" >&2
  exit 1
fi
"$out/clip-public-play" unused storage-on
"$out/clip-public-play" unused storage-off
if [ "${FX_AUDIO_OWNER_REFERENCE:-0}" = 1 ]; then
  "$out/clip-public-play" unused owner-overdub-on
  "$out/clip-public-play" unused owner-overdub-off
  "$out/clip-public-play" unused owner-copy-retire-source
  "$out/clip-public-play" unused owner-copy-retire-target
fi
unset FX_FLAG_OFF
"$out/clip-public-play" "$out/on.raw"
"$out/clip-public-play" "$out/on-overdub.raw" overdub
FX_FLAG_OFF=1 "$out/clip-public-play" "$out/off.raw"
FX_FLAG_OFF=1 "$out/clip-public-play" "$out/off-overdub.raw" overdub
for result in "$out/on.raw" "$out/on-overdub.raw" "$out/off.raw" "$out/off-overdub.raw"; do
  printf '%s  %s\n' 'ca0019e3d468196af571185e57088e88dab936eeff343f6ffef9bb94bf1e3411' "$result" | shasum -a 256 -c
done
for effect in saturation filter reduction combined; do
  FX_FLAG_OFF=1 FX_PREFX_REFERENCE="$effect" "$out/clip-public-play" "$out/prefx-$effect-off.raw"
  FX_PREFX_REFERENCE="$effect" "$out/clip-public-play" "$out/prefx-$effect-on.raw"
  cmp "$out/prefx-$effect-off.raw" "$out/prefx-$effect-on.raw"
  if cmp -s "$out/off.raw" "$out/prefx-$effect-off.raw"; then
    printf '%s pre-FX reference did not change the signal\n' "$effect" >&2
    exit 1
  fi
  case "$effect" in
    saturation) expected=5e0c6211060f011228727adf03e05634bc66907814808fa935666f4368e2a074 ;;
    filter) expected=d62d96cc831769bb3d54dad045f239dee6cf4605e572d52f461728c4e0adb4be ;;
    reduction) expected=ed0132e70231ba0a312c2124e3d85b1db056ce60f479a7e90f60a56fab7df754 ;;
    combined) expected=e0df485e37a020d488b4d6f5b5d97ea56c6fe516e6e028b039d840ff2f2f305f ;;
  esac
  printf '%s  %s\n' "$expected" "$out/prefx-$effect-off.raw" | shasum -a 256 -c
done
printf 'Non-neutral pre-FX fixed and default references match\n'
FX_FLAG_OFF=1 FX_PREFX_FULL=1 FX_PREFX_REFERENCE=combined "$out/clip-public-play" "$out/prefx-full-fixed.raw"
FX_FLAG_OFF=1 FX_PREFX_FULL=1 FX_PREFX_REFERENCE=reduction "$out/clip-public-play" "$out/sound-shaped-chorus-fixed.raw"
FX_TEST_SOUND_DOMAIN=1 FX_SOUND_GRAPH=1 FX_PREFX_FULL=1 FX_PREFX_REFERENCE=reduction \
  "$out/clip-public-play" "$out/sound-shaped-chorus-graph.raw"
UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_sound_tap.py" \
  "$out/sound-shaped-chorus-fixed.raw" "$out/sound-shaped-chorus-graph.raw"
FX_SOUND_GRAPH=1 FX_PREFX_FULL=1 FX_PREFX_REFERENCE=reduction \
  "$out/clip-public-play" "$out/sound-shaped-audio-domain.raw"
if cmp -s "$out/sound-shaped-chorus-fixed.raw" "$out/sound-shaped-audio-domain.raw"; then
  printf 'Sound-shaped Audio route unexpectedly used the Sound gain shortcut\n' >&2
  exit 1
fi
FX_FULL_DEFAULT=1 FX_FULL_DEFAULT_MOVE=1 FX_PREFX_FULL=1 FX_PREFX_REFERENCE=combined \
  "$out/clip-public-play" "$out/prefx-full-default-move.raw"
cmp "$out/prefx-full-fixed.raw" "$out/prefx-full-default-move.raw"
FX_FULL_DEFAULT=1 FX_NO_RECORDER=1 FX_PREFX_FULL=1 FX_PREFX_REFERENCE=combined \
  "$out/clip-public-play" "$out/prefx-full-no-recorder.raw"
UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_sound_tap.py" \
  "$out/prefx-full-fixed.raw" "$out/prefx-full-no-recorder.raw"
FX_PREFX_FULL=1 FX_PREFX_REFERENCE=combined FX_PREFX_GRAPH=serial-full "$out/clip-public-play" "$out/prefx-full-serial.raw"
FX_PREFX_FULL=1 FX_PREFX_REFERENCE=combined FX_PREFX_GRAPH=serial-full-mono "$out/clip-public-play" "$out/prefx-full-serial-mono.raw"
FX_PREFX_FULL=1 FX_PREFX_REFERENCE=combined FX_PREFX_GRAPH=serial-full-bus "$out/clip-public-play" "$out/prefx-full-bus.raw"
FX_PREFX_FULL=1 FX_PREFX_REFERENCE=combined FX_PREFX_GRAPH=serial-full-bus-mono "$out/clip-public-play" "$out/prefx-full-bus-mono.raw"
FX_PREFX_FULL=1 FX_PREFX_REFERENCE=combined FX_PREFX_GRAPH=serial-full-bus-muted "$out/clip-public-play" "$out/prefx-full-bus-muted.raw"
FX_TEST_NORMAL_REVERB_ZERO=1 FX_PREFX_FULL=1 FX_PREFX_REFERENCE=combined \
  "$out/clip-public-play" "$out/prefx-full-implicit-override.raw"
FX_TEST_NORMAL_REVERB_ZERO=1 FX_PREFX_FULL=1 FX_PREFX_REFERENCE=combined FX_PREFX_GRAPH=serial-full-bus \
  "$out/clip-public-play" "$out/prefx-full-explicit-override.raw"
cmp "$out/prefx-full-fixed.raw" "$out/prefx-full-serial.raw"
cmp "$out/prefx-full-fixed.raw" "$out/prefx-full-serial-mono.raw"
cmp "$out/prefx-full-fixed.raw" "$out/prefx-full-bus.raw"
cmp "$out/prefx-full-fixed.raw" "$out/prefx-full-bus-mono.raw"
UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_prefx_bus_mute.py" \
  "$out/prefx-full-bus.raw" "$out/prefx-full-bus-muted.raw"
UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_prefx_bus_mute.py" \
  "$out/prefx-full-fixed.raw" "$out/prefx-full-implicit-override.raw"
UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_prefx_bus_mute.py" \
  "$out/prefx-full-bus.raw" "$out/prefx-full-explicit-override.raw"
if [ "${FX_REFERENCE_GRAIN:-0}" = 1 ]; then
  FX_GRAIN_REFERENCE=1 FX_FLAG_OFF=1 FX_PREFX_FULL=grain FX_PREFX_REFERENCE=reduction \
    "$out/clip-public-play" "$out/sound-shaped-grain-fixed.raw" 2> "$out/sound-shaped-grain-fixed.log"
  FX_TEST_SOUND_DOMAIN=1 FX_SOUND_GRAPH=1 FX_GRAIN_REFERENCE=1 FX_PREFX_FULL=grain FX_PREFX_REFERENCE=reduction \
    "$out/clip-public-play" "$out/sound-shaped-grain-graph.raw" 2> "$out/sound-shaped-grain-graph.log"
  UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_sound_tap.py" \
    "$out/sound-shaped-grain-fixed.raw" "$out/sound-shaped-grain-graph.raw"
  grep -Fq 'Grain backdoor: 0 nonzero samples' "$out/sound-shaped-grain-graph.log"
  FX_GRAIN_REFERENCE=1 FX_PREFX_FULL=grain FX_PREFX_REFERENCE=combined FX_PREFX_GRAPH=serial-full-bus-muted \
    "$out/clip-public-play" "$out/prefx-full-grain-bus-muted.raw" 2> "$out/prefx-full-grain-bus-muted.log"
  grep -Fq 'Grain backdoor: 0 nonzero samples; output=1 reverb=0 capture=1' "$out/prefx-full-grain-bus-muted.log"
  FX_GRAIN_REFERENCE=1 FX_FLAG_OFF=1 FX_PREFX_FULL=grain FX_PREFX_REFERENCE=combined \
    "$out/clip-public-play" "$out/prefx-full-grain-fixed.raw" 2> "$out/prefx-full-grain-fixed.log"
  FX_GRAIN_REFERENCE=1 FX_FULL_DEFAULT=1 FX_PREFX_FULL=grain FX_PREFX_REFERENCE=combined \
    "$out/clip-public-play" "$out/prefx-full-grain-default-layout.raw" 2> "$out/prefx-full-grain-default-layout.log"
  cmp "$out/prefx-full-grain-fixed.raw" "$out/prefx-full-grain-default-layout.raw"
  FX_GRAIN_REFERENCE=1 FX_FULL_DEFAULT=1 FX_FULL_DEFAULT_MOVE=1 FX_PREFX_FULL=grain FX_PREFX_REFERENCE=combined \
    "$out/clip-public-play" "$out/prefx-full-grain-moved-layout.raw" 2> "$out/prefx-full-grain-moved-layout.log"
  cmp "$out/prefx-full-grain-default-layout.raw" "$out/prefx-full-grain-moved-layout.raw"
  for mode in serial-full-bus-grain serial-full-bus-grain-muted serial-full-bus-grain-transition serial-full-bus-mono-grain; do
    FX_GRAIN_REFERENCE=1 FX_PREFX_FULL=grain FX_PREFX_REFERENCE=combined FX_PREFX_GRAPH="$mode" \
      "$out/clip-public-play" "$out/prefx-full-grain-$mode.raw" 2> "$out/prefx-full-grain-$mode.log"
    grep -Fq 'Grain backdoor: 0 nonzero samples' "$out/prefx-full-grain-$mode.log"
  done
  UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_prefx_serial.py" \
    "$out/prefx-full-grain-fixed.raw" "$out/prefx-full-grain-serial-full-bus-grain.raw"
  cmp "$out/prefx-full-grain-fixed.raw" "$out/prefx-full-grain-serial-full-bus-grain.raw"
  cmp "$out/prefx-full-grain-fixed.raw" "$out/prefx-full-grain-serial-full-bus-mono-grain.raw"
  UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_grain_cable.py" \
    "$out/prefx-full-grain-serial-full-bus-grain.raw" "$out/prefx-full-grain-serial-full-bus-grain-muted.raw"
  for mode in serial-full-bus-grain serial-full-bus-grain-muted; do
    FX_TEST_NORMAL_REVERB_ZERO=1 FX_GRAIN_REFERENCE=1 FX_PREFX_FULL=grain FX_PREFX_REFERENCE=combined FX_PREFX_GRAPH="$mode" \
      "$out/clip-public-play" "$out/prefx-full-grain-zero-normal-$mode.raw" 2> "$out/prefx-full-grain-zero-normal-$mode.log"
  done
  UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_grain_cable.py" \
    "$out/prefx-full-grain-zero-normal-serial-full-bus-grain.raw" \
    "$out/prefx-full-grain-zero-normal-serial-full-bus-grain-muted.raw"
  UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_grain_bus.py" \
    "$out/prefx-full-grain-serial-full-bus-grain-muted.raw" "$out/prefx-full-grain-serial-full-bus-grain.raw" \
    "$out/prefx-full-grain-serial-full-bus-grain-transition.raw"
fi
printf 'Full pre-FX, Chorus and Stutter serial route matches fixed playback\n'
FX_PREFX_GRAPH=dry "$out/clip-public-play" "$out/prefx-graph-neutral.raw"
for effect in saturation filter reduction combined; do
  for mode in dry wet parallel; do
    FX_PREFX_REFERENCE="$effect" FX_PREFX_GRAPH="$mode" "$out/clip-public-play" "$out/prefx-graph-$effect-$mode.raw"
  done
  FX_PREFX_REFERENCE="$effect" FX_PREFX_GRAPH=serial "$out/clip-public-play" "$out/prefx-graph-$effect-serial.raw"
  FX_PREFX_REFERENCE="$effect" FX_PREFX_GRAPH=serial-mono "$out/clip-public-play" "$out/prefx-graph-$effect-serial-mono.raw"
  FX_PREFX_REFERENCE="$effect" FX_PREFX_GRAPH=serial-bus "$out/clip-public-play" "$out/prefx-graph-$effect-serial-bus.raw"
  FX_PREFX_REFERENCE="$effect" FX_PREFX_GRAPH=serial-bus-muted "$out/clip-public-play" "$out/prefx-graph-$effect-serial-bus-muted.raw"
  cmp "$out/prefx-graph-neutral.raw" "$out/prefx-graph-$effect-dry.raw"
  if cmp -s "$out/prefx-graph-$effect-wet.raw" "$out/prefx-graph-$effect-dry.raw"; then
    printf 'Real %s graph did not change the signal\n' "$effect" >&2
    exit 1
  fi
  UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_parallel.py" \
    "$out/prefx-graph-$effect-dry.raw" "$out/prefx-graph-$effect-wet.raw" "$out/prefx-graph-$effect-parallel.raw"
  UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_prefx_serial.py" \
    "$out/prefx-$effect-off.raw" "$out/prefx-graph-$effect-serial.raw"
  cmp "$out/prefx-$effect-off.raw" "$out/prefx-graph-$effect-serial.raw"
  cmp "$out/prefx-$effect-off.raw" "$out/prefx-graph-$effect-serial-mono.raw"
  UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_prefx_serial.py" \
    "$out/prefx-$effect-off.raw" "$out/prefx-graph-$effect-serial-bus.raw"
  cmp "$out/prefx-$effect-off.raw" "$out/prefx-graph-$effect-serial-bus.raw"
  UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_prefx_bus_mute.py" \
    "$out/prefx-graph-$effect-serial-bus.raw" "$out/prefx-graph-$effect-serial-bus-muted.raw"
done
FX_PREFX_REFERENCE=combined FX_PREFX_GRAPH=transition "$out/clip-public-play" "$out/prefx-graph-transition.raw"
FX_PREFX_REFERENCE=combined FX_PREFX_GRAPH=serial-bus-transition "$out/clip-public-play" "$out/prefx-bus-transition.raw"
UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_prefx_bus_transition.py" \
  "$out/prefx-graph-combined-serial-bus.raw" "$out/prefx-bus-transition.raw"
UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_prefx_transition.py" \
  "$out/prefx-graph-combined-wet.raw" "$out/prefx-graph-transition.raw"
FX_FLAG_OFF=1 FX_STUTTER_REFERENCE=legacy "$out/clip-public-play" "$out/stutter-legacy.raw"
FX_STUTTER_REFERENCE=graph "$out/clip-public-play" "$out/stutter-graph.raw"
FX_STUTTER_REFERENCE=bypass "$out/clip-public-play" "$out/stutter-bypass.raw"
FX_STUTTER_REFERENCE=transition "$out/clip-public-play" "$out/stutter-transition.raw"
FX_STUTTER_REFERENCE=graph-gain "$out/clip-public-play" "$out/stutter-graph-gain.raw"
FX_STUTTER_REFERENCE=transition-gain "$out/clip-public-play" "$out/stutter-transition-gain.raw"
printf '%s  %s\n' '71f8d66b79361db7fabc0987802074787899d9e10ee616ca253f6002d59db542' "$out/stutter-legacy.raw" | shasum -a 256 -c
cmp "$out/stutter-legacy.raw" "$out/stutter-graph.raw"
test "$(head -c 98304 "$out/off.raw" | shasum -a 256)" = \
     "$(head -c 98304 "$out/stutter-bypass.raw" | shasum -a 256)"
if cmp -s "$out/stutter-legacy.raw" "$out/stutter-bypass.raw"; then
  printf 'Stutter reference did not change the rendered signal\n' >&2
  exit 1
fi
audio_bytes=$((131072 * 12))
fade_bytes=$((4 * 64 * 12))
test "$(tail -c +$((fade_bytes + 1)) "$out/stutter-legacy.raw" | head -c $((audio_bytes - fade_bytes)) | shasum -a 256)" = \
     "$(tail -c +$((fade_bytes + 1)) "$out/stutter-transition.raw" | head -c $((audio_bytes - fade_bytes)) | shasum -a 256)"
test "$(tail -c +$((fade_bytes + 1)) "$out/stutter-graph-gain.raw" | head -c $((audio_bytes - fade_bytes)) | shasum -a 256)" = \
     "$(tail -c +$((fade_bytes + 1)) "$out/stutter-transition-gain.raw" | head -c $((audio_bytes - fade_bytes)) | shasum -a 256)"
printf 'Real Stutter legacy and graph outputs match\n'
FX_FLAG_OFF=1 FX_MODFX_REFERENCE=legacy "$out/clip-public-play" "$out/modfx-legacy.raw"
FX_MODFX_REFERENCE=default "$out/clip-public-play" "$out/modfx-default.raw"
FX_MODFX_REFERENCE=dry "$out/clip-public-play" "$out/modfx-dry.raw"
FX_MODFX_REFERENCE=dry-off "$out/clip-public-play" "$out/modfx-dry-off.raw"
FX_MODFX_REFERENCE=wet "$out/clip-public-play" "$out/modfx-wet.raw"
FX_MODFX_REFERENCE=parallel "$out/clip-public-play" "$out/modfx-parallel.raw"
FX_MODFX_REFERENCE=series "$out/clip-public-play" "$out/modfx-series.raw"
FX_MODFX_REFERENCE=transition "$out/clip-public-play" "$out/modfx-transition.raw"
cmp "$out/modfx-legacy.raw" "$out/modfx-default.raw"
cmp "$out/modfx-legacy.raw" "$out/modfx-series.raw"
cmp "$out/modfx-dry.raw" "$out/modfx-dry-off.raw"
if cmp -s "$out/modfx-wet.raw" "$out/modfx-dry.raw"; then
  printf 'Mod FX reference did not change the signal\n' >&2
  exit 1
fi
UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_parallel.py" \
  "$out/modfx-dry.raw" "$out/modfx-wet.raw" "$out/modfx-parallel.raw"
test "$(tail -c +3073 "$out/modfx-series.raw" | head -c 95232 | shasum -a 256)" = \
     "$(tail -c +3073 "$out/modfx-transition.raw" | head -c 95232 | shasum -a 256)"
printf 'Real Mod FX default and dry-bypass references pass\n'
for type in flanger phaser stereo warble dimension; do
  FX_MODFX_TYPE="$type" FX_FLAG_OFF=1 FX_MODFX_REFERENCE=legacy "$out/clip-public-play" "$out/$type-legacy.raw"
  for mode in default series dry dry-off wet parallel; do
    FX_MODFX_TYPE="$type" FX_MODFX_REFERENCE="$mode" "$out/clip-public-play" "$out/$type-$mode.raw"
  done
  cmp "$out/$type-legacy.raw" "$out/$type-default.raw"
  cmp "$out/$type-legacy.raw" "$out/$type-series.raw"
  cmp "$out/$type-dry.raw" "$out/$type-dry-off.raw"
  if cmp -s "$out/$type-wet.raw" "$out/$type-dry.raw"; then
    printf '%s reference did not change the signal\n' "$type" >&2
    exit 1
  fi
  UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_parallel.py" \
    "$out/$type-dry.raw" "$out/$type-wet.raw" "$out/$type-parallel.raw"
done
printf 'All non-Grain Mod FX reference checks pass\n'
for mode in active muted implicit transition editor; do
  FX_REVERB_REFERENCE="$mode" "$out/clip-public-play" "$out/reverb-$mode.raw"
done
cmp "$out/reverb-active.raw" "$out/reverb-implicit.raw"
cmp "$out/reverb-active.raw" "$out/reverb-editor.raw"
UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_reverb.py" \
  "$out/reverb-active.raw" "$out/reverb-muted.raw" "$out/reverb-transition.raw"
if [ "${FX_REFERENCE_GRAIN:-0}" = 1 ]; then
  FX_MODFX_TYPE=grain FX_GRAIN_REFERENCE=1 FX_FLAG_OFF=1 FX_MODFX_REFERENCE=legacy \
    "$out/clip-public-play" "$out/grain-legacy.raw" 2> "$out/grain-legacy.log"
  for mode in default series dry dry-off wet muted grain-bus grain-bus-muted grain-bus-transition; do
    FX_MODFX_TYPE=grain FX_GRAIN_REFERENCE=1 FX_MODFX_REFERENCE="$mode" \
      "$out/clip-public-play" "$out/grain-$mode.raw" 2> "$out/grain-$mode.log"
  done
  cmp "$out/grain-legacy.raw" "$out/grain-default.raw"
  cmp "$out/grain-legacy.raw" "$out/grain-series.raw"
  cmp "$out/grain-dry.raw" "$out/grain-dry-off.raw"
  cmp "$out/grain-wet.raw" "$out/grain-grain-bus-muted.raw"
  grep -Eq 'Grain backdoor: [1-9][0-9]* nonzero samples' "$out/grain-legacy.log"
  grep -Fq 'Grain backdoor: 0 nonzero samples; output=0 reverb=0 capture=0' "$out/grain-muted.log"
  grep -Fq 'Grain backdoor: 0 nonzero samples; output=1 reverb=1 capture=1' "$out/grain-grain-bus.log"
  UV_CACHE_DIR="$out/uv-cache" uv run --script "$ref/clip_playback/check_grain_bus.py" \
    "$out/grain-wet.raw" "$out/grain-grain-bus.raw" "$out/grain-grain-bus-transition.raw"
  printf 'Real Grain fixed and serial references match; custom reverb is graph-controlled\n'
fi
