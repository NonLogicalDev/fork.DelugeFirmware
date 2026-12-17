#!/bin/sh
set -eu

# Run from a projected source root. The test links the real Grain processor;
# host substitutes supply allocation and capture the reverb-buffer indices.
if [ "$#" -ne 1 ]; then
	printf 'Usage: sh tests/fx_routing/reference/run_grain_offset.sh OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
out=$1
ref=${FX_REFERENCE_DIR:-tests/fx_routing/reference}
routing=${FX_ROUTING_SOURCE_DIR:-src/deluge}
processors=${FX_PROCESSOR_SOURCE_DIR:-src/deluge}
mkdir -p "$out"
sed 's/(uint32_t)dotAddress - (uint32_t)fileName/static_cast<int32_t>(dotAddress - fileName)/' \
	src/deluge/util/functions.cpp > "$out/functions-host.cpp"
clang++ -std=c++23 -include compare -O2 -ffunction-sections -fdata-sections \
	-I "$ref/real_fx/mocks" -I "$routing" -I "$processors/.." -I "$processors" -I build/src/deluge \
	-I src -I src/deluge -I build/_deps/etl-src/include \
	"$ref/test_grain_offset.cpp" "$processors/dsp/granular/GranularProcessor.cpp" \
	"$ref/real_fx/runtime.cpp" "$ref/real_fx/services.cpp" "$out/functions-host.cpp" \
	src/deluge/util/container/list/bidirectional_linked_list.cpp src/deluge/util/lookuptables/lookuptables.cpp \
	-Wl,-dead_strip -o "$out/grain-offset"
"$out/grain-offset"
