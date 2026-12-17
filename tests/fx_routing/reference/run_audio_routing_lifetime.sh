#!/bin/sh
set -eu

if [ "$#" -ne 1 ]; then
	printf 'Usage: sh run_audio_routing_lifetime.sh OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
out=$1
ref=${FX_REFERENCE_DIR:-tests/fx_routing/reference}
routing=${FX_ROUTING_SOURCE_DIR:-src/deluge}
mkdir -p "$out"
"${CXX:-c++}" -std=c++23 -Wall -Wextra -Werror -pedantic -I "$routing" \
	"$ref/test_audio_routing_lifetime.cpp" -o "$out/audio-routing-lifetime"
"$out/audio-routing-lifetime"
