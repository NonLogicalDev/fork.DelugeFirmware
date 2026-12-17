#!/bin/sh
set -eu
out=${1:?output directory required}
reference=${FX_REFERENCE_DIR:-tests/fx_routing/reference}
mkdir -p "$out"
sed -e '/^"\$out\/render-shared-stage" "\$out\/shared-stage.raw"/,$d' \
    -e 's/-DDELUGE_TEST_FORCE_GENERAL_FX_DEFAULT//g' \
    -e 's@"$reference/shared_stage/render.cpp"@"$reference/../control/shared_graph.cpp"@' \
    "$reference/shared_stage/run.sh" > "$out/build-control.sh"
sh "$out/build-control.sh" "$out"
"$out/render-shared-stage"
