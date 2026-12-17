# Kit render-entry host probe

The runner extracts the current complete `Kit::renderOutput` body, changes only its class qualifier and links it to
the production global effects stage. A synthetic row renders an impulse and contributes a fixed direct Song-reverb
value. Host stand-ins replace the Kit container, row rendering, arpeggiators and stem-export state.

The test prepares a real, detached routing owner with a custom stereo cable pair. It checks that:

- Reducing both gains attenuates both channels in Graph mode.
- Fixed Chain and a disabled feature flag each reproduce the no-owner signal.
- Drum stems with Kit FX retain the graph signal. Without Kit FX, they retain the row signal, pitch and direct send.
- Clip stems use the ordinary render path. Both arpeggiator hooks run for each render.

The test does not load a Song, register an owner, render real Drums, write stem files or measure hardware timing.
Run it from a firmware projection with the same host dependencies as `reference/shared_stage/run.sh`:

```sh
FX_REFERENCE_DIR=<overlay-reference> FX_ROUTING_SOURCE_DIR=<overlay-src-deluge> \
FX_AUDIO_SOURCE_DIR=<matching-projected-src-deluge> FX_KIT_SOURCE=<matching-kit-cpp> \
  sh <overlay-reference>/kit_entry/run.sh <output-directory>
```
