#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then printf 'Usage: sh compressor/run.sh OUTPUT_DIRECTORY\n' >&2; exit 2; fi
out=$1
reference=${FX_REFERENCE_DIR:-tests/fx_routing/reference}
mkdir -p "$out"
# Adapt an unrelated 32-bit pointer cast for the 64-bit host. The compressor
# implementation and signal path are production source, not host copies.
sed 's/(uint32_t)dotAddress - (uint32_t)fileName/static_cast<int32_t>(dotAddress - fileName)/' \
  src/deluge/util/functions.cpp > "$out/functions-host.cpp"
c++ -std=c++23 -O1 -ffunction-sections -fdata-sections \
  -I "$reference/real_fx/mocks" -I src -I src/deluge -I build/src/deluge -I build/src/deluge/version \
  -I build/_deps/etl-src/include -I build/_deps/argon-src/include \
  "$reference/compressor/probe.cpp" src/deluge/dsp/compressor/rms_feedback.cpp \
  "$out/functions-host.cpp" src/deluge/util/lookuptables/lookuptables.cpp \
  -Wl,-dead_strip -o "$out/compressor-probe"
"$out/compressor-probe"
