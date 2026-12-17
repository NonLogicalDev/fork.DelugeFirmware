# Drum synthesis engines

## Fine shaping controls

- `/root/dr1_detailed` implemented the Color modulation correction and prototyped the requested model-specific controls, preserving
  the simple macros and bit-exact existing sound at neutral defaults. Prepare coefficients outside the sample loop,
  measure instance memory, and cover rendering, existing macro automation, persistence and applicable horizontal menus.
  Document which new controls support automation; the operator did not require every new control to be automatable.
  Keep drum edits in the drum synthesis layer, separate from FX routing.
- `/root/dr1_param_audit` completed a read-only trace of storage, automation, copying and menus. Dedicated patched
  parameters would grow storage for every Sound and Voice; static Source fields do not support automation or modulation.
  Use one shared DR1 settings set across models, expose only controls that apply, preserve its values when switching models
  or oscillator types in memory, and save them with DR1 under the existing source serialization convention. Existing macro
  automation remains unchanged; explain that the new static controls are not automatable. Saving a different oscillator
  type follows the existing convention and does not preserve DR1-only state through reload.
- DR1 Color uses `LOCAL_CARRIER_0_FEEDBACK`, but the current Sound patch-acceptance branch rejects that destination
  outside FM. Verify whether that prevents DR1 Color modulation in the actual path; if confirmed, fix it in the drum
  layer without changing the ordinary FM contract and add a destination-acceptance test. The actual Sound acceptance
  method now passes active/inactive DR1, ordinary non-FM and FM cases in a host fixture; the original source fails the
  active-DR1 case. The correction is in the drum layer. A reusable independent-layer extracted-method test and its
  negative control also pass on an independent run (`build/checks/dr1-detailed/accept-independent`); layer replay
  The patched real Sound object compiles for ARM (`build/checks/dr1-detailed/color-sound-arm.log`), with an existing FX
  codec stack warning. Full Layerctl replay passes (`build/checks/dr1-detailed/layer-final.log`). The guide, layer message
  and deviation contract are updated. No full firmware build or physical modulation check has been performed.

- Existing model: DR1 uses shared Decay, Punch, and Color macros. A fixed transient envelope and a shared body envelope
  couple pitch, attack noise, and decay; component frequency ratios and clap spacing are fixed.
- Desired behavior: add model-specific sweep time, noise decay, transient level, overtone tuning, and clap spacing while
  retaining the existing macros and the sound of stored Kits at the new controls' defaults.
- Integration: keep the controls and their saved state in the original DR1 layer. Present only applicable controls in
  the existing horizontal DR1 menu. Document their effect, defaults, and automation support. Keep pad and voice behavior
  unchanged outside DR1 and avoid allocations or expensive setup work in the audio sample loop.
- Interface: retain Model, Level, Transpose, Decay, and the existing model-specific macros together for fast exploration.
  Put detailed controls on later horizontal-menu pages and show only those that apply to the selected model. Macros remain
  independently useful; advanced settings refine their results rather than replacing them.
- Verification: compare default output to the current engine, exercise each new control and model, check saved state and
  copy behavior, replay the layer stack, and build Release firmware. Hardware listening and timing need device checks.
- Investigation: the current engine shares one envelope and one filter state between some noise and tonal components.
  A first local prototype adds independent state but performs divisions in the per-sample path and increases every
  `DrumEngine` instance from 32 to 44 bytes. One host benchmark measured about 4.00 versus 5.15 microseconds per block;
  this is a preliminary host measurement, not a device CPU result. Its default demo differs at three 16-bit samples.
  The prototype is saved under ignored `build/checks/r38-drum-*-prototype.h`, not in the layer. Redesign coefficient
  preparation outside the sample loop; verify default equivalence and memory cost before integrating the controls.
- A newer scratch engine prepares coefficients per block and matches the old host output across 12 models and 27 macro
  combinations at neutral settings. Each proposed control changes the applicable models at both endpoints. The target
  size check found `DrumEngine` grows 32 → 44 bytes and `Voice` 1,972 → 2,164 bytes: all 16 unison/source slots embed
  a drum engine even for non-DR1 sounds. The 192-byte cost applies per allocated Voice, not just drum voices. Seek a
  smaller state layout and measure target cost before projecting the draft; host timings do not establish device CPU.
