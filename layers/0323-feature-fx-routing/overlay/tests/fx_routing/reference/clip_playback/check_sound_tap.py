# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
"""Check an output tap (Sound or no Recorder) against the fixed Audio chain."""
from pathlib import Path
import sys

fixed, graph = (Path(name).read_bytes() for name in sys.argv[1:])
frames = 131072
block = 64
mix_size = frames * 12  # stereo track and mono reverb, then the separate stereo capture
assert len(fixed) == len(graph) == frames * 20
assert fixed[:mix_size] == graph[:mix_size], "Track output or reverb changed"
output = b"".join(graph[i:i + block * 8] for i in range(0, mix_size, block * 12))
assert graph[mix_size:] == output, "Expected recording from Output"
assert fixed[mix_size:] != output, "The fixture must distinguish pre-fader and output taps"
print(f"{sys.argv[2]}: track and reverb match. Graph records Output; fixed Audio records before the fader.")
