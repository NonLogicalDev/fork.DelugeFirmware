# Modular effects routing

## Current handoff

- `/root` built `build/fx-graph-r45/build/Release/deluge-r47.bin` (2,009,620 bytes). Independent export matched.
  SHA-256: `d089b6915b2c40dfc6de040c96e5602ab67fffc598681c84c080f0ab133f6326`.
  Real Delay impulse tests passed for input loss, hidden output, reconnect, finite decay and hidden infinite feedback.
  Graph reachability, editor, Audio and Sound owner, control and codec tests passed. Hardware checks remain for Grain,
  Stutter, shared reverb, Panic, clicks and CPU load during long tails.

- `/root` verified `build/fx-graph-r45/build/Release/deluge-r46.bin` (2,006,620 bytes). Independent export matched.
  SHA-256: `7ecd73e40bd88c4788e6923bc2eb9bf241e438dea3551c6316585bb0d5a888e3`.
  The grid accepts edits during suspended fades without overwriting the playing route. Host tests passed for
  fade-out retargeting, multiple fade-in edits, changed and missing Delay rates, cross-page reconnection, rendering
  and storage. On hardware, stop a Synth mid-tail, rewire without auditioning and check the next note.

- r45 adds LFO and Value fan-out to the four EQ controls and Reverb Send, horizontal control menus, two resets,
  Sound Pan and a blinking latch. Blank leaves only IN and OUT without cables. Both resets use normal graph Undo.
- An idle track can pin the old plan while the newer published plan waits for playback. The next edit may reserve
  the unheard plan under publication exclusion and replace it at commit. Keep any matching pending Delay change
  for the new generation or retire it when no longer needed. Never overwrite the renderer's lease.
- Hardware check: disconnect both inputs on a silent track, change a cable on page 2, reconnect, then audition.
  Repeat during playback and check the latch, Pan and LFO Rate increments.

- r44 sets the idle pad and occupied sidebar intensity to 48, midway between r43 (85) and Song Grid (10).
  Selected pads and connected peers retain full color. The editor probe passed (`build/checks/r44-mid.log`).
  Verify contrast on hardware.

- r43 accepts graphs without an IN → OUT path. OUT always sums into a cleared buffer. Recorder and Reverb Bus
  branches remain independent. The editor publishes each disconnection and no longer retains a separate incomplete
  draft. Keep mandatory endpoint modules, cycle checks, port checks and resource limits.
- `/root` verified the routing editor with a host ActionLogger double and production routing consequences:
  second-pad selection, Save/Delete, menu Disconnect, removal of both IN cables, Undo/Redo and Reset routing passed
  (`build/checks/r43-disconnect.log`). The host logger now commits each prepared edit before calling revert.
  The audio fixture rendered silent Audio and Kit outputs without IN or OUT connections. XML and JSON preset readers
  accepted a zero-cable graph. Check physical controls, transitions, Song persistence and playback on hardware.

- r43: keep page position on the sidebar. Use the OLED header for connection number and count. The same page
  navigation handles Vertical and sidebar jumps. Shift latches a port without holding a module for movement.
  Reset routing restores the domain's default patch through the existing edit path and returns to the first page.
- `/root` ran the editor probe with menu navigation, cable highlighting and pad movement enabled
  (`build/checks/r43-final.log`). It passed rendered RGB peaks (255 selected, 85 idle), sidebar jumps including
  empty pages, latch cancellation, same-page and cross-page pairing, read-only connection paging and a reset
  from −6 dB to 0 dB. Check apparent brightness, legibility and physical gestures on the Deluge.

- `/root` reproduced r41 access to an unlinked track during failed Grid insertion with a retained test object.
  The test establishes access after removal, not a crash on hardware. r42 captures track identity before insertion,
  then finds a matching Song output before detaching the Clip and again after destroying it.
  `build/checks/r42-positive.log` passed Row and Grid failures, existing-track clone, competing claim and removal.
  Keep r41 for comparison only.

- `/root` built `build/fx-graph-r41/build/Release/deluge-r41.bin` (2,003,800 bytes).
  SHA-256: `e089199c005a9ea5cb7e448c50fbc7f5caaf239de1911767a751566478b8ca3f`. Independent objcopy matched.
  Layerctl composed the source. The final rebuild included the same control action limit in the projection and overlay.
  The linker warned about an RWX LOAD segment. r40 remains available without control cables.
- Control → LFO connects to EQ Bass in both domains. The production gate is enabled. Editor-state tests covered the
  guide coordinates, reversed order, signed depth, replacement, removal, capacity, cross-page and invalid links.
  Unity-wired Audio and Kit renders passed with the standard processing path (`r41-unity.log`). Host browser, Sound
  XML, Kit XML/JSON and Undo consequence tests preserved LFO settings and depth. The Undo test uses mock owners.
  Check double-tap focus, Rate/Shape selection, live playback, preset and Song reload and CPU headroom on a device.

- `/root` staged control state for Audio and Kit buses. r40 exposes audio cables only. The layer now allocates
  per-owner LFO state before publication, keeps it across transitions and releases it at retirement. The editor assigns
  transient identities before preset validation. Audio gain uses dB; control depth uses signed percent and a centred ruler.
  `build/checks/r41-control.log` passed with an isolated host-only LFO gate change: zero depth, signed depths, shape,
  rate, unchanged Bass, two editor-state recalls, failed allocation, cancellation, commit and retirement. The display
  formatter test passed. Layerctl replay passed before the display and editor-state changes.
  r41 supersedes this staging result. The shared test no longer changes module availability.

- `/root` verified XML and JSON Kit bus recall with the r40 Kit reader and save header (`build/checks/fx40-kit-recall.log`).
  FX Graph, Fixed Chain and a disabled-feature save preserved EQ → Delay at −6 dB left and 0 dB right. A Sound row
  loaded with a separate −12 dB left cable. Membership, invalid input and missing scratch checks passed. Host Song
  and Drum services stand in for full Song reload. Run the codec harness with `FX_KIT_REFERENCE=1` to reproduce.

- `/root` verified the r40 Kit render method with a detached bus owner and synthetic row (`build/checks/r40-kit-entry.log`).
  Stereo attenuation, Fixed Chain, flag off, stem bypass, pitch and direct send passed. The Kit writer saves custom wiring
  even in Fixed Chain. The reader prepares that graph separately from the requested mode. Verify this on a real Song
  with the Kit reload procedure in the routing guide. The host render test does not load a Kit or register its owner.

- `/root` tested the r40 preset browser callbacks and production XML codec with a memory-backed card.
  Save, load, overwrite cancellation and confirmation, malformed and newer files, and retries after read and close errors passed.
  `/root/graph_presets` verified that applying, restoring and reapplying EQ Bass values preserved the automation nodes
  on both tracks. This test calls the value handlers directly. Test the full Undo gesture and SD I/O on the Deluge
  with the preset recall procedure in `docs/features/fx-routing.md`.

- `/root` built `build/fx-graph-hw1/build/Release/deluge-r40.bin` (2,001,264 bytes).
  SHA-256: `5f0138d1f6e15386420df24230a4a1717b879d78bc8aa2d3879d5422da13c37e`. A second objcopy matches.
  The complete source tree matches the fresh `fx-graph-r40-final` projection excluding Python bytecode caches.
- r40 resolves the r39 send mismatch below. With the original serial order, take the automatic send before Level/Pan.
  For direct routes, do not apply the volume twice. Keep fader input trim downstream of Stutter. Recognize Delay MIX
  as the Recorder source if Stutter is absent. Explicit Bus wiring still takes precedence.
- The executor, standard Audio Clip and Grain playback tests passed (`build/checks/hw2-executor`, `hw2e-clip.log`,
  `hw2grain-clip.log`). The Release log is `build/checks/fx-hw-release-4.log`. Hardware checks remain pending.

### r39 baseline

- `/root` built `build/fx-graph-hw1/build/Release/deluge-r39.bin` (2,000,944 bytes).
  SHA-256: `3884927b0c1816f60ac90e6d4c46d4b2f738f0201642ae6a823224b5a9bc10fc`. The complete projection passed.
  The OLED gain formatter fix is in both the overlay and the projection. The incremental Release linked and a
  second objcopy matched the original binary. No SD card was mounted. No flash or push.
- The real Synth oscillator, fixed effects digest and Audio Clip playback and overdub references passed.
  In `build/checks/hw1h-clip`, the moved default and both full serial routes with a Reverb Bus matched the fixed
  signal, send and capture over 131,072 frames. Removing Recorder preserved output and send and recorded Output.
  The broad reference suite stopped at the no-Bus serial comparison. Dry output and recording still match, but
  the automatic reverb send follows Output after the fader. Check the intended send point before changing the test.
  Pending hardware: SD preset save/load, Song reload, Kit playback, live rewiring and real-time headroom.
- `/root/routing_undo` completed Kit bus selection, mode controls and six focused checks against the projection.
  The test browser permits Load but rejects Save and a changed target. The preset consequence restores native values
  with the graph. Both negative controls failed at the expected assertions (`build/checks/fx-undo-preset.aG0Eeb`).
- `/root/graph_presets` completed the browser and value snapshots. `/root` connected them to editor publication and Undo.
  Keep automation out of presets. Check actual SD-card browsing on hardware.
- `/root/control_automation` completed the track mode codec, effect stages and documentation. `/root` integrated
  Audio, Synth and Kit selection, the stopped-only switch, owner registration, overdub transfer and Recorder.
  Keep unsupported control sources hidden. The separate SQLite study does not change firmware storage.

- Operator direction: do not allow switching between Fixed Chain and FX Graph while transport is playing. Reject the
  request with a clear message and preserve the active mode and graph; allow the change when transport is stopped.
  This restriction applies to the mode switch, not automatically to edits inside the active graph. Reassess the
  coordination design with this rule while retaining safe behavior for auditions, effect tails and other active audio.
  Check the actual transport state rather than only `isEitherClockActive()`: the existing tempo-less recording path
  sets `PLAYBACK_SWITCHED_ON` without an active clock. Cover internal/external clocks, count-in and tempo-less recording.
- 2026-12-14: Resume FX routing Undo with a fresh worker. Earlier worker errors ended those runs; they did not
  change the scope of this firmware task. Review ActionLogger, Song cleanup and Audio Output lifetime against current
  source and tests. Preserve the failed cases as regressions. A failed edit must leave the graph and Undo/Redo history
  unchanged. Verify Undo and Redo after a successful edit.
- Verified by `/root`: the Sound consequence, Action pin and Action preparation tests pass
  in `build/checks/fx-undo-review.JT0IS5`. The combined feature switch still fails at `fxAccessesAfterRemoval == 0`
  when allocation removes an Output. This is separate from Undo. Earlier assignments below are historical.

- New operator direction: provide reusable FX Graph presets with save and load through familiar Deluge preset workflows,
  separate from Song and Kit saving. Determine a coherent file format, browser entry, compatible track types, stored
  graph/module settings and automation behavior; preserve the current graph on a failed load and document operation.
  Treat the routing format as WIP but preserve legacy fixed-chain projects. Implement and verify the full workflow.
- FX Graph presets contain topology, module settings and parameter values, not Clip/row timeline automation. Loading
  must not accidentally associate existing Clip automation with unrelated replacement modules; a failed load retains
  the existing graph and values.
  Native shared effect parameters retain their existing Clip automation when a preset changes their base values; fresh
  automation identities apply to independent graph-owned module instances, not the shared native EQ/Delay parameters.
- `/root/routing_undo` restored the test callback for the Audio owner configuration. The expanded host test
  reproduces a gain turn merging into unrelated history when both addresses are reused (exit 27).
- Fixed by `/root`: Audio and Sound identify a gain gesture independently of memory addresses. The Audio test
  confirms that replacing the entry during preparation leaves the graph and replacement unchanged. Two subsequent
  turns on the same cable undo and redo together (`build/checks/fx-real-action-logger-gesture-pair/clip-public-play`).
  The Sound consequence test passes separately. It does not test the complete Sound editor gesture.
- `/root/graph_presets` previously prototyped native preset save/load in scratch. Coordinate
  graph codec, module settings and automation with `/root/control_automation`; preserve the existing graph on failure.
  Scratch XML/JSON tests cover graph and setting validation, and real Sound and Audio-style ParamManager fixtures cover
  native effect values and settings while retaining existing automation. Loading a different Mod FX type also needs
  prepared resources and a safe processor transition; the draft rejects an unprepared type rather than mutating it.
  A generation-aware fade prototype covers topology-preserving type changes but not actual render ownership or release.
  Reproducible experimental checks now live under `prototypes/effect-router/firmware-lab/`; its codec, Sound, Audio,
  prepared-resource, next-block renderer and ARM compile checks passed. The lab still depends on ignored combined
  staging trees and does not provide a complete build or live owner exchange.

- Paused `/root/control_automation`: develop and test instance-aware graph-parameter automation in isolated scratch,
  including Clip/row ownership, stable saved identity, playback and persistence. Keep incomplete controls hidden and
  coordinate integration before modifying production layers.
  A lazy extension prototype adds 4 bytes to the ARM ParamManager and allocates graph storage only when needed. Host
  tests cover two real AutoParam lanes, XML nodes and IDs, seeking, interpolation and selected clone/steal failure cases;
  production registration, complete lifecycle, graph persistence, history and UI remain unfinished.
- `/root/graph_capacity` evaluated dense routes and Kits with multiple routed rows. Keep existing limits until a
  tested budget is chosen.
- Paused `/root`: review the 0205 save preflight and serializer failure contract against existing save roots. A logical
  failure is reported, but instrument presets are opened at the final path before serialization; a late graph snapshot
  failure can therefore leave an overwritten preset incomplete. Establish whether graph edits can occur during the
  save and prevent the new failure before enabling graph consumers. Do not claim that error reporting preserves the
  previous preset; distinguish this introduced risk from pre-existing I/O failure handling.
  The current editor defers pad presses and module moves during card routines, but its Select-encoder gain-edit path
  does not itself check `sdRoutineLock`; this is not proof that graph creation can occur during a save. Check actual
  save/UI dispatch and every graph mutation entry point before relying on a card-routine guard as the invariant.
  The file writer calls `routineForSD()` during output, so the time between preflight and final serialization includes
  cooperative audio work; a non-yielding preflight alone does not prove the graph cannot change later.

- Operator direction: provide two effect modes per track: **Fixed Chain**, using the upstream effects path, and
  **FX Graph**, using the routing grid. Existing songs default to Fixed Chain. Retain the graph and existing parameter
  values when switching; native effect parameters may remain shared rather than introducing duplicate banks. The graph
  recording point is an optional Recorder I/O module: when absent, record the graph Output; when present, record the
  signal connected to Recorder. Fixed Chain retains upstream recording behavior. Validate Sound, Kit rows, Kit master and Audio
  owners separately; do not reinterpret the NL feature flag as a substitute for each track's mode choice. The Kit
  Output's mode governs both row Sounds and its master bus; Synth uses its track Output. Trace every Sound render
  caller, including auditions and null-active-Clip Kit paths, before choosing how the Output is passed to rendering.
  Source tracing found three production callers: Synth Output, Kit row rendering and the separate unowned sample-preview
  Sound. Pass the owning Output explicitly for the first two, including Kit with no active Clip; only the standalone
  sample preview has no owning track and should use Fixed Chain.

- Current integration status:
  - The production layer contains the `RoutingMode` parsing/flag helper and its host test. Track mode storage,
    mode-switch publication, and the requested combined routing changes have not been projected.
  - Foundation 0205's neutral save-scratch layer passed Layerctl replay, isolated XML/JSON serializer-error and lease
    tests, and targeted ARM compilation. Its Song preflight list scan is being audited; concurrent behavior is not
    established. Kit/Synth graph-snapshot consumers remain scratch and must cover Song, instrument preset and
    standalone row save roots without treating a failed snapshot as a successful save.
  - The combined draft in `build/checks/control-eq-stage` has a Sound-only LFO-to-EQ Bass route, saved LFO settings,
    and a draft editor. The Sound host fixture also renders a real oscillator with the Delay buffer cleared. The Audio editor handler
    passes checks for EQ Bass double-tap, Level/Pan, Compressor and Recorder footprints, and cable release order.
    Sound LFO creation, settings and history are not tested through the real handler. The full control draft is not
    exposed in production. The audio-stage-only candidate in `build/checks/fx-projection-staging` hides control
    sources and rejects control graphs; it is also not projected.
  - Signal-stage host tests cover optional Recorder, Output fallback, disconnected Recorder silence, phased compressor,
    split-block fader, fixed/Graph parity, and prepared handoff failure. They are not device tests. Sound Graph Pan's
    separate AutoParam has a host XML automation round trip; its device menu and full clip automation remain unverified.
  - Mode is owned by the Output. The Synth and Kit row callers need to pass their actual Output to Sound rendering,
    including Kit playback without an active Clip; standalone sample preview has no Output. Saved Graph mode with the
    NL flag off must use Fixed Chain without discarding graph data. Mode changes need a coordinator covering Audio,
    Synth, Kit rows and Kit bus, plus hibernation/revival.
  - The scratch coordinator is not wired. A Kit prepared commit can still fail after its readiness check because the
    shared Delay handoff readiness check does not establish every buffer-transfer precondition. Do not publish a
    multi-owner mode switch until the readiness check covers every condition that can reject the transfer.
  - Panic host checks cover Sound Delay-tail silence and pending Sound handoff cancellation. They do not establish
    silence for every voice, global reverb, Audio Output or Kit bus. A mode or flag change interrupted by Panic needs
    its desired transition prepared again; automatic reprepare is not implemented.
  - Kit's draft mode parser, retained graph, owner, renderer, row Output argument and save consumers remain in
    `build/checks/fx-save-neutral-draft`. Host fixtures cover XML/JSON mode and graph round trips and Sound snapshot
    reuse, not complete real Kit/Song/card saves. Kit activation, hibernation reconciliation, owner retirement,
    editor/Undo and integration are not complete.
  - The Kit scratch requirement returns zero for an ordinary no-graph Kit or Sound and reserves one Patch for a stored
    custom bus or row graph, including one retained in Fixed Chain mode. An extracted-method host check covers these
    requirements and the save/read fragments; it substitutes Kit, Drum and Sound services and does not exercise the
    real Song save or SD card. The 0205 preflight traverses `Song::firstOutput` without exclusion; output-list mutations
    use audio exclusion. Whether an interrupt can mutate or retire an Output during that non-yielding traversal is not
    established. Resolve that lifetime boundary and measure any proposed audio exclusion before treating 0205 as ready
    for graph consumers.
  - Independently automatable graph-module parameters need a stable per-module automation identity and a Clip/row
    ParamCollection with serialization, undo, playback and lifecycle integration. Static LFO Rate/Shape settings are
    not automatable and do not receive parameter pads. See `build/checks/control-eq-stage/AUTOMATION_DESIGN.md`.
  - Current default capacity is 14/16 modules and 26/32 cables for Audio/Kit, and 12/16 and 22/32 for Sound. A
    24-module / 48-cable / 96-instruction scratch candidate passes a bounded compile stress test but requires
    worst-case Kit memory, dense-graph and hardware tests before selection. No capacity change has been projected.
  Correction: the target audio block contains 128 stereo samples. Scratch for 8/12/16 total buffers is therefore
  7,168/11,264/15,360 bytes per active owner, excluding other owner, plan and allocator memory.
  Dense generated graphs reached the 48-cable limit with 8, 12 and 16 buffers, but many intermediate routes exhausted
  8 buffers and five exhausted 12 where 16 succeeded. Twelve is a test candidate, not a proven limit. Audio and
  overdub allocations currently hard-code seven scratch buffers and must change with the compiler limit. ARM estimates
  for 64 active custom Sound owners with control are about 1.01/1.26/1.51 MiB at 8/12/16 buffers, excluding Delay,
  transient edits and allocator overhead; real free RAM and target timing are not established. Evidence and commands:
  `build/checks/graph-capacity/README.md`.

- Prior `/root/control_runtime` work: continue the unified control graph toward real editor creation, module settings,
  persistence and Sound rendering. Reuse the validated scratch work; keep unsupported paths rejected and do not
  present the feature as complete before actual graph, editor, save/load and owner integration are verified.
- Prior `/root/kit_bus_delivery` work: continue Kit-specific bus integration from its tested scratch storage, renderer and
  menu work. Preserve fixed playback, stem export and row reverb, and coordinate shared files before editing them. The
  scratch writer incorrectly reports success after a routing-snapshot allocation failure: Kit's boolean return controls
  tag closure, not save success. Nested serializers need a real logical-write error path, and Kit preset saves must not
  destroy an existing preset on late failure. Find or build the smallest tested foundation before projecting this code.
- Prior `/root/fx_signal_stages` work: continue integration of the requested Level / pan and Compressor modules, preserving
  the measured fixed-chain recorder and reverb boundaries. Coordinate graph/editor files with the other workers. The
  real compressor gives different output for one 128-frame call versus two 64-frame calls, including after ten blocks
  (`fx-compressor-segment-audit.log`); a routable node must account for this rather than assume segmentation is neutral.
  A parallel custom graph has no unique equivalent of the original serial pre-fader/pre-compressor tap. The operator
  chose an optional Recorder I/O module: if absent, use graph Output; if present, use its incoming connections. Retain
  upstream Fixed Chain recording behavior and test Audio, Kit and Sound tap semantics.

