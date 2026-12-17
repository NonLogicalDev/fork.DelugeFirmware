#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
	printf 'Usage: sh run_routing_song_lifetime.sh OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
out=$1
fixture=${FX_ACTION_FIXTURE_DIR:-tests/fx_routing/action_snapshot}
scratch=${FX_ACTION_SCRATCH_DIR:-src/deluge}
mkdir -p "$out"
"${CXX:-c++}" -std=c++23 -Wall -Wextra -Werror -I "$scratch" \
	"$fixture/test_routing_song_lifetime.cpp" -o "$out/routing-song-lifetime"
"$out/routing-song-lifetime"
