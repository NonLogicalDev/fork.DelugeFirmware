#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then printf 'Usage: sh kit_entry/run.sh OUTPUT_DIRECTORY\n' >&2; exit 2; fi
out=$1
reference=${FX_REFERENCE_DIR:-tests/fx_routing/reference}
kit_source=${FX_KIT_SOURCE:-src/deluge/model/instrument/kit.cpp}
mkdir -p "$out"
# Extract the complete production method, stopping at the next Kit function.
awk '/^void Kit::renderOutput\(/ { in_method=1 } in_method && /^void Kit::setupAndRenderArpPreOutput\(/ { exit } in_method { sub(/Kit::renderOutput/, "HostKit::renderOutput"); print }' "$kit_source" > "$out/kit-render.inc"
test "$(grep -c '^void HostKit::renderOutput(' "$out/kit-render.inc")" -eq 1
grep -q 'stemExport.includeKitFX' "$out/kit-render.inc"
grep -q 'GlobalEffectableForClip::renderOutput' "$out/kit-render.inc"
# Reuse the real shared-stage host link, replacing only the probe main and
# stopping before its unrelated comparison commands.
sed -e '/^"\$out\/render-shared-stage" "\$out\/shared-stage.raw"/,$d' \
    -e 's@"\$reference/shared_stage/render.cpp"@"$reference/kit_entry/render.cpp"@' \
    -e 's@-O1 -ffunction-sections@-I "$out" -O1 -ffunction-sections@' \
    "$reference/shared_stage/run.sh" > "$out/build-kit-entry.sh"
sh "$out/build-kit-entry.sh" "$out"
"$out/render-shared-stage"
