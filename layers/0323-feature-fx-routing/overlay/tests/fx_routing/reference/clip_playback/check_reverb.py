# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
"""Compare dry output, recorder and the independent reverb branch."""
from pathlib import Path
import struct
import sys

active, muted, transition = (Path(name).read_bytes() for name in sys.argv[1:])
block_bytes = 64 * 12
blocks = 8192 // 64
assert all(len(data) == 8192 * 20 for data in (active, muted, transition))
changed_reverb = 0
for block in range(blocks):
    start = block * block_bytes
    dry = slice(start, start + 64 * 8)
    wet = slice(start + 64 * 8, start + block_bytes)
    assert active[dry] == muted[dry], f"dry output changed at block {block}"
    a = struct.unpack("<64i", active[wet])
    m = struct.unpack("<64i", muted[wet])
    assert not any(m), f"muted explicit reverb leaked at block {block}"
    changed_reverb += sum(x != y for x, y in zip(a, m))
    if block >= 4:
        assert active[start : start + block_bytes] == transition[start : start + block_bytes], block
assert changed_reverb > 0, "the reverb branch did not change the shared bus"
assert active[blocks * block_bytes :] == muted[blocks * block_bytes :], "recording tap changed"
print(f"Reverb cable changes {changed_reverb} bus samples without changing dry output or the recorder")
