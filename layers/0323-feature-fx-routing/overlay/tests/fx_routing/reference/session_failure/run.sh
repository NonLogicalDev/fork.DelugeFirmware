#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
  printf 'Usage: sh action_logger_audio/run.sh OUTPUT_DIRECTORY\n' >&2
  exit 2
fi
out=$1
ref=${FX_REFERENCE_DIR:-tests/fx_routing/reference}
audio=${FX_AUDIO_SOURCE_DIR:-src/deluge}
mkdir -p "$out"
mkdir -p "$out/mocks/gui/views"
sed 's/^private:/public:/' src/deluge/gui/views/session_view.h > "$out/mocks/gui/views/session_view.h"
awk -f "$ref/session_failure/extract.awk" "$audio/gui/views/session_view.cpp" > "$out/session-extracted.cpp"
sed -e 's/DEF_STACK_STRING_BUF(newName, source->name.getLength() + 2)/DEF_STACK_STRING_BUF(newName, 256)/' \
    -e 's/OutputType toCreate = context_menu::clip_settings::newClipType.toCreate;/OutputType toCreate = OutputType::AUDIO; \/\/ Host fixture: simulated menu choice./' \
    -e '/^using namespace gui;/a\
extern void fxObserveOutputAccess(Output*);' \
    -e 's/if (auto\* output = find(); output \&\&/if (auto* output = find()) fxObserveOutputAccess(output); if (auto* output = find(); output \&\&/' \
    "$out/session-extracted.cpp" > "$out/session-host.cpp"
# Reuse the editor fixture's typed UI and guarded unrelated objects, but remove
# its ActionLogger double. The real logger, Action, and Clip state are linked.
awk '
  /^\/\/ This is deliberately not the firmware ActionLogger/ { omit = 1 }
  /^MenuPermission MenuItem::checkPermissionToBeginSession/ { omit = 0 }
  !omit { print }
' "$ref/editor_audio/stubs.cpp" | sed 's/GUARDED_OBJECT(sessionView)//g' > "$out/real-logger-ui.cpp"
awk '
  /^namespace AudioEngine \{/ { print; print "extern void (*fxDuringManagerRoutine)();"; print "void routineWithClusterLoading(bool) { if (fxDuringManagerRoutine) fxDuringManagerRoutine(); }"; skip=1; next }
  skip && /^\}/ { skip=0; next }
  !skip { print }
' "$ref/action_logger_audio/stubs.cpp" > "$out/manager-services.cpp"
sed \
  -e 's|"$ref/editor_audio/probe.cpp"|"$ref/session_failure/probe.cpp"|' \
  -e 's|"$ref/editor_audio/stubs.cpp"|"$out/real-logger-ui.cpp" "$out/manager-services.cpp" "$ref/session_failure/array_stubs.cpp" "$ref/session_failure/stubs.cpp" "$out/session-host.cpp" "$audio/model/action/action_logger.cpp" "$audio/model/action/action_clip_state.cpp" "$audio/model/song/clip_iterators.cpp" src/deluge/model/action/action.cpp src/deluge/model/consequence/consequence_clip_existence.cpp|' \
  -e 's|sh "$out/runner.sh" "$out"|sh "$ref/session_failure/filter.sh" "$out" "$ref"; sh "$out/real-logger-link.sh" "$out"|' \
  "$ref/editor_audio/run.sh" > "$out/real-logger-runner.sh"
sh "$out/real-logger-runner.sh" "$out"
"$out/clip-public-play"
FX_SESSION_REMOVE=1 "$out/clip-public-play"