- `/root/kit_bus_delivery` resumed the requested Kit master routing integration from the existing Kit prototypes.
  That assignment covered Kit-specific render, menu and storage paths.
  Keep the fixed path for ordinary Kits, preserve stem export and row reverb, and integrate only behavior that can be
  checked end to end. Do not present a scratch owner or codec as a completed player-facing feature. The extracted real
  Kit schema-aggregation method has a reusable host regression for Sound-row routing/choke requirements and MIDI/Gate
  rows; its deliberate missing-routing negative control fails as expected. The test passed independently in
  `build/checks/fx-kit-schema-independent`; it uses Drum stand-ins and does not establish Kit-bus persistence. A
  scratch proposed bus-tag branch in the extracted `Kit::readFromFile` body passes XML/JSON checks for bus/row
  separation, missing and invalid data, and preserving the prior bus field on failure (`build/checks/fx-kit-real-read5.log`,
  independently rerun in `fx-kit-real-read-independent.log`). Omitting the proposed branch makes the negative control
  fail as expected (`fx-kit-real-read-negative.log`).
  A later scratch Kit storage draft compiles as an ARM object and its actual draft reader passes XML/JSON, replacement,
  absent-route, duplicate/malformed and allocation-failure tests (`fx-kit-actual-read-independent.log`). It has no
  production owner, switch, editor or completed compatibility handling, and is not projected into the layer.
  A separate scratch Kit render draft passes a real shared-stage host test with distinct custom routes, the drum-stem
  FX bypass and synthetic row reverb (`fx-kit-render-independent.log`), and compiles for ARM. Its owner is not attached
  in production. Kit registration must cover add, replace, load, remove and hibernate/revive, not only `addOutput` or
  the current-Song-only LFO resync hook; the current switch also omits Kit buses.
  Kit, Drum and Song services are host stand-ins; this is not production Kit loading, whole-Kit atomicity or owner publication.
- `/root/control_runtime` continued the requested typed control graph, focusing on graph scheduling and real DSP
  parameter consumption independently of Audio Output lifetime and history. Preserve fixed-path sound and automated
  base values; keep unsupported control graphs from being accepted until their runtime can actually execute them. A
  coherent Sound-only LFO-to-EQ intermediate is permitted while the common graph, codec and executor are developed;
  it is not feature completion and must not silently accept unsupported Audio or Kit graphs. Keep a single design for
  eventual use across all requested owners. A scratch typed LFO plan now passes an explicit transient value to the real
  EQ without an injected hook; the stored base remains unchanged and neutral output matches (`control-eq-explicit2.log`).
  A later scratch combined audio/control graph schedules the LFO to the real shared-stage EQ; zero depth matches and
  signed depths change the synthetic host output. This is not integrated Sound rendering, persistence, editor controls
  or the production graph. The fixed Audio/Kit reference also matches at zero depth for output, reverb and recorder,
  while nonzero depth changes output (`control-unified-fixed`, independently rerun as `control-independent-fixed.log`).
  This uses synthetic host input and is not a device or real Sound-voice test. Before projection, implement and test per-Sound runtime
  instance identity across graph replacement and overlapping plan transitions; keep saved IDs distinct from runtime
  identity, and do not allow unsupported owner domains to accept a non-executable graph. Scratch owner tests cover
  independent Sounds, unchanged-node edits, a same-ID replacement marker and temporary plan switches. XML/JSON tests
  preserve serialized IDs while leaving transient identities for the owner; invalid depth, mismatched ports and Audio
  control graphs are rejected. Both scratch checks passed independently (`control-independent-owner.log`,
  `control-independent-codec.log`). The real editor uses fixed processor IDs and does not yet provide the replacement
  marker; identity through history remains unverified. Test replacement followed by Undo and Redo before integration.

- `/root/routing_ui_audit` checked Add and Replace against the accepted prototype without finding another substantiated
  independent defect. Source inspection and existing state tests cover some limits, placement and replacement wiring;
  complete handler interaction, persistence and hardware remain unverified. Keep incomplete control modules hidden.
  The editor now records
  whether module settings were entered from Module Actions or directly from a pad, returning there after the native menu
  closes. A real-handler host probe covers Back, Select-close, nested depth and denied entry
  (`build/checks/fx-editor-navigation-final.log`); the pre-fix control fails at the action-menu return assertion
  (`fx-editor-navigation-negative.log`). The focused host probe passed an independent rerun
  (`fx-editor-navigation-independent.log`), ARM editor compilation passes (`fx-editor-navigation-arm.log`), and the
  complete Layerctl stack replays (`fx-editor-navigation-layer.log`). A separate
  broad editor fixture aborts against both versions in this scratch environment; its cause is unestablished and it is
  not a passing test. Guide and deviation contract are updated. No device behavior or full build is established.
  The same audit found Color cancellation always returns to Grid, including when opened from Module Actions. Restore
  the originating action menu on cancel, while direct Input/Output Color entry continues to return to Grid; test both
  entry paths and selecting a color without touching routing-owner or history code. The actual-handler host probe now
  passes Module Actions, direct Input and direct Output cancellation plus Input color confirmation
  (`fx-editor-color-final.log`); the pre-fix negative fails at the action-menu return assertion
  (`fx-editor-color-negative.log`), ARM compilation passes (`fx-editor-color-arm.log`), and an independent focused
  rerun passes (`fx-editor-color-independent.log`). Physical behavior remains untested. Check whether Back from the
  module browser improperly resets the chosen category and, if confirmed, restore it with a real-handler regression.
  The pre-fix handler loses the selected category when both are available; the fix restores its filtered-list position
  or falls back to the first available category. A host probe covers both categories, single-category filters, a
  disappearing category and reopening the correct module list (`fx-editor-category-final3.log`); the pre-fix control
  fails as expected (`fx-editor-category-negative2.log`). ARM editor compilation passes (`fx-editor-category-arm-final.log`),
  as do the independent host rerun (`fx-editor-category-independent.log`) and full layer replay
  (`fx-editor-category-layer.log`).
- The real editor handler and pad renderer show that an EQ parameter pad becomes dim when its module moves while the
  pad remains physically held (`fx-editor-movement-before.log`). Keep the moved pad's held highlight, track release at
  the original physical position, and ensure movement cannot turn the next tap into an unintended double-tap edit.
  The fix keeps logical selection at the moved position after release and separately invalidates repeat-tap eligibility.
  The actual-handler/render host probe covers endpoint and parameter pads, repeated turns, rejected edge and overlap
  moves, release at the original physical position, and first/second touch (`fx-editor-movement-final3.log`); the
  pre-fix control fails at the missing highlight, and ARM editor compilation passes (`fx-editor-movement-arm.log`).
  The focused probe passes independently (`fx-editor-movement-independent.log`); the prior Color and category probes
  also pass, and the full layer stack replays (`fx-editor-movement-layer.log`). Device behavior remains untested.
- Check the selected-cable display after both gesture pads are released: the OLED retains `selectedCable()`, but the
  renderer appears to stop highlighting its two endpoints. The accepted prototype highlights the connection's ends;
  test the real handler and renderer and fix only if reproduced, without touching route ownership or history. Also
  verify that Back clears cable detail and returns to Grid rather than closing the routing editor; that is a selection
  change only and must not edit the graph. Both defects were reproduced against the old code (negative controls exit
  75 and 79) and the current host handler/render probe passes both release orders, unrelated-pad dimming, cross-page
  endpoint visibility and Back deselection (`fx-editor-cable-highlight-final.log`). ARM editor compilation and prior
  menu/movement probes pass; the cable probe passes independently (`fx-editor-cable-independent.log`) and the complete
  layer stack replays (`fx-editor-cable-layer.log`). Device behavior remains untested.

- `/root/level_pan_module` assessed the requested routable Level / pan module in the owning layer
  where its full processing, graph, editor and persistence paths can be made coherent. Preserve the untouched fixed
  path, reverb-send and recorder ordering, parameter automation and Sound versus track semantics. Use real signal tests
  before exposing a module. Audio and Kit
  currently apply final track volume/pan and compression after the recorder tap, while Sound pan can be per voice before
  mixing. The prototype places Level / pan between the Reverb Send and Compressor; simply moving existing parameters
  into the present post-mix graph would double-process the track or change voice modulation and recording semantics.
  A real shared-effects-stage fixture confirms for synthetic Audio and Kit input that pan and volume change output,
  pan leaves the direct Song reverb send unchanged, volume changes it, and neither changes recorder capture
  (`build/checks/fx-level-pan.log`, independently rerun as `fx-level-pan-independent.log`). The test uses a synthetic
  source and recorder; it does not prove real Drum or voice
  playback, automation, storage or hardware. Design explicit graph boundaries and separate post-mix Sound controls before
  exposing the module; no Level / pan processor has been integrated.
- `/root/reverb_module` assessed an independently owned Reverb module against the existing shared Song reverb,
  including mono/stereo behavior, tails and target memory. Prototype real DSP separately without changing shared layer
  files, and report the integration requirements; do not conflate it with the existing shared send/bus. Add a reusable
  real-DSP host fixture under the feature layer's tests; keep target sizing and unfinished module integration in scratch.
- `/root/compressor_module` assessed the routable Compressor against its real existing DSP and
  fixed-chain signal position. Validate actual compression, per-instance state and placement/recorder constraints
  before exposing the module.
  The native implementation uses a shared fixed-size `dryBuffer` for blending and accesses the first frame during
  initialization. A graph caller must honor nonempty block and capacity requirements and cannot assume nested use is
  safe. The reusable real-DSP probe observes different output and gain-reduction state at different thresholds, independent
  sequentially interleaved instances, reset and guarded 1-/128-frame renders (`build/checks/fx-compressor-overlay-max.log`,
  independently rerun as `fx-compressor-independent.log`). The target projection sets the shared buffer capacity to
  128 frames. This does not prove graph use, actual automation, concurrent execution, recorder storage or device behavior;
  the Compressor module is not integrated. The full Layerctl stack replays with the Level/Pan, Reverb and Compressor
  reference fixtures (`build/checks/fx-module-fixtures-layer-replay.log`); this is not a firmware build.

- `/root/kit_master_integration` completed an independent investigation and prototypes of the Kit master-bus integration
  work. Preserve Kit stem-export bypass and row-to-Song reverb sends; establish safe owner lifecycle and validate real
  Kit entry paths before treating the shared-stage fixture as Kit coverage. Do not project unsafe Audio cleanup.
  A host fixture extracts the current `Kit::renderOutput` body and links the real global effects stage. It covers the
  ordinary, Clip-stem, drum-stem with FX, and drum-stem bypass branches; bypass retains the supplied pitch and synthetic
  direct row-reverb contribution (`build/checks/fx-kit-entry-final.log`). The Kit object, row rendering and export state
  are stand-ins: this does not prove real Drum playback, Kit-bus ownership, file export or hardware behavior. An
  independent rerun passes (`build/checks/fx-kit-entry-independent.log`); an inverted stem-branch condition fails the
  expected comparison (`build/checks/fx-kit-entry-negative.log`). Kit currently has no bus routing storage, and its
  save-schema aggregation covers rows. Bus integration needs its own persistence and must detach before the yielding
  Drum destructor loop while preserving hibernation; existing Sound and Audio owners are not drop-in replacements.
  A scratch synthetic Kit wrapper exercises a separately registered owner through the shared effects stage and reports
  custom-route output, hibernation/revival and pinned retirement checks (`build/checks/fx-kit-bus-final.log`). An
  independent rerun also passes with a real active Delay buffer transferred during synthetic teardown
  (`build/checks/fx-kit-bus-independent.log`). This is not production Kit ownership or evidence for its editor,
  save/load, global switch, true concurrent destruction or actual Drum rendering. A hibernating Kit is outside the
  active Output scan; revival must reconcile its graph and resources with the current feature flag, including a flag
  change during hibernation. The scratch hibernate/revive test does not change the flag.
  A separate scratch Kit envelope uses the production routing codec and XML/JSON serializers to exercise independent
  row and bus data, absent bus data and rejection of malformed or duplicate blocks (`build/checks/fx-kit-codec-final.log`).
  It does not call Kit's actual serializer or publish a Kit owner. Its schema-5 marker is a test candidate, not a
  compatibility decision. See `build/checks/fx-kit-bus-prototype/integration.md` for target and lifecycle dependencies.
- `/root/control_graph` completed a control-model investigation and prerequisites independently
  of Audio lifetime work. Preserve automated base parameter values, account for distinct module instances and verify
  the control signal reaches a real effect; do not claim completion for an isolated graph or UI stub. A scratch host
  proof drives actual EQ Bass activity and coefficients from independent native LFO values with signed depth, and checks
  that the base parameter remains unchanged (`build/checks/fx-control-overlay-real.log`). The reusable test lives under
  `overlay/tests/fx_routing/control/`. The proof injects test hooks and
  does not test automation playback, graph, editor, persistence or target behavior. Develop the complete control model
  and a coherent LFO-to-EQ slice in the owning feature layer, then continue to the remaining requested modules and
  destinations; a single destination is not feature completion. The audio compiler now uses a bounded dependency sorter
  that can also represent control dependencies. Its cross-domain cycle test, exhaustive four-node ordering comparison,
  502-case audio graph check and ARM compilation pass (`build/checks/fx-control-dependencies.log`,
  `fx-control-audio-liveness.log`, `fx-control-compiler-arm.log`); the dependency test was independently rerun. A bounded
  signed-value mixer is tested but not used by production. With identical ARM Release flags, `compile()` reports a
  1,880-byte static frame versus 1,888 bytes before the sorter; both also have two 8-byte non-inlined compiler lambdas.
  The sorter is inlined. Library frames and the full caller chain remain unmeasured, so this is not a stack-safety proof
  (`build/checks/fx-control-proof/before.su`, `after.su`). The complete Layerctl stack replays with the current sorter
  and tests (`build/checks/fx-control-layer-replay.log`); replay does not prove a full firmware build. A separate
  scratch model tests typed endpoints, two independent LFO IDs and owner states, signed depths and EQ signal delivery
  (`build/checks/fx-control-proof/model-run.log`). It lacks actual audio scheduling, follower/envelope nodes, persistence,
  UI and an ID-reuse rule, and is not the firmware Patch schema.

- Prototype-to-firmware inventory: the prototype also lists Level / pan, Compressor, Chorus, Reverb, LFO, Envelope and
  Env follower. None is a distinct `ModuleType` in the current routing graph; do not count the existing Mod FX or
  shared Reverb Send/Bus as proof that their separate prototype modules are implemented. The prototype's control
  cables target individual automatable parameters and use signed percentages; the firmware graph currently models
  only audio ports and dB cable gains. Implement and validate those behaviors before declaring the feature complete.
- A dedicated Reverb module is not just another connection to the existing Song bus: the firmware has one global
  `AudioEngine::reverb`, and `dsp::Reverb` owns a variant of processor state. Its Mutable model alone embeds 32,768
  floats (128 KiB on the ARM target) before object overhead. Its processor takes mono input and accumulates stereo
  output. Independent module instances therefore need separately owned state, explicit input/output and mix semantics,
  allocation and tail lifecycle, and measured target resource limits; do not quietly route them to the shared bus. ARM
  Release compilation reports `sizeof(Reverb) == 131272` bytes, excluding allocator and graph-buffer overhead
  (`build/checks/fx-reverb-prototype/target-sizes.log`). Host tests exercise each real algorithm's impulse, tail, clear
  and independent state. Reapplying pan after construction, model change or clear is required; standalone initialization
  also needs explicit filter settings. `Reverb::base_`, Freeverb's spans and Mutable's engine point into the instance's
  own storage, so graph swaps, cloning and Undo cannot blindly copy or move the processor. Construct each instance in
  stable storage and specify settings and tail ownership explicitly. The reusable real-DSP test and independent rerun
  pass (`overlay/tests/fx_routing/reference/reverb/`, `build/checks/fx-reverb-independent.log`); these checks do not
  demonstrate graph execution or hardware timing. The existing processor accepts mono input and accumulates stereo wet
  output. Downmixing loses input side information in the wet path; two independently driven processors would require
  262,544 bytes per module before scratch and allocation overhead, with target cost unmeasured. Define wet-input and
  mix behavior before implementation rather than claiming a fully stereo effect from the mono-input API.
- The existing firmware `LFO` has block rendering and its own phase state. `Envelope` has note-triggered APIs tied to
  Sound/Voice as well as a lower-level render API. Track-level control modules need explicit trigger, ownership and
  lifetime semantics across Audio, Synth and Kit, not an assumption that a voice envelope works unchanged on a bus.
  The prototype does not establish those runtime semantics; trace the existing parameter and note paths before choosing
  an implementation, and retain the requested control modules and parameter connections in scope.
- Instance limits also need an explicit design: the current compiler rejects duplicate types and uses fixed IDs for
  the existing processors, while the prototype assigns limits only to selected module types. Do not infer that every
  future control module must be a singleton. Independent instances need distinct IDs, runtime state, parameter ownership,
  persistence and bounded resource accounting; existing upstream processors may still impose real per-type limits.
- The existing global effects read unpatched parameter values in several processing functions, including EQ, filters,
  Delay, volume and pan. A control cable must affect the value used for processing without writing its transient output
  into the saved or automated base value. Trace each destination's conversion and update cadence, including Sound's
  patched parameters, before defining the shared modulation path; reading a value in the editor is not sufficient.
  EQ specifically checks the unpatched base values to decide whether each band is active before calculating its
  coefficients. A neutral base value with nonzero modulation must drive both the activity check and coefficients from
  the same effective value; otherwise modulation can remain inaudible. Preserve base automation and verify real audio.
- Audio and control nodes require a shared dependency schedule: an envelope follower can consume an audio node and
  modulate a later node. Reject mixed-domain cycles such as EQ output → follower → the same EQ parameter. Module
  instances need distinct settings, automation and live state; save, clone and Undo must carry settings and cables,
  while an owning track controls runtime state. Combine control and base values transiently at each destination.
- A generated host harness extracts current SessionView function bodies and exercises the scratch Row new-Audio-Clip
  insertion failure. It confirms the ordinary failure removes the unused new Output (`build/checks/fx-session-failure4.log`).
  The same harness covers Grid clone insertion failure and confirms an existing Output and active Clip are preserved
  (`build/checks/fx-session-failure6.log`). A third case covers Grid new-track insertion failure and preserves the
  neighboring Output and active Clip (`build/checks/fx-session-failure7.log`); that case simulates the Audio menu
  selection and navigation mapping. A controlled callback that attaches another Clip during Grid insertion failure
  ran and preserved the claimed Output and selected that Clip (`build/checks/fx-session-failure8.log`). Unrelated view
  and instrument paths use fail-closed stand-ins. A separate controlled negative test unlinks the new Output during
  insertion failure, retains its storage, and confirms the candidate cleanup accesses it after unlink
  (`build/checks/fx-session-unlink9.log`). This establishes stale membership, not a real freed-object access; it leaves
  the cached-Output lifetime gap open. Hardware dispatch remains untested and the draft is not in the layer. After
  reporting this result, `/root/audio_output_integration` stopped on an automated safety-filter error while investigating
  a lifetime remedy. Preserve the scratch draft and the passing and negative controls for the next lifetime test.

### Latest status and next work

- The independently allocated Audio routing owner and registry have focused tests. Editor, Undo, feature switching
  and cleanup still need integrated verification; do not make a device build from this draft.
- Extend that primitive into a detached Audio routing owner containing graph, transition, handoff, scratch and overdub
  state. Its destruction must wait for pins, and Audio Output deletion must be able to transfer Delay buffers without
  allocation or free. Test the owner independently before connecting the existing Audio Output paths.
- The detached owner prototype passes independently rerun real-Delay and lifetime tests and ARM object compilation
  (`build/checks/fx-audio-owner-verified.log`, `fx-lifetime-verified.log`, `fx-audio-owner-arm.log`). The compiler
  initially reported a 3,288-byte `prepareInitial` frame, above the 2,000-byte warning threshold. The prototype is not
  used by firmware yet; it also needs detached edit/activation preparation, track integration and overdub preallocation.
- Initial preparation now uses a separately allocated context: allocate it before validating and copying the source
  patch under audio exclusion, then do the yielding preparation from that detached snapshot. Host tests pass after
  the change (`build/checks/fx-audio-owner-heap-verified.log`); ARM compilation reports a 48-byte static frame for
  `prepareInitial` (`build/checks/fx-lazy-arm/audio_owner.su`). Full call-chain stack use is not measured.
- `/root/audio_output_integration` drafted Audio Output integration in the ignored scratch projection only. The draft
  adds owner attachment, retirement at destruction, a bounded retirement-drain pass, and render/Panic/save handling
  for an attached owner. It compiles for ARM, but no normal caller attaches an owner; edits, Undo, feature switch,
  overdubs and service still use the old path. Do not project or build this draft as a complete or safe integration.
- The scratch draft's legacy/no-owner Audio Clip host comparison passed
  (`build/checks/fx-audio-owner-integration-host.log`). It does not test owner attachment or playback. Final render
  guards were subsequently ARM compiled (`build/checks/fx-audio-owner-integration-final-arm.log`), but were not
  included in that host run. The draft remains unprojected while the missing owner paths are implemented.
- `/root/audio_owner_primitive` implemented transactional detached Audio owner edit and feature-activation
  preparation with pinned lifetime and no allocation or free in commit. An independent rerun passes real-Delay
  tests including stale target, rate and stable Delay topology, cancellation and allocation failure
  (`build/checks/fx-audio-owner-reviewed.log`); affected ARM code compiles
  (`build/checks/fx-audio-owner-reviewed-arm.log`). `/root` retains editor, Undo, switch and integration work.
- `/root/audio_output_integration` drafted unprojected Audio Output owner loading, membership-aware edit/copy,
  overdub transfer and retirement. The layer patch and shared editor, Undo and toggle are not yet connected.
- Audio routing Undo now uses a pinned detached owner. Host tests cover removal, unlink/re-add, address reuse,
  allocation failures and action destruction (`build/checks/fx-audio-undo-owner-final.log`), and ARM compilation
  passes (`build/checks/fx-audio-undo-owner-arm-final.log`). End-to-end Undo still depends on the logger repair.
- `/root/audio_owner_primitive` added a failing production-coordinator regression showing the current global switch
  skips detached Audio owners while changing Sound and the flag (`build/checks/fx-global-detached-mixed.log`). The
  bounded all-or-nothing publication remains unimplemented: it must account for owner retirement, Song membership,
  Delay-rate changes and render transitions during preparation.
- A single global publication requires staged per-owner handoffs and invalidation of owner/population/graph changes;
  publishing the flag alone cannot safely install current prepared resources. Continuously automated Delay rates make
  exact-rate revalidation potentially starve. Full-range preallocation would require up to 705,760 bytes per Delay;
  three such buffers exceed the current allocator's 2 MiB large external region before overhead. Do not use that as a
  general solution without a viable memory design and target/DSP evidence.
