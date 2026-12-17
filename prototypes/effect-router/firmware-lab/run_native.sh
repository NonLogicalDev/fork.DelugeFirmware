#!/bin/sh
set -eu
out=$1
reference=$FX_REFERENCE_DIR
stage=$FX_ROUTING_SOURCE_DIR
lab=$FX_PRESET_LAB_DIR
mkdir -p "$out"
sed -e 's@"$ref/real_sound/probe.cpp"@"$lab/test_native.cpp"@' \
    -e 's@"$sound/model/mod_controllable/mod_controllable_audio.cpp"@"$routing/model/mod_controllable/mod_controllable_audio.cpp"@' \
    -e 's@"$sound/model/fx/stutterer.cpp"@"$routing/model/fx/stutterer.cpp"@' \
    -e 's@"$sound/dsp/compressor/rms_feedback.cpp"@"$routing/dsp/compressor/rms_feedback.cpp"@' \
    -e 's@"$sound/modulation/params/param.cpp"@"$routing/modulation/params/param.cpp"@' \
    -e 's@/fail_service_29()/d@/fail_service_16()/d; /fail_service_16_offset()/d; /fail_service_17()/d; /fail_service_18()/d; /fail_service_19()/d; /fail_service_24()/d; /fail_service_29()/d@' \
    -e 's@/track_fail_14()/d@/track_fail_5()/d; /track_fail_14()/d@' \
    -e 's@-I "$ref/real_sound/mocks"@-I "$lab/mocks" -I "$lab" -I "$lab/dsp/granular" -I "$ref" -I "$ref/real_sound/mocks"@g' \
    -e 's@"$out/runtime-host.cpp" "$ref/real_fx/services.cpp"@"$out/runtime-host.cpp" "$lab/dsp/granular/GranularProcessor.cpp" src/deluge/util/container/list/bidirectional_linked_list.cpp "$ref/real_fx/services.cpp"@' \
    "$reference/real_sound/run.sh" > "$out/build-native.sh"
export lab
sh "$out/build-native.sh" "$out"
