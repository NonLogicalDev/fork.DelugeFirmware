#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
	printf 'Usage: sh run_detached_owner_regression.sh OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
out=$1
fixture=${FX_GLOBAL_FIXTURE_DIR:-tests/fx_routing/global_switch}
undo=${FX_UNDO_FIXTURE_DIR:-tests/fx_routing/undo}
routing=${FX_ROUTING_SOURCE_DIR:-src/deluge}
mkdir -p "$out"
"${CXX:-c++}" -std=c++23 -DIN_UNIT_TESTS -I "$undo/mocks" -I "$routing" -I src -I src/deluge \
	-I build/_deps/etl-src/include "$fixture/detached_owner_regression.cpp" \
	"$routing/gui/menu_item/runtime_feature/fx_toggle.cpp" -o "$out/detached-owner-regression"
"$out/detached-owner-regression"
