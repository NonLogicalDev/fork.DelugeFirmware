#!/bin/sh
set -eu
out=$1
reference=$FX_REFERENCE_DIR
lab=$FX_PRESET_LAB_DIR
mkdir -p "$out"
sed -e 's@"$reference/shared_stage/render.cpp"@"$lab/test_next_block.cpp"@' \
    -e 's@-I "$routing_src"@-I "$lab" -I "$reference" -I "$routing_src"@g' \
    -e 's@"$audio_src/model/mod_controllable/mod_controllable_audio.cpp"@"$lab/model/mod_controllable/mod_controllable_audio.cpp"@' \
    -e '/^"$out\/render-shared-stage" "\$out\/shared-stage.raw"/,$d' \
    "$reference/shared_stage/run.sh" > "$out/build-next-block.sh"
export lab
sh "$out/build-next-block.sh" "$out"
"$out/render-shared-stage"