- An exact-size reservation can be initialized at a render boundary only when the current positive effective rate
  needs no more than its capacity. The existing Delay buffer size calculation divides before clamping and narrows to
  32 bits; its render setup also divides by a shifted spin rate. Validate domains and clamp in a wide type for any
  new API, and prove bounded resampling work across its allowed rate ratio. A size-class preflight may reduce memory
  but can retry indefinitely under automation and introduces an owner-count-dependent audio pass; it is not yet a
  complete switch design. The 705,760-byte worst case applies only to owners that actually need a new Delay handoff.
- A real `Sound::render` host fixture reproduces Delay activation with an input-to-output graph containing no Delay,
  positive feedback and a synthetic active-tail counter (`build/checks/fx-real-sound-probe28.log`). It has no sounding
  voice. The scratch Sound guard makes that regression pass (`build/checks/fx-real-sound-probe29.log`). A separate
  synced transition confirms the pre-fix path feeds the already transformed rate back into setup, while the guarded
  version calls setup once with the raw rate (`build/checks/fx-real-sound-probe33.log`, `fx-real-sound-probe31.log`).
  A seeded non-silent Delay-tail baseline matches before and after; oscillator voice and hardware coverage remain open.
  The independent fixture rerun passes (`build/checks/fx-real-sound-independent.log`), the guard is folded into the
  routing layer, and full Layerctl replay passes (`build/checks/fx-sound-guard-final-layer.log`).
- Routing Action preparation has two reproduced hazards: Clip growth during allocation can exceed the allocated
  state count, and same-count replacement can silently snapshot the wrong Clip
  (`build/checks/fx-action-snapshot-hazard.log`). Repair needs Song lifetime and Clip population/order invalidation,
  safe Kit selected-drum indexing without an unbounded traversal under exclusion, and coordinated history commit and
  Redo cleanup. This is an own-layer defect; do not rely on routing Undo until it is fixed.
- The unprojected Action snapshot draft now validates mutation epochs while capturing Clips and traverses Kit rows
  incrementally under short audio exclusion. Extracted production snapshot tests pass, including a Song change away
  and back (`build/checks/fx-routing-action-prepare-host3.log`). Affected ARM objects compiled before the latest Song
  assignment hooks. Graph/history publication, Undo re-entry, hook coverage and latest target compilation remain open.
- The latest Song-switch hook sources compile for ARM. `Action::prepareForDestruction` can yield, so a routing Undo
  must also retain the selected Action and consequence across preparation; a history-head check alone is not enough.
  `updateAction` traverses Clip state after publication and cannot simply run inside a bounded atomic commit.
- The scratch routing Undo now prepares the route before atomically committing it with the history move, pins the
  Action during preparation/navigation, validates Clip identities and fences Kit Drum-list mutations. Its ARM
  ActionLogger and consequence objects compile; extracted-method tests pass. This is incomplete: editor entry and
  gain coalescing do not yet share the transaction, navigation and Redo-cleanup lifetime are not fully established,
  and full ActionLogger workflow coverage remains incomplete.
- A production-linked host fixture now runs an Audio routing edit, Undo and Redo through the actual editor,
  ActionLogger, Action and FX consequence (`build/checks/fx-real-action-logger-sixth/clip-public-play`). Its Clip
  arrays are empty, the selected Clip and UI/device services are host stand-ins, and it does not cover deletion,
  failures, address reuse, Sound or cleanup re-entry. The unverified Song cleanup lifetime remains a blocker.
- The extended real-logger fixture refuses routing Undo when its Clip is removed or replaced and permits it after
  the original Clip object is reinserted; Redo then passes (`build/checks/fx-real-action-logger-membership2/clip-public-play`).
  It uses real ClipArray and iterator code over a bounded host pointer-array stand-in. It does not exercise the real
  Clip-existence Undo workflow, target allocator, Sound or cleanup re-entry.
- The real-logger fixture additionally passes three allocation-refusal cases and refuses a different current Song
  without changing the graph or history (`build/checks/fx-real-action-logger-failures/clip-public-play`). Same-address
  Song reuse, actual Clip-existence Undo, Sound routing and Song destruction during Redo cleanup remain open.
- Two additional allocation failures during real ActionLogger Undo preparation preserve graph and history in the host
  fixture (`build/checks/fx-real-action-logger-undo-failure/clip-public-play`). The changed Clip recording fallback
  is separate and is not covered by that test.
- The resumed ActionLogger test covers history deletion and replacement at the same addresses. Its allocation hook
  previously ran only when the Audio owner probe was disabled. With the hook fixed, the earlier editor fails at
  case 27 in `build/checks/fx-real-action-logger-hook/clip-public-play`. The editor now assigns a gesture ID to a
  new gain entry and checks the current Undo head after preparation. It retains no Action or consequence pointers
  between turns. The original regression passes in `build/checks/fx-real-action-logger-gesture/clip-public-play`.
  The fixture uses the layer editor and the staged logger and consequence from `build/checks/fx-lazy-source`.
  Song/backup-array teardown and actual Clip-existence Undo remain unverified.
- The real ActionLogger host fixture now also passes nested history deletion during Redo cleanup
  (`build/checks/fx-real-action-logger-reentry/clip-public-play`). This controlled callback is not actual audio
  scheduling and does not cover Song destruction or backup-array mutation during cleanup; those remain open.
- Initial routing-action preparation now also validates the history epoch across allocation; its focused host test
  and ARM object pass. Redo cleanup can yield while consequences still use a Song that may be destroyed, so detaching
  the Redo list alone is insufficient. The gesture ID protects gain edits, not general Song teardown. Do not
  project the draft until cleanup and graph/history publication have complete lifetime and integration tests.
- `ConsequenceClipExistence` is the projected consequence that needs the Song during destruction; it removes backed-up
  parameter managers before deleting a detached Clip. The Song can be destroyed on load, clear or old-Song cleanup.
  A routing-specific lifetime strategy must cover those paths and test memory pressure and teardown, not simply hold
  a raw Song pointer. The earlier implementation from `/root/audio_owner_primitive` remains in scratch.
- Draft routing-Action pin/deferred-destruction and stable Clip identities pass extracted-method tests, and affected
  ARM objects compile. They are not connected to Undo yet. The audit found `ClipArray::ensureEnoughSpaceAllocated`
  also needs a mutation bracket, now drafted. Kit row cursors need their own lifetime protection across incremental
  snapshot steps; Clip-array epochs alone do not protect a deleted Drum. Actual ActionLogger tests remain required.
- The independent mutation audit found Clip insertion, removal, swap and replacement covered in the scratch draft;
  `ensureEnoughSpaceAllocated` needed an additional guard and now has one. The inspected Clip-existence Undo retains
  and reinserts the same Clip object. All three runtime `currentSong` assignments found in the projected source are
  guarded in scratch. This is not yet proof for every Kit-row mutation or the complete ActionLogger workflow.
- Kit linked-list writers include `addDrum`, `removeDrumFromLinkedList`, destruction and save-time unlink/rebuild.
  Saving may yield while the list is rearranged, so a mutation fence must span that whole operation. The snapshot
  cursor itself has no explicit yield; an interrupt-driven Drum deletion has not been demonstrated. Treat the cursor
  as lacking a lifetime guarantee rather than describing a confirmed reachable use-after-free.
- `/root/audio_output_integration` adapted the Audio routing editor to pin its selected owner, snapshot patches and
  prepare membership-checked edits. The editor and Audio Output compile for ARM; ownerless unlink/re-add is tested.
  Actual UI interaction and ActionLogger atomicity remain unverified, and the layer is not ready to project.
- Active `/root/audio_output_integration`: design a bounded all-or-nothing global routing-flag publication, accounting
  for Audio and Sound owner changes, current playback topology and Delay rates. Do not replace the unsafe coordinator
  with a partial switch or expose the feature until the transaction can be proved and tested.
- The actual Audio routing editor now passes a host fixture for default-owner attach, graph edit, gain coalescing,
  cancellation, refusal, unlink and removal (`build/checks/fx-editor-audio-probe/clip-public-play`). Song, Clip,
  Audio Output and the FX consequence are real scratch code, but ActionLogger and UI are typed stand-ins; Undo/Redo
  and physical controls are therefore not proven. The gain check does not independently verify each turn's value.
- New-track overdubs need a prepared destination owner in the pinned source owner, not just the existing reservation
  of a patch and raw buffers. Reserve and validate that owner outside the audio callback; transfer it without
  allocation during launch and reclaim cancelled reservations on the control side. Until this exists, loading routes
  into the detached owner would lose custom routing on overdubs.
- The Audio owner now has a preallocated overdub-owner slot and a retryable queue for stale or lease-held candidates.
  Independent real-buffer, registry and ARM checks pass (`build/checks/fx-audio-deferred-reviewed.log`,
  `fx-audio-registry-reviewed.log`, `fx-audio-deferred-reviewed-arm.log`). The scratch Audio Output transfers a
  prepared owner without allocation and ARM-compiles (`fx-audio-owner-overdub-queued-arm.log`); its earlier
  production-linked host fixture passed before the Song-membership changes. Clone, editor, Undo and global switch
  integration remain required.
- The scratch overdub entry now separates the old transfer into a non-inlined helper. ARM stack reports show 32 bytes
  for the owner-backed entry and 1,336 bytes for the legacy helper (`build/checks/fx-audio-owner-overdub-stack-arm.log`).
  This is per-function compiler output, not a measured call-chain high-water mark.
- `/root/audio_output_fixture` added production-linked Audio Output owner-overdub cases. Its host run passes for
  enabled/disabled routing, missing and reused reservations, failed attachment, setting mismatch, source/target
  teardown and allocation/free counters (`build/checks/fx-audio-owner-e2e.log`). It uses host Song, allocator and
  device stand-ins and an unprojected scratch source; it is not target or real-Song evidence.
- The same fixture now exercises the scratch Audio Output's pinned copy helper: same-owner no-op, preparation
  allocation failures, source generation changes, successful copy and source or destination deletion. The copy,
  overdub and existing Audio Clip/Grain checks pass (`build/checks/fx-audio-owner-copy-e2e.log`). Song membership
  invalidation is not in that version and remains a blocker.
- The Grid new-column clone and the non-audio `AudioClip::cloneOutput` branch also read the old embedded patch
  directly. Both callers must copy from the live detached owner safely before owner-backed loading can be projected;
  a successful clone must not silently fall back to the default graph.
- Active `/root/audio_output_integration`: migrate those clone callers in ignored scratch sources using the pinned
  copy/overdub helpers. Preserve existing targets and graphs on failure; test the real entry points before projection.
- An arbitrary Grid target has no owner pin before attachment. A safe migration needs a bounded Audio Output lifetime
  and membership check covering teardown from its start, plus atomic publication of a new Output and its token. Grid
  insertion itself changes Clip epochs, so it cannot simply refresh a snapshot after a yielding mutation. A
  destructor-only counter or a post-factory pin leaves a gap. Design and test the complete lifecycle before wiring it.
- Song teardown is already covered by the scratch routing-snapshot mutation guard. Independent backed-up
  parameter-manager insertions and removals are not; a newly created Audio Output may have no active Clip and fall
  back to that mutable container for its Delay rate. Add and test an appropriate manager-lifetime/mutation guard
  rather than assuming a valid Output token also protects its parameter manager or simply rejecting normal targets.
- An existing failure path can leave a dangling Audio Output active-Clip pointer: Session's new Audio Clip is set
  active before insertion, and insertion failure directly destroys it while leaving its newly created Output linked.
  The same Session path exists in the local Synthstrom checkout. Grid has a corresponding candidate failure path;
  verify its exact ownership and add an independently owned prerequisite bugfix layer with real failure tests.
  Do not rely on a mutation epoch to make an already-stale pointer safe.
- The backed-up lookup uses binary search rather than a linear scan. A separate saturating, nesting-aware writer
  epoch is a candidate for guarding the scalar rate snapshot, but it must cover both Song backup-array mutations and
  ParamManager collection moves/destruction, including active-Clip swaps. The writer audit is in progress; do not
  treat a Song-only array guard as sufficient.
- An unintegrated scratch guard now brackets the identified backup-array and ParamManager ownership changes; a Song
  helper copies only the scalar rate under exclusion. Song and ParamManager compile for ARM
  (`build/checks/fx-param-guard-song-arm.log`, `fx-param-guard-manager-arm.log`). A production-linked fixture and
  complete writer audit are in progress; routing transactions still use the old snapshot method.
- A production-linked host fixture now backs up a real unpatched manager for a new ownerless Audio Output and verifies
  snapshot refusal during backup insertion, nested mutation and epoch saturation (`build/checks/fx-manager-guard1.log`).
  Its array storage is a bounded host stand-in. Removals, active-Clip manager lifetime and routing integration remain open.
- The expanded real-Song fixture now also rejects snapshots during backup stealing and deletion by Output, then
  returns the retained rate after the writer exits (`build/checks/fx-manager-guard2/clip-public-play`). Clip-specific
  and bulk deletion, in-place replacement, active-Clip ownership and transaction integration remain open.
- It also rejects a reentrant snapshot at the audio-service point in real Clip-specific backup cleanup, then preserves
  the saved rate (`build/checks/fx-manager-guard5/clip-public-play`). This does not test mutation of the backup array
  during cleanup, bulk deletion, active-Clip ownership or transaction integration.
- `routingDelayRateSnapshot()` currently uses `getUnpatchedParamSet()` as a nullable accessor, but that accessor
  freezes when the expected collection is absent. Check the collection type before access and test the missing case;
  that check alone does not protect a manager that is concurrently moved or destroyed.
- A real Audio Output host fixture reproduced that freeze with an empty active-Clip manager
  (`build/checks/fx-empty-manager-before.log`); the scratch precheck returns zero instead
  (`build/checks/fx-empty-manager-after.log`). Concurrent manager lifetime, backed-up lookup and zero-rate handling
  at every transaction caller remain unverified. The scratch change is not projected.
- The recording failure fallback also checks only the old embedded graph. An owner-backed custom route would be
  mistaken for default and could record into the source track after a failed clone; include this Clip caller in the
  scratch migration. The operator does not require compatibility with older experimental routing formats, but
  standard fixed-chain songs and current-session routing must not be silently changed.
- The scratch Clip guard now checks owner-backed routing. A real Clip entry-point host case passes when destination
  creation fails: it leaves the source Output selected and marks the overdub refused (`build/checks/fx-overdub-failure7.log`).
  That fixture injects failure while creating the destination, not a later owner-reservation failure; the latter is
  tested only at the separate owner slot. The guard is not projected into the layer.
- A pin proves an Audio Output is alive, not that it remains in its Song. Some unlink paths may yield before the
  destructor retires the owner. Audit all mutations and add bounded membership invalidation before permitting an
  edit or copy to commit to an unlinked track; preserve temporary replacement and hibernation semantics.
- The real Song host fixture now unlinks and re-adds an ownerless selected Audio Output during candidate allocation.
  The old membership epoch is rejected and the current one attaches (`build/checks/fx-membership-ownerless.log`).
- `/root/audio_owner_primitive` stopped with an automated safety-filter error while working on Song/Clip mutation and
  action-history safeguards. Its scratch Song includes an unverified parameter-manager pointer revalidation. Review
  the partial work and continue safe diagnostics; bounded exclusion, cleanup lifetime and retry/refusal remain open.
- Continue that worker's ActionLogger task through editor graph/history publication, gain coalescing and safe Redo
  cleanup, preserving navigation and other Undo behavior. Validate through real ActionLogger and FX consequence code.
- `/root/audio_output_fixture` audited Session and Arrangement Clip-array mutation and Clip Undo recreation. The
  inspected Undo retains its Clip object; current scratch guards include the identified array operations and runtime
  Song assignments. Kit save-time linked-list mutation has a separate bracket. Further full-workflow tests remain.
- `/root/audio_output_fixture` prepared the ActionLogger and FX consequence fixture. Keep real history behavior in
  the test and fail if the fixture unexpectedly calls an unrelated service.
- `ConsequenceOutputExistence` can unlink an Output for Undo while retaining the object and its graph for Redo.
  Destructor-only invalidation is therefore insufficient; removal must invalidate live membership without destroying
  the retained owner, and restoration must republish it. `Song::deleteAllOutputs` also unlinks without the ordinary
  removal helper and needs coverage.
- Additional Audio membership mutations occur at Song load's direct append and `replaceOutputLowLevel`; hook them as
  well as `addOutput`, `removeOutputFromMainList` and `deleteAllOutputs`. Keep hibernating/Undo-retained owners and
  patches intact, invalidate work across unlink and relink using a saturating membership generation, and associate
  membership with the owning Song. Arranger reordering changes list order but not membership; a separate owner
  registry must not treat it as deletion. `replaceInstrument` temporarily unlinks only Instrument outputs.
- The scratch Song draft locates list splice points before entering audio exclusion to avoid an unbounded locked
  traversal. It is not yet proved that an interrupt cannot remove that predecessor before the splice. Scheduler
  re-entry at explicit waits is documented, but that does not rule out direct IRQ mutation. Audit this boundary or
  redesign it before projecting the hooks; do not claim atomic Song membership from the draft alone.
- The Audio owner and registry now support Song-specific online/offline membership. Offline owners retain their
  patches and Undo pins; edit and activation snapshots reject leave/re-entry even when the same address is reused.
  Saturated epochs still permit Undo/Redo membership changes but reject new snapshots. Independent host tests and
  ARM compilation pass (`build/checks/fx-audio-membership-reviewed.log`,
  `fx-audio-membership-registry-reviewed.log`, `fx-audio-membership-arm.log`). Song hooks and Audio callers remain
  scratch work and have not yet been verified together.
- Add a bounded membership-invalidation fallback that takes an inconsistent owner offline without freeing or
  freezing, and tag preallocated overdub destinations with their source Song and membership epoch. An Undo unlink
  and re-entry must invalidate a reservation made before that transition, even if the route generation is unchanged.
- The owner/registry draft now implements that fallback and tags reservations with Song and membership epoch. A
  population fault blocks global routing snapshots until all attached owners retire, then may clear without reviving
  old snapshots; epoch exhaustion remains fail-closed. Independent owner/registry host reruns and ARM compile pass
  (`build/checks/fx-audio-song-final.log`, `fx-audio-song-registry-final.log`, `fx-audio-song-final-arm.log`).
- `/root/audio_output_fixture` drafted Song membership hooks in the ignored source projection. The real Song host
  fixture passes add, unlink/re-add, replacement, delete-all and wrong-Song fail-closed cases while checking that
  allocation and free do not occur inside exclusion (`build/checks/fx-membership-run-4.log`). Song ARM compilation
  passes (`build/checks/fx-membership-song-arm.log`). Replacement uses a stand-in for two empty ClipInstance vectors;
  non-empty arrangement replacement, direct deserialization and predecessor/IRQ safety remain unproven. Keep the
  layer patch untouched until the owner and all callers are integrated and reviewed.
- `/root/audio_owner_primitive` drafted the Audio-engine slow-service traversal using pinned, Song-scoped owner
  registry entries. Focused host tests cover retirement, re-entry and Song filtering; the ARM object compiles. It
  removes the legacy Output-list service and therefore must not be projected until custom Audio routes and their
  callers are migrated or an equally safe legacy fallback exists. The focused host test
  `build/checks/fx-slow-service-regression` covers retirement during service, re-entry, Song filtering and pin
  release; ARM compilation passes (`build/checks/fx-audio-engine-registry-traversal.log`). A Song change during
  service is guarded in code but not directly tested. The separate pending-overdub Clip cleanup loop still needs
  a lifetime audit across its own yielding removal.
- Sound edit and activation transactions had the same stale-topology exposure. They now recheck the playing Delay
  topology, rendered state and stable transition after yielding preparation and at commit. Cancellation detaches
  owned pointers and guards re-entry before freeing, while retaining the owner pin until cleanup ends. Real/stub host
  regressions and ARM owner compilation pass (`build/checks/fx-sound-topology-reviewed.log`,
  `build/checks/fx-sound-topology-reviewed-arm.log`). Actual Sound playback, action-logger integration and target
  timing remain unverified.
- The scratch Audio draft now loads a parsed detached route into an owner, refuses owner-backed audio-thread overdubs
  until a destination owner is reserved, and has a pinned static edit helper. It ARM-compiles, but the editor, Undo,
  switch and clone callers do not use it yet. The Delay-rate lookup's parameter-manager fallback uses binary search
  with signed 32-bit indices rather than a linear scan; its complete target interrupt duration remains unmeasured.
- `/root/kit_bus_trace` traced the Kit master-bus render, menu, persistence and ownership paths. The real shared
  effects stage now has a Kit-mode host comparison: fixed and forced routed output, reverb and recorder samples
  match with normal and self-overdub capture (`build/checks/fx-kit-shared-stage.log`). The fixture uses a synthetic
  source and does not exercise the actual Kit/Sound Drum mix, stems, persisted graph or device.
- The fixture also runs a deliberately attenuated custom Kit route and confirms it changes the signal. This requires
  the graph's reverb destination and current effects draft; an earlier run mixed an older projected implementation and
  omitted that destination. With both supplied, the default comparisons and custom-route check pass. The custom
  check compares two otherwise identical graph routes at -0.001 dB and -6 dB, with the same reverb destination, so
  it cannot pass merely because one route has a destination (`build/checks/fx-kit-current-stage-final.log`). This
  does not establish actual Kit-track integration.
- Detached Audio owner edit and feature-switch contexts now pass real-Delay host cases for allocation failure,
  deletion, stale rates, cancellation and matching handoffs. Their contexts pin owners until discarded; publication
  across multiple tracks is still unresolved. Affected methods compile for ARM with 48-byte reported static frames
  for the edit preparation and the exercised wrapper calls (`build/checks/fx-audio-owner-transaction-arm.log`,
  `build/checks/fx-lazy-arm/audio_owner.su`); full stack use and target timing remain unmeasured.
