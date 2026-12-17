#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.11"
# ///
"""Compile one scratch Action snapshot source with the projection's ARM flags."""
import json
import shlex
import subprocess
import sys
from pathlib import Path

root = Path.cwd()
projection = root / "build/fx-routing-final8"
scratch = root / "build/checks/fx-lazy-source/src/deluge"
overlay = root / "layers/0323-feature-fx-routing/overlay/src/deluge"
source = {
    "song": "model/song/song.cpp",
    "kit": "model/instrument/kit.cpp",
    "clip_array": "model/clip/clip_array.cpp",
    "clip": "model/clip/clip.cpp",
    "clip_iterators": "model/song/clip_iterators.cpp",
    "action_logger": "model/action/action_logger.cpp",
    "routing_consequence": "model/consequence/consequence_fx_routing.cpp",
    "deluge": "deluge.cpp",
    "playback_handler": "playback/playback_handler.cpp",
}[sys.argv[1]]
entries = json.loads((projection / "build/compile_commands.json").read_text())
entry = next(x for x in entries if x["file"].endswith("/" + source) and "/Release/" in x["command"])
command = shlex.split(entry["command"])
command[command.index("-c") + 1] = str(scratch / source)
command[command.index("-o") + 1] = str(root / "build/checks/fx-lazy-arm" / f"routing-{sys.argv[1]}.o")
command[1:1] = [f"-I{scratch}", f"-I{scratch.parent}", f"-I{overlay}"]
command.extend(["-fno-lto", "-fstack-usage"])
subprocess.run(command, cwd=entry["directory"], check=True)
