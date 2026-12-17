# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
"""Grain's extra bus cable changes reverb, not dry output or the recorder."""
from pathlib import Path
import struct
import sys

disconnected, connected, transition = (Path(name).read_bytes() for name in sys.argv[1:])
frames = 131072
block_bytes = 64 * 12
blocks = frames // 64
assert len(disconnected) == len(connected) == len(transition) == frames * 20
changed = 0
for block in range(blocks):
    start = block * block_bytes
    assert disconnected[start : start + 512] == connected[start : start + 512]
    dry = struct.unpack("<64i", disconnected[start + 512 : start + block_bytes])
    wet = struct.unpack("<64i", connected[start + 512 : start + block_bytes])
    changed += sum(a != b for a, b in zip(dry, wet))
    assert transition[start : start + 512] == connected[start : start + 512]
    if block < 1400:
        assert transition[start : start + block_bytes] == disconnected[start : start + block_bytes]
    if block >= 1402:
        assert transition[start : start + block_bytes] == connected[start : start + block_bytes]
assert changed > 0, "Grain's reverb cable produced no signal"
assert disconnected[blocks * block_bytes :] == connected[blocks * block_bytes :]
assert transition[blocks * block_bytes :] == connected[blocks * block_bytes :]
print(f"Grain's reverb cable changed {changed} bus samples without changing dry output or recording")
print("Unmuting the Grain cable during active playback settles to the same reverb signal")