- A further review found that a render transition can settle on a different Delay topology without changing the
  routing generation. Both Audio transaction types now reject the stale topology; a regression drives the actual
  fade, handoff and stable state. Independent host and ARM reruns pass (`build/checks/fx-audio-owner-stable-reviewed.log`,
  `build/checks/fx-audio-owner-stable-arm.log`). This is still isolated owner code, not live Audio integration.
- The Audio lifetime registry primitive passes a separately rerun host test for removal, address reuse, pin overflow
  and generation exhaustion (`build/checks/fx-lifetime-independent.log`). It is not yet connected to firmware.
- The Kit master renders summed rows through `GlobalEffectableForClip`, so its graph needs Audio-like global FX
  semantics. Keep stem export that deliberately bypasses Kit FX and the Sound Drum sends directly to Song reverb.
  Add a Kit-specific routing menu and target; the shared global FX menu also serves unsupported Song contexts.
  Persist the bus separately from Sound rows and check save-schema compatibility. Kit destruction must detach its
  owner before the destructor yields; hibernation must preserve the owner's graph.
- `/root/audio_owner_design` compared detached routing ownership with deferred Output destruction. Deferring the
  Output destructor also delays recorder, monitoring-claim and Grain cleanup, so it would change track deletion
  semantics. Retaining allocation after destruction would not preserve the C++ object lifetime. Continue with a
  detached routing owner, while transferring upstream Delay buffers during actual Output destruction.
- `/root/audio_lifetime` audited the Audio Output lifetime read-only. Editor and Undo can also retain the Output
  across allocation; the post-commit service traverses the same mutable list while freeing or allocating. The existing
  retirement node saves resources after destruction, but does not keep the containing Output or an in-flight embedded
  handoff alive. An owner detached from the Output and pinned during preparation and cleanup is a candidate design;
  it must also transfer Delay buffers safely and preserve overdub reservations.
- A new production-coordinator regression simulates an Audio Output being removed during allocation. The stand-in
  remains allocated so it can detect the invalid access without undefined behavior. The test currently fails at
  `fxAccessesAfterRemoval == 0` (`build/checks/fx-audio-removal-regression.log`): the coordinator calls into the
  removed Output. Keep this test and make it pass by fixing the lifetime, not by suppressing the assertion.
- A second regression exercises the real Audio routing Undo consequence with the same controlled removal. It also
  records an invalid post-removal access and fails (`build/checks/fx-audio-undo-removal.log`). Both checks are currently
  red by design while the defect remains; the shared runner stops at the first failure. The Audio-engine slow routine
  also traverses Outputs while servicing routing resources and needs the same safe ownership treatment.
- Active `/root`: design Audio routing ownership and publication across editing, Undo, switch, destruction, re-entry
  and overdubs. Account for a retired owner, pins, Delay buffer transfer, and non-yielding render/retirement paths;
  add adversarial tests for each before treating the feature as safe. A registry alone does not make global
  publication bounded or prevent a prepared Delay rate from going stale.
- Before the wider ownership change, make Delay handoff reclamation detach its buffers under short audio exclusion
  before freeing them. Test destruction or nested cleanup during the first free with real Delay buffers. This addresses
  the handoff's duplicate-ownership window only; it does not keep an Audio Output alive through later service work.
- The handoff now moves active retired buffers to local ownership under audio exclusion before any free. A real-buffer
  host test retires an Output during the first free and confirms the retirement node cannot capture that allocation;
  the test passes (`build/checks/fx-detached-handoff-final.log`). Sound owner host tests and ARM compilation of Audio
  Output and the Sound owner pass. This does not fix callers holding a stale Output, prove target timing or make the
  red deletion tests pass. Layer replay passes (`build/checks/fx-detached-handoff-layer.log`).
- The host Delay allocator and deallocator now assert that audio exclusion is not held. The real-buffer handoff and
  Sound-owner tests pass with that check (`build/checks/fx-detached-handoff-lock.log`, `build/checks/fx-owner-lock.log`).
  This checks the tested cleanup paths, not target interrupt duration or the remaining Audio service lifecycle.
- Active `/root`: resolve Audio Output lifetime during feature-switch preparation and control-side Delay cleanup.
  Audio Outputs can be removed while allocation or reclamation yields; the current traversal and embedded cleanup
  state can then outlive the object. Treat both as safety blockers, including editor and Undo paths that depend on
  the same lifetime. Trace and protect the full ownership and overdub lifecycle before a device build.
- The combined switch prepares Audio and Sound owners, but its final interrupt-excluded transaction grows with the
  number of tracks. Establish a bounded publication design or credible target deadline evidence; a passing mocked
  transaction does not establish either. Do not add an arbitrary track limit to conceal the issue.
- Sound Delay retirement now has a control-side service queue and focused real-buffer tests; the combined coordinator
  has mocked multi-owner tests. Their results do not establish real playback, Audio Output lifetime or device timing.
- Still required: Kit master-bus routing, control cables, complete processor and UI behavior, actual Song and preset
  save/reload, real Synth and Kit playback, Undo integration, full firmware build and physical checks. The reviewed
  prototype and the NL feature flag remain the intended interface and compatibility boundary.
- The entries below preserve the progression and evidence; earlier `Active` and `Next` entries are historical when
  they conflict with this handoff.

- Active `/root`: trace Song, instrument preset and Kit row persistence before connecting Sound routes. The Song marker
  aggregates Clip and Output requirements; standalone instrument saves use the Output requirement, and Kit scans its
  Sound Drums. Add domain-aware decoding and test rejection without changing the destination before wiring save/load
  and copy paths. Do not advertise a new compatibility schema until all supported Sound and Kit load paths handle it.
- The Sound decoder now rejects Saturation and Filters, which the post-mix Sound renderer cannot represent, before it
  replaces the destination. Production XML and JSON round trips test the Sound default and rejection of an Audio
  default without mutation, plus a custom Sound route with a changed color and cable gain
  (`build/checks/fx-sound-domain-load-final.log`). The Audio Output ARM object and full Layerctl replay pass
  (`build/checks/fx-sound-domain-arm-audio.log`, `build/checks/fx-sound-domain-load-layer.log`). The compiler
  reports a 2,072-byte decoder stack frame, so call-chain stack measurement remains open. Song,
  Synth preset, Kit preset, and individually saved Sound Drum routes each need the new compatibility requirement:
  `SoundDrum::writeToFileAsInstrument` writes its own marker, independently of Output. Sound save/load and clone
  remain unimplemented.
- Active `/root`: implement a prepared-owner load path before enabling schema 4. Sound loading creates a detached
  owner, prepares its graph and scratch on the control side, and publishes it only after successful decoding and
  preparation; failure must release the detached resources without taking a live Sound's Delay buffers. Check
  allocation failure, bypassed Delay, feature-off loading and owner retirement. Then wire each save marker, row copy
  and actual Synth and Kit UI before advertising compatibility for the new schema.
- Before wiring the loader, distinguish an attached owner from one that was primed but never published. Permit the
  latter to be discarded only before any render or active prepared edit; once attached, only Sound retirement may
  destroy it. Exercise both allocation failure and successful preparation with the production DelayBuffer fixture.
- Sound attachment now marks its owner under audio exclusion; a primed but unattached owner can be discarded only
  before rendering and after its prepared edits are gone. Real-Delay and stub tests cover allocation failures,
  a pending bypass handoff, and rejection of attached-owner disposal
  (`build/checks/fx-sound-discard-final.log`). The Sound ARM object compiles
  (`build/checks/fx-sound-discard-arm.log`); Layerctl replay passes (`build/checks/fx-sound-discard-layer.log`).
  Actual loading, copying, markers and Synth/Kit playback remain open.
- Active `/root`: connect `Sound::readFromFile` to the domain-aware decoder and prepare an independent owner before
  attaching it. Allocate the large prepared-edit object outside the stack, reject duplicate route blocks, and clean up
  every error path. Keep route writing and schema 4 disabled until all save roots and compatibility tests are wired.
- The Sound parser now decodes one route block and prepares an owner before attachment; the default route requires no
  owner. The same preparation function passes allocation-failure, invalid-domain and successful custom-route tests
  with the real DelayBuffer (`build/checks/fx-sound-loader-preparation.log`). The Sound ARM object compiles
  (`build/checks/fx-sound-loader-preparation-arm.log`), and Layerctl replay passes
  (`build/checks/fx-sound-loader-layer.log`). This is not yet a complete Sound load test: the actual Sound/Synth/Kit
  deserialization paths and duplicate-block rejection still need production-linked coverage.
- Active `/root`: write custom Sound routes from the Sound serializer and add cumulative local schema 4 to each
  save root: Synth Output, Kit Output and standalone Sound Drum. Song already aggregates Output requirements.
  Keep unmodified Sounds on the existing schemas; reject schema 4 in older firmware and preserve schema 1–3
  requirements. Exercise individual Sound, combined Kit and Audio-plus-Sound Song compatibility before claiming
  save/load support.
- Custom Sound routes are now written by the shared Sound serializer. Synth Outputs, Kit Sound Drums and standalone
  row saves report schema 4; Song aggregates Output requirements. The new compatibility evaluator and combined
  requirement test pass (`build/checks/fx-sound-save-codec.log`), and the preceding schema-3 evaluator rejects schema 4
  even with its firmware-version override enabled (`build/checks/fx-sound-schema3.log`). Sound, Sound Drum, Sound
  Instrument and Kit ARM objects compile; the full layer replay passes (`build/checks/fx-sound-save-arm-*.log`,
  `build/checks/fx-sound-save-layer.log`). These checks do not exercise complete Song or preset save/reload,
  Sound cloning, on-device behavior or custom-route editor access.
- Active `/root`: preserve a Sound's custom route through the existing Kit-row clipboard and paste path. Snapshot the
  source route before any allocation can yield, create independent owner and scratch resources for the new Sound, and
  let the existing clipboard error path discard the uncommitted Sound on failure. Share the same installation logic
  with the loader and test independent edits, allocation failures and source retirement during preparation.
- The Sound clone path now snapshots the source patch under audio exclusion and installs it through the loader's
  preparation logic. Focused owner tests pass for independent edits, allocation failures and source retirement during
  allocation (`build/checks/fx-sound-copy.log`); the Sound ARM object compiles (`build/checks/fx-sound-copy-arm.log`).
  The compiler reports a 664-byte snapshot frame. Interrupt-exclusion duration, the full clipboard UI, actual Sound
  playback and end-to-end save/reload remain unmeasured. Full Layerctl replay passes
  (`build/checks/fx-sound-copy-layer.log`).
- Active `/root`: extend the existing editor and routing Undo to Synth and Kit Sound rows. Resolve each target through
  its live Song Output and, for Kits, the current Drum list before dereferencing it; use the routing owner's identity
  to reject stale or reused objects. Open the Sound-domain default without altering the patch, create an owner only
  when it can be safely attached, prepare edits and Delay handoffs off the audio path, and keep native parameter menus
  and transactional Undo. Update feature-flag transitions for all Sound owners. Kit master-bus routing is a separate
  required target and is not satisfied by per-row routing.
- Routing Undo now also accepts a Synth or Kit Sound target. It locates the Output in the current Song, finds the
  Sound Drum in the Kit when applicable, checks the routing-owner identity, prepares the replacement off the audio
  path and rechecks the feature state before committing. The Sound exposes a Delay-rate snapshot for handoff
  preparation. A host test of the real consequence with mocked targets covers Audio, Synth, Kit, replacement,
  allocation-time deletion and refusal (`build/checks/fx-sound-undo-runner.log`); both affected ARM objects compile
  and the full Layerctl replay passes (`build/checks/fx-sound-undo-layer.log`).
  The editor does not yet create these Sound consequences, and actual action-logger, Sound audio and device tests
  remain open.
- Active `/root`: adapt the existing editor to resolve either an Audio Output or the current Synth/Kit Sound.
  Preserve transactional Undo and validate the owner after each yielding allocation. Use the native patched Delay,
  Mod FX and Reverb menus for Sounds, and the unpatched menus for Audio; hide per-voice Saturation and Filter modules
  from the Sound post-mix browser. Leave Kit master-bus routing and coordinated feature-flag transitions open.
- The editor draft now opens from the Sound FX menu, resolves Synth and Kit Sound owners, prepares edits and
  Sound-specific Undo actions, and uses the native patched Delay, Mod FX and Reverb menus. Per-voice Saturation and
  Filters stay outside the Sound post-mix browser. The editor ARM object compiles
  (`build/checks/fx-sound-editor-integrated-arm.log`), as does the menu object
  (`build/checks/fx-sound-editor-menus-arm.log`); Layerctl replay and the Sound consequence mock test pass. The actual
  player interaction, patched parameter values, routing presets, audio playback, feature-flag transitions and Kit
  master-bus path are not yet validated or complete.
- Review found an attachment race in the new Sound editor path: after validating the Sound, an audio interrupt may
  destroy it before `attachRoutingOwner` is called. Do not treat the editor as safe or produce a device build until
  Sound lifetime is validated again under bounded audio exclusion without scanning an unbounded Song or Kit list in
  that exclusion. Also complete the multi-owner feature-flag transaction before exposing the Sound path.
- Active `/root`: protect Sound-editor selection with a bounded check of the current Clip, Output and selected Drum
  while audio interrupts are excluded. Track a saturating Sound-retirement generation across yielding owner allocation
  so a destroyed Sound cannot be replaced at the same address. Snapshot the initial route under that exclusion; never
  scan the Song or Kit inside it. Revalidate the owner identity and selection at each edit commit.
- The editor's attachment path now snapshots a saturating Sound-retirement generation and validates the current Clip,
  Output and selected Drum under audio exclusion before attachment. It snapshots the route there and rechecks
  selection, owner identity and Delay rate at commit. Owner tests exercise retirement during allocation and generation
  saturation (`build/checks/fx-sound-editor-lifetime-final.log`); Sound and editor ARM objects compile
  (`build/checks/fx-sound-lifetime-final-arm-*.log`); Layerctl replay passes
  (`build/checks/fx-sound-editor-lifetime-layer.log`). This does not yet establish complete lifetime safety: the Sound
  Undo consequence still traverses Song and Drum lists without exclusion while a target may be removed. Fix and test
  that path, feature-flag transactions and actual audio before a device build.
- Active `/root`: replace Sound Undo's mutable-list traversal with a pinned routing-owner reference. The action pins
  an attached owner under audio exclusion, releases the pin on destruction, and may dereference its Sound only while
  the same exclusion confirms that the owner has not retired. Owner reclamation waits for both edit and action pins.
  A Sound removed but retained for Undo keeps its own route; a destroyed Sound retires the owner and rejects later
  reversion. Test deletion, reuse, action destruction, allocation yields and real Delay-buffer cleanup.
- Sound Undo now pins its attached routing owner instead of traversing mutable Song or Drum lists. Under audio
  exclusion it checks that the owner is not retired before reading the Sound or committing; action destruction
  releases the pin, and retirement waits for it. Real-Delay owner tests and consequence tests with mocked targets
  pass (`build/checks/fx-undo-pin.log`, `build/checks/fx-undo-pin-consequence-final.log`); Sound, editor and consequence ARM
  objects compile (`build/checks/fx-undo-pin-arm-*.log`), and Layerctl replay passes
  (`build/checks/fx-undo-pin-layer.log`). A host test also confirms destruction through the virtual
  consequence base releases the pin. The real action-logger destruction path, retained-history
  resource cost and device timing are not yet measured.
- Active `/root`: prepare Sound feature-flag activation separately from editing its saved graph. A transaction must
  reserve any scratch and Delay handoff before publishing the setting, preserve an already-prepared matching
  handoff, and cancel an obsolete handoff only at commit. Reject a busy, stale or retired owner without changing the
  setting or graph. Test flag on/off, bypassed Delay, rapid reversal, resource failure and retirement before combining
  Sound and Audio owners into the global transaction.
- The Sound activation preparation now handles both directions, matching and obsolete Delay handoffs, scratch
  allocation, stale edits and retirement in real-Delay host tests (`build/checks/fx-sound-activation-final.log`);
  affected ARM objects compile (`build/checks/fx-sound-activation-arm-*.log`). Next, enumerate live Sound owners
  safely alongside Audio Outputs, detect Sound-list changes during yielding preparation, and publish the feature flag
  only after every owner can commit. The existing Audio transaction holds audio exclusion while checking and committing
  all owners; measure that duration and avoid increasing its unbounded real-time cost.
- The first combined transaction will use the existing all-owner commit model to preserve all-or-nothing behavior,
  while bracketing Sound-list mutations and rejecting a changed population. This increases the amount of work under
  audio exclusion; it is a draft only. A bounded publication design or target timing evidence is required before a
  device build.
- The draft setting now prepares custom Sound owners alongside Audio Outputs, pins each Sound owner and rejects
  Sound-list mutations during preparation. Sound-list insertion and removal are bracketed by a saturating generation
  and in-progress count. A two-owner host test covers a later preparation failure without publishing either owner
  (`build/checks/fx-sound-multi-activation.log`); Sound, editor and settings ARM objects compile
  (`build/checks/fx-global-activation-arm-*.log`). The real combined setting has no production-linked transaction
  test yet. Its inherited Audio Output traversal may still be invalidated during yielding allocation, and its final
  interrupt-excluded loop grows with track count. Both must be addressed before device use.
- Next: move the coordinator into its own firmware source file so a host fixture can exercise the real combined
  transaction with Audio and Sound targets, failed preparation, changed populations and setting publication.
  Preserve the existing Settings and reset call sites.
- The coordinator now lives in `fx_toggle.cpp`. A host fixture calls the production coordinator with mocked Audio
  and Sound targets and checks mixed success, later Sound preparation failure, a changed Sound population or Delay
  rate, and a preview Sound without a Song (`build/checks/fx-global-transaction-host-final.log`). The Settings and
  coordinator ARM objects compile and the full layer replay passes (`build/checks/fx-toggle-split-arm-*.log`,
  `build/checks/fx-combined-toggle-layer.log`). A retired Sound Delay handoff is reclaimed on the next control-side
  service or edit, but there is not yet a guaranteed prompt service after an audio-side transition. Fix that resource
  lifetime along with the Audio Output traversal and the unbounded transaction lock before device use.
- Active `/root`: queue Sound owners whose Delay handoff reaches retired state for control-side reclamation. The audio
  path may only enqueue a preallocated intrusive node; it must not allocate or free. Keep queued and in-service
  owners alive across Sound destruction and yielding cleanup, make handoff reclamation exclusive against re-entry,
  and requeue a new retirement that arrives during service. Exercise real Delay buffers, owner deletion and re-entry.
- Sound rendering and Panic now enqueue retired handoffs on an intrusive service queue. The slow routine services the
  queue before retired owners; the queue pins each owner until cleanup finishes, and Sound-side handoff service rejects
  re-entry. Host tests with real Delay buffers cover no frees while enqueuing, deletion before service and a nested
  service call (`build/checks/fx-sound-service-final.log`). Sound, audio-engine, owner and feature-toggle ARM objects
  compile (`build/checks/fx-sound-service-final-arm-*.log`), and Layerctl replay passes
  (`build/checks/fx-sound-service-final-layer.log`). The Audio Output handoff still needs its own lifetime
  review; this Sound-specific guard does not prove Audio Output cleanup is re-entry safe.
