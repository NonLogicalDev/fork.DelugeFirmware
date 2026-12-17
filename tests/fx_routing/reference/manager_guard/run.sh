#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
  printf 'Usage: sh action_logger_audio/run.sh OUTPUT_DIRECTORY\n' >&2
  exit 2
fi
out=$1
ref=${FX_REFERENCE_DIR:-tests/fx_routing/reference}
mkdir -p "$out"
# Reuse the editor fixture's typed UI and guarded unrelated objects, but remove
# its ActionLogger double. The real logger, Action, and Clip state are linked.
awk '
  /^\/\/ This is deliberately not the firmware ActionLogger/ { omit = 1 }
  /^MenuPermission MenuItem::checkPermissionToBeginSession/ { omit = 0 }
  !omit { print }
' "$ref/editor_audio/stubs.cpp" > "$out/real-logger-ui.cpp"
awk '
  /^namespace AudioEngine \{/ { print; print "extern void (*fxDuringManagerRoutine)();"; print "void routineWithClusterLoading(bool) { if (fxDuringManagerRoutine) fxDuringManagerRoutine(); }"; skip=1; next }
  skip && /^\}/ { skip=0; next }
  !skip { print }
' "$ref/action_logger_audio/stubs.cpp" > "$out/manager-services.cpp"
sed \
  -e 's|"$ref/editor_audio/probe.cpp"|"$ref/manager_guard/probe.cpp"|' \
  -e 's|"$ref/editor_audio/stubs.cpp"|"$out/real-logger-ui.cpp" "$out/manager-services.cpp" "$ref/manager_guard/array_stubs.cpp" "$ref/overdub_failure/stubs.cpp" "$audio/model/action/action_logger.cpp" "$audio/model/action/action_clip_state.cpp" "$audio/model/song/clip_iterators.cpp" src/deluge/model/action/action.cpp src/deluge/model/consequence/consequence_clip_existence.cpp|' \
  -e 's|sh "$out/runner.sh" "$out"|sh "$ref/manager_guard/filter.sh" "$out" "$ref"; sh "$out/real-logger-link.sh" "$out"|' \
  "$ref/editor_audio/run.sh" > "$out/real-logger-runner.sh"
sh "$out/real-logger-runner.sh" "$out"
