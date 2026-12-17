#!/bin/sh
set -eu

# Run in a projected firmware root. Generate only host copies; the sole EQ
# change replaces each Bass read with an observation/injection hook. Assert the
# count so a source change cannot silently test the wrong code.
if [ "$#" -ne 1 ]; then printf 'Usage: sh tests/fx_routing/control/run_real_eq.sh OUTPUT_DIRECTORY\n' >&2; exit 2; fi
out=$1
mkdir -p "$out"
control=${FX_CONTROL_TEST_DIR:-tests/fx_routing/control}
ref=${FX_REFERENCE_TEST_DIR:-tests/fx_routing/reference/real_fx}
routing=${FX_ROUTING_SOURCE_DIR:-src/deluge}
audio=${FX_AUDIO_SOURCE_DIR:-src/deluge}
src="$audio/model/mod_controllable/mod_controllable_audio.cpp"
count=$(grep -Fc 'unpatchedParams->getValue(params::UNPATCHED_BASS)' "$src")
test "$count" -eq 2
sed 's/unpatchedParams->getValue(params::UNPATCHED_BASS)/fxControlBass(unpatchedParams->getValue(params::UNPATCHED_BASS))/g' \
  "$src" > "$out/eq-host.cpp"
sed 's/(uint32_t)dotAddress - (uint32_t)fileName/static_cast<int32_t>(dotAddress - fileName)/' \
  src/deluge/util/functions.cpp > "$out/functions-host.cpp"

c++ -std=c++23 -DROUTING_PROBE -O1 -ffunction-sections -fdata-sections -include "$control/host_hook.h" \
  -I "$ref/mocks" -I "$routing" -I "$audio" -I "$audio/.." -I src/deluge/model/mod_controllable \
  -I build/src/deluge -I build/src/deluge/version \
  -I src -I src/deluge -I build/_deps/etl-src/include -I build/_deps/argon-src/include \
  "$control/real_eq.cpp" "$ref/runtime.cpp" "$ref/services.cpp" "$ref/host_globals.cpp" "$ref/host_traps.cpp" \
  "$out/functions-host.cpp" "$out/eq-host.cpp" src/deluge/model/mod_controllable/mod_controllable.cpp \
  src/deluge/model/mod_controllable/ModFXProcessor.cpp "$audio/model/fx/stutterer.cpp" \
  "$routing/model/fx_routing/compile.cpp" src/deluge/dsp/delay/delay.cpp src/deluge/dsp/delay/delay_buffer.cpp \
  src/deluge/dsp/compressor/rms_feedback.cpp src/deluge/modulation/params/param_manager.cpp \
  src/deluge/modulation/params/param_set.cpp src/deluge/modulation/params/param_collection.cpp \
  src/deluge/modulation/params/param_node_vector.cpp src/deluge/modulation/automation/auto_param.cpp \
  src/deluge/modulation/sidechain/sidechain.cpp src/deluge/util/container/array/ordered_resizeable_array.cpp \
  src/deluge/util/lookuptables/lookuptables.cpp -Wl,-dead_strip -o "$out/control-eq"
"$out/control-eq"