- Sharing mutually exclusive auxiliary state reduces the scratch size to 40 bytes per engine and 2,100 bytes per Voice
  on ARM (+128 bytes per allocated Voice). Neutral and endpoint checks still pass. Live control changes take effect on
  the next render call, except Clap spacing affects future bursts; a host test found a 0.232 full-scale first-sample
  discontinuity on an abrupt Transient reset. Do not integrate this draft until the transition is handled and retested.
- A control-value smoothing prototype reduces that discontinuity in the host test, but grows each Voice by 256 bytes
  and measured roughly 28% more host time in one benchmark. A next-trigger latch leaves sounding hits unchanged and
  preserves live macros; its scratch version costs 192 bytes per Voice and about 6% in one host benchmark. Both are
  preliminary and neither establishes device CPU. The operator was asked whether next-hit application is acceptable;
  continue safe analysis while awaiting the answer and do not silently choose that player-facing behavior.

## 808-compatible drum classes

- Existing model: DR1 has Kick, Snare, Clap, Closed Hat, and Open Hat. Kit replacement matches row names first and
  assigns unmatched rows in order.
- Goal: Add synthetic Maraca, Rim, Claves, Crash, Cowbell, Tom, and Conga models. Use tuned Tom and Conga variants to
  cover the 808 Kit's low, medium, and high rows. Keep the existing five model IDs and sounds intact.
- Integration: Extend the existing DR1 model menu, persistence, controls, documentation, and tests in the original
  drum synthesis layer. Add the new models to `000-ENGINE` with the exact 808 names and order; retain the existing
  DR1 variations after the 808 rows. Preserve a recoverable copy of the Kit before changing the SD card.
- Completion: Verify all model renders, names and save/load bounds, layer replay, and a Release build. Copy a numbered
  build and the updated Kit to the SD card only after validation. Listening and performance still need device testing.

Result: All 12 models pass host render checks, and the original five produce byte-identical reference renders. The
Release build passed with a linker warning about an RWX LOAD segment. `deluge-r35.bin` has SHA-256
`991ff41a706e21e234abb89f5578a81e542258b6ec042af1377083b6cb3e6337`. The 19-row Kit has the exact 16 reference 808
names followed by three existing variations. Its SHA-256 is
`79b52b63ef28932bbbc4ab81a236f757d137fca7dbaca9e45e3822460bde1638`. Both files were copied to the SD card; r34 and
the previous Kit were preserved in `FWS`. The Kit source belongs at `examples/kits/000-ENGINE.XML` in the projection.
Device listening, performance, and real save/reload checks remain outstanding.

Latest result: The renumbered layer stack replays successfully. The Release build completed as
`build/drum-synthesis-2026-12-12/deluge-r33.bin`, SHA-256
`ceaa34c66fb633502369111751cf9fc99b2c5061c2933b98926c38d76b19ebe9`. Host tests for Pulse Width precision and all
five DR1 models passed. The linker reported a LOAD segment with RWX permissions. Hardware testing remains pending.
The DR1 guide describes the controls, synthesis algorithms, and source lineage. The repository `AGENTS.md` records
the operator's Markdown and commit-message instructions. Earlier entries below are historical work notes.

Operator asks for high-quality layer commit messages that conform to ASD-STE100. /root/classification_audit is reviewing init, bugfix and foundation messages, /root/layer_overlap_audit features 0300–0310, and /root/row_reorder_undo features 0311–0321. Preserve the facts and scope of each layer, use the current official writing rules and controlled dictionary, and verify each message without changing layer operations.

Commit messages must retain specific technical meaning and useful original subjects. Exclude conversation and verification-status commentary. For bugfixes, explain why the fault happens, what it affects, and how the fix changes it. Prefer bullets when they make distinct effects or behaviors easier to read.

Current layer naming: `0000-init`, then `01xx-bugfix-*`, `02xx-foundation-*`, and `03xx-feature-*`. Preserve dependency order in each group. Follow-up work is in progress to split upstream Slicer fixes from our existing-Kit behavior and extract shared save-schema infrastructure. Renumber once both workers finish.

