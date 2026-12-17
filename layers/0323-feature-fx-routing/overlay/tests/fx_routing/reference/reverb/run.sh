#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then printf 'Usage: sh reverb/run.sh OUTPUT_DIRECTORY\n' >&2; exit 2; fi
out=$1
test_dir=${FX_REVERB_TEST_DIR:-tests/fx_routing/reference/reverb}
source_dir=${FX_FIRMWARE_SOURCE_DIR:-src/deluge}
mkdir -p "$out"
# Compile real processors and tables, without stand-ins or test hooks. Dead-strip unused firmware functions.
c++ -std=c++23 -O1 -ffunction-sections -fdata-sections -I src -I "$source_dir" \
  -I build/src/deluge -I build/src/deluge/version -I build/_deps/etl-src/include -I build/_deps/argon-src/include \
  "$test_dir/probe.cpp" "$source_dir/dsp/reverb/freeverb/freeverb.cpp" \
  "$source_dir/util/lookuptables/lookuptables.cpp" -Wl,-dead_strip -o "$out/probe"
"$out/probe"
