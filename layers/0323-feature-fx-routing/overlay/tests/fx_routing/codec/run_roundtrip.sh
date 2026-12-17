#!/bin/sh
set -eu

# From the projected source root. Supply the generated version, ETL and Argon
# include directories and an output directory. File I/O is backed by host memory;
# the XML and JSON serializers and readers are the production implementations.
if [ "$#" -ne 4 ]; then
	printf 'Usage: sh tests/fx_routing/codec/run_roundtrip.sh VERSION_INCLUDE ETL_INCLUDE ARGON_INCLUDE OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
version_include=$1
etl_include=$2
argon_include=$3
output_dir=$4
mkdir -p "$output_dir"
compiler=${CXX:-c++}
routing_source=${FX_ROUTING_SOURCE_DIR:-src/deluge}
routing_fixture=${FX_ROUTING_FIXTURE_DIR:-tests/fx_routing/codec}
# Substitute only the hardware and browser dependencies. Compile the actual save and load handlers.
if [ "${FX_KIT_REFERENCE:-0}" = 1 ]; then
	kit=${FX_KIT_SOURCE:-src/deluge/model/instrument/kit.cpp}
	awk '/^Error Kit::readFromFile\(/ { capture=1; sub(/Kit::/, "HostKit::") }
	     capture && /^Error Kit::readDrumFromFile\(/ { exit }
	     capture { print }' "$kit" > "$output_dir/kit-read.inc"
	awk '/^bool Kit::joinKitRoutingLocked\(/ { capture=1 }
	     capture && /^Kit::Kit\(/ { exit }
	     capture { sub(/Kit::/, "HostKit::"); print }' "$kit" > "$output_dir/kit-membership.inc"
	awk '/^bool Kit::writeDataToFileWithSaveScratch\(/ { capture=1; sub(/Kit::writeDataToFileWithSaveScratch/, "HostKit::writeRoutingHeader") }
	     capture && /writer.writeArrayStart\("soundSources"\)/ { print "\treturn true;\n}"; exit }
	     capture { print }' "$kit" > "$output_dir/kit-write-header.inc"
	grep -q 'draftBusOwner_ = owner;' "$output_dir/kit-read.inc"
	grep -q 'fx::writeRouting' "$output_dir/kit-write-header.inc"
	CXXFLAGS="${CXXFLAGS:-} -I$output_dir -DFX_KIT_REFERENCE"
elif [ -f "$routing_fixture/preset_browser.h" ]; then
	sed '/^#include /d' "$routing_source/gui/ui/fx_routing_preset.cpp" > "$output_dir/preset_handlers.inc"
	CXXFLAGS="${CXXFLAGS:-} -I$output_dir -DFX_BROWSER_REFERENCE"
fi
# CXXFLAGS may provide the generated include parent, e.g. -I build/src/deluge.
# Intentional splitting permits the conventional space-separated compiler flags.
# shellcheck disable=SC2086
"$compiler" ${CXXFLAGS:-} -std=c++23 -DIN_UNIT_TESTS -DgetNibble=mockGetNibble \
	-I "$version_include" -I tests/32bit_unit_tests/mocks -I src -I src/deluge -I "$etl_include" \
	-c tests/spec/json_deserializer_test_support.cpp -o "$output_dir/json-support.o"
# shellcheck disable=SC2086
"$compiler" ${CXXFLAGS:-} -std=c++23 -DIN_UNIT_TESTS -ffunction-sections -fdata-sections -I "$routing_source" \
	-I "$version_include" -I tests/32bit_unit_tests/mocks -I src -I src/deluge -I "$etl_include" \
	-I "$argon_include" "$routing_fixture/roundtrip.cpp" "$output_dir/json-support.o" \
	src/deluge/storage/Serializer.cpp src/deluge/storage/JSONSerializer.cpp src/deluge/storage/Deserializer.cpp \
	src/deluge/storage/JsonDeserializer.cpp src/deluge/util/firmware_version.cpp src/deluge/util/semver.cpp \
	"$routing_source/model/fx_routing/compile.cpp" -Wl,-dead_strip -o "$output_dir/roundtrip"
"$output_dir/roundtrip"
