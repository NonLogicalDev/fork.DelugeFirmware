#!/bin/sh
set -eu

if [ "$#" -ne 1 ]; then
	printf 'Usage: sh tests/fx_routing/undo/run_sound_consequence.sh OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
out=$1
fixture=${FX_UNDO_FIXTURE_DIR:-tests/fx_routing/undo}
routing=${FX_ROUTING_SOURCE_DIR:-src/deluge}
mkdir -p "$out"
"${CXX:-c++}" -std=c++23 -DIN_UNIT_TESTS -I "$fixture/mocks" -I "$routing" -I src -I src/deluge \
	-I build/_deps/etl-src/include "$fixture/sound_consequence_host.cpp" \
	"$routing/model/consequence/consequence_fx_routing.cpp" -o "$out/sound-consequence"
"$out/sound-consequence"
"${CXX:-c++}" -std=c++23 -DIN_UNIT_TESTS -I "$fixture/mocks" -I "$routing" -I src -I src/deluge \
	-I build/_deps/etl-src/include "$fixture/combined_toggle_host.cpp" \
	"$routing/gui/menu_item/runtime_feature/fx_toggle.cpp" -o "$out/combined-toggle"
"$out/combined-toggle"
