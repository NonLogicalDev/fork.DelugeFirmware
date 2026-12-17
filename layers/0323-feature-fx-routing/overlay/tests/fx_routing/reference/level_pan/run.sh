#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then printf 'Usage: sh level_pan/run.sh OUTPUT_DIRECTORY\n' >&2; exit 2; fi
out=$1
reference=${FX_REFERENCE_DIR:-tests/fx_routing/reference}
sh "$reference/shared_stage/run.sh" "$out"
c++ -std=c++23 -O2 "$reference/level_pan/compare.cpp" -o "$out/compare-level-pan"
for track in audio kit; do
	if [ "$track" = kit ]; then mode=kit-fixed; else mode=fixed; fi
	for change in base pan volume; do
		if [ "$change" = base ]; then selected=$mode; else selected="$mode-$change"; fi
		"$out/render-shared-stage" "$out/$track-$change.raw" "$selected"
	done
	"$out/compare-level-pan" "$out/$track-base.raw" "$out/$track-pan.raw" "$out/$track-volume.raw"
done
