#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then printf 'Usage: sh run_patch_acceptance.sh OUTPUT_DIR\n' >&2; exit 2; fi
out=$1
source_file=${DRUM_ACCEPT_SOURCE:-src/deluge/processing/sound/sound.cpp}
test_file=${DRUM_ACCEPT_TEST:-tests/drum_engine/patch_acceptance.cpp}
mkdir -p "$out/positive" "$out/negative"
# Copy the entire method, so the fixture exercises current dispatch instead of a hand-written policy copy.
awk '/^PatchCableAcceptance Sound::maySourcePatchToParam\(/ { capture=1 }
     capture && /^void Sound::noteOn\(/ { exit }
     capture { print }' "$source_file" > "$out/positive/acceptance.inc"
test "$(grep -c '^PatchCableAcceptance Sound::maySourcePatchToParam(' "$out/positive/acceptance.inc")" -eq 1
test "$(grep -c 'synthMode == SynthMode::SUBTRACTIVE && isDrumOsc(sources\[0\].oscType)' "$out/positive/acceptance.inc")" -eq 1
# Delete just the DR1 exception to prove the active-DR1 case fails against the old behavior.
awk '/if \(synthMode == SynthMode::SUBTRACTIVE && isDrumOsc\(sources\[0\].oscType\)\)/ { skip=4 }
     skip { --skip; next } { print }' "$out/positive/acceptance.inc" > "$out/negative/acceptance.inc"
c++ -std=c++20 -O2 -I "$out/positive" "$test_file" -o "$out/positive/test"
"$out/positive/test"
c++ -std=c++20 -O2 -I "$out/negative" "$test_file" -o "$out/negative/test"
if "$out/negative/test"; then printf 'Negative control unexpectedly passed\n' >&2; exit 1; else result=$?; fi
test "$result" -eq 2
printf 'Pre-fix negative control rejected active DR1 as expected\n'
