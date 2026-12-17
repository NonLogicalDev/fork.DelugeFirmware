# Real reverb host probe

This fixture exercises the firmware's real Freeverb, Mutable and Digital reverb processors. It does not use DSP mocks
or injected hooks. It verifies that each model produces an impulse response and a later tail, that another instance
remains silent, and that the wet output adds to an existing stereo buffer. It also checks the models' observed input
mutation and that `clear()` reconstructs the model with its output gains reset.

The probe explicitly sets the low-pass filter and output pan gains. In particular, `clear()` and `setModel()` require
the caller to set the gains again; the existing global AudioEngine sets them each block.

Run from a configured firmware projection:

```sh
FX_REVERB_TEST_DIR=<layer-overlay-tests>/fx_routing/reference/reverb \
  sh <layer-overlay-tests>/fx_routing/reference/reverb/run.sh <output-directory>
```

This is a host test of the existing mono-input, additive-stereo-output DSP API. It does not implement or verify a
routable reverb module, stereo-input policy, dry/wet mix, target execution time, per-track ownership, persistence,
automation, hardware behavior or real audio playback.

The processors hold pointers or spans into their own objects: `Reverb::base_` points into its variant, Freeverb filter
objects point into its embedded buffers, and Mutable's engine points into its embedded buffer. A future routing owner
must construct each instance in stable storage; blindly copying or moving one does not establish independent state.
