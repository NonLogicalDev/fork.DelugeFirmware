#!/bin/sh
set -eu
out=$1
reference=$FX_REFERENCE_DIR
lab=$FX_PRESET_LAB_DIR
mkdir -p "$out"
sed '/fail_service_24()/d' "$reference/real_fx/host_traps.cpp" > "$out/host-traps.cpp"
sed -e 's@"$reference/shared_stage/render.cpp"@"$lab/test_audio.cpp"@' \
    -e 's@-I "$routing_src"@-I "$lab" -I "$reference" -I "$routing_src"@g' \
    -e 's@"$reference/real_fx/host_traps.cpp"@"$out/host-traps.cpp"@' \
    -e '/^"$out\/render-shared-stage" "\$out\/shared-stage.raw"/,$d' \
    "$reference/shared_stage/run.sh" > "$out/build-audio.sh"
export lab
sh "$out/build-audio.sh" "$out"
"$out/render-shared-stage"
