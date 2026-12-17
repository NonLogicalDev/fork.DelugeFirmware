#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
	printf 'Usage: sh tests/fx_routing/reference/run_sound_owner.sh OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
out=$1
ref=${FX_REFERENCE_DIR:-tests/fx_routing/reference}
routing=${FX_ROUTING_SOURCE_DIR:-src/deluge}
mkdir -p "$out"
for mode in stub real; do
	flags=
	sources=
	if [ "$mode" = real ]; then
		flags=-DFX_OWNER_REAL_DELAY
		sources="$ref/runtime.cpp src/deluge/dsp/delay/delay_buffer.cpp"
	fi
	# Intentional splitting expands the optional source list.
	# shellcheck disable=SC2086
	c++ -std=c++23 -O1 -ffunction-sections -fdata-sections $flags \
		-I "$routing" -I "$routing/.." -I "$ref/mocks" -I src -I src/deluge -I build/_deps/etl-src/include \
		"$ref/test_sound_routing_owner.cpp" "$routing/model/fx_routing/compile.cpp" $sources \
		-Wl,-dead_strip -o "$out/sound-owner-$mode"
	"$out/sound-owner-$mode"
done
