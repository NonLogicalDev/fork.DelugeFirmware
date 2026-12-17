#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
	printf 'Usage: sh tests/fx_routing/reference/monitor/run.sh OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
out=$1
reference=${FX_REFERENCE_DIR:-tests/fx_routing/reference}
routing_src=${FX_ROUTING_SOURCE_DIR:-src/deluge}
mkdir -p "$out/mocks/processing/engines" "$out/mocks/util/container"

# Adapt host-only pointer widths and a redundant array-size assertion. Firmware source stays unchanged.
sed 's/extern uint32_t i2sRXBufferPos;/extern uintptr_t i2sRXBufferPos;/' \
	src/deluge/processing/engines/audio_engine.h > "$out/mocks/processing/engines/audio_engine.h"
sed 's/static_assert(N == std::size(init),/static_assert(N == N,/' \
	src/deluge/util/container/enum_to_string_map.hpp > "$out/mocks/util/container/enum_to_string_map.hpp"
sed -E -e 's/\(uint32_t\)modControllable([^[:alnum:]_])/static_cast<uint32_t>(reinterpret_cast<uintptr_t>(modControllable))\1/g' \
	-e 's/\(uint32_t\)thisInstance->clip([^[:alnum:]_])/static_cast<uint32_t>(reinterpret_cast<uintptr_t>(thisInstance->clip))\1/g' \
	-e 's/\(uint32_t\)clip([^[:alnum:]_])/static_cast<uint32_t>(reinterpret_cast<uintptr_t>(clip))\1/g' \
	src/deluge/model/song/song.cpp > "$out/song-host.cpp"
sed 's/(uint32_t)dotAddress - (uint32_t)fileName/static_cast<int32_t>(dotAddress - fileName)/' \
	src/deluge/util/functions.cpp > "$out/functions-host.cpp"

compile_probe() {
	probe=$1
	shift
	c++ -std=c++23 -O1 -ffunction-sections -fdata-sections -I "$reference/monitor" -I "$out/mocks" \
	-I "$reference/real_fx/mocks" -I "$routing_src" -I build/src/deluge -I build/src/deluge/version \
	-I src -I src/deluge -I src/OSLikeStuff -I build/_deps/etl-src/include -I build/_deps/argon-src/include \
	"$reference/monitor/$probe.cpp" "$@" "$reference/monitor/services.cpp" "$reference/monitor/arrays.cpp" \
	"$reference/monitor/host.cpp" "$reference/monitor/traps.cpp" "$reference/monitor/extra_traps.cpp" \
	"$reference/monitor/monitor_traps.cpp" "$reference/real_fx/runtime.cpp" "$reference/real_fx/services.cpp" \
	"$out/functions-host.cpp" "$out/song-host.cpp" src/deluge/processing/audio_output.cpp src/deluge/model/output.cpp \
	src/deluge/model/global_effectable/global_effectable_for_clip.cpp src/deluge/model/global_effectable/global_effectable.cpp \
	src/deluge/model/global_effectable/global_effectable_for_song.cpp src/deluge/model/mod_controllable/mod_controllable_audio.cpp \
	src/deluge/model/mod_controllable/mod_controllable.cpp src/deluge/model/mod_controllable/ModFXProcessor.cpp \
	src/deluge/model/fx/stutterer.cpp "$routing_src/model/fx_routing/compile.cpp" src/deluge/dsp/delay/delay.cpp \
	src/deluge/dsp/delay/delay_buffer.cpp src/deluge/dsp/filter/filter.cpp src/deluge/dsp/filter/filter_set.cpp \
	src/deluge/dsp/filter/lpladder.cpp src/deluge/dsp/filter/hpladder.cpp src/deluge/dsp/filter/svf.cpp \
	src/deluge/dsp/compressor/rms_feedback.cpp src/deluge/modulation/envelope.cpp src/deluge/model/scale/musical_key.cpp \
	src/deluge/model/scale/note_set.cpp src/deluge/model/scale/preset_scales.cpp src/deluge/model/timeline_counter.cpp \
	src/deluge/model/clip/clip_instance_vector.cpp src/deluge/io/midi/learned_midi.cpp \
	src/deluge/util/container/array/resizeable_pointer_array.cpp \
	src/deluge/util/container/array/ordered_resizeable_array_with_multi_word_key.cpp \
	src/deluge/modulation/params/param_manager.cpp src/deluge/modulation/params/param_set.cpp \
	src/deluge/modulation/params/param_collection.cpp src/deluge/modulation/params/param_node_vector.cpp \
	src/deluge/modulation/automation/auto_param.cpp src/deluge/modulation/sidechain/sidechain.cpp \
	src/deluge/util/container/array/ordered_resizeable_array.cpp src/deluge/util/lookuptables/lookuptables.cpp \
	-Wl,-dead_strip -o "$out/$probe"
}
compile_probe render

