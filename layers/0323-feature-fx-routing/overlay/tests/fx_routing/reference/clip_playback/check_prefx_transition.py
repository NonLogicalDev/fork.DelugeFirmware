# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
"""A live pre-FX route must settle to the same result as the established route."""
from pathlib import Path
import sys

steady, transition = (Path(name).read_bytes() for name in sys.argv[1:])
block_bytes = 64 * 12
frames = 8192
assert len(steady) == len(transition) == frames * 20
settled_block = 32
assert steady[settled_block * block_bytes : frames * 12] == transition[settled_block * block_bytes : frames * 12]
assert steady[frames * 12 + settled_block * 64 * 8 :] == transition[frames * 12 + settled_block * 64 * 8 :]
print("Pre-FX topology transition settles to the established route")
