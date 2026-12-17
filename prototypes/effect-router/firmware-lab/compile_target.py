#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.11"
# ///
import json
import os
import shlex
import subprocess
from pathlib import Path

root = Path.cwd()
projection = Path(os.environ.get("FX_PROJECTION_DIR", root / "build/fx-routing-final8"))
scratch = Path(os.environ["FX_PRESET_LAB_DIR"])
stage = Path(os.environ["FX_ROUTING_SOURCE_DIR"])
overlay = root / "layers/0323-feature-fx-routing/overlay/src/deluge"
source = Path(os.environ.get("FX_LAZY_SOURCE_DIR", root / "build/checks/fx-lazy-source/src/deluge"))
commands = json.loads((projection / "build/compile_commands.json").read_text())
entry = next(item for item in commands if item["file"].endswith("/processing/audio_output.cpp") and "/Release/" in item["command"])
command = shlex.split(entry["command"])
command[command.index("-o") + 1] = str(scratch / "preset-target.o")
command[command.index("-c") + 1] = str(scratch / "fx_graph_preset_ui.cpp")
command[1:1] = [f"-I{scratch}", f"-I{stage}", f"-I{overlay}", f"-I{source}", f"-I{source.parent}"]
command += ["-fno-lto", "-fstack-usage"]
subprocess.run(command, cwd=entry["directory"], check=True)
command[command.index("-o") + 1] = str(scratch / "preset-params-target.o")
command[command.index("-c") + 1] = str(scratch / "instantiate.cpp")
subprocess.run(command, cwd=entry["directory"], check=True)
