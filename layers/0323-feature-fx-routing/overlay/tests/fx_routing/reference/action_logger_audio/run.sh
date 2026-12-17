#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
  printf 'Usage: sh action_logger_audio/run.sh OUTPUT_DIRECTORY\n' >&2
  exit 2
fi
out=$1
ref=${FX_REFERENCE_DIR:-tests/fx_routing/reference}
mkdir -p "$out"
# Both the Audio owner probe and its no-op fallback must call the history hook.
sed 's/^void fxOwnerBeforeAllocation() {/extern void fxFixtureBeforeAllocation(); void fxOwnerBeforeAllocation() { fxFixtureBeforeAllocation();/' \
  "$ref/clip_playback/render.cpp" > "$out/render-host.cpp"
sed 's|"../clip_playback/render.cpp"|"render-host.cpp"|' \
  "$ref/action_logger_audio/probe.cpp" > "$out/fixture-probe.cpp"
# Reuse the editor fixture's typed UI and guarded unrelated objects, but remove
# its ActionLogger double. The real logger, Action, and Clip state are linked.
awk '
  /^\/\/ This is deliberately not the firmware ActionLogger/ { omit = 1 }
  /^MenuPermission MenuItem::checkPermissionToBeginSession/ { omit = 0 }
  !omit { print }
' "$ref/editor_audio/stubs.cpp" > "$out/real-logger-ui.cpp"
sed \
  -e 's|"$ref/editor_audio/probe.cpp"|"$out/fixture-probe.cpp"|' \
  -e 's|"$ref/editor_audio/stubs.cpp"|"$out/real-logger-ui.cpp" "$ref/action_logger_audio/stubs.cpp" "$ref/action_logger_audio/array_stubs.cpp" "$audio/model/action/action_logger.cpp" "$audio/model/action/action_clip_state.cpp" "$audio/model/song/clip_iterators.cpp" src/deluge/model/action/action.cpp src/deluge/model/consequence/consequence_clip_existence.cpp|' \
  -e 's|sh "$out/runner.sh" "$out"|sh "$ref/action_logger_audio/filter.sh" "$out" "$ref"; sh "$out/real-logger-link.sh" "$out"|' \
  "$ref/editor_audio/run.sh" > "$out/real-logger-runner.sh"
sh "$out/real-logger-runner.sh" "$out"