set +e
"$out/render" unused trap > "$out/guard-trap.log" 2>&1
trap_status=$?
"$out/render" unused guard > "$out/guard-memory.log" 2>&1
memory_status=$?
set -e
if [ "$trap_status" -ne 134 ] || [ "$memory_status" -ne 138 ] \
	|| ! grep -Fq 'unexpected service:' "$out/guard-trap.log"; then
	printf 'Monitoring host guards failed: trap=%s memory=%s\n' "$trap_status" "$memory_status" >&2
	exit 1
fi
"$out/render" "$out/monitor.raw"
printf '%s  %s\n' '30241cdded2a62dad9c552cc507e66abfc732e4fc66e3ceaa85c7209b99c24cb' "$out/monitor.raw" | shasum -a 256 -c
compile_probe full -DROUTING_PROBE -DRECORD_PROBE -DDELUGE_TEST_FORCE_GENERAL_FX_DEFAULT \
	"$reference/monitor/recorder_capture.cpp"
"$out/full" "$out/full.raw"
"$out/full" "$out/full-overdub.raw" overdub
for result in "$out/full.raw" "$out/full-overdub.raw"; do
	printf '%s  %s\n' '7654b4eba86cb37a1fe25ed4c64377822c596b6b98fe3e227a82791cf7d47fda' "$result" | shasum -a 256 -c
done

# Exercise AudioOutput's public entry with a real inactive Audio Clip and a real feature setting.
c++ -std=c++23 -DROUTING_PROBE -DRECORD_PROBE -DDELUGE_TEST_FORCE_GENERAL_FX_DEFAULT \
	-O1 -ffunction-sections -fdata-sections -I "$reference/monitor" -I "$out/mocks" \
	-I "$reference/real_fx/mocks" -I "$routing_src" -I build/src/deluge -I build/src/deluge/version \
	-I src -I src/deluge -I src/OSLikeStuff -I build/_deps/etl-src/include -I build/_deps/argon-src/include \
	"$reference/monitor/public.cpp" "$reference/monitor/public_services.cpp" "$reference/monitor/public_host.cpp" \
	"$reference/monitor/arrays.cpp" "$reference/monitor/traps.cpp" "$reference/monitor/extra_traps.cpp" \
	"$reference/monitor/public_extra_traps.cpp" "$reference/monitor/public_clip_traps.cpp" \
	"$reference/monitor/recorder_capture.cpp" "$reference/real_fx/runtime.cpp" "$reference/real_fx/services.cpp" \
	"$out/functions-host.cpp" "$out/song-host.cpp" src/deluge/processing/audio_output.cpp src/deluge/model/output.cpp \
	src/deluge/model/clip/audio_clip.cpp src/deluge/model/clip/clip.cpp src/deluge/model/settings/runtime_feature_settings.cpp \
	src/deluge/storage/audio/audio_file_holder.cpp src/deluge/model/sample/sample_holder.cpp \
	src/deluge/model/sample/sample_holder_for_clip.cpp src/deluge/model/sample/sample_controls.cpp \
	src/deluge/model/sample/sample_playback_guide.cpp src/deluge/model/global_effectable/global_effectable_for_clip.cpp \
	src/deluge/model/global_effectable/global_effectable.cpp src/deluge/model/global_effectable/global_effectable_for_song.cpp \
	src/deluge/model/mod_controllable/mod_controllable_audio.cpp src/deluge/model/mod_controllable/mod_controllable.cpp \
	src/deluge/model/mod_controllable/ModFXProcessor.cpp src/deluge/model/fx/stutterer.cpp \
	"$routing_src/model/fx_routing/compile.cpp" src/deluge/dsp/delay/delay.cpp src/deluge/dsp/delay/delay_buffer.cpp \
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
	-Wl,-dead_strip -o "$out/public"
set +e
"$out/public" unused trap > "$out/public-trap.log" 2>&1
trap_status=$?
"$out/public" unused guard > "$out/public-guard.log" 2>&1
memory_status=$?
set -e
if [ "$trap_status" -ne 134 ] || [ "$memory_status" -ne 138 ] \
	|| ! grep -Fq 'unexpected service:' "$out/public-trap.log"; then
	printf 'Public-entry host guards failed: trap=%s memory=%s\n' "$trap_status" "$memory_status" >&2
	exit 1
fi
unset FX_FLAG_OFF
"$out/public" "$out/public-on.raw"
"$out/public" "$out/public-on-overdub.raw" overdub
FX_FLAG_OFF=1 "$out/public" "$out/public-off.raw"
FX_FLAG_OFF=1 "$out/public" "$out/public-off-overdub.raw" overdub
for result in "$out/public-on.raw" "$out/public-on-overdub.raw" "$out/public-off.raw" "$out/public-off-overdub.raw"; do
	printf '%s  %s\n' '7654b4eba86cb37a1fe25ed4c64377822c596b6b98fe3e227a82791cf7d47fda' "$result" | shasum -a 256 -c
done
