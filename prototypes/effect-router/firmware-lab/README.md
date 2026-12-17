# FX Graph preset staging

This is an experimental prototype, not a feature-layer implementation or a usable firmware build. The existing routing
layer already has an `FXROUTING` browser and Load / Save As actions. It currently saves graph topology only; it does
not capture the shared effect values or static settings. Its reader also assumes the Audio domain.

The staged browser retains the native preset folder, names, and save/load UI. It accepts an explicit target domain and
keeps the browser open if publication fails. Its portable envelope holds the graph and per-module signed values. The
staged native mapping captures current AutoParam values and static Delay, Stutter, saturation, Mod FX and filter
settings. The caller must prepare and publish the graph and all of those settings together; that integration is not
implemented here. The codec checks each field and requires a caller to validate that all mandatory fields are present.

Presets do not contain Clip or Kit-row automation. Native shared effect parameters keep their existing automation lanes,
which continue to control the same parameters after loading a preset. Loading applies the preset values and settings;
active automation can then change the corresponding parameter as the Clip plays. Independent graph-module controls need
fresh instance identities on load so unrelated old automation is not assigned to a new module. Their lanes remain in
the Clip or row and must not be deleted by preset loading.

The existing Reverb Bus is Song-wide. A track preset stores its local Reverb Send amount and routing, but it must not
capture or change shared room size, damping, model, pan or other Song reverb settings. A future independent graph Reverb
module would own and save its own settings.

## Run the checks

From the repository root, run `sh prototypes/effect-router/firmware-lab/run_all.sh`. The script creates a new directory
under the ignored `build/checks/` directory and leaves its logs there. It needs `uv`, `clang++`, `patch`, the configured
ARM toolchain and these existing unprojected trees:

- `build/fx-routing-final8`, with its generated host dependencies and ARM compile commands.
- `build/checks/control-eq-stage`, containing the combined graph and renderer draft.
- `build/checks/fx-lazy-source/src/deluge`, containing the Sound and Audio draft sources used by the fixtures.
- `build/checks/fx-instance-automation-lazy`, containing the graph-owned automation identity draft.

Set `FX_PROJECTION_DIR`, `FX_CONTROL_STAGE_DIR`, `FX_LAZY_SOURCE_DIR` and `FX_IDENTITY_STAGE_DIR` to use other copies.
These dependencies are not included in the prototype, so preserve them until the corresponding implementation is
integrated. The runner applies the small staged changes in this folder to disposable copies and never edits those source
trees.

## Checks

- `roundtrip.cpp` runs the actual firmware XML and JSON codecs with a test-only field whitelist. It checks successful
  Audio and Sound XML round trips, Audio JSON, invalid numeric fields, duplicate entries, incomplete records and
  incompatible domains. Parse failure leaves the caller's existing object unchanged.
- `identity-roundtrip/roundtrip.cpp` loads a Sound LFO preset without importing its source automation identity, assigns
  a fresh identity against a copy of the destination ledger, and checks that the original ledger remains unchanged until
  publication. Exhaustion preserves the graph and ledger. Existing native EQ/Delay values are checked separately.
- `compile_target.py` compiles the staged browser and codec for ARM. The browser uses one shared save/load workspace to
  avoid an additional full-graph stack copy; opening either browser while one is already open is rejected. The loader
  has a 32-byte static frame, but the body and routing parser have 1,656- and 2,352-byte frames respectively; the
  complete call-chain stack budget remains unverified.
- `test_native.cpp` uses a real Sound, AutoParam and ParamManager to capture native settings, encode and decode XML,
  and apply the result. It verifies Delay settings and values, existing EQ automation nodes, and that invalid fields
  and an unprepared Mod FX type change leave values and settings unchanged. View notification is a host mock.
- `test_audio.cpp` uses a real GlobalEffectableForClip and unpatched ParamManager to capture and apply Audio-domain
  filter, Delay, saturation and related values; it rejects an invalid setting before changing values or settings.
- `test_prepared_modfx.cpp` checks detached Chorus-buffer and Grain preparation, allocation failure cleanup, and a
  generation-driven forced fade for unchanged topology. Its old-resource reader and Grain factory are simulated.
- The Sound fixture also uses the real `GranularProcessor` constructor with a host allocator that forces its stealable
  buffer allocation to fail, followed by a successful allocation. The old Sound's Mod FX type and resource pointers
  remain unchanged throughout preparation. This verifies constructor/readiness behavior, not a live audio handoff.
- `test_next_block.cpp` uses the shared Audio/Kit renderer to test the proposed hold-until-next-block behavior with a
  Phaser-to-Chorus switch. It checks nonzero output, recording and reverb before the switch; silent held frames at all
  three destinations; and resumed output after a successful exchange or stale-owner rejection. It covers fallback,
  connected and disconnected Recorder. Held spans of 3, 40 and 127 samples were tested; 127 samples is about 2.88 ms
  at 44.1 kHz. A separate failed-allocation check continues all three signals without scheduling a fade. Resource
  exchange and old-resource readers are simulated on one host thread; this is not a live owner or hardware test.
- `processing/fx_routing/transition.h` is a scratch copy that forces the existing fade when processor generation
  changes. `prepared_modfx_firmware.h` and the scratch Grain header prototype an explicit buffer readiness check.
  These files are not connected to any routing owner, editor or audio callback.
- No test connects this prototype to a live graph owner, SD-card save/load, or the actual editor handler. Tests do not
  show that publication, cancellation, hardware, or SD-card failure preserves live state.

## Remaining integration

- Review the staged native field registry against every supported module and future graph-owned parameters. Verify the
  Audio/Kit and Sound capture paths with their real editor-selected owners and all static settings.
- Assign fresh identities to instance-owned graph controls and retain the existing identity of shared native controls.
- Prepare the graph, parameter updates, and resources before publishing them together. On any failure, leave the live
  graph, effect settings, clip automation, and browser selection unchanged.
- A changed Mod FX type currently fails the native settings apply preflight. Detached prepared resources demonstrate a
  possible solution, but a real no-fail owner handoff must exchange the graph and processor at the same silent
  transition boundary, maintain a non-reused generation, and retire old resources only after all renders release them.
  A preflight failure or stale owner must leave the current graph, params, type and resources unchanged. No allocation
  or free may occur in the audio callback. Reverb, recorder, Panic and concurrent mode changes need matching checks.
- The staged renderer holds a block's remainder silent after fading out and exchanges at the start of the next block,
  because the current renderer receives the Mod FX type and values by value for the whole block. This design still
  needs real owner integration, Delay handoff atomicity, live-tail treatment, shared-bus and transition tests, and
  measurement of any audible gap on the instrument.
- Check save-overwrite behavior when a card write fails. The existing upstream preset save writes directly to its
  destination; a parse-safe loader alone does not protect an older preset from a failed overwrite.
- Add real-handler and full Song/Kit/Synth/Audio tests, a user guide, and a self-contained deviations contract before
  projecting into the layer and building firmware.