/root/row_reorder_undo is checking and, if confirmed missing, fixing gesture integration in the Kit-row reorder undo feature layer. User directed that defects in our own features must be repaired at their source. This work is distinct from the Slicer and saved-schema splits.

Reorder undo gesture was confirmed disconnected. /root/row_reorder_undo is implementing it in its own layer and extracting shared ActionLogger allocation/redo ordering from Audio Clip Start into a foundation, so failed allocation does not clear redo. Preserve exact Audio Clip behavior and validate both callers.

Before final replay, migrate files added by existing layer patches into their owning layers' overlays where the conversion is mechanically verifiable. A dry run found 59 files across 18 layers before the current splits; the count will be rechecked after workers finish. Preserve each file's exact content and executable bit. Compare the composed firmware tree before and after conversion.

The source-import layer is now `0000-init`. Shared save-schema work must fail closed for schema versions whose features are disabled. The augmented-chord fix was extracted from chord detection into its own upstream bugfix. Reordering and final replay are pending. An audit found that the Kit-row reorder undo layer defined infrastructure without connecting the gesture; the repair is awaiting validation.

Shared save-schema infrastructure was extracted into a foundation and validated with isolated replay, Release build and a four-way compatibility matrix. Choke retains its dependency on External Step because the existing schema-2 marker is cumulative. The reorder gesture fix and action-history foundation are integrated and awaiting targeted replay. Device checks remain pending.

Latest direction: work in the `fork.DelugeFirmware-layerctl` checkout. Classify each layer as foundation, bugfix or feature. Layerctl rejects underscores in layer IDs, so use its compatible numbered `foundation-`, `bugfix-` and `feature-` prefixes while retaining order. Update dependencies, current graph, provenance and scripts. Preserve historical plans and existing projections. Restore and finish the in-progress DR1 Decay range after classification; the Pulse Width prequel is already captured in this checkout.

Operator requested foundation and bugfix layers first. Move the base, Pulse Width precision, envelope precision, and independent Audio Looper, waveform and Song-loader fixes before feature layers. Keep the Slicer playhead fix after its waveform feature prerequisite. Renumber sequentially and update layer references, then replay the full stack and resolve any real patch dependencies. Preserve the original source and generated firmware behavior.

Further direction: keep layers independent where practical. Move shared groundwork and prerequisite work into separate foundation or upstream-bugfix layers. Fold fixes to our own features into the feature that introduced them; do not classify them as upstream bugfixes. /root/classification_audit is tracing Slicer playhead provenance; /root/layer_overlap_audit is reviewing cross-layer interactions. The initial reordered stack replay passed, but the Slicer layer classification is not yet resolved.

Verified against upstream v1.3.0: Region Slicer follows the Kit's first drum while displaying the browser preview and draws only four of its eight waveform rows. Existing-Kit mode is our feature and must follow its selected row. /root/classification_audit owns splitting the pre-existing Region repair into a frontloaded bugfix and folding the selected-row behavior into the existing-Kit feature. /root owns DR1 Decay and integration. Preserve the later waveform playhead feature and replay the stack.

The Slicer split is integrated and replayed through the existing-Kit feature. /root/classification_audit is now evaluating whether the later waveform-playhead layer's preparatory change to the earlier OLED waveform renderer can live in its originating layer without changing the final rendering behavior.

Operator requested local build artifacts under ignored `build/`. Moved the previous `build/` directory to `build/` without removing files and added `/build/` to `.gitignore`.

Latest direction: implement finer Pulse Width adjustment first and fold it into the existing envelope precision layer. Hold the DR1 range expansion until this is verified. Keep the ordinary oscillator's stored values and coarse behavior; offer held-Select fine adjustment and decimal readout.

Updated direction: put Pulse Width precision in a prequel immediately after the base, ahead of all feature layers. New files belong in overlays. `0001-pulse-width-precision` adds a 0.00–50.00 readout and held-Select hundredth steps while preserving raw values. Existing direct base dependencies now point to this prequel, and drum layer 0028 was rebased with its new files in an overlay. The host arithmetic test, integrated Release build and complete layer replay passed. Build `r32` is `build/drum-synthesis-2026-12-12/deluge-r32.bin`, SHA-256 `f02dd8eb6d70e156e0f1a498d50179161fd5e154df0a4bd3825eb4c32f860ce0`. The shorter DR1 decay range is not implemented yet. Hardware checks remain pending.

