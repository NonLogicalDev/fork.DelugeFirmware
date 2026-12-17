#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
	printf 'Usage: sh run_routing_action_prepare_host.sh OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
out=$1
fixture=${FX_ACTION_FIXTURE_DIR:-tests/fx_routing/action_snapshot}
scratch=${FX_ACTION_SCRATCH_DIR:-src/deluge}
mkdir -p "$out"
{
	sed -n '1,/PREPARE_BODY/p' "$fixture/routing_action_prepare_host.cpp" | sed '$d'
	sed -n '/^Action\* ActionLogger::prepareRoutingAction(/,/^void ActionLogger::commitRoutingAction(/p' "$scratch/model/action/action_logger.cpp" | sed '$d'
	sed -n '/^bool ActionLogger::routingClipSnapshotMatches(/,/^void ActionLogger::deleteLastActionIfEmpty(/p' "$scratch/model/action/action_logger.cpp" | sed '$d'
	sed -n '/END_PREPARE_BODY/,$p' "$fixture/routing_action_prepare_host.cpp" | sed '1d'
} | "${CXX:-c++}" -std=c++23 -Wall -Wextra -Werror -I "$scratch" -I src -I src/deluge \
	-x c++ - -o "$out/routing-action-prepare-host"
"$out/routing-action-prepare-host"
