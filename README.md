# Deluge Firmware layers

**Upstream base:** [v1.3.0](https://github.com/SynthstromAudible/DelugeFirmware/releases/tag/v1.3.0) · [156500e7](https://github.com/SynthstromAudible/DelugeFirmware/commit/156500e7c4b756840bd4b116e70a3b27c27d64bb) · November 3, 2026 (commit date)

This branch defines a customized Deluge Community Firmware using ordered [layerctl](https://github.com/bracesdev/layerctl)
layers. The [main branch](https://github.com/NonLogicalDev/fork.DelugeFirmware/tree/main) contains the projected
firmware source. The base layer imports the pinned upstream source, normalizes Korg directory casing, and adds a local
Nix build environment. Other layers add firmware features and fixes.

## Feature highlights

- [Keyboard chords](DEVIATIONS.md#3-keyboard-view-exact-chord-recognition) and [the latest held note](DEVIATIONS.md#4-keyboard-view-chord-and-latest-physical-note-display) in Keyboard View.
- [Kit creation and reuse](DEVIATIONS.md#5-kit-sample-creation-entry-and-reuse), with improved [Manual Slicer controls](DEVIATIONS.md#6-manual-slicer-positioning-and-preview-stop).
- An emergency [Panic action](DEVIATIONS.md#9-panic-action) and [copy and paste for Kit rows](DEVIATIONS.md#10-copy-paste-and-reorder-a-kit-sound-drum-row).
- [MIDI sustain pedal support](DEVIATIONS.md#11-optional-incoming-midi-sustain-pedal) and [externally stepped MIDI clips](DEVIATIONS.md#23-externally-stepped-midi-clips).
- [OLED waveform displays](DEVIATIONS.md#17-oled-sample-editing-waveform-companions), a [clip progress ruler](DEVIATIONS.md#18-oled-clip-timeline-ruler), and [recoverable Audio Clip start editing](DEVIATIONS.md#20-recoverable-audio-clip-start-editing).
- [Velocity Drums profiles](DEVIATIONS.md#22-velocity-drums-velocity-profiles), [Kit choke groups](DEVIATIONS.md#27-kit-sound-drum-choke-groups), and [fine envelope time controls](DEVIATIONS.md#30-fine-envelope-time-controls).

See [CHANGELOG.md](CHANGELOG.md) for fork changes, [DEVIATIONS.md](DEVIATIONS.md) for detailed behavior, and the [keybinding catalog](keybindings/README.md) for the control reference.

## Create a firmware workspace

Install Perl and [layerctl](https://github.com/bracesdev/layerctl), configure your Git author and committer identity, and ensure SSH access to GitHub. From this repository, run:

```sh
layerctl projection create firmware --worktree /path/to/new-firmware-workspace
layerctl check
```

The workspace path must not already exist. The base clone prepares the casing fix in Git before writing files, so the workspace can be created on a case-insensitive filesystem.

## Build locally

The included Nix environment targets Apple Silicon macOS. From the firmware workspace, run:

```sh
nix develop path:./.nix
DBT_NO_SYNC=1 ./dbt build Release
```

The build produces `build/Release/deluge.bin`. The workspace’s `.nix/README.md` describes the toolchain, compiler cache, and build configuration.

## Work with layers

Each directory in `layers/` contains a `layer.toml` defining its dependencies, commit message, and operations. Layerctl applies enabled layers in numbered order. Use a conventional commit subject and wrap message bodies to a 90-character target.

The source import is `0000-init`. Bugfixes use `01xx-bugfix-*`, shared foundations use `02xx-foundation-*`, and
features use `03xx-feature-*`. `9999-final` copies the root `DEVIATIONS.md` into the projected source and adds links to
the development branch. Upstream bug fixes belong in bugfix layers. Fix a defect introduced by a local layer in that
layer. Use overlays for newly added files and patches for changes to existing files.

To make a change, create a projection through the relevant layer, commit the edit in that workspace, and use `layerctl layer add` or `layerctl layer refresh`. The [layerctl authoring walkthrough](https://github.com/bracesdev/layerctl/tree/main/skills/layerctl) covers editing, refresh, conflict recovery, and cleanup. `provenance.json` records source commit metadata, and [project plans](docs/plans/README.md) track repository work.

## Layer graph

Arrows point from prerequisites to dependent layers; colors identify the main firmware area each layer changes. To update the graph, run `layerctl graph --format mermaid` and preserve the area color assignments below.

```mermaid
flowchart LR
  n0["0000-init"]
  n1["0100-bugfix-augmented-chord"]
  n2["0101-bugfix-fix-repeated-audio-looper-recording"]
  n3["0102-bugfix-keep-waveform-rendering-valid-for-long-samples"]
  n4["0103-bugfix-reject-unsupported-song-compatibility-versions"]
  n5["0104-bugfix-slicer-playhead"]
  n6["0200-foundation-pulse-width-precision"]
  n7["0201-foundation-add-precise-envelope-time-controls"]
  n8["0202-foundation-action-history-safety"]
  n9["0203-foundation-local-save-schema"]
  n10["0300-feature-add-keyboard-view-chord-detection"]
  n11["0301-feature-add-manual-slicer-kit-creation-option"]
  n12["0302-feature-improve-manual-slicer-controls"]
  n13["0303-feature-add-panic-action"]
  n14["0304-feature-copy-and-paste-kit-rows"]
  n15["0305-feature-reuse-a-kit-from-manual-slice"]
  n16["0306-feature-make-kit-row-reordering-undoable"]
  n17["0307-feature-add-midi-sustain-pedal-feature-flag"]
  n18["0308-feature-add-song-grid-track-column-glow"]
  n19["0309-feature-synchronize-grid-and-audio-clip-colors"]
  n20["0310-feature-add-efficient-oled-waveform-displays"]
  n21["0311-feature-add-compact-oled-clip-progress-ruler"]
  n22["0312-feature-audition-current-waveform-editor-kit-row"]
  n23["0313-feature-add-recoverable-audio-clip-start-editing"]
  n24["0314-feature-improve-waveform-editor-entry-and-bound-selection"]
  n25["0315-feature-add-velocity-drums-velocity-profiles"]
  n26["0316-feature-add-external-step-midi-clips"]
  n27["0317-feature-make-preview-only-note-input-release-order-safe"]
  n28["0318-feature-improve-waveform-playhead-visibility"]
  n29["0319-feature-add-kit-choke-groups"]
  n30["0320-feature-add-shared-song-scale-menu"]
  n31["0321-feature-drum-synthesis"]
  n32["9999-final"]
  n0 --> n1
  n0 --> n2
  n0 --> n3
  n0 --> n4
  n0 --> n5
  n0 --> n6
  n6 --> n7
  n0 --> n8
  n4 --> n9
  n1 --> n10
  n6 --> n11
  n11 --> n12
  n6 --> n13
  n6 --> n14
  n5 --> n15
  n12 --> n15
  n11 --> n15
  n6 --> n16
  n8 --> n16
  n6 --> n17
  n6 --> n18
  n6 --> n19
  n15 --> n20
  n3 --> n20
  n6 --> n21
  n6 --> n22
  n16 --> n23
  n21 --> n23
  n22 --> n24
  n6 --> n25
  n17 --> n26
  n9 --> n26
  n10 --> n27
  n23 --> n28
  n24 --> n28
  n15 --> n28
  n14 --> n29
  n22 --> n29
  n26 --> n29
  n23 --> n30
  n30 --> n31
  n31 --> n32
  classDef foundation fill:#e5e7eb,stroke:#4b5563,color:#111827
  classDef keyboard fill:#ede9fe,stroke:#6d28d9,color:#111827
  classDef slicer fill:#ffedd5,stroke:#c2410c,color:#111827
  classDef waveform fill:#ccfbf1,stroke:#0f766e,color:#111827
  classDef song fill:#dbeafe,stroke:#1d4ed8,color:#111827
  classDef control fill:#dcfce7,stroke:#15803d,color:#111827
  classDef sound fill:#fce7f3,stroke:#be185d,color:#111827
  class n0,n4,n6,n8,n9,n32 foundation
  class n1,n10,n27,n30 keyboard
  class n11,n12,n14,n15,n16,n29 slicer
  class n2,n3,n5,n20,n21,n22,n23,n24,n28 waveform
  class n18,n19 song
  class n13,n17,n26 control
  class n7,n25,n31 sound
```

Firmware area colors:

```mermaid
flowchart LR
  legend_foundation["Foundation"]
  legend_keyboard["Keyboard and scales"]
  legend_slicer["Slicer and Kit"]
  legend_waveform["Audio and waveforms"]
  legend_song["Song and arrangement"]
  legend_control["Playback and MIDI"]
  legend_sound["Sound and expression"]
  legend_foundation ~~~ legend_keyboard ~~~ legend_slicer ~~~ legend_waveform ~~~ legend_song ~~~ legend_control ~~~ legend_sound
  classDef foundation fill:#e5e7eb,stroke:#4b5563,color:#111827
  class legend_foundation foundation
  classDef keyboard fill:#ede9fe,stroke:#6d28d9,color:#111827
  class legend_keyboard keyboard
  classDef slicer fill:#ffedd5,stroke:#c2410c,color:#111827
  class legend_slicer slicer
  classDef waveform fill:#ccfbf1,stroke:#0f766e,color:#111827
  class legend_waveform waveform
  classDef song fill:#dbeafe,stroke:#1d4ed8,color:#111827
  class legend_song song
  classDef control fill:#dcfce7,stroke:#15803d,color:#111827
  class legend_control control
  classDef sound fill:#fce7f3,stroke:#be185d,color:#111827
  class legend_sound sound
```

## License

The firmware patches and included [LICENSE](LICENSE) retain their source license and attribution recorded in `provenance.json`.