The shortest DR1 Snare decay is still too long. Its current Decay reuses Pulse Width's nonnegative range, and the default value is already at its minimum. Extend DR1 Decay into the signed half of the stored parameter range, preserving the existing sound at zero and keeping ordinary Pulse Width behavior. Check menu and automation mapping, host envelope durations, the layer replay and Release build r32. Hardware listening remains pending.

Local only, 2026-12-12. [Owner register](../../OWNERS.md) and [research](page://page_b277262d8ea08191872709806b699a0f).

Add one layer for distinct sample-free drum voices. Start with kick and extend to snare, clap and hats per follow-up. Use existing Sound Drum synthesis, voice ownership, automation and save paths. Preserve existing patches. Check source candidates and integration before editing, verify offline renders, layer replay and Release. Hardware timing and listening remain separate.

Active /root integrates voice lifecycle, layer and build. Separate audio, menu and persistence assignments follow after reconnaissance.

Prototype on 2026-12-12: Kick, Snare, Clap, Closed Hat and Open Hat are available on Oscillator 1. Existing controls map to Level, Transpose, Decay, Color and Punch. Guide is `docs/drums.md` in the projection. `layers/0028-drum-synthesis` holds the local patch. The standalone host render test passed, the Release firmware build linked, and layerctl check replayed all layers. Host test is not device timing or listening evidence. Source audit and demo are in `/private/tmp/delugekick.9W2xnL/`. The test workspace is `/private/tmp/delugekick.9W2xnL/dev`. Verify project save/reload, kit-row creation, sequencing, automation, choke behavior, amplitude and CPU on hardware before treating this as complete. Older firmware does not understand the new oscillator names.

The installed utility reports an older build, while the current source module is `github.com/bracesdev/layerctl`. Check replay compatibility and update references when finishing this work. No publication requested.

Firmware build revisions start at `r30` by operator direction. The 2026-12-12 drum prototype is `deluge-r30.bin`, SHA-256 `f90626b4e788f8174c16921691ee012311e7c2f59d184d9394385c4fd762be42`, in `build/drum-synthesis-2026-12-12/`. Assign the next build revision sequentially. The unnumbered original is an identical copy.

User tested r30 and reports the sounds are good. Rework its interface so oscillator type has a single DR1 entry, with Select opening a DX7-style menu for the drum model and relevant sound controls. Earlier prototype compatibility is not needed; update the existing 000-ENGINE Kit to the new format. Retain existing grid controls. Fold this work into layer 0028. /root/dr1_menu owns menu implementation; /root owns review, guide, layer capture and build. Build revision r31 after verification.

Each drum model must have an appropriate horizontal menu with the controls that actually shape that model. /root/dr1_menu is assessing the DSP and existing menu renderer before implementing this. The current r31 build was already running when this direction arrived; preserve it through completion and rebuild after the horizontal-menu changes.

Final verification: layerctl replay passed with revised layer 0028. Updated `/Volumes/DELUGE/KITS/000-ENGINE.XML` to DR1, preserving all eight model assignments and other Kit settings. Its SHA-256 is `371d7d23a9e7875a2e615029322a8cac26bea98e8b1061e6ebef22685388a247`. The prior r30 Kit remains backed up locally. The updated Kit requires r31; physical testing remains pending. No firmware was copied to the SD card or flashed.

DR1 implementation and final Release build passed. The model is stored separately and copied with Sound state; values outside 0–4 read as Kick. The horizontal menu uses the Oscillator 1 controls and model-specific labels. The five-model offline render test passed. Final `r31` BIN is `build/drum-synthesis-2026-12-12/deluge-r31.bin`, SHA-256 `78343b693dba19fc5f8fcb6691cab5188f05e5814048f94c399f3b8fbd385f52`. The old Kit is saved in the same directory as `000-ENGINE-r30.XML`; new-format Kit is prepared at `/private/tmp/000-ENGINE-r31.XML`. Layer replay is underway. Device testing, including save/reload and menu behavior, remains pending.
