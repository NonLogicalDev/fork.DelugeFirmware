#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
	printf 'Usage: sh run_routing_action_pin_host.sh OUTPUT_DIRECTORY\n' >&2
	exit 2
fi
out=$1
fixture=${FX_ACTION_FIXTURE_DIR:-tests/fx_routing/action_snapshot}
scratch=${FX_ACTION_SCRATCH_DIR:-src/deluge}
mkdir -p "$out"
{
	sed -n '1,/PIN_BODY/p' "$fixture/routing_action_pin_host.cpp" | sed '$d'
	sed -n '/^bool ActionLogger::pinRoutingActionLocked(/,/^bool ActionLogger::routingClipSnapshotMatches(/p' "$scratch/model/action/action_logger.cpp" | sed '$d'
	sed -n '/END_PIN_BODY/,$p' "$fixture/routing_action_pin_host.cpp" | sed '1d'
} | "${CXX:-c++}" -std=c++23 -Wall -Wextra -Werror -x c++ - -o "$out/routing-action-pin-host"
"$out/routing-action-pin-host"
