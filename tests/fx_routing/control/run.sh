#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then printf 'Usage: sh tests/fx_routing/control/run.sh OUTPUT_DIRECTORY\n' >&2; exit 2; fi
mkdir -p "$1"
c++ -std=c++23 -O2 -I "${FX_ROUTING_SOURCE_DIR:-src/deluge}" \
  "${FX_CONTROL_TEST_DIR:-tests/fx_routing/control}/dependencies.cpp" -o "$1/control-dependencies"
"$1/control-dependencies"
src=${FX_ROUTING_SOURCE_DIR:-src/deluge}
c++ -std=c++23 -O2 -I "$src" "${FX_CONTROL_TEST_DIR:-tests/fx_routing/control}/editor.cpp" \
  "$src/model/fx_routing/compile.cpp" -o "$1/control-editor"
"$1/control-editor"
