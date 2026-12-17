# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
"""Unmuting a reverb cable must not alter the serial dry path or recorder."""
from pathlib import Path
import sys

steady, transition = (Path(name).read_bytes() for name in sys.argv[1:])
frames = 8192
block_bytes = 64 * 12
assert len(steady) == len(transition) == frames * 20
for block in range(frames // 64):
    start = block * block_bytes
    assert steady[start : start + 512] == transition[start : start + 512]
    if block == 0:
        assert transition[start + 512 : start + block_bytes] == bytes(256)
    if block >= 3:
        assert steady[start + 512 : start + block_bytes] == transition[start + 512 : start + block_bytes]
assert steady[frames * 12 :] == transition[frames * 12 :]
print("Live reverb unmute leaves dry audio and recording unchanged")
