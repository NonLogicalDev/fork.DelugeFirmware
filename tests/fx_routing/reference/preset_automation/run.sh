#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
	printf 'Usage: sh run.sh OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
out=$1
reference=${FX_REFERENCE_DIR:-tests/fx_routing/reference}
fixture=${FX_PRESET_FIXTURE_DIR:-"$reference/preset_automation"}
mkdir -p "$out"
sed '/fail_service_11()/d; /fail_service_12()/d; /fail_service_14()/d; /fail_service_15()/d; /fail_service_24()/d' \
	"$reference/real_fx/host_traps.cpp" > "$out/host-traps.cpp"
sed -e 's@"$reference/shared_stage/render.cpp"@"$fixture/probe.cpp"@' \
	-e 's@-I "$routing_src"@-I "$reference" -I "$routing_src"@g' \
	-e 's@"$reference/real_fx/host_traps.cpp"@"$out/host-traps.cpp" "$fixture/host_nodes.cpp"@' \
	-e '/^"$out\/render-shared-stage" "\$out\/shared-stage.raw"/,$d' \
	"$reference/shared_stage/run.sh" > "$out/build.sh"
export fixture
sh "$out/build.sh" "$out"
"$out/render-shared-stage"
