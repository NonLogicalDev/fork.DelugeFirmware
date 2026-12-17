#!/bin/sh
set -eu
lab=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
repo=$(CDPATH= cd -- "$lab/../../.." && pwd)
projection=${FX_PROJECTION_DIR:-"$repo/build/fx-routing-final8"}
stage=${FX_CONTROL_STAGE_DIR:-"$repo/build/checks/control-eq-stage"}
lazy=${FX_LAZY_SOURCE_DIR:-"$repo/build/checks/fx-lazy-source/src/deluge"}
identity=${FX_IDENTITY_STAGE_DIR:-"$repo/build/checks/fx-instance-automation-lazy"}
reference="$repo/layers/0323-feature-fx-routing/overlay/tests/fx_routing/reference"
for path in "$projection/build/compile_commands.json" "$stage/processing/fx_routing/transition.h" \
            "$stage/model/mod_controllable/mod_controllable_audio.cpp" "$lazy/processing/audio_output.h" \
            "$identity/graph_identity_codec.h"; do
	if [ ! -e "$path" ]; then printf 'Missing staged dependency: %s\n' "$path" >&2; exit 2; fi
done
mkdir -p "$repo/build/checks"
work=$(mktemp -d "$repo/build/checks/fx-preset-repro.XXXXXX")
cp -R "$lab/." "$work/"
mkdir -p "$work/processing/fx_routing" "$work/model/mod_controllable" "$work/dsp/granular" "$work/storage"
cp "$stage/processing/fx_routing/transition.h" "$work/processing/fx_routing/transition.h"
cp "$stage/model/mod_controllable/mod_controllable_audio.cpp" "$work/model/mod_controllable/mod_controllable_audio.cpp"
cp "$projection/src/deluge/dsp/granular/GranularProcessor.h" "$work/dsp/granular/GranularProcessor.h"
cp "$projection/src/deluge/dsp/granular/GranularProcessor.cpp" "$work/dsp/granular/GranularProcessor.cpp"
cp "$projection/src/deluge/storage/storage_manager.h" "$work/storage/storage_manager.h"
cp "$repo/layers/0323-feature-fx-routing/overlay/src/deluge/storage/fx_routing_preset_codec.h" "$work/storage/"
cp "$repo/layers/0323-feature-fx-routing/overlay/src/deluge/storage/fx_routing_preset_native.h" "$work/storage/"
cp "$repo/layers/0323-feature-fx-routing/overlay/src/deluge/storage/fx_routing_preset_processor.h" "$work/storage/"
cp "$repo/layers/0323-feature-fx-routing/overlay/src/deluge/storage/fx_routing_preset_change.h" "$work/storage/"
cp "$identity/graph_identity_codec.h" "$work/graph_identity_codec.h"
patch -s "$work/processing/fx_routing/transition.h" "$lab/transition.patch"
patch -s "$work/model/mod_controllable/mod_controllable_audio.cpp" "$lab/render-boundary.patch"
patch -s "$work/dsp/granular/GranularProcessor.h" "$lab/grain-header.patch"
patch -s "$work/dsp/granular/GranularProcessor.cpp" "$lab/grain-source.patch"
patch -s "$work/storage/storage_manager.h" "$lab/file-reader-end.patch"
export FX_PRESET_LAB_DIR="$work" FX_ROUTING_SOURCE_DIR="$stage" FX_REFERENCE_DIR="$reference"
export FX_SOUND_SOURCE_DIR="$lazy" FX_AUDIO_SOURCE_DIR="$stage" FX_SOUND_INPUT="$stage/processing/sound/sound.cpp"
export FX_PROJECTION_DIR="$projection" FX_LAZY_SOURCE_DIR="$lazy"
cd "$projection"
clang++ -std=c++23 -DIN_UNIT_TESTS -I "$work" -I "$stage" -I tests/32bit_unit_tests/mocks -I src -I src/deluge \
	-I build/src/deluge -I build/src/deluge/version -I build/_deps/etl-src/include -I build/_deps/argon-src/include \
	"$work/test_prepared_modfx.cpp" -o "$work/prepared-test" > "$work/prepared.log" 2>&1
"$work/prepared-test" >> "$work/prepared.log" 2>&1
FX_ROUTING_FIXTURE_DIR="$work" CXXFLAGS="-I build/src/deluge -I $work" \
	sh "$repo/layers/0323-feature-fx-routing/overlay/tests/fx_routing/codec/run_roundtrip.sh" \
	build/src/deluge/version build/_deps/etl-src/include build/_deps/argon-src/include "$work/codec-out" > "$work/codec.log" 2>&1
FX_ROUTING_SOURCE_DIR="$identity" FX_ROUTING_FIXTURE_DIR="$work/identity-roundtrip" CXXFLAGS="-I build/src/deluge -I $work" \
	sh "$repo/layers/0323-feature-fx-routing/overlay/tests/fx_routing/codec/run_roundtrip.sh" \
	build/src/deluge/version build/_deps/etl-src/include build/_deps/argon-src/include "$work/identity-out" > "$work/identity.log" 2>&1
sh "$work/run_native.sh" "$work/native-out" > "$work/native.log" 2>&1
sh "$work/run_audio.sh" "$work/audio-out" > "$work/audio.log" 2>&1
sh "$work/run_next_block.sh" "$work/next-block-out" > "$work/next-block.log" 2>&1
cd "$repo"
UV_CACHE_DIR="$repo/build/checks/uv-cache" uv run --script "$work/compile_target.py" > "$work/arm.log" 2>&1
printf 'Experimental preset checks passed. Logs: %s\n' "$work"
