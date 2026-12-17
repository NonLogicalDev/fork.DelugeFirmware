# Delay reference probe

This Apple Silicon macOS probe runs the firmware's real `Delay`, `DelayBuffer`, and lookup tables. Its test support replaces only
the hardware allocator, shared scratch storage, and allocator stack check. It does not replace the audio processor.
It primes the Delay, plays an asymmetric stereo burst or loop, and records its actual output through silence and the tail.

From a firmware source root with the ETL build dependency fetched, run:

```sh
sh tests/fx_routing/reference/run_delay_reference.sh build/fx-delay-reference
```

The output is concatenated native little-endian signed 32-bit stereo samples for normal, ping-pong, analog, synced,
triplet, dotted, loop, and automated loop cases, in that order. The automated case varies Delay rate and feedback at
block boundaries; it stops at the fixed capture limit while output remains nonzero. Each case prints its frame count.
Each is rendered twice in the same process;
the probe reports the first differing frame and channel against the checked-in reference, and fails on non-determinism,
a silent tail, or a truncated or extended fixture. The fixture was captured from the unchanged
`500f31f35c8a317c73e47089bc84fb37782c52fe` reference projection using Apple clang 17.0.0. Its SHA-256 is
`03ceae4bf11d484336e85c31116a918c33aa82472c9423f0c527b01f096c0101`.

The graph probe also runs real Delay through three compiled graphs, including fan-out and separate MIX and WET
connections. Its Apple Silicon output hash is `5bf2a41924d3ce64fc563f53e2e2b7823066b1ac72d3eaf552d2f820f04a7e14`,
captured with the original compiler from `ef621f63` before buffer reuse and compared byte-for-byte with the revised
compiler. It checks that each graph has a nonzero tail. Its EQ callback is a simple deterministic stand-in, not the
firmware EQ; it does not establish equivalence for other graphs, processors, or hardware.

The `real_fx` probe links the firmware's actual EQ, Delay and unpatched parameter manager into a forced canonical
graph. It compares an 8,192-frame stereo render with a non-neutral EQ and nonzero Delay tail against a render from the
pre-routing `500f31f35c8a317c73e47089bc84fb37782c52fe` projection. The reference SHA-256 is
`86368e85b5fd5b6fba32615c5055b787c5e25a44e7f07d4ba87c2e11374cc90c`. Missing host services are explicit aborting
stubs; unused UI globals are protected against reads and writes. The runner tests both guards before rendering, and
links without dynamic symbol lookup. It replaces the target allocator and creates a host-only copy of `functions.cpp`
to correct an unrelated pointer-width cast. This comparison covers one EQ setting, one Delay setting, and one canonical
graph; it does not cover the Audio Clip, monitoring, reverb or recorder taps, automation, or hardware arithmetic.

The Delay-only probe is not a reference for the complete Audio track. It does not render EQ, Clip or monitoring input, recorder and
reverb taps, modulation, or Song output. Host fixed-point behavior and the test allocator must not be assumed to be
identical to target hardware. Do not use it as evidence that the complete routing path is sample-equivalent.

The separate `shared_stage` probe runs the real shared Clip renderer, filters, effects, output mixing and reverb send
with a synthetic stereo source and a stopped-clock host service. It requires nonzero output, reverb and recorder input,
then compares those buffers against the pre-routing projection. Its reference hash is
`a5a2b50f65a8cc6858069780d1efee8acad80ba022c1c3902e2139f933403e1b`. A host recorder stand-in captures the tap and checks
the requested gain shift for normal recording and self-overdub; it does not apply the gain or test recorder storage. The
test does not run the real Audio Clip source or input monitoring, and covers one signal and parameter setting rather than
every filter or effect configuration.

The `monitor` probe exercises the real `AudioOutput` monitoring routine before effects with warmed-up stereo host input.
It compares the original firmware's output for stereo, left, right, balanced and combined inputs in Looper, Player and
empty Sampler modes. It asserts the expected sample values and silent modes; its reference SHA-256 is
`30241cdded2a62dad9c552cc507e66abfc732e4fc66e3ceaa85c7209b99c24cb`. On the 64-bit host, the input pointer declaration
is widened in a generated header and unrelated Song pointer casts are adapted in a generated source copy. Empty container,
clock and allocator services are host stand-ins. Unsupported functions and unrelated objects fail closed; the runner
checks both guards. A second probe feeds real Looper monitoring through the shared effects renderer and compares output,
reverb and the recorder tap with the original; its reference SHA-256 is
`7654b4eba86cb37a1fe25ed4c64377822c596b6b98fe3e227a82791cf7d47fda`. It checks both normal and self-overdub gain
requests with a recorder stand-in. The public-entry probe also uses a real Audio Clip object and parameter manager, and
compares routing enabled and disabled, each with normal recording and self-overdub, against the same original reference.
The Clip is inactive; this does not test sample playback. The probes do not cover active-Clip Sampler, the input warm-up
fade, recorder storage, real ADC hardware or target pointer behavior.

The `clip_playback` probe renders 8,192 stereo frames from a real active Audio Clip through the public AudioOutput entry,
real VoiceSample and sample reader, EQ and Delay, reverb send, and recorder tap. Routing off and the forced canonical
graph match the pre-routing projection for normal and self-overdub recorder requests. The output, reverb and captured tap
hash is `ca0019e3d468196af571185e57088e88dab936eeff343f6ffef9bb94bf1e3411`. The fixture manually prepares a real
in-memory Cluster and voice, uses a stopped playback-mode service and recorder stand-in, and traps unused services.
Host-only generated source explicitly preserves the reader's 32-bit pointer arithmetic; the sample buffer must not
cross a 32-bit address boundary. The test does not cover sample loading, playback startup, looping, interpolation,
time-stretching, recorder storage, target address behavior or hardware.

The same probe repeats its prepared source long enough to capture and play real Stutter. It compares the fixed and
routed Stutter paths, verifies that an unconnected Stutter module bypasses the effect, and changes routing during
capture both with unity wiring and with an attenuated cable. After the transition, the rendered signal matches the
corresponding route that was present from the start. The fixture uses a host clock and manually repeats the source;
it does not establish hardware timing or every possible live rewire.

The active-Clip probe also exercises Chorus, Flanger, Phaser, Stereo Chorus, Warble and Dimension with real processor
code. It checks fixed-path and unity-serial equivalence, dry bypass, and that the parallel result is the sum of the dry
and processed branches within fixed-point rounding. Chorus also has a live-transition comparison. Grain has a separate
real-processor test for segment reverb indices, including nonzero reverb samples after grains start. Set
`FX_REFERENCE_GRAIN=1` when running the active-Clip reference to link the real Grain processor. It checks fixed, Default,
serial and dry routes, verifies that muted output and disconnected Grain reverb do not leak, and checks a Grain-to-Bus
connection with the cable muted and unmuted. It uses a host recorder and does not establish real recorder storage or
device performance.
The active-Clip reference also exercises an internal Reverb Send and Bus. A unity route must match the implicit send;
muting its cable must silence that send without changing dry output or the recorder tap. A live transition must settle
to the same result. The fixture also constructs and publishes the route with editor-state pad gestures and compares the
result with a directly constructed patch. It does not exercise physical pad dispatch or OLED rendering.
The same runner pins fixed-path reference hashes with non-neutral saturation, low-pass filtering, combined bitcrushing
and sample-rate reduction, and all three together. For each, the canonical routing path must match the fixed path for
the output, reverb and host recorder tap; the chosen setting must also change the signal.
