#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
	printf 'Usage: sh run_snapshot_hazard.sh OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
out=$1
fixture=${FX_ACTION_FIXTURE_DIR:-tests/fx_routing/action_snapshot}
source_file=${FX_ACTION_LOGGER_SOURCE:-src/deluge/model/action/action_logger.cpp}
mkdir -p "$out"
# Compile the exact current block between small stand-ins; no firmware source
# or checked-in test source is rewritten by this diagnostic.
{
	sed -n '1,/SNAPSHOT_BODY/p' "$fixture/snapshot_hazard.cpp" | sed '$d'
	sed -n '/void\* actionMemory = routingConsequence/,/newAction->numClipStates = numClips;/p' "$source_file"
	sed -n '/END_SNAPSHOT_BODY/,$p' "$fixture/snapshot_hazard.cpp" | sed '1d'
} | "${CXX:-c++}" -std=c++23 -Wall -Wextra -Werror -x c++ - -o "$out/snapshot-hazard"
"$out/snapshot-hazard"
