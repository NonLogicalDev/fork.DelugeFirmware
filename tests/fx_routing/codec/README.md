# Routing codec checks

`fx_routing_codec_spec` exercises the production JSON parser against valid and malformed routing blocks.
`roundtrip.cpp` uses the production XML and JSON serializers and readers with host-memory file I/O. It checks a
custom route and rejects an unsupported XML version without changing the caller's existing patch.

The browser check compiles the preset Save and Load handlers with a simulated card and UI. It runs the production XML
serializer, deserializer, envelope check and routing codec. It verifies snapshot isolation, overwrite cancellation and
confirmation, file position restoration, refusal of malformed or newer files, read and close failures, a busy target
and retry. The test uses a single EQ value and a callback in place of the editor. It does not test folder navigation,
on-device timing or physical SD writes.

Run the round-trip harness from a projected firmware root after the host dependencies and the firmware version header
have been generated:

```sh
sh tests/fx_routing/codec/run_roundtrip.sh VERSION_INCLUDE ETL_INCLUDE ARGON_INCLUDE OUTPUT_DIRECTORY
```

Use the generated firmware version header directory, and the `include` directories from the ETL and Argon build
dependencies. Set `CXX` to the host C++23 compiler if necessary. The host linker option in the script is for macOS.
This test does not exercise a complete Song save/load, the SD card, or audio rendering.

### Kit bus persistence

Run the same command with `FX_KIT_REFERENCE=1` and a separate output directory. The runner compiles the projected
Kit reader, Song membership methods and save method up to the start of the Drum array. It uses the actual routing
owner and codec. Host stand-ins supply the Song, Drum, parameter and memory services.

- Check XML and JSON with the same EQ → Delay cable at −6 dB on the Kit bus and −12 dB on a Sound row.
  Both right channels must stay at 0 dB. The row is an input fixture, not part of the Kit header save test.
- Save and reload the bus in FX Graph and Fixed Chain. Save again with the feature disabled and reload it enabled.
- Reject unknown modes, duplicate or malformed routes, invalid membership and a flag change during preparation.
  A missing save buffer must report insufficient RAM without changing the live patch.

The round-trip test checks canonical detection and XML and JSON round trips for a valid 28-cable graph. This does not
prove that a larger graph fits the device's memory budget.
