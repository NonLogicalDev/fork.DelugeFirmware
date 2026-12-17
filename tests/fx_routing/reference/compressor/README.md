# Compressor host probe

This test links the production `RMSFeedbackCompressor`, initialization and lookup tables. It uses the reference host
fixed-point support and adapts one unrelated pointer cast in a generated host copy of `functions.cpp`.

- Different thresholds change both the reported gain-reduction state and rendered audio for the tested signal.
- Sequentially interleaved compressor instances retain their own state, and reset restores the first-block output.
- Rendering the same signal as two half-blocks produces different samples from a single whole-block call. Graph
  transitions must not assume that segmenting the fixed-chain compressor preserves its output.
- One-frame and `SSI_TX_BUFFER_NUM_SAMPLES`-frame nonempty blocks preserve canaries with a 50% wet blend. In the tested
  projection, `src/definitions.h` sets that maximum to 128 frames; the test uses the compiled definition directly.
- The processor uses a shared dry buffer for wet/dry blending. This test does not exercise nested or concurrent calls.
- The processor assumes a nonempty block and a block no larger than its shared dry buffer; empty and oversized spans are
  deliberately not passed to it.

This is not graph, recorder, automation, real-time timing, memory-allocation or hardware coverage. Run from a firmware
projection using the same host support as the shared-stage fixture:

```sh
FX_REFERENCE_DIR=<overlay-reference> sh <overlay-reference>/compressor/run.sh <output-directory>
```
