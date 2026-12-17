#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
	printf 'Usage: sh run_routing_snapshot_epoch.sh OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
out=$1
fixture=${FX_ACTION_FIXTURE_DIR:-tests/fx_routing/action_snapshot}
scratch=${FX_ACTION_SCRATCH_DIR:-src/deluge}
mkdir -p "$out"
"${CXX:-c++}" -std=c++23 -Wall -Wextra -Werror -I "$scratch" -I src -I src/deluge \
	"$fixture/test_routing_snapshot_epoch.cpp" -o "$out/routing-snapshot-epoch"
"$out/routing-snapshot-epoch"
