#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then printf 'Usage: sh tests/phased_compressor/run.sh OUTPUT_DIRECTORY\n' >&2; exit 2; fi
out=$1
tests=${PHASED_COMPRESSOR_TESTS:-tests/phased_compressor}
source_root=${PHASED_COMPRESSOR_SOURCE:-src/deluge}
mkdir -p "$out"
# Widen an unrelated address difference for the 64-bit host. DSP source is unchanged.
sed 's/(uint32_t)dotAddress - (uint32_t)fileName/static_cast<int32_t>(dotAddress - fileName)/' \
  src/deluge/util/functions.cpp > "$out/functions-host.cpp"
c++ -std=c++23 -O1 -DPHASED -ffunction-sections -fdata-sections \
  -I "$tests/mocks" -I "$source_root" -I src -I src/deluge -I build/src/deluge -I build/src/deluge/version \
  -I build/_deps/etl-src/include -I build/_deps/argon-src/include \
  "$tests/regression.cpp" "$source_root/dsp/compressor/rms_feedback.cpp" \
  "$out/functions-host.cpp" src/deluge/util/lookuptables/lookuptables.cpp \
  -Wl,-dead_strip -o "$out/regression"
"$out/regression"
