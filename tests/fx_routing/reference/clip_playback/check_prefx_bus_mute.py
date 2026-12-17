# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
"""Muting the explicit reverb cable must not affect dry audio or recording."""
from pathlib import Path
import sys

active, muted = (Path(name).read_bytes() for name in sys.argv[1:])
frames = len(active) // 20
block_bytes = 64 * 12
assert len(active) == len(muted) == frames * 20
assert frames % 64 == 0
for block in range(frames // 64):
    start = block * block_bytes
    assert active[start : start + 512] == muted[start : start + 512]
    assert muted[start + 512 : start + block_bytes] == bytes(256)
assert active[frames * 12 :] == muted[frames * 12 :]
print("Muting the reverb cable leaves dry audio and recording unchanged")
