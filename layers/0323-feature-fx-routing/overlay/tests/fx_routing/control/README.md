# Control routing checks

`run_shared_graph.sh OUTPUT_DIRECTORY` compiles the Audio and Kit processor with a synthetic track and a real bus
owner. It uses the production module checks and unity-gain audio wiring, without forcing the general effects path.
Run it from a projection with the same host dependencies as `reference/shared_stage/run.sh`.

- Compare zero and signed LFO depths, rate and shape at EQ Bass. Check that the stored Bass value stays at zero.
- Load a graph with no live LFO identity twice through the editor state. Each recall needs a fresh identity.
- Fail the runtime allocation, cancel a prepared edit, then commit and retire an owner. Check allocation balance.

This does not exercise hardware gestures, the full browser, a Song round trip or a real-time deadline.

`run.sh` checks bounded signed control-value arithmetic and the shared module-dependency sorter. It includes a cycle
that exists only when an audio dependency and a control dependency are considered together, and compares the sorter
against the former audio-only ordering for every four-node edge graph and each output node.

`run_real_eq.sh` compiles the actual EQ with a host-only hook at its two Bass reads. Native LFO samples with positive
and negative depths change the real EQ output without writing the base value. The hook and source-count check make the
test exploratory: they do not prove that firmware control cables, actual automation playback or owner state work.

Run either script from a projected firmware root and pass an output directory. The scripts also accept
`FX_ROUTING_SOURCE_DIR`, `FX_CONTROL_TEST_DIR`, `FX_REFERENCE_TEST_DIR` and `FX_AUDIO_SOURCE_DIR` to select the current
feature overlay and scratch Audio source when the projection is older. No device timing or hardware test is included.