- `/root` owns implementation of the reviewed prototype for Audio, Synth and Kit, including the missing effects modules. This is not yet a complete feature.
- The uncommitted Audio routing draft supports independent left/right audio connections, page-aware editing, native effect menus, and persisted module colors. Input, Output, EQ, Delay, Stutter and Mod FX are available. Control cables and Synth/Kit integration remain open.
- A host fixture now exercises real active Audio Clip sample playback through AudioOutput. Its routing-off and forced canonical routes match the original for output, reverb and recorder taps. Sample loading, looping, actual recorder storage and device behavior are not covered; see the detailed evidence below.
- Next: verify the expanded graph and storage lifecycle on the target, then integrate and test the remaining pipeline stages and track owners, complete UI and persistence, build the current firmware, and obtain device validation.
- Capacity preparation: correct the serializer's two-digit field names and canonical-patch comparison before raising limits. Exercise these with a host-only expanded-capacity build; leave production limits unchanged until graph storage and overdub handoff have safe ownership.
- Reduce per-Output plan storage before changing ownership: compiled instructions need the prepared fixed-point gain, not a second copy of the editable cable's dB value. Remove that redundant value from plans and adapt tests to verify the fixed-point gain and pinned-plan immutability. This does not replace the required lazy-storage redesign.
- The redundant dB field is removed from compiled instructions; editable patches and serialized gain are unchanged. At the current limits, Apple Silicon object sizes show each plan shrinking from 684 to 492 bytes and each `RoutingState` from 1,612 to 1,228 bytes. The active-Clip host comparison still matches the original for routing on/off and both recorder tap modes (`build/checks/fx-compact-clip.log`); the expanded-capacity codec test, 19 focused tests with 227 checks, and complete Layerctl replay (`build/checks/fx-routing-compact-layer-check.log`) pass. These are host measurements, not ARM device RAM or CPU results.
- Storage redesign must account for leases held by `Transition`: dropping an Output can happen in the audio routine, and freeing its graph before releasing those leases would leave dangling plan pointers. Prepare graph storage and a retirement node off the audio path, transfer both during overdub, release transition leases before retirement, and reclaim only outside the audio routine. The disabled-feature overdub currently copies directly into embedded storage; it also needs a preallocated destination if storage becomes lazy. Test both flag states, failed preparation, cancellation, generation changes, pinned plans and Output destruction before raising the limits.
- Active `/root`: move the two published plan slots to optional caller-owned storage. Prepare storage and retirement on the control side for custom patches even with the routing flag off; reserve the same for a new-track overdub. Commit only transfers prepared resources, and teardown releases transition pins before retiring storage. Preserve the embedded editable patch for now, and do not increase device limits until the lifecycle and real-audio tests pass.
- The optional plan-slot implementation now prepares storage and a retirement node off the audio path. A production-linked AudioOutput host fixture exercises edit allocation failures, new-track handoff and destruction with the flag on and off, and checks that the locked handoff and destruction allocate and free no routing resources. The active Audio Clip fixed-path reference also passes. Focused plan pin, cancellation, reservation and failure tests pass. Target timing and hardware checks remain open.
- The serializer now writes all decimal digits of a field index, and canonical detection examines only occupied modules. A host-only expanded-capacity experiment compiled and round-tripped a 28-cable graph before the production limits were raised. The normal codec runner now covers that case at the expanded production limits.
- Production graph bounds are now 16 modules, 32 cables and 64 instructions, with eight scratch buffers unchanged. Host tests pass: 20 routing/editor tests and 239 checks; the XML/JSON 28-cable round trip; 502 graph/mute cases; reservation failures; and the real AudioOutput edit, overdub retirement and active-Clip references (`build/checks/fx-lazy-expanded-*`). Apple Silicon object sizes are 664 bytes for `RoutingState` plus 800 for gain ramps, versus 1,612 plus 312 before the plan-storage redesign; the optional two-plan storage is allocated only for custom routes. These figures omit other Output fields, overdub reserves and scratch, and are not target measurements. The render-side gain-ramp synchronization now has a larger fixed temporary; target stack high-water and audio deadlines still require validation. The module catalog still contains only Input, Output, EQ and Delay.
- Target checks: the pinned v22 ARM compiler builds the changed AudioOutput, graph compiler, editor and global effects sources with Release flags, LTO disabled for stack reporting. ARM object sizes are 656 bytes for `RoutingState`, 832 for gain ramps and 2,592 for the optional plan slots. Reported static stack frames include 1,336 bytes for new-track overdub transfer, 1,232 for the shared effects renderer, 1,768 for graph compilation and 2,064 for routing codec reading, which exceeds the configured 2,000-byte warning threshold. These are individual compiler estimates, not a call-chain high-water measurement or a real-time deadline test. The active-Clip host fixture also confirms both public edit entry points refuse to prepare custom routing while the audio routine is locked (`build/checks/fx-lazy-final-clip.log`); the complete Layerctl replay passes (`build/checks/fx-lazy-final-layer-check.log`).
- Active `/root`: add the real Stutter stage as a singleton routable module. The current fixed pipeline applies it after EQ/Delay; route it through the same processor when a custom graph is active, keep the fixed path unchanged for legacy songs, and avoid processing it twice. Its capture state changes at block boundaries, so explicitly test live-routing transitions and preserve unsegmented legacy capture behavior. Add the module's real parameter pads, native horizontal settings, categorized Add/Replace, persistence, contract and signal-path tests rather than a visual placeholder.
- Real active-Clip host comparisons show routed Stutter matches the fixed effect and a disconnected module bypasses it. A live edit from the fixed path to the equivalent routed path during Stutter capture exposed a persistent mismatch after the fade: the fade splits a render block and changes the capture boundary. Treat that exact equivalent graph as the same topology only when the new Stutter links are unity and unmuted; preserve fades for different routes. Re-run the real transition test. Other rewires during active capture still require explicit analysis.
- A different live edit, with an attenuated output cable, confirms the same capture mismatch when a fade is necessary. Preserve Stutter's existing end-of-block capture transition across routing segments: process each segment but finish the Stutter block once after the complete original buffer. Keep the non-routing path's existing one-call behavior and test the real attenuated transition against a graph that used that gain from the start.
- Stutter is available from the Effects browser with stereo inputs and outputs, an automatable Rate pad, and the native horizontal menu. The graph invokes the existing processor once; the fixed Default path retains its existing implicit stage. Real AudioOutput/Audio Clip host tests compare audible fixed and graph Stutter, disconnected bypass, an equivalent live rewire, and a fading rewire with an attenuated cable. The segmented capture fix preserves the original whole-block Stutter decision; the real-audio comparisons and the pre-change legacy Stutter hash pass (`build/checks/fx-stutter-segment-fix.log`). The 21 routing/editor unit tests, codec, target-object checks and full Layerctl replay (`build/checks/fx-stutter-segment-layer-check.log`) also pass. Other processor stages, Synth/Kit owners, physical interaction and target timing remain open.
- Active `/root`: integrate the existing Mod FX processor as a singleton graph node with its native Type, Depth, Rate, Feedback and Offset menu. The fixed path applies its gain compensation to the whole track after processing; doing that for a parallel graph branch would incorrectly change the dry branch. Preserve the original fixed path exactly and apply compensation within the Mod FX branch for custom routing, including graph changes that divide a block. Exercise real processor output and bypass/parallel behavior; do not substitute a fake effect or claim bit-exact custom routing without evidence. Preserve Grain's own parameter and resource behavior and measure any added callback work.
- An earlier transition shortcut treated an explicit Stutter chain as equivalent to the fixed route. That is unsafe once custom graphs can omit other implicit fixed processors such as Mod FX. The custom/default boundary now fades; the Stutter end-of-block fix, not the shortcut, preserves capture across the fade.
- Real Chorus comparisons show branch-local compensation keeps the final serial output within 32 Q31 units but changes the pre-volume recorder tap substantially. Recognize the exact unity serial Mod FX → EQ → Delay path and keep its Mod FX compensation at the original post-recorder position. Use branch-local compensation for other custom graphs so a parallel dry path remains independent. Test output, reverb and recorder samples against the legacy signal; keep the compatible path's original processing order and apply the graph node only once.
- Grain also writes directly to the shared reverb buffer. A routed fade divides an audio block, so its internal reverb write must use the segment's offset in the original block. Its existing backdoor is not affected by downstream graph cables or mute; make that limitation visible and revisit it when the reverb bus is a graph endpoint. This is a larger change to upstream signal flow, not just a menu entry.
- Active `/root`: establish a real, non-silent Grain reference before changing that reverb path. Drive the actual processor long enough to produce grains and capture its shared-reverb writes. Check the existing segmented-offset behavior with audible wet data, then use that evidence to design a graph-owned reverb endpoint without changing legacy processing or silently removing Grain's extra send.
- The real Grain processor now runs for two buffer lengths in the offset test. It produces 87,436 nonzero reverb samples, and every write lands at the correct position in blocks split at sample 23 (`build/checks/fx-grain-audible.log`). This checks one host parameter set and the backdoor indices, not routed output, reverb-bus control, target sound or CPU cost.
- Active `/root`: extend the guarded AudioOutput reference to link the real Grain processor and capture its shared reverb writes alongside the normal track send. Compare fixed and canonical routes with a sufficiently long active sample, then exercise custom dry, wet and muted routes. This gives a whole-track baseline for the reverb endpoint design; do not replace the reverb path based only on the isolated processor test.
- The real Grain AudioOutput fixture now renders 131,072 frames. Fixed, Default and exact serial routes match byte-for-byte, including normal reverb and the host recorder tap; a disconnected Mod FX also matches the dry bypass. With both Mod FX-to-Output cables muted, output and recorder are silent, but 97,555 nonzero Grain writes still reach the shared reverb (`build/checks/fx-clip-grain-final.log` and `grain-muted.log`). This confirms the leak through the actual track path. The optional runner deliberately detects this known current behavior; replace that diagnostic with a silence assertion when the graph owns the send. This does not test actual recorder storage or hardware.
- Design the shared reverb as the prototype's separate Reverb Send and singleton Reverb Bus, not an inline effect. The Send takes stereo input and produces a mono control-scaled signal; the Bus mixes its mono inputs into the existing shared reverb. A graph can feed the bus independently of its dry Output. Preserve the legacy fixed path and do not expose unfinished modules in the browser. The compiler must retain all nodes feeding either sink, preserve the source until both finish, reject cycles and invalid channel connections, and require an explicit executor callback for either reverb operation. Grain's extra wet send also needs an explicit routable source; the bus alone does not fix the leak.
- The internal graph compiler and executor now model the two reverb operations and a mono connection. Output is scheduled last so a separate bus branch can still read the original input; callers without both reverb callbacks reject such a plan before processing. A focused host executor test covers the independent bus, muting, invalid port types and fail-closed behavior (`build/checks/fx-reverb-executor.log`); the existing graph-liveness test, ARM compiler object and real AudioOutput reference also pass (`build/checks/fx-reverb-liveness.log`, `build/checks/fx-reverb-arm-compile.log`, `build/checks/fx-reverb-graph-reference.log`). These operations are deliberately not exposed in the editor or accepted by the storage codec yet. The callbacks, parameter ownership, Grain wet source and shared-bus integration are not implemented; the Grain leak remains.
- Active `/root`: connect the internal Send and Bus to AudioOutput's actual shared-reverb buffer. For this first integration, the Send uses the existing track reverb amount and post-FX level; the Bus adds its mono signal at the correct segment offset. Match the graph's transition fade without advancing the main transition twice. The existing automatic track send remains in place until the complete explicit graph and its default route are ready, so this internal branch is additional and must remain unavailable to users. Test actual reverb samples, independent cable mute and live transitions before exposing anything.
- The internal AudioOutput reverb callbacks now write to the real track reverb buffer. A copied fade cursor follows the exact dry-path gain without consuming its transition. The active-Clip host test confirms that muting this additional branch changes 8,063 shared-reverb samples without changing dry output or the recorder, and a transition reaches the same signal after its fade (`build/checks/fx-reverb-bus-checked.log`). The cursor test compares every fade-out and fade-in gain (`build/checks/fx-reverb-bus-executor.log`); affected ARM objects and the full Layerctl replay pass (`build/checks/fx-reverb-bus-arm-*.log`, `build/checks/fx-reverb-bus-layer-check.log`). This is still not the finished reverb UI or pipeline: the implicit track send remains, and Grain's extra direct send still bypasses the graph.
- Active `/root`: give Mod FX a separate mono Grain reverb output for the processor's existing extra wet send. In a custom graph, produce this signal only for an explicit connection and never write it directly to the shared reverb; a disconnected or muted connection must not leak. Keep the fixed route and its exact serial-compatibility path unchanged. The output uses the existing track reverb amount and post-FX scaling, so a unity cable directly to Reverb Bus preserves the original extra send. Validate nonzero Grain audio, disconnected and muted cables, explicit bus wiring, fixed-path identity and live transitions. Do not expose the new port until storage and UI support are complete.
- The custom graph now routes Grain's extra wet send through an optional mono output instead of the shared-reverb backdoor. The real AudioOutput fixture confirms that muted main outputs and a disconnected Grain send leave the shared reverb silent; wiring the Grain output to the Bus adds 97,555 nonzero reverb samples without changing dry output or the recorder, and muting that cable reproduces the disconnected result. Fixed, Default and exact serial references match (`build/checks/fx-grain-graph-final.log`). A focused executor test checks the second output and zeroes its buffer for non-Grain effects; the ordinary guarded runner, affected ARM objects and complete Layerctl replay pass (`build/checks/fx-grain-graph-executor.log`, `build/checks/fx-grain-graph-traps.log`, `build/checks/fx-grain-graph-arm-*.log`, `build/checks/fx-grain-graph-layer-check.log`). Live edits while Grain is already producing wet audio, target CPU and hardware behavior still need checks. The port and Bus remain unavailable in the editor and codec, so a custom Grain route currently omits this extra send.
- Active `/root`: test unmuting the Grain-to-Bus cable while Grain is already producing audio, not merely during its silent buffer-fill period. Compare the pre-edit and settled signals to otherwise identical muted and unmuted tracks; verify dry output and recorder stay unchanged. Then finish the reverb interface and Song codec with explicit handling of the existing implicit track send, rather than exposing a second unintended send.
- The real Grain AudioOutput fixture now unmutes its Bus cable after 89,600 frames. Before the edit it matches the muted reference; after the gain ramp it matches the connected reference, while dry and recorder signals remain identical (`build/checks/fx-grain-live.log`). This is one cable edit and does not prove every topology switch or hardware timing.
- Active `/root`: preserve automatic reverb for legacy and graphs without a Reverb Bus, but make a graph containing that Bus own the track's send. Handle this per transition segment so an edit can switch between implicit and explicit sends without double-counting or abruptly changing levels. Compare fixed-path audio and reverb byte-for-byte; verify a disconnected Bus silences the explicit send and a connected Bus applies its cable level exactly once.
- A graph containing a Reverb Bus now replaces the implicit track send, including when the Bus is disconnected. A transition selects the appropriate send per segment. The real AudioOutput reference matches a unity explicit send byte-for-byte against the equivalent implicit send, verifies that a muted explicit send is silent, and continues to pass the Grain connected, disconnected and active-edit cases (`build/checks/fx-reverb-exclusive.log`). The editor and codec still need integration, and target-device checks remain.
- Active `/root`: add the Reverb Send, Reverb Bus and Grain reverb port to the production Song and preset codec. Round-trip both XML and JSON with mono cables, gain, mute and layout, and retain fail-closed validation of malformed types and ports. Expose the modules and their native controls only after the graph and storage paths agree.
- The production XML and JSON codecs now round-trip the two reverb modules and Grain's mono output, including cable gain, mute and layout (`build/checks/fx-reverb-codec.log`). This is a host memory-backed codec test, not a device save/reload test. The editor still does not expose the modules or port.
- Active `/root`: expose Reverb Send in Effects and the singleton Reverb Bus in Audio I/O, hiding modules at their instance limits. Give Send left/right input pads, the existing track Reverb Amount parameter, and mono output; give Bus one mono input. Add a ninth Mod FX pad for Grain's mono reverb output. Keep the existing add, replace, connection, color, move and delete gestures and the native horizontal Reverb menu. Treat the current experimental layout as WIP, with no compatibility promise for earlier local routing drafts. Verify editor endpoint direction, placement, replacement and real-audio/save behavior before claiming the interface works.
- The reverb modules and Grain output are now exposed in the Audio routing editor. The focused editor-state test checks their pad mappings, cross-page and held-pad connections, singleton placement, removal and non-destructive rejection of incompatible replacement (`build/checks/fx-reverb-editor-test.log`); the ARM editor object, production XML/JSON codec, real AudioOutput/Grain reference and full Layerctl replay pass (`build/checks/fx-reverb-ui-arm.log`, `build/checks/fx-reverb-ui-codec.log`, `build/checks/fx-reverb-ui-real.log`, `build/checks/fx-reverb-ui-layer.log`). The user guide and deviation contract describe the controls and the Bus replacing the automatic send. These are host and object checks; actual OLED and pad interaction, device save/reload and target audio remain unverified.
- Active `/root`: join the separate editor-state and real AudioOutput checks. Construct the reverb route through the same add-module, pad-connection and cable-gain operations used by the editor, publish it through AudioOutput, and compare actual output, reverb and recording-tap samples to the existing direct-patch reference. Exercise both same-page and cross-page connections and keep device interaction and recorder storage explicitly outside this host fixture's claims.
- The AudioOutput host fixture now builds and publishes a reverb route through `EditorState` operations: it adds direct stereo cables, restores their default -12 dB connection gains to unity, removes the old links, adds Send and Bus, and connects both cross-page and same-page pads. Its output, reverb and host recorder tap match the direct-patch reference byte-for-byte (`build/checks/fx-reverb-editor-audio.log`). This exercises editor state and AudioOutput publication, not physical pad dispatch, menu rendering or real recorder storage.
- Next processor work must account for the existing order before the current graph input: saturation runs first, followed by filters and sample-rate/bit reduction. Simply adding any of them after IN would change the sound and leave it processed twice. Trace their state, gain and transition ownership before moving that boundary; keep the fixed path exact and do not present placeholders as routable effects.
- Active `/root`: extend the real AudioOutput fixed-path reference with non-neutral saturation, filters, bit reduction and their combination. Compare routing disabled with the canonical route, including output, reverb and recorder taps, and require each setting to change the signal. Saturation retains per-channel filter history; filter setup also changes post-FX gain; bit reduction can change post-FX gain and owns down/up-sampling state. Graph segmentation must not apply those gain adjustments more than once per original block or turn branch gain into whole-track gain.
- The active-Clip fixture now captures non-neutral saturation, low-pass filtering, combined bitcrush/sample-rate reduction, and all three together. Each changes the signal, and routing disabled and canonical routing match byte-for-byte for output, reverb and host recorder taps (`build/checks/fx-prefx-baseline.log`). The four fixed-path hashes are pinned in the reference runner for the next boundary change. These are host references for one setting each; they do not establish target performance, real recorder storage or every filter mode.
- Active `/root`: add saturation, filters and bit reduction as distinct internal stereo graph processors. Validate their order, bypass, branching and buffer ownership with the executor, and make existing callers reject a plan containing them until all real callbacks are available. Keep them hidden from the editor and codec until the graph boundary, real DSP, parameters and state transitions are integrated; the internal model alone is not a user feature.
- The compiler and executor now represent the three stages independently. A focused test covers their order, a parallel dry branch, cycle rejection and fail-closed old callers (`build/checks/fx-prefx-model-test.log`). ARM compiler, editor and effects objects compile; the pinned non-neutral AudioOutput references and complete layer replay pass (`build/checks/fx-prefx-model-real.log`, `build/checks/fx-prefx-model-layer.log`). This is only graph infrastructure: the existing real stages still run before IN and the new nodes are deliberately unavailable in the editor and codec.
- Active `/root`: extract the existing Audio/Kit pre-effects sequence into a callable owner method without changing when it runs, its rendering guards, state, parameter access or gain pointer. Check the four pinned non-neutral references and target compilation before moving any stage into the graph. This is a mechanical preparation, not completion of the routing feature.
- The Audio/Kit owner now has one callable pre-FX method; its original order, guards and gain pointer are unchanged. All pinned non-neutral real-audio comparisons, ARM object compilation and layer replay pass (`build/checks/fx-prefx-extract.log`, `build/checks/fx-prefx-extract-arm.log`, `build/checks/fx-prefx-extract-layer.log`).
- Active `/root`: pass that owner method into the existing routing render context and invoke it once on the whole block immediately before Mod FX. Retain the direct call when routing is disabled, and preserve a no-callback context for non-Clip host fixtures. This moves the entry point without yet splitting or exposing processors. Verify all fixed-path hashes, output/reverb/recorder comparisons, ARM compilation and replay before introducing graph-driven per-stage processing.
- The routing context now invokes the owner's pre-FX method once before Mod FX; the disabled path still calls it directly. Pinned non-neutral AudioOutput references and existing Grain/reverb checks pass (`build/checks/fx-prefx-boundary.log`), as do the affected ARM objects and full layer replay (`build/checks/fx-prefx-boundary-arm-*.log`, `build/checks/fx-prefx-boundary-layer.log`). The ARM compiler reports a 1,256-byte static frame for the Clip renderer and 224 bytes for `processFX`; these are per-function estimates, not a measured call-chain high-water mark. Pre-FX still runs as one implicit whole-block sequence and is not routable.
- Active `/root`: split the pre-FX owner operation into individually callable saturation, filter and bit-reduction stages while retaining the existing ordered whole-block call. Provide a stage callback that accepts an explicit gain pointer so later graph processing can keep compensation branch-local. The callback is not connected to graph nodes yet. Re-run pinned fixed and canonical audio references and ARM/layer checks; do not expose the nodes or change song behavior in this preparation.
- The three actual owner stages now have individual callbacks, while the fixed sequence still calls them in its original order with the original gain pointer. The pinned real-audio references and affected ARM object pass (`build/checks/fx-prefx-stage.log`, `build/checks/fx-prefx-stage-arm.log`), and a full layer replay passed on retry (`build/checks/fx-prefx-stage-layer-retry.log`). The first replay failed while fetching the base source and left an 88 KiB retained check composition at `.git/layerctl/compositions/layerctl-check-443436304`; it has not been removed. The graph still does not invoke these stage callbacks. Filter configuration currently adjusts the track gain before rendering; branch-local routing must account for that separately from bit reduction's gain adjustment.
- Active `/root`: connect the real stage callbacks to custom graph nodes. Treat a graph containing any pre-FX module as explicitly owning all three stages; otherwise preserve the established implicit sequence. Keep filter configuration outside the graph but apply its gain adjustment to the Filter branch, and apply bit-reduction gain adjustment to its own branch. During a topology fade, use per-segment branch compensation for the implicit side instead of applying gain repeatedly to the whole block. Preserve the unmodified fixed path and test real serial, bypass, parallel and live-transition behavior before exposing the nodes.
- Custom graph nodes now call the actual saturation, filter and bit-reduction processors. Filter and reduction compensation is applied locally to their branches; graphs without pre-FX nodes retain the implicit sequence. A real AudioOutput host fixture tests each effect and their combination with dry, processed and parallel routes: the dry route matches neutral settings, and the parallel sum is within 32 Q31 units of separately rendered branches. One live switch into the combined route settles to the established output and recorder reference; all pinned fixed/default references and Grain/reverb checks pass (`build/checks/fx-prefx-real-final.log`). The affected ARM objects and complete layer replay pass (`build/checks/fx-prefx-graph-arm-*.log`, `build/checks/fx-prefx-real-layer.log`). These are one-setting host tests, not proof for all filter modes, transition directions, clipping levels, target CPU or hardware. Branch compensation uses 64-bit division; measure its target cost. The stages remain hidden from the editor and codec pending further validation and UI integration.
- Active `/root`: compare the explicit unity serial Saturation → Filters → Bit Reduction → EQ → Delay graph against the fixed path with each non-neutral reference, including the recorder and reverb taps. In particular, check whether applying filter compensation before bit reduction changes its nonlinear input or moves gain ahead of the recorder. Characterize any difference before deciding how to preserve the familiar serial chain; parallel summation alone cannot prove equivalence.
- The real serial comparison found a regression (`build/checks/fx-prefx-serial-audit.log`): saturation-only and filter-only final output differ by at most 32 Q31 units but the recorder tap differs by up to 2,605,814; with reduction enabled, the output differs by up to 3,670,720 and the recorder by 10,818,096. Moving compensation before nonlinear reduction changes its input, and moving it ahead of the recorder changes the capture level. Do not expose these stages until corrected.
- Active `/root`: recognize only the exact unity-wired legacy pre-FX → EQ → Delay chain, including the mono wiring used by the editor. Process its pre-FX sequence at the original whole-block point with original gain and recorder placement, and let its graph nodes pass that already-processed signal exactly once. Other graphs retain branch-local compensation. Add real output/reverb/recorder equality checks for each non-neutral reference and negative compiler tests for changed gains, mute, extra branches and rewiring.
- The exact unity Saturation → Filters → Bit Reduction → EQ → Delay chain now keeps the original whole-block pre-FX and gain placement. For all four non-neutral references, both stereo and separate left/right wiring match fixed output, reverb and host recorder samples byte-for-byte (`build/checks/fx-prefx-serial-mono.log`). Compiler tests reject the shortcut when a cable is attenuated, muted or a branch is added (`build/checks/fx-prefx-serial-executor.log`). ARM objects and full layer replay pass (`build/checks/fx-prefx-serial-arm-*.log`, `build/checks/fx-prefx-serial-layer.log`). This shortcut is deliberately limited to that exact chain without explicit Mod FX, Stutter or Reverb Bus; those combinations need separate tests and must not be assumed equivalent. Other graph shapes retain branch-local gain, with target performance and additional transitions still unchecked.
- Active `/root`: extend exact legacy-order recognition to include the existing Mod FX and Stutter processors in their original positions. Preserve the whole-block pre-FX and Mod FX gain placement without running either stage twice; keep Stutter's normal block boundary. Compare the full active processor chain against fixed AudioOutput with output, reverb and recorder taps, using real non-neutral pre-FX and Mod FX settings. Continue rejecting the shortcut for altered gains, mutes, extra branches and different order. Reverb Bus integration and non-equivalent graph shapes remain separate.
- Exact legacy-order recognition now also supports Mod FX and Stutter in their original positions. With non-neutral pre-FX, Chorus and active Stutter, the real AudioOutput host fixture matches the fixed path byte-for-byte for output, reverb and recorder with both stereo and individual left/right links (`build/checks/fx-prefx-full-mono.log`). The compiler rejects the shortcut for a muted link or reordered processors (`build/checks/fx-prefx-full-final-executor.log`); the affected ARM compiler object and full layer replay pass (`build/checks/fx-prefx-full-arm.log`, `build/checks/fx-prefx-full-layer.log`). The shared Reverb Bus and other processor settings and transition cases still need separate checks; this does not establish target-device behavior.
- Active `/root`: test the exact legacy pre-FX → EQ → Delay audio chain with an explicit Reverb Send and Bus fed after Delay. A unity reverb route should match fixed output, reverb and recorder; changing or muting only its Bus cable must not alter dry audio or the recorder. Keep the scope explicit: Grain's extra wet send and Mod FX gain compensation need their own handling before claiming that combination matches.
- A post-Delay Reverb Send and Bus now preserve the exact legacy pre-FX shortcut when the audio chain is otherwise unity and unchanged. For all four non-neutral cases, a unity send matches fixed output, reverb and recorder byte-for-byte; muting it silences reverb without changing dry or recorder (`build/checks/fx-prefx-bus-fix.log`). A live unmute also preserves dry and recorder and settles to the same reverb (`build/checks/fx-prefx-bus-live.log`). Compiler checks reject the shortcut when the send taps an earlier processor (`build/checks/fx-prefx-bus-executor.log`); the ARM compiler object and full layer replay pass (`build/checks/fx-prefx-bus-arm.log`, `build/checks/fx-prefx-bus-layer.log`). This explicit-Bus shortcut deliberately excludes Mod FX because Grain's direct extra send needs separate handling.
- Active `/root`: extend the exact-chain shortcut with an explicit post-chain Reverb Send/Bus for non-Grain Mod FX, without letting Grain's extra send bypass its graph cable. Select the shortcut using the active Mod FX type at render time; Grain must remain on the graph-owned path until its legacy-gain-compatible wet output is handled. Compare the full real pre-FX, Chorus, Stutter and Bus chain to fixed playback and verify the Grain safety path separately.
- The exact pre-FX → Mod FX → EQ → Delay → Stutter chain with a post-Stutter Send/Bus now preserves fixed playback for non-Grain Mod FX. The real AudioOutput fixture with non-neutral pre-FX, Chorus and active Stutter matches output, reverb and host recorder byte-for-byte in both stereo and separate left/right wiring; muting the Bus cable leaves dry and recorder unchanged (`build/checks/fx-full-bus-final.log`). With Grain selected, the shortcut is not used: the muted Bus test confirms nonzero dry/recording with no reverb or direct Grain backdoor (`build/checks/fx-full-bus-final/prefx-full-grain-bus-muted.log`). Compiler negative tests, ARM objects and full layer replay pass (`build/checks/fx-full-bus-executor.log`, `build/checks/fx-full-bus-arm-*.log`, `build/checks/fx-full-bus-layer.log`). Grain's graph-owned extra send works in the earlier explicit-cable reference, but its full-chain fixed-gain equivalence and live type switching remain unverified.
- Active `/root`: preserve original serial gain and recorder placement for Grain with an explicit post-chain Bus. Run Grain once at its graph position with the original post-FX gain pointer, and route its extra wet signal through the graph output instead of the shared-reverb backdoor. Recognize only exact legacy audio wiring plus the post-chain send and optional Grain-to-Bus cable; any other topology keeps ordinary graph behavior. Compare fixed output, reverb and recorder over active Grain, and verify muting the Grain cable changes only reverb. Do not infer safety from non-Grain tests or expose unrelated unfinished stages.
- The active Grain fixture now matches fixed output, reverb and host recorder samples for the full legacy-order chain with explicit Send/Bus and Grain-to-Bus cables; muting Grain's cable changes reverb but not dry audio or the recorder (`build/checks/fx-full-grain-bus.log`). The whole-block legacy gain path is limited to stable, unsplit buffers; transitions and other settings need separate checks. Latest target-object attempts could not start because the pinned compiler path was absent. The Nix environment restore finished, but the objects and full layer replay have not been rerun for this revision. Next add explicit compiler negative and live-transition checks, then rerun target and layer verification before exposing the internal pre-FX stages.
- The pinned ARM compiler was restored and the current compiler, effects owner and Mod FX objects compile (`build/checks/fx-full-grain-arm-{compile,effects,modfx}.log`). The full layer replay passes (`build/checks/fx-full-grain-layer.log`). Compiler tests verify that a Grain cable remains eligible when attenuated or muted, but a parallel dry branch does not (`build/checks/fx-grain-guard-executor.log`). The full active-Grain host reference now asserts exact fixed-path equality with stereo and separate left/right wiring and verifies a Grain-cable unmute after audio begins, preserving dry and recorder output (`build/checks/fx-grain-full-live.log`). These checks do not cover arbitrary graph transitions, all settings, real recorder storage, target timing or hardware.
- Active `/root`: integrate the already functioning Saturation, Filters and Bit Reduction graph stages into the editor and codec, using the existing effects and native parameter menus. Map only automatable parameters to pads, preserve singleton limits and independent channel routing, and validate XML/JSON round trips, pad endpoints, replacement, audible behavior and legacy compatibility before treating them as user-facing. Audit filter configuration and nonlinear gain behavior before allowing arbitrary placement; test transitions as well as the exact legacy order. Keep legacy songs on the fixed pipeline.
- The three stages are now in the Effects browser, editor-state endpoint mapping, XML/JSON codec and native horizontal menus. Saturation has no parameter pad because its existing setting is not automatable; Filters has six parameter pads and Bit Reduction has two. Editor-state checks exercise placement, singleton limits, ports, cross-page and same-page connections and connected replacement; codec tests round-trip all three and reject an invalid type without changing the destination. The editor ARM object, guarded real AudioOutput references and complete layer replay pass (`build/checks/fx-prefx-editor-test.log`, `build/checks/fx-prefx-codec.log`, `build/checks/fx-prefx-editor-arm.log`, `build/checks/fx-prefx-ui-real.log`, `build/checks/fx-prefx-ui-layer.log`). The guide and deviation describe the current behavior. Adding any one stage makes the graph own all three; omitted stages are bypassed. This is an unresolved usability issue, not a finished default-pipeline design. Physical pad dispatch, native menu operation, actual Song save/reload, arbitrary signal levels and topology transitions still need validation.
- Active `/root`: replace the partial initial layout with a visible unity-wired version of the complete existing chain: Input, Saturation, Filters, Bit Reduction, Mod FX, EQ, Delay, Stutter and Output, plus Reverb Send and Bus and Grain's separate Bus connection. Keep the fixed engine as the default for unchanged songs and opening the editor; the visible graph must match that engine when edited only in position and must not omit hidden stages. First construct and test the complete layout, compiler capacity and legacy-chain recognition independently. Then change default selection and affected tests, cover graph transitions and Grain, and update the player guide and contract. Treat compatibility with earlier experimental router data as WIP, but preserve songs without routing data and feature-off behavior.
- A candidate full layout now fits in two pages, compiles within the existing graph limits and is recognized as the exact legacy-order chain. Real active Grain playback with non-neutral pre-FX and Stutter matches the fixed output, reverb and host recorder byte-for-byte; moving Saturation within this already-published graph leaves all samples unchanged (`build/checks/fx-complete-default-move.log`). Editor-state and codec layout checks, affected ARM objects and the layer replay pass (`build/checks/fx-full-default-editor.log`, `build/checks/fx-full-default-codec.log`, `build/checks/fx-full-default-arm-*.log`, `build/checks/fx-full-default-layer.log`). This layout is not yet the default: the current canonical render plan and transition logic assume the old partial graph. Change those together and test moving from an unmodified fixed-path Song, not just within an already-published graph; otherwise effects can be duplicated or the move can produce an audible fade.
- The full layout is now the editable default while untouched songs continue to use the fixed audio pipeline. The internal fixed render fallback keeps its original partial graph; it is separate from the visible layout. A layout-only transition to the exact unity full graph avoids a fade, but a muted Grain cable still triggers a fade. The active Grain host fixture compares fixed playback to the first move from the untouched default byte-for-byte (`build/checks/fx-new-default-real.log`); focused transition tests cover returning to default and the muted-cable negative case (`build/checks/fx-new-default-executor.log`). The editor and AudioOutput ARM objects, codec and full layer replay pass (`build/checks/fx-new-default-arm-*.log`, `build/checks/fx-new-default-codec.log`, `build/checks/fx-new-default-layer.log`). This does not establish hardware behavior, all effect types or arbitrary topology changes; update and run the full unit suite and build before delivery.
- The current routing and editor unit binary passes 23 tests and 266 checks (`build/checks/fx-full-default-units.log`). For Synth and Kit Sound rows, the source renderer applies voice filters before mixing, then applies sample-rate/bit reduction, Mod FX, EQ, Delay and Stutter after mixing. The prior isolated owner draft runs reduction and Stutter outside the proposed graph and lacks the current pre-FX callback and explicit-reverb integration; it cannot be merged as-is. Before integrating it, define a Sound-specific graph and preserve voice filter ownership, reduction gain, reverb and processor state with real sound-path tests. Extend the fixed-to-layout-only audio reference to a non-Grain Mod FX type as well.
- Sound's reverb/volume stage is followed by its compressor and recorder feed before it is mixed into the destination. Its track-level routing default therefore cannot simply reuse Audio's Saturation/Filters nodes or Audio's recorder placement: voice filters and voice saturation must stay inside the voices, and the Sound post-mix reduction stage must run once. Kit affect-entire uses the global Clip effects renderer, but stem export can deliberately bypass that FX path. Any shared owner abstraction must retain these distinct render boundaries, not merely share a menu.
- Active `/root`: give routing state an explicit Audio or Sound domain and provide a Sound default that starts after the voices, with Bit Reduction → Mod FX → EQ → Delay → Stutter and the existing send endpoints. Its canonical default must remain unpublished and allocate no plan storage, just like Audio's; reset and edited states must preserve their own domain. This is state preparation only, not a claim that Sound rendering or its reverb is routed. Verify both domains, reject cross-domain default equivalence, and keep all existing Audio behavior and tests intact before connecting any Sound owner.
- Routing state now has an Audio or Sound domain. The Sound default excludes the two voice-level stages and keeps the post-mix processors and reverb endpoints; its untouched canonical state publishes no plan and needs no plan storage. Domain-aware reset and canonical checks pass, including an XML codec round trip and cross-domain negative checks. The focused suite passes 24 tests and 298 checks; the Audio real-output reference, AudioOutput/editor ARM objects and layer replay pass (`build/checks/fx-sound-domain-units.log`, `build/checks/fx-sound-domain-codec.log`, `build/checks/fx-sound-domain-real.log`, `build/checks/fx-sound-domain-arm-*.log`, `build/checks/fx-sound-domain-layer.log`). No Sound owner uses the new domain yet. In particular, the Sound default does not yet have a validated real-signal or reverb contract; rendering, persistence ownership, editor access, lifetimes, feature activation and clone behavior remain unimplemented.
- Active `/root`: distinguish the exact Sound post-mix serial chain from Audio's pre-FX chain in the graph compiler. Preserve the existing Audio flags; identify only unity-wired Input → Bit Reduction → Mod FX → EQ → Delay → Stutter → Output with the intended Send/Bus and optional Grain cable, and reject changed audio cables or extra branches. This compiler metadata alone must not change rendering. Sound uses a different amount for Grain's reverb and its ordinary reverb send, so its eventual render adapter must carry both values without altering existing Audio behavior. Add positive and negative compiler tests before wiring either into Sound.
- The compiler now recognizes the exact Sound post-mix chain separately from Audio, without using the new flag in rendering. Its default and negative gain, mute and parallel-branch tests pass; the current routing/editor suite has 24 tests and 302 checks. Audio's real playback reference, affected ARM objects and complete layer replay pass (`build/checks/fx-sound-chain-units.log`, `build/checks/fx-sound-chain-real.log`, `build/checks/fx-sound-chain-arm-*.log`, `build/checks/fx-sound-chain-layer.log`).
- Active `/root`: let the shared routing context supply a separate normal-reverb amount while retaining the existing Mod FX/Grain amount. Audio continues to use the same amount for both; Sound's adapter will supply its original unshifted send for normal reverb and its existing shifted amount for Grain. Check both explicit Bus and implicit send paths, and compare the existing real Audio references before using the override in a Sound owner.
- The routing context can now override the ordinary reverb amount without changing the Mod FX/Grain amount; Audio's unset override retains its existing behavior. A host-only AudioOutput fixture supplies a zero override and checks both the implicit send and an explicit Bus: reverb becomes silent while dry output and the recorder remain unchanged (`build/checks/fx-sound-reverb-override-final.log`). With normal send zero, the real Grain output still reaches its separate Bus cable and muting that cable changes only reverb. The affected ARM object, focused context test, patch application check and layer replay pass (`build/checks/fx-sound-reverb-arm.log`, `build/checks/fx-sound-reverb-executor.log`, `build/checks/fx-sound-reverb-layer.log`). This tests the shared renderer through AudioOutput, not the unimplemented Sound adapter or its full reverb lifecycle.
- Active `/root`: use the Sound exact-chain metadata only when the caller explicitly identifies a Sound owner. Preserve the Sound chain's original whole-block reduction and Mod FX gain placement, and keep Grain's explicit reverb on its graph cable. Do not apply Sound shortcuts to an Audio graph with the same shape. Compare fixed and routed real processors in a host Sound-shaped fixture for both Grain and a non-Grain effect, including output, reverb and recorder taps; retain negative Audio-domain and changed-cable checks. The actual Sound owner and its real voice renderer remain a separate integration gate.
- Make fixed-to-graph layout-only transitions domain-aware as well. A Sound-domain state may skip the fade only for its exact unity-wired post-mix graph with both reverb sends; an Audio-domain state with the same graph must retain the fade. Verify both directions and muted-cable rejection, without treating this as evidence of real Sound rendering.
- The shared effects renderer now uses Sound's legacy-chain gain handling only when the render context identifies a Sound owner. A host-only AudioOutput adaptation runs the actual effects with a Sound-shaped graph and neutral voice-only stages: both Chorus and Grain match fixed output, reverb and recorder bytes; an Audio-domain graph of the same shape does not take the shortcut (`build/checks/fx-sound-shaped-real.log`, `build/checks/fx-sound-shaped-isolation.log`). Domain-aware transition tests cover a layout-only Sound move and return, an Audio owner with the same graph, and a muted Grain cable (`build/checks/fx-sound-transition-executor.log`). The affected ARM objects, routing/editor units and layer replays pass (`build/checks/fx-sound-shaped-arm-*.log`, `build/checks/fx-sound-transition-arm.log`, `build/checks/fx-sound-transition-units.log`, `build/checks/fx-sound-shaped-layer.log`). This fixture is not Sound::render: actual voices, Sound reverb/volume, compressor, recorder and object ownership still require production-path integration and tests.
- The full layer replay also passes after the domain-aware transition change (`build/checks/fx-sound-transition-layer.log`).
- Active `/root`: add an optional Sound render-context argument, defaulting to null for every existing caller. When supplied, keep voice processing untouched, let the graph own post-mix reduction, Mod FX and Stutter exactly once, send ordinary and Grain reverb at their respective existing levels, and leave Sound's output-volume, compressor and recorder order intact. Ensure a Sound graph without Bit Reduction really bypasses it, while the fixed/default path preserves it. Compile the production Sound object and retain the existing Audio host reference. The adapter remains unreachable from the interface until owner lifetime, routing publication, save/load and actual Sound-render tests are implemented.
- An optional routing context is now accepted by the production Sound renderer; all existing callers still pass null. Its draft adapter supplies Sound's normal and Grain reverb amounts separately, moves reduction and Stutter ownership into the graph, and preserves the existing post-graph volume, compressor and recorder sequence. The Sound, SoundDrum, SoundInstrument, Kit and shared Mod FX ARM objects compile, the existing Audio real-effects reference passes, and the complete layer replay passes (`build/checks/fx-sound-adapter-arm*.log`, `build/checks/fx-sound-adapter-real.log`, `build/checks/fx-sound-adapter-layer.log`). This is not an actual Sound-render test: no owner supplies the context yet. Validate reduction bypass, Sound-specific reverb, transitions, voice processing, recorder, lifetime and unsupported Audio-only stage rejection through the real Sound path before exposing it.
- Active `/root`: reject Saturation and Filters modules when preparing a Sound-domain route, because Sound owns these processors per voice and the post-mix adapter cannot implement them. Check both ordinary and precompiled preparation paths before publishing or consuming storage; leave the existing Audio domain unchanged. Verify rejection preserves the last route and does not allocate or publish a plan. This guard does not replace editor filtering or real Sound-path validation.
- Use the same domain rule in editor state before opening, adding, replacing or accepting a patch. Keep Audio as the default editor domain; later Sound UI wiring must pass the Sound domain explicitly and hide unsupported choices from its browser. Rejection must leave the draft and its last valid patch unchanged.
- Sound-domain state and editor preparation now share that validation. Both ordinary and precompiled publication reject the unsupported stages before taking storage; tests also confirm that rejection preserves an existing published route. The editor rejects them on open, add, replace and patch acceptance without changing its draft. The routing/editor suite passes 26 tests and 329 checks; Sound, AudioOutput and editor ARM objects, the Audio real-effects reference and full layer replay pass (`build/checks/fx-sound-editor-domain-units.log`, `build/checks/fx-sound-editor-domain-arm-*.log`, `build/checks/fx-sound-domain-guard-real.log`, `build/checks/fx-sound-editor-domain-layer.log`). Sound UI entry and its browser are not wired yet, and actual Sound-render tests remain open.
- Active `/root`: implement a lazy Sound routing owner using the existing Sound-domain state, bounded transition and Delay handoff. Prepare graph slots, scratch and Delay buffers outside rendering; preserve unpublished edits on failure; keep the owner alive across yielding allocations and defer destruction and buffer release until audio is quiescent. Do not bring in the earlier unbounded interrupt-disabled activation collector. Test allocation failures, stale edits, disabled-feature loading, render-side handoff, retirement and independent owners before adding it to Sound objects.
- Validate Sound-owner layout before resource allocation, as Audio does. Share the existing layout check between the codec and owner rather than duplicating it. Check activation and deactivation against the actually rendering plan when deciding whether a Delay handoff is required; stored routing may differ while the feature is off.
- The new Sound routing owner is still unconnected to Sound objects. It prepares storage and scratch outside rendering, rejects unsupported or invalid layouts, pins itself across yielding allocations, reserves Delay handoff from the actually playing route, and queues retirement for quiescent reclamation. Focused host tests cover failed allocations, undersized scratch, stale edits, duplicate retirement, independently edited owners, feature-off loading, and enabling/disabling a Delay-bypass route. The real-Delay variant verifies no Delay allocation or free in the render-side handoff and no leak after retirement (`build/checks/fx-sound-owner-final.log`); its ARM compilation also passes (`build/checks/fx-sound-owner-final-arm.log`). A separate address-sanitized test is still running but a process sample shows it stuck in sanitizer initialization before main; it has not validated the code. The owner does not yet provide safe multi-owner feature-flag activation, and caller synchronization, Sound lifetime, actual Sound render, UI, cloning and persistence still need integration and tests.
- The final local layer replay passes (`build/checks/fx-sound-owner-postcheck-layer.log`). The ARM compiler reports static frames of 1,360 bytes for Sound-owner preparation and 1,368 bytes for commit; these are individual estimates, not measured call-chain high-water or real-time timing. The sanitizer process remains running as shell session `54692`; do not treat it as a test pass or restart it merely because it has not produced output.
- Active `/root`: harden the Sound-owner retirement queue before attaching it to Sound. Retire and detach queue links under bounded critical sections; never traverse a variable number of owners or free memory while interrupts are excluded. Reclamation must tolerate a yielding allocator, re-entry and a prepared edit that still pins a retired owner. Test interruption during reclamation, queued additions and deferred pins; then connect ownership and cleanup to Sound.
- Copy the proposed patch into the prepared edit before any yielding allocation. A caller may copy routing from another Sound whose owner is retired while allocation yields; the copied data must remain valid even if that source owner is reclaimed.
- After the retirement tests pass, attach an optional owner pointer to Sound. Rendering must poll it with the existing feature flag and keep the fixed path when no route is active; destruction must detach and retire it in one bounded critical section, with reclamation outside the audio routine. Do not provide an unsafe allocating UI entry or claim the feature is usable until Sound identity, feature-flag activation, persistence and real Sound tests are complete.
- Integrate the owner into Sound's Panic cleanup too: cancel any pending Delay handoff and reset the routing transition after the ordinary Sound FX reset, matching AudioOutput. Keep saved routing and the feature flag unchanged.
- A Sound may already be playing when an owner is attached. Require a custom owner to be primed against the live fixed path before it is prepared and attached, so removing Delay reserves the necessary handoff. If a later feature-flag change would alter Delay ownership without a prepared handoff, keep the currently playing route instead of repeatedly fading into a failed switch. This is a fail-safe only; the complete feature-flag workflow still must prepare every affected owner.
- Sound now holds an optional routing owner, polls it from its renderer, resets it on Panic, and retires it under a bounded critical section; the slow routine reclaims detached owners outside audio. A custom owner must be primed for a live Sound and have scratch before attachment. Unprepared toggles that need scratch or a Delay handoff retain the playing route. A Sound with no active graph still takes the original fixed path. The owner lifecycle and real-Delay tests pass (`build/checks/fx-sound-live-guard.log`); Sound and audio-engine ARM objects compile (`build/checks/fx-sound-live-guard-arm-*.log`). This is not a completed user feature: there is no safe UI or loader creating these owners, no atomic multi-owner flag activation, no clone or persistence integration, and no real Sound-render test. The fail-safe can temporarily leave an old route sounding after an unprepared flag change.
- The ARM compiler estimates a 320-byte static Sound render frame with owner attachment, compared with 264 bytes for the earlier optional-adapter build. This is not a measured call-chain high-water mark or target performance result. Measure and reduce the fixed-path overhead if the integrated build or device checks show a problem.
- The finalized live-attachment layer replay and existing Audio real-effects reference pass (`build/checks/fx-sound-live-final-layer.log`, `build/checks/fx-sound-live-final-real.log`).
- A layout-only edit from the untouched default now also matches the fixed Chorus chain byte-for-byte in the real AudioOutput fixture, alongside the existing Grain check (`build/checks/fx-default-chorus-move.log`). This tests one non-Grain setting and does not establish every Mod FX type or arbitrary rewiring.
- Mod FX is available in the Effects browser with stereo ports and its existing native parameter menu. Real host comparisons cover Chorus, Flanger, Phaser, Stereo Chorus, Warble and Dimension: fixed and exact unity serial routes match, bypass leaves the dry route unchanged, and the parallel mix differs from independently rendered branches by at most 32 Q31 units (`build/checks/fx-modfx-types.log`). The serial comparison includes output, reverb and the host recorder tap; a Chorus rewire also matches the established graph after its fade. A separate test invokes the real Grain processor and verifies its 40 reverb writes begin at the supplied segment offset (`build/checks/fx-grain-offset-repeatable.log`); it does not validate audible Grain or downstream control of its shared-reverb backdoor. The ARM compiler builds the affected sources. Branch compensation performs one 64-bit division per processed segment; device CPU cost and Grain behavior still require measurement.
- The same real-audio fixed, serial, dry-bypass and parallel tests now pass for Flanger, Phaser, Stereo Chorus, Warble and Dimension as well as Chorus (`build/checks/fx-modfx-types.log`). All parallel residuals peak at 32 Q31 units. This is host evidence for one parameter set per type, not device timing or an audible Grain test.
- The current draft is uncommitted and has no verified current full firmware build. Existing checkpoints precede it. Keep legacy songs on the fixed pipeline and routing behind the default-off `NL` flag. WIP routing data does not require compatibility with earlier drafts.

