#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then printf 'Usage: sh tests/save_scratch/run.sh OUTPUT_DIRECTORY\n' >&2; exit 2; fi
out=$1
mkdir -p "$out"
awk '/^Error FileWriter::closeAfterWriting\(/ { capture=1 } capture && /^Error FileWriter::verifyWrittenFile\(/ { exit } capture { print }' src/deluge/storage/storage_manager.cpp > "$out/real-close.inc"
c++ -std=c++23 -I src -I src/deluge -I build/src/deluge -I build/_deps/etl-src/include \
	tests/save_scratch/lease_test.cpp -o "$out/lease-test"
"$out/lease-test"
c++ -std=c++23 -ffunction-sections -fdata-sections -I "$out" -I src -I src/deluge -I build/src/deluge \
	-I build/src/deluge/version -I build/_deps/etl-src/include -I build/_deps/argon-src/include \
	tests/save_scratch/serializer_test.cpp src/deluge/storage/Serializer.cpp src/deluge/storage/JSONSerializer.cpp \
	-Wl,-dead_strip -o "$out/serializer-test"
"$out/serializer-test"
