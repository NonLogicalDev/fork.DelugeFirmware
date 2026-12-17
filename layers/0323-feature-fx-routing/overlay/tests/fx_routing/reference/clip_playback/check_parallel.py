#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.11"
# ///
"""Check that summing a dry and a real Mod FX branch does not change either branch's gain."""
from array import array
from pathlib import Path
import sys

paths = [Path(path) for path in sys.argv[1:]]
if len(paths) != 3:
    raise SystemExit("usage: check_parallel.py DRY WET PARALLEL")
if array("i").itemsize != 4 or sys.byteorder != "little":
    raise SystemExit("reference requires little-endian 32-bit signed samples")
streams = []
for path in paths:
    data = array("i")
    data.frombytes(path.read_bytes())
    streams.append(data)
if len({len(data) for data in streams}) != 1:
    raise SystemExit("reference lengths differ")
dry, wet, parallel = streams
maximum = 0
for a, b, actual in zip(dry, wet, parallel, strict=True):
    expected = max(-(1 << 31), min((1 << 31) - 1, a + b))
    maximum = max(maximum, abs(actual - expected))
print(f"maximum parallel-mix error: {maximum}")
# The track's fixed-point gain and recorder tap round each separately rendered branch.
# Allow 64 Q31 units (less than 0.000003% of full scale) for those rounding differences.
if maximum > 64:
    raise SystemExit("parallel output differs from the sum of its branches")