Source: [Deluge modular effects routing and ZOIA style patching](https://chatgpt.com/space/page_12db821318f481918b49726e395013da).

## Integration

- Existing Audio outputs own their effects and use a fixed EQ → Delay path; Clips provide parameter state and automation.
- The target is a feature-flagged, editable Audio-track routing graph using those same effect instances. Songs without
  routing data must keep the original fixed path and sound; opening an editor must not rewrite the Song.
- Capture a deterministic reference and build the isolated, bounded graph compiler with tests. Then implement the
  audio executor, routing editor, Song storage and compatibility protection. Do not alter the audio callback before
  the reference gate passes.
- Prefix all fork-owned feature flags with `NL`. Preserve existing settings keys and stored values when changing their
  displayed names or internal identifiers. Upstream feature flags retain their existing names.
- Keep this work in a separate numbered feature layer. Preserve unrelated in-progress work, document player behavior
  and compatibility as it becomes available, and validate the full replay. Hardware behavior requires device tests.

## Reference and first model

- Definitions HEAD: `0c05b412094aac9931c165154df6ec4f1fd12a4c`; the reference includes the pre-existing uncommitted
  Scale and live-record layer definitions. The clean reference projection is commit
  `500f31f35c8a317c73e47089bc84fb37782c52fe`, built with xPack ARM GCC 14.2.1 and the Release Nix environment.
  `build/fx-routing-reference/build/Release/deluge.bin` SHA-256 is
  `f8c33bac34715e4d0b38661c5e048eb4ee7d9a3d4d160a6815bf7fee74424928`. The linker reported the existing RWX segment.
- A host link probe of the real Delay implementation failed on target runtime dependencies including DelayBuffer,
  AudioEngine, the allocator, the shared scratch buffer and saturation tables. See `build/checks/fx-delay-link.log`.
  A second probe added the real DelayBuffer and lookup tables, but still needs the target allocator, audio-engine state,
  scratch buffer, and supporting containers; see `build/checks/fx-delay-link-with-buffer.log`.
  A subsequent host harness links the real Delay and DelayBuffer with allocator and scratch-buffer substitutes.
  It captures deterministic stereo impulse and tail output for normal, ping-pong, analog, synced, triplet and dotted
  Delay modes, plus a loop and a loop with changing rate and feedback. The layer includes the harness and an Apple ARM64
  reference fixture captured from the unchanged source; its SHA-256 is
  `03ceae4bf11d484336e85c31116a918c33aa82472c9423f0c527b01f096c0101`.
  The harness passes against that fixture, but it does not capture EQ, the full Audio-track path or recorder and reverb
  taps. The reference-audio gate remains open; host samples alone do not establish target-device equivalence.
- Source trace: `AudioOutput::renderOutput` obtains the Clip parameter manager and calls
  `GlobalEffectableForClip::renderOutput`. That creates the Delay state before rendering, then applies source,
  saturation, conditional filters and reduction, and `processFXForGlobalEffectable`. Its shared `processFX` runs Mod
  FX or Grain, computes EQ amounts and frequencies from unpatched parameters, applies EQ, then calls `delay.process`.
  Stutter follows, then the recorder tap with shift 3 for self-overdub or 2 otherwise, reverb send, gain/pan, compressor,
  and output summing. This trace is source inspection, not a captured signal or proof of audio equivalence.
- The initial bounded compiler lives in layer `0323-feature-fx-routing` and is not connected to audio, file storage,
  menus, or a runtime feature flag. An `NL`-prefixed routing flag and compatibility gate must be added with the actual
  feature, not as a nonfunctional setting. Existing fork flags use `NL` labels and identifiers while retaining their
  previous persisted setting keys.
- The prototype uses four singleton modules, at most 12 cables, and at most eight buffer IDs including the input. It
  stores finite cable gain in thousandths of a dB from -120 dB to +24 dB, with mute separate. These are model limits,
  not a frozen Song format or a claim about target memory budgets.
- The host suite passed all 27 registered test targets. Its `FxRouting` test ran 54 checks for topology, branching,
  destructive processing, limits, cycles, invalid inputs, and preservation of a previous plan after a rejected edit.
  This validates the model, not actual audio output. The shortcut catalog validates 1,279 entries and its 19 tests pass;
  previously identified source drift remains open.
- The optional AddressSanitizer probe stalled before entering the test, in its macOS shadow-memory initialization, and
  was stopped after inspection. It is not a passing sanitizer result. The ordinary host suite completed successfully.
- Clean verification projection `96f8aa46c0d9b4aaacbc4cadbddc45ebf56bc633` passed all 27 host test targets and the
  Release build. Its isolated routing test ran 54 checks. The Release binary SHA-256 is
  `5c81fdc101eed8eeacfb48c3cb0fc96316fa892f895aaa963b19ff99c9816dcf`. This is not a playable routing feature.

## Integrated candidate and remaining gate

- Layer `0323-feature-fx-routing` now includes the Audio-output graph executor, grid editor, Song codec, presets,
  routing history, `NL FX Routing` flag, and playback transition and resource-handling code. Layers 0105 and 0106 fix
  the independently traced Audio Clip Sound Editor model-stack bug and legacy Community settings reset behavior.
- Layer patches were consolidated. A clean full replay produced commit `c9ceb18edb410b32c1d57a62cd203c512e6c5f1c`
  in `build/fx-routing-final8`. `layerctl check` passed for the consolidated definitions. The Release build passed;
  `build/Release/deluge.bin` SHA-256 is `03f5f74a4fe60744d576431aba57c697a8304932e0d08633583741d53254fb59`.
  The linker reported an RWX segment, also present in the reference build.
- The final projection passed all 30 host test targets. Its checked-in reference runner passed the eight real-Delay
  cases, Delay WET, detached-buffer handoff and retirement, graph mixing and fades, and overdub-reservation tests.
  The shortcut catalog validates against this projection and its 19 catalog tests pass. These do not prove device
  behavior or the complete audio path.
- The required full Audio-track reference gate remains open. The host can compile the original shared FX source but
  cannot yet link its real processor and parameter manager without additional Song, UI, MIDI, Mod FX and runtime
  services. The real-EQ original/default/forced-general sample comparison, recorder and reverb taps, monitored input,
  and self-overdub references have not been captured. The audio callback was changed before that gate was satisfied;
  the Delay-only reference must not be presented as equivalent coverage.
- Hardware checks remain open for editor gestures, Song and preset save/reload, schema refusal, monitoring, repeated
  overdubs, live rewiring, Panic, CPU deadlines and memory high-water. ARM object measurement shows AudioOutput grows
  by 2,164 bytes even when the feature is off. An enabled custom route also reserves 7,168 bytes of active scratch and
  approximately 8,400 bytes for its next overdub, excluding allocator overhead and Delay buffers. These are sizes, not
  measurements of available device headroom.
- The final consolidated layer replay produced commit `c9ceb18edb410b32c1d57a62cd203c512e6c5f1c`; the source tree
  matches the independently replayed pre-consolidation tree. The catalog's 19 tests pass and all binding records
  validate against the final projection. Its broader audit still reports one uncovered existing Pulse Width handler and
  68 source files whose hashes differ from the earlier catalog snapshot. Do not refresh those hashes without review.

## Extend routing to internal instrument tracks

- Treat this routing feature and its saved representation as work in progress. Do not promise backward compatibility
  between local work-in-progress builds until the feature is finalized. Preserve the normal fixed effects behavior for
  upstream or older songs without routing data.
- Existing model: Audio outputs own routing state, while the EQ/Delay executor already belongs to the shared effects
  processor. The Kit bus calls the same global renderer as Audio. Synths and Kit Sound rows call the shared processor
  from their Sound renderer after voices mix.
- Intent: make the same routing editor and EQ/Delay routing available to Synths, the Kit bus, and individual Kit Sound
  rows. Preserve the original path for every owner without custom routing. MIDI and CV outputs have no internal audio
  to route; an Audio track can process an external instrument's input.
- Integrated model: share routing lifecycle, rendering, storage, editor, and history behavior across the owners rather
  than duplicating AudioOutput-specific logic. Allocate state only where it is needed, especially for Kit rows.
- Preserve voice-level filtering, Sound and Kit effects state, Kit stem-export bypass, existing automation and parameter
  ownership, Panic, clone behavior and the current Audio feature. Use compatibility requirements that an older build
  with Audio-only routing cannot mistake for support for the new owners.
- The complete real Audio-track reference and hardware gates above remain open. Add equivalent tests for each new owner;
  do not treat shared source code, a link, or fake effects as evidence of identical audio or device performance.

## Integrate the reviewed routing prototype

- Replace the current fixed four-module, stereo-pair model with a bounded graph that supports separate audio channels,
  control sources and parameter destinations. Retain the unmodified fixed path for songs without a custom route.
- Expose the editor on Audio tracks, Synths, Kit buses and Kit Sound rows, with owner-specific lifetime, parameter
  access, storage, clone, undo, feature-flag transitions and real-time resource management.
- Implement the prototype's categorized Add and Replace, module limits and colors, horizontal parameter menus,
  per-parameter pads, connection list and `C[n]` count, two-tap edit, cable gain, page gestures, and encoder movement.
- Support the fixed Audio Clip stages and prototype control modules as real processors or explicit shared-bus endpoints.
  Match each existing stage's position, parameter ownership and mono/stereo behavior before permitting its routing.
- Validate actual rendered signals, including the fixed-path reference, legacy playback, tails, reverb sends, recorder
  taps, transitions, per-channel routing and owner-specific persistence. Measure bounded memory and callback work.
  The prototype does not prove those properties, and the existing owner draft's interrupt-disabled collector is unsafe.
- Active `/root`: remove the current graph compiler's monotonic scratch allocation as groundwork for the larger
  requested graph. Track live buffer consumers and reuse a buffer only after its last scheduled read; retain an immutable
  input buffer and distinct live processor input, output and Delay WET buffers. Compare compiled plans and output
  against the original allocation across graph shapes, including destructive processors, fan-out and both Delay outputs.
  This changes scheduling, not processor behavior or the audio callback, and does not close the real-audio gate.
- The uncommitted compiler draft and the original compiler each pass an independent synthetic signal evaluator for 502
  graph/mute combinations. The default compiled plan uses four buffers instead of seven; fixed scratch allocation has
  not yet changed, so this is not a measured device-memory saving. The routing and editor unit binary passes 19 tests
  and 224 checks. The full Audio-track reference and real-device checks remain open.
- Actual Delay graph comparison now passes byte-for-byte against the original compiler for three graph shapes, including
  fan-out, MIX and WET connections, ping-pong, and nonzero tails. The Apple Silicon reference hash and test scope are in
  `tests/fx_routing/reference/README.md`; EQ is a stand-in and the complete Audio-track gate remains open.
- The revised compiler also passes the production XML/JSON round-trip harness and the existing executor tests, compiles
  to an ARM object, and the complete Layerctl stack replays successfully (`build/checks/fx-routing-liveness-layer-check.log`).
  These checks do not establish a complete current firmware build or physical behavior. Next investigate the existing
  full-track host link probe and its remaining dependencies, then build a reference covering real EQ and track taps.
- Active `/root`: trace the existing full-FX probe's initialization and link dependencies. Supply host services only
  where they are outside the tested signal path; keep actual EQ, Delay and parameter values in the comparison. A probe
  that merely links with unresolved dynamic symbols, or mocks the signal path, is not a passing audio reference.
- Provisional host experiment: freshly compiled original `processFX`, the current fixed path, and the forced canonical
  graph produce byte-identical 8,192-frame stereo renders with real non-neutral EQ, real Delay, and a nonzero tail
  (SHA-256 `86368e85b5fd5b6fba32615c5055b787c5e25a44e7f07d4ba87c2e11374cc90c`). The probe uses actual unpatched
  parameters, but permits unresolved dynamic symbols and substitutes untyped UI global storage. It does not establish
  that those substitutions are safe, so it is not a passing reference gate. Its source, service probe and output are
  under ignored `build/checks/fx-reference/`; replace unsafe placeholders with typed services or production objects,
  enforce link completeness and verify untouched dependencies before promoting it to a repeatable test. Audio Clip
  rendering, input monitoring, recorder and reverb taps, and other parameter and transition cases remain untested.
- Active `/root`: turn the real-EQ/Delay experiment into a repeatable Apple Silicon reference. Link all firmware symbols
  explicitly; trap inactive service calls and make unused UI globals inaccessible. Verify both guards with negative
  tests, preserve production EQ/Delay and parameter processing, and compare the forced graph to the captured original
  signal. Keep this as one focused signal-path test, not a substitute for the Audio Clip and recorder/reverb gates.
- The repeatable `real_fx` runner now links without unresolved firmware symbols, traps unsupported host services and
  protects unused UI globals. Its negative guard checks pass, and the real EQ/Delay canonical graph matches the original
  8,192-frame render. The runner and reference scope are in `tests/fx_routing/reference/`; the broader Audio-track and
  device gates remain open. Local verification logs: `build/checks/fx-real-repro.log` and
  `build/checks/fx-routing-real-reference-layer-check.log` (full stack replay passed).
- The next reference must cover `GlobalEffectableForClip::renderOutput`: source rendering, saturation/filter/reduction,
  the actual effects chain, the recorder tap before post-FX gain and pan, reverb send, and output summing. Its Delay
  setup reads playback timing even while stopped; replace the protected playback placeholder with a correctly typed,
  controlled host service before exercising that path. A synthetic source can test this shared stage but cannot by
  itself establish real Audio Clip or input-monitoring behavior.
- Active `/root`: build a host probe around the real shared `GlobalEffectableForClip` renderer with deterministic source
  input and a correctly typed stopped playback service. Compare original, fixed and routed output and reverb buffers
  first; add recorder taps after the shared stage is linked. Keep unimplemented services fail-closed and distinguish
  the synthetic source from an actual Audio Clip or live monitoring input.
- A strict-link host probe now runs the original and forced-graph shared renderer with real filters, EQ, Delay,
  unpatched parameter initialization, output gain and reverb send. For one synthetic stereo impulse and non-neutral EQ,
  the nonzero output and reverb buffers match byte-for-byte across 8,192 frames (SHA-256
  `d3ed97595e929170248d74315a325f4ecb98cda24eb81bf29a69dc31ef74c708`). The probe uses a typed stopped-clock service,
  a synthetic source and fail-closed placeholders; source and logs are in ignored `build/checks/fx-reference/`. This is
  not yet a repeatable checked-in test and does not exercise a real Audio Clip, input monitoring, or recorder tap. A
  repeat with the current overlay compiler also matches the original hash; the first run used the older projection.
- Active `/root`: promote that shared-stage experiment into the layer's reference suite, with strict linking, a typed
  stopped-clock service, nonzero output/reverb assertions and the original-render hash. Then exercise the recorder tap
  separately for ordinary recording and self-overdub; a host capture stand-in proves the renderer's tap and gain request,
  not actual recorder storage or device operation.
- The shared-stage reference is now repeatable from the layer overlay. A separate strict-link experiment captures the
  actual renderer's recorder input for ordinary recording and self-overdub: both match the original signal and request
  the original gain shifts of 2 and 3, respectively. This uses a host recorder stand-in and does not test recorder
  storage, SD writes, actual Clip source, or device behavior. Fold these assertions into the repeatable reference next.
- The checked-in shared-stage runner now includes both recorder-tap cases and passes against the original output,
  reverb and tap buffers (`build/checks/fx-shared-repro.log`). A stand-in verifies nonzero tap samples and gain requests;
  it does not perform the recorder's gain or file writing. The complete layer replay passes
  (`build/checks/fx-routing-shared-reference-layer-check.log`). Actual Clip playback, monitoring and hardware remain open.
- Active `/root`: investigate an AudioOutput monitoring reference. Its production input buffer pointer is stored as a
  32-bit address; an Apple Silicon host probe must allocate a valid low address without truncation or use a 32-bit target
  environment. Check that constraint first, then use actual AudioOutput monitoring and controlled host input; compare
  original and routed output for channel and monitoring-mode cases without changing firmware pointer semantics.
- The standard Apple Silicon host mapped a test buffer above the 32-bit range. A low-page-zero executable was killed both
  inside and outside the sandbox, and neither installed Docker nor Podman has an active Linux runtime. Next evaluate a
  host-only copy of the audio-engine declaration that widens the input address to `uintptr_t`; keep the actual monitoring
  code unchanged and compare against a target or 32-bit test before claiming equivalence. Do not start a VM or change the
  user's container setup as a side effect of this test.
- A host-only probe compiles the unmodified `AudioOutput` monitoring implementation to an Apple Silicon object after
  widening the input-pointer declaration and adapting a Clang-incompatible, size-tautology assertion in copied test
  headers (`build/checks/fx-reference/monitor-mocks/`). This is compilation evidence only, not an audio comparison.
  A real `Song` and `AudioOutput` still need valid host construction and dependencies; compiling the full Song source
  also exposes target-only 32-bit pointer casts outside the monitoring path. Preserve those target semantics and keep
  any host-only adaptations explicit and isolated before running the renderer.
- The original pre-routing AudioOutput source also compiles with the same host-only header adaptations. The original
  and current audio-engine headers are byte-identical, so the widened declaration applies equally to both comparisons.
  No monitored audio has been rendered yet.
- Active `/root`: prepare a host-only Song compilation by adapting only unrelated target pointer-to-32-bit casts in an
  ignored generated copy. Use real typed object construction and the real monitoring routine, with fail-closed service
  stubs, to compare the original and current input paths. Do not treat modified host pointer widths as target validation.
- A generated host-only Song source now compiles after explicit casts in unrelated Clip-reference and backup-manager
  methods are adapted (`build/checks/fx-reference/song-host.cpp`). The initial combined AudioOutput/Song probe links only
  with dynamic symbol lookup and does not run: real construction exposes additional UI, storage, timeline, Song and
  hardware services. Its source and link log are in `build/checks/fx-reference/render-monitor*`. No monitoring output or
  playback equivalence has been established. Replace required construction services with typed, controlled host support
  and trap unused paths before using this as evidence.
- The original and current `AudioOutput::renderGlobalEffectableForClip` now run with valid typed Song and AudioOutput
  objects, controlled stopped-clock and input services, and fail-closed stubs for unrelated host services. A 64-frame
  stereo Looper monitoring input matches byte-for-byte (SHA-256
  `2985d32ef7d4e5fb66c4407af62e84b0c510498b909575781a977d226006a7a2`). Both binaries link without unresolved firmware
  symbols. The host widens the input pointer and adapts unrelated Song casts; several containers and UI services are
  host stand-ins. This is only the pre-effects monitoring stage for one warmed-up stereo case, not the full AudioOutput,
  routed playback, input gain ramp, Clip playback, target arithmetic or a checked-in repeatable test. Next add channel,
  mode and warm-up cases, guard checks, and integrate the full rendering chain before promoting this evidence.
- The strict-link comparison now covers five input selections (stereo, left, right, balanced and combined) in Looper,
  Player and Sampler modes with no active Clip. It checks expected sample values and rendered/silent state, then matches
  original and current output byte-for-byte (SHA-256 `30241cdded2a62dad9c552cc507e66abfc732e4fc66e3ceaa85c7209b99c24cb`).
  Input is already warmed up and stereo output is enabled. The host-only pointer and Song adaptations, controlled clock,
  stand-in containers and fail-closed unused services remain; actual effects, cold-input fade, active-Clip Sampler,
  target hardware, and a checked-in runner are not covered. Next make the probe reproducible and test its guards.
- Active `/root`: add a repeatable host-only monitoring reference to the routing layer, preserving the explicit pointer
  and Song adaptations and the original comparison hash. Test that forbidden service calls and protected stand-ins fail;
  then run all five input selections in the three tested modes against the original baseline. Do not promote the probe
  to target, full effects-chain, warm-up or active-Clip evidence.
- The repeatable host monitoring runner passes its guarded input and mode cases, and the full Layerctl replay passes
  (`build/checks/fx-routing-monitor-reference-layer-check.log`). Active `/root`: join actual AudioOutput monitoring to
  `GlobalEffectableForClip::renderOutput` with a controlled parameter manager; compare original and forced-graph output,
  reverb and recorder tap. This does not yet exercise AudioOutput's public entry point or an actual Clip.
- A strict-link joined host probe now feeds actual stereo Looper monitoring through the real shared effects renderer,
  comparing output, reverb and recorder input to the pre-routing source. Both normal recording and self-overdub match
  (SHA-256 `7654b4eba86cb37a1fe25ed4c64377822c596b6b98fe3e227a82791cf7d47fda`); the recorder stand-in checks gain
  requests. It bypasses the public AudioOutput entry point and uses the documented host adaptations; it does not prove
  Clip playback, recorder storage, warm-up or hardware behavior. Integrate the comparison into the repeatable suite.
- The joined monitoring and effects comparison is now part of the repeatable `monitor/run.sh` suite; both normal and
  self-overdub cases match the original hash and require nonzero output, reverb and recorder tap
  (`build/checks/fx-monitor-full-repro.log`). The full Layerctl replay passes
  (`build/checks/fx-routing-monitor-full-layer-check.log`). Full AudioOutput entry, real Clip input and target checks
  remain open.
- Active `/root`: extend the monitor reference through `AudioOutput::renderOutput` with a valid active Audio Clip and
  feature flag. Compare the original, flag-off and forced canonical graph behavior with monitored input; preserve the
  real entry point, parameter manager and routing setup. Distinguish inactive-Clip monitoring from Clip sample playback.
- A strict-link exploratory host harness now invokes the actual `AudioOutput::renderOutput` with an actual Audio Clip
  object and its own parameter manager, while that Clip is inactive and Looper monitoring supplies the signal. Original,
  routing-off and forced canonical routing match output, reverb and recorder-tap buffers (SHA-256
  `7654b4eba86cb37a1fe25ed4c64377822c596b6b98fe3e227a82791cf7d47fda`); normal and self-overdub gain requests match.
  The harness is currently under ignored `build/checks/fx-reference/`, uses the documented host pointer and service
  adaptations, and has not yet been added to the repeatable suite. It does not render the Clip's sample, test real
  recorder storage, cover warm-up or prove device behavior. Next add guard checks and integrate it into the reference suite.
- Active `/root`: integrate the public-entry comparison into the existing monitor runner. Keep Audio Clip, AudioOutput,
  parameter manager and runtime feature setting real; isolate host-only storage and address-width adaptations, trap unused
  playback services, and test routing on/off with ordinary and self-overdub recorder gain requests. Clip sample playback
  and recorder storage remain separate unfinished checks.
- The repeatable monitor runner now tests the real AudioOutput public entry with routing on and off and normal/self-
  overdub gain requests. All four cases match the original reference and the added fail-closed function and memory
  guards pass (`build/checks/fx-public-repro.log`). The complete layer replay also passes
  (`build/checks/fx-routing-public-reference-layer-check.log`). The real Clip is inactive; this is not sample-playback,
  storage, warm-up or hardware evidence. Next exercise actual Clip sample playback and target-specific behavior.
- Active `/root`: trace the actual Audio Clip sample and VoiceSample startup, storage and rendering contracts before
  constructing a sample-playback reference. Use real playback and loaded sample data; keep host substitutes explicit
  and fail-closed, and compare the original and routed public entry. Avoid presenting a mocked voice as sample playback.
- The actual `VoiceSample` source compiles for the Apple Silicon host, but the sample reader contains target-specific
  32-bit pointer operations in its playback path. The host reader does not yet compile. Any host adaptation must retain
  the target arithmetic explicitly and remain separate from device validation; no real Clip sample has been rendered in
  this reference. The exploratory object and compiler diagnostics are in ignored `build/checks/fx-reference/`.
- A generated host-only reader now compiles after explicitly converting its pointer operands through `uintptr_t` before
  narrowing to the original 32-bit type. The Sample source also compiles after widening two casts in an unrelated FFT
  routine. These objects have not been linked or run, and the reader's sentinel and address-wrap behavior still needs
  targeted validation; compilation alone is not sample-playback or target evidence.
- An initial native-reader probe using actual `Sample` and `SampleLowLevelReader` objects does not yet link: their
  constructors and virtual tables pull in cluster, allocator, array and AudioFile services. Its source and linker
  diagnostics are in `build/checks/fx-reference/reader-probe*`. Supply real construction and explicit fail-closed
  services before interpreting its output; a native-reader check alone would still not prove Audio Clip playback.
- An exploratory strict-link probe now constructs real Sample and reader objects and reads eight stereo frames through
  `readSamplesNative`, checking exact expected sample values and both cursor advances. It exits successfully; unrelated
  service functions abort if called and unused global storage is protected. It does not yet test those guards, sample
  boundaries, reader sentinel behavior, VoiceSample, Audio Clip playback or the graph. The probe and host-only
  adaptations remain ignored build artifacts and are not a completed regression test.
- Active `/root`: extend the exploratory probe to real `VoiceSample::render` at native speed using a valid in-memory
  Cluster and guide. Keep unused cache, time-stretch and storage services fail-closed. Establish exact output and
  position checks before connecting the same playback path to AudioOutput; this is still a host-only experiment.
- The exploratory native-speed voice probe now links without unresolved firmware symbols and renders eight stereo
  frames through real `VoiceSample::render` and the real adapted reader. Exact output values and the final read position
  match expectations. It manually prepares a typed in-memory Cluster and guide, uses aborting stubs for unused services,
  and protects unrelated globals; it has not yet tested its guards or the address-wrap assumption. This is neither a
  Cluster loading/startup test nor Audio Clip, effects-graph, storage, or hardware evidence.
- Active `/root`: connect that manually prepared voice to an active Audio Clip in the public AudioOutput host fixture,
  with monitoring disabled. Render the sample through real EQ/Delay, reverb and the recorder tap, then compare with the
  original source. The first strict-link run hit protected host storage; identify and provide the actual needed service
  without weakening the guards. The fixture and diagnostics are exploratory ignored build artifacts.
- The exploratory strict-link public-entry fixture now renders 8,192 stereo sample frames through the actual Audio
  Clip, voice, reader, effects, reverb send and recorder tap. Original pre-routing source, routing off and the forced
  canonical graph agree byte-for-byte for both normal and self-overdub tap requests (SHA-256
  `ca0019e3d468196af571185e57088e88dab936eeff343f6ffef9bb94bf1e3411`). The formerly protected object was the playback
  mode: AudioClip consults it even when stopped; a typed host implementation now returns no continuation. The host
  prepares the voice and Cluster directly, adapts 32-bit reader pointers, and substitutes recorder storage, so this
  does not test sample loading, start, loop boundaries, target pointer behavior, SD writes or hardware. The function
  and protected-memory guards were exercised; the fixture now rejects any sample allocation crossing a 32-bit address
  boundary, and all six original/current renders still match. The probe and generated service traps remain ignored
  artifacts; make the reference reproducible before treating it as a regression gate.
- Active `/root`: move the Audio Clip playback fixture into the routing layer's reference suite. Generate explicit
  host-only reader and Sample adaptations from firmware sources, keep unsupported paths trapped and unrelated globals
  protected, test the guards and address bound, and compare normal and overdub renders with the captured original hash.
  Run the checked-in fixture from the composed source and replay the layer; preserve the limits of this single case.
- The routing layer now contains the repeatable `clip_playback` fixture. The original-reference hash matches for all
  four routing and recorder-request combinations, and the function and protected-memory guard checks pass
  (`build/checks/fx-clip-repro.log`). The complete Layerctl composition check also passes
  (`build/checks/fx-routing-clip-reference-layer-check.log`). The fixture's manually prepared native-speed voice,
  host pointer adaptations, and recorder stand-in do not prove loading, looping, recorder storage or hardware behavior.
  Next implement the missing router functionality and extend tests for each changed path; this reference is not a full
  signal-path equivalence gate.
- Active `/root`: add independent mono left/right ports to the graph compiler and audio executor while retaining the
  existing stereo ports for the legacy default route. Each mono cable transfers exactly its selected source channel to
  its selected destination channel, including cross-channel routing; reject mixed stereo/mono connections. Preserve
  immutable source and Delay MIX/WET buffer ownership, deterministic edge order and gain ramps. Add source-backed tests
  for isolation, cross-patching, summing, wet outputs and invalid ports before wiring those endpoints into the editor and
  storage. This is a foundation for the requested UI, not a complete router or a new compatibility promise for WIP data.
- The compiler and executor now accept explicit left/right input, output, Delay MIX and Delay WET endpoints. Mono cables
  route one source channel to one destination channel; stereo-to-mono or mono-to-stereo cables are rejected. Existing
  stereo routes remain unchanged. Focused host checks pass for swapped and isolated channels, same-input summing,
  deterministic edge ordering, incompatible port rejection and a Delay WET cross-connection; the 502-case existing
  liveness check and XML/JSON mono-port round trips also pass. This is not yet exposed in the editor, and the complete
  graph, track owners, integrated build and hardware behavior remain open. Next update default layout, editor gestures,
  channel labels and persistence together so every displayed cable corresponds to an actual channel.
- Active `/root`: replace the editor's combined stereo pads with separate left/right endpoint pads, including separate
  Delay MIX and WET outputs. Give each automatable parameter its own pad; keep endpoint and parameter labels distinct.
  The default editable graph uses paired mono cables and keeps Input/Output on the top row. Recognize that graph as the
  unmodified default so opening it does not change sound. Preserve legacy fixed-path playback and avoid silently showing
  an old combined stereo cable as a single channel. Validate default recognition, gain transitions, placement,
  connection gestures, codec, actual audio and editor rendering before considering this slice complete.
- The draft editor now maps separate input and output pads for each channel, including four Delay MIX/WET outputs;
  parameter pads and module footprints follow the new positions. The default uses six mono cables and is recognized as
  the fixed route. Combined-stereo WIP patches are refused by this editor rather than displayed as mono; preservation of
  old WIP routing files was explicitly out of scope. The native-speed active-Clip reference still matches the original
  with routing on and off, and 13 editor tests (139 checks), channel endpoint tests, the 502-case liveness test and the
  XML/JSON round trip pass. Full hardware-editor rendering, integrated compilation, module additions and non-Audio
  owners remain unverified; do not treat this as completion.
- The revised editor unit suite passes 13 tests and 139 checks; a separate endpoint fixture checks every new pad,
  same-page and cross-page channel connections, invalid endpoints and rejection of combined stereo WIP cables. The
  full Layerctl composition passes (`build/checks/fx-routing-channel-editor-layer-check.log`). The guide and deviation
  contract now describe mono cables and the new footprints. The current projected build's cached ARM toolchain path is
  absent on this host, so the production editor has not yet been compiled for ARM after this change; acquire the normal
  build environment when performing the integrated build. Complete the remaining prototype gestures, processors and
  track owners rather than treating the channel editor as the finished feature.
- Active `/root`: implement the reviewed add-module interaction for the currently implemented modules while the graph
  expands: an empty-pad press records a white placement anchor, Select browses categories then available modules, and
  each module previews its footprint at that anchor. Hide modules already at their instance limit. Confirm places a
  fitting module; Back cancels without changing the patch. Keep the existing fixed processor scope explicit and extend
  the same browser as real modules become available. Validate placement and cancellation without changing audio.
- The current add browser now anchors an empty pad, shows the Effects category and available EQ/Delay choices, previews
  fitting or invalid footprints, rejects overlaps and out-of-grid placement, and cancels with Back. Module availability
  hides present singletons. The editor passes an Apple Silicon syntax check, the editor/graph unit binary passes 19
  tests and 225 checks, placement checks pass, and Layerctl replay succeeds
  (`build/checks/fx-routing-browser-layer-check.log`). These checks do not exercise the physical controls, OLED or LED
  rendering; Replace, additional categories and real processors remain open.
- Active `/root`: add a module action menu with Edit first and a categorized Replace path. Replacements keep the
  position and every compatible left/right connection, gain and mute; refuse a replacement if an existing port has no
  equivalent, including Delay WET when replacing Delay with EQ. Exclude instances already owned by another module.
  Preview fit at the original location, preserve the prior patch on rejection or cancellation, and use the existing
  routing history for accepted changes. Verify both pad and parameter selection, connection remapping and undo.
- The draft has a horizontal Edit / Replace / Delete menu for selected EQ or Delay modules and a Replace path through
  the category browser. Compatible channel connections retain their gain and mute; Delay WET to EQ is rejected without
  changing the draft. Host state tests cover remapping, rollback and rejection, the 19-test routing/editor suite and
  host syntax check pass, and the full layer replay succeeds (`build/checks/fx-routing-replace-layer-check.log`). The
  physical menu, LED feedback and actual Undo/Redo gesture remain unverified; additional module types and owners remain
  unfinished.
- Active `/root`: replace the truncated one-line selected-cable readout with the reviewed compact OLED connection view:
  source and destination module/port side by side, readable gain or mute, and a bounded dB scale with unity and current
  markers. Keep it within the visible 128 × 48 OLED, preserve 7SEG behavior and gain controls, and test scale boundaries
  and fractional saved gains. No audio processing or routing data changes belong to this display work.
- The selected-cable OLED now shows compact source/destination module and channel labels, gain or mute, and a dB ruler
  with separate unity and current markers. An incomplete draft retains an indication on this screen. Host tests cover
  ruler endpoints, clamping, monotonicity and negative fractional gain text; the editor passes host syntax checking and
  Layerctl replay succeeds (`build/checks/fx-routing-connection-display-layer-check.log`). The display has not been
  rendered on a Deluge or checked against long translations, and the routing feature remains incomplete.
- Active `/root`: add the prototype's selectable module colors as routing-layout state, including Input and Output.
  Keep default colors when no explicit choice is stored; show dim modules and brighter selected or connected pads, and
  preview a new color without changing sound. Save colors in Songs and presets, preserve them during moves and compatible
  replacement, and include them in routing undo/redo. Validate codec bounds, round trips, canonical-default detection,
  selection brightness and audio-plan equivalence. WIP routing data has no backward-compatibility requirement.
- A color-only change makes the saved layout noncanonical but leaves the compiled audio route at the default. A draft
  scratch-allocation optimization was reverted: the current new-track overdub reservation depends on a retirement
  object created along that path. Without a coordinated lifecycle change, layout-only routing could prevent overdubs.
  Keep the existing allocation until the reservation and retirement paths are updated and tested together.
- Active `/root`: validate colors through the persisted patch, rollback and graph equality. Preserve existing AudioOutput
  allocation and overdub behavior until their shared lifecycle has its own tested redesign. Do not claim LED rendering
  or hardware behavior from host tests.
- Module colors are now part of the routing patch and its version-2 WIP codec. The editor previews Auto or eight colors;
  EQ/Delay use the module action menu, while Input/Output open Color directly. State tests cover invalid values, rollback,
  move, replacement and unchanged compiled instructions; XML/JSON round trips and malformed-color rejection pass.
  Editor host syntax, 19 routing/editor tests and complete layer replay pass
  (`build/checks/fx-routing-colors-final-layer-check.log`). Selection brightness, Undo/Redo gestures, display output,
  overdub allocation behavior and the ARM firmware remain unverified on the hardware.
- Capacity investigation: on Apple Silicon, the current 4-module/12-cable graph uses 1,604 bytes for `RoutingState`,
  312 for gain ramps and 2,960 for editor state. A host-only 16-module/32-cable/64-instruction trial increased those to
  4,236, 832 and 7,888 bytes respectively, excluding scratch and allocator overhead. This is a relative host estimate,
  not target RAM measurement. `prepareValidated` is also reached inside an interrupt-disabled commit and from the
  real-time overdub handoff, so a future lazy allocation must be prepared before those paths, including for disabled
  routing; do not allocate or free a graph there. No capacity or ownership change has been made yet.
- Active `/root`: prepare the graph for the complete default pipeline, which cannot fit the current four-module and
  twelve-cable bounds. First measure the existing per-Output, editor and graph storage and trace the ownership of the
  two render plans, gain ramps and scratch. Choose bounded capacity and control-side allocation that do not multiply a
  full graph across every unused Audio Output or Kit row. Extend codec numbering and overflow checks along with the
  graph, then add the real stages; a larger fixed array by itself is not the finished architecture.
- Page-aware endpoint lookup, placement and gesture identity have standalone host coverage: 11 tests and 119 checks
  pass. Production XML and JSON codec round trips also pass with the same layout coordinates on different pages; a
  same-page overlap is rejected. Page navigation and cross-page cable selection have been added to the hardware editor,
  and the editor passes the ARM compiler's syntax check. A complete firmware build and device validation remain open.
- Active `/root`: integrate the prototype's two-tap editing gesture with native horizontal EQ and Audio-track Delay
  menus. First tap must select the pad and expose its connections without entering an editor; a second tap opens the
  module's horizontal menu, focused on the touched parameter where applicable. Preserve simultaneous-pad connections,
  cross-page selection, Back navigation and card-routine safety. This work does not make the other modules or control
  cables operational and must not be reported as completing routing.
- The current Delay layout assigns pads to Sync, Ping Pong and Analog even though those settings are not automatable.
  Compact the existing Delay footprint to its input, two automatable parameters, MIX and WET outputs. Keep the other
  settings in the native horizontal menu. Validate placement, saved layouts and connection identity after the change.
- Local draft: first tap selects an endpoint or parameter, second released tap opens the native EQ or global Delay
  horizontal menu, and held parameter pads participate in module movement. The Delay footprint now excludes the three
  non-automatable settings. The focused host state suite passes 13 tests and 138 checks; the production XML/JSON codec
  harness passes; the routing editor compiles to an ARM object; and the complete Layerctl stack replays successfully
  (`build/checks/fx-routing-two-tap-layer-check.log`). Native UI navigation and real-device behavior have not been
  exercised, and the missing processors, per-channel/control graph and other track owners remain open.

### Current ownership and earlier assignments

- `/root` owns the current integration and validation. The earlier workers listed below have completed their assigned
  investigations; their isolated drafts are evidence and are not merged or approved for release.

- The ZOIA-inspired prototype is available for review. Firmware UI integration has started, but the current editor
  exposes only EQ and Delay; it does not offer the full set of Deluge effects.
- Prototype direction: represent Input and Output as modules in the categorized browser, not special fixed screen
  elements. Allow at most one instance of each per routing graph, and make duplicate availability clear in the browser.
  Add and Replace share the category and module browser. Parameter editing uses Deluge horizontal menus and shows the
  module name. Base the grid interaction on ZOIA's endpoint and parameter pads while respecting actual Deluge controls.
- The official ZOIA manual is available at `build/references/zoia/ZOIA_User_Manual_rev02_web.pdf`. Its category,
  placement, parameter and connection screens were inspected. The category illustrations are concepts, not an
  interactive prototype or a claim that the pictured modules are implemented.
- The local preview at `prototypes/effect-router` distinguishes per-channel audio cables (dB) from
  control-to-parameter cables (signed percent), rejects basic type mismatches, and shows endpoints. Control modules
  are design examples, not implemented routing. Its visual and hardware fidelity checks remain open; see its
  `design-qa.md`.
- Prototype separate L/R audio ports on stereo modules without Split or Join modules, each connection with its own
  level. The current executor mixes `StereoSample` pairs, so independent channel routing requires graph, executor,
  storage, and audio-test work. Separate per-channel effects also need processor state and measured resource budgets.
- The prototype supports module color selection and gives each automatable parameter a separate pad. Non-automatable
  settings stay in the horizontal menu without pads. A Delete control removes a selected connection or module. These
  interactions and planned module metadata are design work, not claims of firmware support.
- The prototype provides Undo for committed routing edits, including restoring deleted modules and connections. Its
  history is local to the browser session and does not establish firmware undo behavior.
- The isolated owner prototype in `build/fx-routing-owner-work` includes Sound and Kit render hooks, cleanup, identity
  checks and a draft activation collector. The combined scratch projection `build/fx-routing-combined-check` passed
  nine ARM syntax checks and a host test with real Delay. It predates a Kit null-guard fix in the owner prototype.
- Do not merge or ship the draft: the collector performs unbounded work while interrupts are disabled, editor target
  lifetime and integration are incomplete, and a full firmware build and device checks have not passed.
- The earlier `/root/track_persistence` draft remains isolated. Its host codec tests do not exercise the actual Sound
  or Kit load/save paths. The earlier `/root/track_paths` investigation preceded the present UI integration.
