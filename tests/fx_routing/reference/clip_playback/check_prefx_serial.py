# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
"""Report differences against the fixed path; this is not an equivalence assertion."""
from pathlib import Path
import struct
import sys

fixed, serial = (Path(name).read_bytes() for name in sys.argv[1:])
frames = len(fixed) // 20
assert len(fixed) == len(serial) == frames * 20 and frames % 64 == 0
peak_audio = peak_reverb = peak_recorder = 0
for block in range(frames // 64):
    offset = block * 64 * 12
    a = struct.unpack_from("<128i", fixed, offset)
    b = struct.unpack_from("<128i", serial, offset)
    peak_audio = max(peak_audio, *(abs(x - y) for x, y in zip(a, b)))
    a = struct.unpack_from("<64i", fixed, offset + 512)
    b = struct.unpack_from("<64i", serial, offset + 512)
    peak_reverb = max(peak_reverb, *(abs(x - y) for x, y in zip(a, b)))
offset = frames * 12
a = struct.unpack_from(f"<{frames * 2}i", fixed, offset)
b = struct.unpack_from(f"<{frames * 2}i", serial, offset)
peak_recorder = max(abs(x - y) for x, y in zip(a, b))
print(f"Fixed vs serial peak Q31 difference: output={peak_audio}, reverb={peak_reverb}, recorder={peak_recorder}")
