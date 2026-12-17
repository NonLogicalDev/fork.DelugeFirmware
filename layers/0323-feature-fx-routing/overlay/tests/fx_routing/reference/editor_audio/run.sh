#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
  printf 'Usage: sh editor_audio/run.sh OUTPUT_DIRECTORY\n' >&2
  exit 2
fi
out=$1
ref=${FX_REFERENCE_DIR:-tests/fx_routing/reference}
nav_flags=
if [ "${FX_MENU_NAVIGATION_TEST:-0}" = 1 ]; then nav_flags=-DFX_MENU_NAVIGATION_TEST; fi
if [ "${FX_CATEGORY_NAVIGATION_TEST:-0}" = 1 ]; then nav_flags="$nav_flags -DFX_CATEGORY_NAVIGATION_TEST"; fi
if [ "${FX_PAD_MOVEMENT_TEST:-0}" = 1 ]; then nav_flags="$nav_flags -DFX_PAD_MOVEMENT_TEST"; fi
if [ "${FX_CABLE_HIGHLIGHT_TEST:-0}" = 1 ]; then nav_flags="$nav_flags -DFX_CABLE_HIGHLIGHT_TEST"; fi
if [ "${FX_CABLE_BACK_TEST:-0}" = 1 ]; then nav_flags="$nav_flags -DFX_CABLE_BACK_TEST"; fi
mkdir -p "$out"
# Reuse the playback fixture's host adaptations. Replace only its entry point,
# protected editor object and deliberate editor trap; keep every other guard.
sed -e '/unsigned char fxRoutingEditor\[/d' \
    -e 's/ || mprotect(fxRoutingEditor, 16384, PROT_NONE)//' \
    -e 's/extern "C" void ENTER_CRITICAL_SECTION() {}/extern uint32_t fx_test_allocations, fx_test_deallocations; static unsigned depth, allocBefore, freeBefore; extern "C" void ENTER_CRITICAL_SECTION() { if (depth++ == 0) { allocBefore = fx_test_allocations; freeBefore = fx_test_deallocations; } }/' \
    -e 's/extern "C" void EXIT_CRITICAL_SECTION() {}/extern "C" void EXIT_CRITICAL_SECTION() { if (!depth || (--depth == 0 \&\& (allocBefore != fx_test_allocations || freeBefore != fx_test_deallocations))) std::abort(); }/' \
    "$ref/clip_playback/core_services.cpp" > "$out/editor-core-services.cpp"
sed -e '/public_fail_19/d' -e '/public_fail_42/d' -e '/ClipArray::ensureEnoughSpaceAllocated/d' \
    "$ref/clip_playback/clip_traps.cpp" > "$out/editor-clip-traps.cpp"
sed '/monitor_fail_29/d' "$ref/monitor/public_extra_traps.cpp" > "$out/editor-extra-traps.cpp"
sed -e '/track_fail_11/d' -e '/track_fail_13/d' "$ref/monitor/extra_traps.cpp" > "$out/editor-l10n-traps.cpp"
sed -e '/uint8_t actionLogger\[/d' -e '/uint8_t display\[/d' \
    -e '/if (mprotect(actionLogger/d' -e '/|| mprotect(display/d' \
    -e 's/|| mprotect(view/if (mprotect(view/' \
    "$ref/monitor/public_host.cpp" > "$out/editor-public-host.cpp"
sed 's|#include "clip.h"|#include "model/clip/clip.h"|' \
  src/deluge/model/clip/audio_clip.cpp > "$out/editor-audio-clip.cpp"
awk '
  /^# Both guards must fail/ { exit }
  { print }
' "$ref/clip_playback/run.sh" | sed \
  -e "s|-std=c++23|-std=c++23 $nav_flags|" \
  -e 's|"$ref/clip_playback/render.cpp"|"$ref/editor_audio/probe.cpp" "$ref/editor_audio/stubs.cpp" "${FX_EDITOR_SOURCE:-$routing/gui/ui/fx_routing_editor.cpp}" "$audio/model/consequence/consequence_fx_routing.cpp" src/deluge/model/consequence/consequence.cpp|' \
  -e 's|-I "$routing" -I "$audio"|-I "$audio" -I "$routing"|' \
  -e 's|"$ref/clip_playback/core_services.cpp"|"$out/editor-core-services.cpp"|' \
  -e 's|"$ref/clip_playback/clip_traps.cpp"|"$out/editor-clip-traps.cpp"|' \
  -e 's|"$ref/monitor/public_host.cpp"|"$out/editor-public-host.cpp"|' \
  -e 's|"$ref/monitor/public_extra_traps.cpp"|"$out/editor-extra-traps.cpp"|' \
  -e 's|"$ref/monitor/extra_traps.cpp"|"$out/editor-l10n-traps.cpp"|' \
  -e 's|src/deluge/model/clip/audio_clip.cpp src/deluge/model/clip/clip.cpp|"$out/editor-audio-clip.cpp" "$audio/model/clip/clip.cpp" "$audio/model/clip/clip_array.cpp"|' \
  -e 's|src/deluge/model/song/song.cpp >|"$audio/model/song/song.cpp" >|' > "$out/runner.sh"
sh "$out/runner.sh" "$out"
"$out/clip-public-play"
