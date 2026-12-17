#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then printf 'Usage: sh kit_schema/run.sh OUTPUT_DIRECTORY\n' >&2; exit 2; fi
out=$1
source_file=${FX_KIT_SOURCE:-src/deluge/model/instrument/kit.cpp}
source_dir=${FX_KIT_SOURCE_DIR:-src/deluge}
base_source_dir=${FX_KIT_BASE_SOURCE_DIR:-src/deluge}
test_dir=${FX_KIT_SCHEMA_TEST_DIR:-tests/fx_routing/kit_schema}
mkdir -p "$out/positive" "$out/negative"
# Compile the production method, not a manually copied aggregation policy.
awk '/^deluge::project_compatibility::LocalSaveSchema Kit::requiredSaveSchema\(\) const/ { capture=1 }
     capture && /^void Kit::writeDrumToFile\(/ { exit }
     capture { print }' "$source_file" > "$out/positive/kit-schema.inc"
test "$(grep -c '^deluge::project_compatibility::LocalSaveSchema Kit::requiredSaveSchema() const' "$out/positive/kit-schema.inc")" -eq 1
test "$(grep -c 'requirement.include(soundDrum->requiredSoundSaveSchema())' "$out/positive/kit-schema.inc")" -eq 1
# Remove the routing inclusion to confirm the fixture catches the original omission.
sed '/requirement.include(soundDrum->requiredSoundSaveSchema());/d' \
    "$out/positive/kit-schema.inc" > "$out/negative/kit-schema.inc"
c++ -std=c++23 -O2 -I "$out/positive" -I "$source_dir" -I "$base_source_dir" "$test_dir/probe.cpp" -o "$out/positive/probe"
"$out/positive/probe"
c++ -std=c++23 -O2 -I "$out/negative" -I "$source_dir" -I "$base_source_dir" "$test_dir/probe.cpp" -o "$out/negative/probe"
if "$out/negative/probe"; then printf 'Negative control unexpectedly passed\n' >&2; exit 1; else result=$?; fi
test "$result" -eq 4
printf 'Negative control detected missing Sound routing schema\n'
