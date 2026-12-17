#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
	printf 'Usage: sh run_song_backup_reentry_hazard.sh OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
out=$1
fixture=${FX_ACTION_FIXTURE_DIR:-tests/fx_routing/action_snapshot}
scratch=${FX_ACTION_SCRATCH_DIR:-src/deluge}
mkdir -p "$out"
{
	sed -n '1,/SONG_BODY/p' "$fixture/song_backup_reentry_hazard.cpp" | sed '$d'
	sed -n '/^void Song::deleteBackedUpParamManagersForClip(/,/^void Song::deleteBackedUpParamManagersForModControllable(/p' "$scratch/model/song/song.cpp" | sed '$d' | sed 's/(uint32_t)modControllable/(uintptr_t)modControllable/g'
	sed -n '/END_SONG_BODY/,$p' "$fixture/song_backup_reentry_hazard.cpp" | sed '1d'
} | "${CXX:-c++}" -std=c++23 -g -x c++ - -o "$out/song-backup-reentry-hazard"
"$out/song-backup-reentry-hazard"
