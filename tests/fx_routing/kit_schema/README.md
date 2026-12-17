# Kit row compatibility aggregation

This test extracts the current `Kit::requiredSaveSchema()` method and compiles it against bounded Drum stand-ins and
the real compatibility helpers. It checks that the highest Sound-row choke or routing requirement survives changes
in row order and that MIDI and Gate rows do not contribute Sound requirements. A negative control removes the Sound
routing inclusion and must fail at the routed-row check.

Run from the projected firmware root with `FX_KIT_SOURCE`, `FX_KIT_SOURCE_DIR`, and `FX_KIT_SCHEMA_TEST_DIR` set to
the current source and feature-layer test directories, then invoke `run.sh` with an output directory.

The `SoundDrum` requirement is a host stand-in. This test does not exercise real Sound owners, Kit-bus routing,
serialization, Song preflight, hardware, or concurrent changes.
