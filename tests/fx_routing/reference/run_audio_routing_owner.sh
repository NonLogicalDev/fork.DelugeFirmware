#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
	printf 'Usage: sh run_audio_routing_owner.sh OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
out=$1
ref=${FX_REFERENCE_DIR:-tests/fx_routing/reference}
routing=${FX_ROUTING_SOURCE_DIR:-src/deluge}
mkdir -p "$out"
"${CXX:-c++}" -std=c++23 -O1 -ffunction-sections -fdata-sections \
	-I "$routing" -I "$routing/.." -I "$ref/mocks" -I src -I src/deluge -I build/_deps/etl-src/include \
	"$ref/test_audio_routing_owner.cpp" "$ref/runtime.cpp" "$routing/model/fx_routing/compile.cpp" \
	src/deluge/dsp/delay/delay.cpp src/deluge/dsp/delay/delay_buffer.cpp \
	src/deluge/util/lookuptables/lookuptables.cpp -Wl,-dead_strip -o "$out/audio-routing-owner"
"$out/audio-routing-owner"
