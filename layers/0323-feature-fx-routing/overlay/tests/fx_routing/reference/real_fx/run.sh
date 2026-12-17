#!/bin/sh
set -eu

# Run from the projected firmware root on Apple Silicon macOS.
if [ "$#" -ne 1 ]; then
	printf 'Usage: sh tests/fx_routing/reference/real_fx/run.sh OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
out=$1
testdir=${FX_REFERENCE_TEST_DIR:-tests/fx_routing/reference/real_fx}
routing_src=${FX_ROUTING_SOURCE_DIR:-src/deluge}
mkdir -p "$out"

# This host-only copy fixes a 32-bit pointer cast in an unrelated filename helper.
# Its DSP functions remain unchanged; the projected firmware source is not edited.
sed 's/(uint32_t)dotAddress - (uint32_t)fileName/static_cast<int32_t>(dotAddress - fileName)/' \
	src/deluge/util/functions.cpp > "$out/functions-host.cpp"

c++ -std=c++23 "$testdir/test_host_guards.cpp" "$testdir/host_globals.cpp" "$testdir/host_traps.cpp" \
	-o "$out/test-host-guards"
set +e
"$out/test-host-guards" function > "$out/guard-function.log" 2>&1
function_status=$?
"$out/test-host-guards" data > "$out/guard-data.log" 2>&1
data_status=$?
set -e
if [ "$function_status" -ne 134 ] || [ "$data_status" -ne 138 ] \
	|| ! grep -Fq 'unexpected host service:' "$out/guard-function.log"; then
	printf 'Host service guards failed: function=%s data=%s\n' "$function_status" "$data_status" >&2
	exit 1
fi

c++ -std=c++23 -DROUTING_PROBE -DDELUGE_TEST_FORCE_GENERAL_FX_DEFAULT -O2 -ffunction-sections -fdata-sections \
	-I "$testdir/mocks" -I "$routing_src" -I build/src/deluge -I build/src/deluge/version -I src -I src/deluge \
	-I build/_deps/etl-src/include -I build/_deps/argon-src/include \
	"$testdir/render.cpp" "$testdir/runtime.cpp" "$testdir/services.cpp" "$testdir/host_globals.cpp" \
	"$testdir/host_traps.cpp" "$out/functions-host.cpp" \
	src/deluge/model/mod_controllable/mod_controllable_audio.cpp src/deluge/model/mod_controllable/mod_controllable.cpp \
	src/deluge/model/mod_controllable/ModFXProcessor.cpp src/deluge/model/fx/stutterer.cpp \
	"$routing_src/model/fx_routing/compile.cpp" src/deluge/dsp/delay/delay.cpp src/deluge/dsp/delay/delay_buffer.cpp \
	src/deluge/dsp/compressor/rms_feedback.cpp src/deluge/modulation/params/param_manager.cpp \
	src/deluge/modulation/params/param_set.cpp src/deluge/modulation/params/param_collection.cpp \
	src/deluge/modulation/params/param_node_vector.cpp src/deluge/modulation/automation/auto_param.cpp \
	src/deluge/modulation/sidechain/sidechain.cpp src/deluge/util/container/array/ordered_resizeable_array.cpp \
	src/deluge/util/lookuptables/lookuptables.cpp -Wl,-dead_strip -o "$out/render-real-fx"
"$out/render-real-fx" "$out/real-fx.raw"
printf '%s  %s\n' '86368e85b5fd5b6fba32615c5055b787c5e25a44e7f07d4ba87c2e11374cc90c' "$out/real-fx.raw" | shasum -a 256 -c
