# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
"""Muting Grain's extra cable changes reverb but not dry or recorder output."""
from pathlib import Path
import sys

active, muted = (Path(name).read_bytes() for name in sys.argv[1:])
frames = len(active) // 20
assert len(active) == len(muted) == frames * 20 and frames % 64 == 0
changed = False
for block in range(frames // 64):
    start = block * 768
    assert active[start : start + 512] == muted[start : start + 512]
    changed |= active[start + 512 : start + 768] != muted[start + 512 : start + 768]
assert active[frames * 12 :] == muted[frames * 12 :]
assert changed, "muting Grain's cable did not change reverb"
print("Muting Grain's extra cable changes reverb only")
