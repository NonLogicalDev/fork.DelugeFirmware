#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
	printf 'Usage: sh tests/fx_routing/reference/shared_stage/run.sh OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
out=$1
reference=${FX_REFERENCE_DIR:-tests/fx_routing/reference}
routing_src=${FX_ROUTING_SOURCE_DIR:-src/deluge}
audio_src=${FX_AUDIO_SOURCE_DIR:-src/deluge}
mkdir -p "$out"
sed 's/(uint32_t)dotAddress - (uint32_t)fileName/static_cast<int32_t>(dotAddress - fileName)/' \
	src/deluge/util/functions.cpp > "$out/functions-host.cpp"
c++ -std=c++23 -DSHARED_STAGE_PROBE -DRECORD_PROBE -DROUTING_PROBE -DDELUGE_TEST_FORCE_GENERAL_FX_DEFAULT \
	-O1 -ffunction-sections -fdata-sections -I "$reference/real_fx/mocks" -I "$routing_src" -I "$audio_src" -I "$audio_src/.." \
	-I src/deluge/model/mod_controllable -I src/deluge/model/global_effectable -I src/deluge/model/fx \
	-I build/src/deluge -I build/src/deluge/version -I src -I src/deluge \
	-I build/_deps/etl-src/include -I build/_deps/argon-src/include \
	"$reference/shared_stage/render.cpp" "$reference/shared_stage/host.cpp" "$reference/shared_stage/host_traps.cpp" \
	"$reference/shared_stage/recorder_capture.cpp" \
	"$reference/real_fx/runtime.cpp" "$reference/real_fx/services.cpp" "$reference/real_fx/host_traps.cpp" \
	"$out/functions-host.cpp" "$audio_src/model/global_effectable/global_effectable_for_clip.cpp" \
	src/deluge/model/global_effectable/global_effectable.cpp "$audio_src/model/mod_controllable/mod_controllable_audio.cpp" \
	src/deluge/model/mod_controllable/mod_controllable.cpp src/deluge/model/mod_controllable/ModFXProcessor.cpp \
	"$audio_src/model/fx/stutterer.cpp" "$routing_src/model/fx_routing/compile.cpp" src/deluge/dsp/delay/delay.cpp \
	src/deluge/dsp/delay/delay_buffer.cpp src/deluge/dsp/filter/filter.cpp src/deluge/dsp/filter/filter_set.cpp \
	src/deluge/dsp/filter/lpladder.cpp src/deluge/dsp/filter/hpladder.cpp src/deluge/dsp/filter/svf.cpp \
	"$audio_src/dsp/compressor/rms_feedback.cpp" src/deluge/modulation/params/param_manager.cpp \
	src/deluge/modulation/params/param_set.cpp src/deluge/modulation/params/param_collection.cpp \
	src/deluge/modulation/params/param_node_vector.cpp src/deluge/modulation/automation/auto_param.cpp \
	src/deluge/modulation/sidechain/sidechain.cpp src/deluge/util/container/array/ordered_resizeable_array.cpp \
	src/deluge/util/lookuptables/lookuptables.cpp -Wl,-dead_strip -o "$out/render-shared-stage"
"$out/render-shared-stage" "$out/shared-stage.raw"
"$out/render-shared-stage" "$out/shared-stage-overdub.raw" overdub
for result in "$out/shared-stage.raw" "$out/shared-stage-overdub.raw"; do
	printf '%s  %s\n' 'a5a2b50f65a8cc6858069780d1efee8acad80ba022c1c3902e2139f933403e1b' "$result" | shasum -a 256 -c
done
for mode in kit kit-fixed kit-overdub kit-fixed-overdub kit-custom kit-attenuated; do
	"$out/render-shared-stage" "$out/shared-stage-$mode.raw" "$mode"
done
cmp "$out/shared-stage-kit.raw" "$out/shared-stage-kit-fixed.raw"
cmp "$out/shared-stage-kit-overdub.raw" "$out/shared-stage-kit-fixed-overdub.raw"
if cmp -s "$out/shared-stage-kit-custom.raw" "$out/shared-stage-kit-attenuated.raw"; then
	printf 'Kit custom route was bypassed.\n' >&2
	exit 1
fi
printf 'Kit shared stage: fixed and routed output, reverb and recorder match.\n'
printf 'Kit shared stage: custom route changes the rendered signal.\n'
"$out/render-shared-stage" unused ramp-probe
for kind in audio kit; do
	prefix=
	[ "$kind" = kit ] && prefix=kit-
	"$out/render-shared-stage" "$out/$kind-fixed-continuous.raw" "${prefix}fixed-comp-volume-pan-continuous"
	"$out/render-shared-stage" "$out/$kind-null-graph.raw" "${prefix}null-graph-comp-volume-pan-continuous"
	cmp "$out/$kind-fixed-continuous.raw" "$out/$kind-null-graph.raw"
done
"$out/render-shared-stage" "$out/no-rec.raw" kit-custom-no-rec-comp-volume-continuous
"$out/render-shared-stage" "$out/output-rec.raw" kit-custom-output-rec-comp-volume-continuous
cmp "$out/no-rec.raw" "$out/output-rec.raw"
"$out/render-shared-stage" "$out/disconnected-rec.raw" kit-custom-disconnected-comp-volume-continuous
"$out/render-shared-stage" "$out/transition-13.raw" kit-custom-switch-comp-volume-continuous-ramp-split-13-
"$out/render-shared-stage" "$out/transition-63.raw" kit-custom-switch-comp-volume-continuous-ramp-split-63-
"$out/render-shared-stage" "$out/rejected-handoff.raw" kit-custom-switch-reject-comp-volume-continuous-split-63-
for setting in pre pre-volume post-send post-send-volume; do
	"$out/render-shared-stage" "$out/reverb-$setting.raw" "kit-custom-$setting"
done
c++ -std=c++23 "$reference/shared_stage/check_reverb.cpp" -o "$out/check-reverb"
"$out/check-reverb" "$out/reverb-pre.raw" "$out/reverb-pre-volume.raw" \
  "$out/reverb-post-send.raw" "$out/reverb-post-send-volume.raw"
printf 'Fixed/default audio, Recorder fallback and active-compressor transitions passed.\n'
