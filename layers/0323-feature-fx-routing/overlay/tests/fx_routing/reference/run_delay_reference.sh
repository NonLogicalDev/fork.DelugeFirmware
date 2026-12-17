#!/bin/sh
set -eu

# Run from the firmware source root after fetching the existing ETL build dependency.
# Argument: an output directory outside the source tree or under the ignored build directory.
if [ "$#" -ne 1 ]; then
	printf 'Usage: sh tests/fx_routing/reference/run_delay_reference.sh OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
out=$1
mkdir -p "$out"
c++ -std=c++23 -O2 -ffunction-sections -fdata-sections \
	-I tests/fx_routing/reference/mocks -I src -I src/deluge -I build/_deps/etl-src/include \
	tests/fx_routing/reference/render_delay.cpp tests/fx_routing/reference/runtime.cpp \
	src/deluge/dsp/delay/delay.cpp src/deluge/dsp/delay/delay_buffer.cpp \
	src/deluge/util/lookuptables/lookuptables.cpp -Wl,-dead_strip -o "$out/render-delay"
"$out/render-delay" "$out/delay-reference.raw" tests/fx_routing/reference/fixtures/delay-apple-arm64.raw
shasum -a 256 "$out/delay-reference.raw"
c++ -std=c++23 -O2 -ffunction-sections -fdata-sections \
	-I tests/fx_routing/reference/mocks -I src -I src/deluge -I build/_deps/etl-src/include \
	tests/fx_routing/reference/test_delay_wet.cpp tests/fx_routing/reference/runtime.cpp \
	src/deluge/dsp/delay/delay.cpp src/deluge/dsp/delay/delay_buffer.cpp \
	src/deluge/util/lookuptables/lookuptables.cpp -Wl,-dead_strip -o "$out/test-delay-wet"
"$out/test-delay-wet"
c++ -std=c++23 -O2 -ffunction-sections -fdata-sections \
	-I tests/fx_routing/reference/mocks -I src -I src/deluge -I build/_deps/etl-src/include \
	tests/fx_routing/reference/test_delay_handoff.cpp tests/fx_routing/reference/runtime.cpp \
	src/deluge/dsp/delay/delay.cpp src/deluge/dsp/delay/delay_buffer.cpp \
	src/deluge/util/lookuptables/lookuptables.cpp -Wl,-dead_strip -o "$out/test-delay-handoff"
"$out/test-delay-handoff"
c++ -std=c++23 -O2 -I src -I src/deluge -I build/_deps/etl-src/include \
	tests/fx_routing/reference/test_executor.cpp src/deluge/model/fx_routing/compile.cpp -o "$out/test-executor"
"$out/test-executor"
c++ -std=c++23 -O2 -I src -I src/deluge -I build/_deps/etl-src/include \
	tests/fx_routing/reference/test_graph_output_stages.cpp src/deluge/model/fx_routing/compile.cpp -o "$out/test-graph-output-stages"
"$out/test-graph-output-stages"
c++ -std=c++23 -O2 -I src -I src/deluge -I build/_deps/etl-src/include \
	tests/fx_routing/reference/test_editor_channels.cpp src/deluge/model/fx_routing/compile.cpp -o "$out/test-editor-channels"
"$out/test-editor-channels"
c++ -std=c++23 -O2 -I src -I src/deluge tests/fx_routing/reference/test_connection_display.cpp -o "$out/test-connection-display"
"$out/test-connection-display"
c++ -std=c++23 -O2 -I src -I src/deluge -I build/_deps/etl-src/include \
	tests/fx_routing/reference/test_buffer_liveness.cpp src/deluge/model/fx_routing/compile.cpp -o "$out/test-buffer-liveness"
"$out/test-buffer-liveness"
c++ -std=c++23 -O2 -ffunction-sections -fdata-sections \
	-I tests/fx_routing/reference/mocks -I src -I src/deluge -I build/_deps/etl-src/include \
	tests/fx_routing/reference/render_graph_delay.cpp tests/fx_routing/reference/runtime.cpp \
	src/deluge/model/fx_routing/compile.cpp src/deluge/dsp/delay/delay.cpp \
	src/deluge/dsp/delay/delay_buffer.cpp src/deluge/util/lookuptables/lookuptables.cpp \
	-Wl,-dead_strip -o "$out/render-graph-delay"
"$out/render-graph-delay" "$out/graph-delay.raw"
printf '%s  %s\n' '5bf2a41924d3ce64fc563f53e2e2b7823066b1ac72d3eaf552d2f820f04a7e14' "$out/graph-delay.raw" | shasum -a 256 -c
c++ -std=c++23 -O2 -ffunction-sections -fdata-sections \
	-I tests/fx_routing/reference/mocks -I src -I src/deluge -I build/_deps/etl-src/include \
	tests/fx_routing/reference/test_overdub_reservation.cpp tests/fx_routing/reference/runtime.cpp \
	src/deluge/model/fx_routing/compile.cpp src/deluge/dsp/delay/delay_buffer.cpp -Wl,-dead_strip -o "$out/test-overdub-reservation"
"$out/test-overdub-reservation"
sh tests/fx_routing/reference/real_fx/run.sh "$out/real-fx"
sh tests/fx_routing/reference/shared_stage/run.sh "$out/shared-stage"
sh tests/fx_routing/reference/monitor/run.sh "$out/monitor"
sh tests/fx_routing/reference/clip_playback/run.sh "$out/clip-playback"
