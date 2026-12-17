# Level and pan stage reference

This host test uses the real `GlobalEffectableForClip::renderOutput` effects stage with a synthetic source and recorder.
For both Audio and Kit modes, it compares the fixed path at baseline, with changed native Pan, and with changed native
Volume. It checks that both controls change the output, that Pan does not change the direct Song reverb send, that Volume
does change it, and that neither changes the recorder capture. The unchanged recorder capture verifies that the native
track fader follows the recorder tap in this stage.

The Kit source is synthetic. This does not exercise actual Drum output or its direct Song reverb send, automation
interpolation, sidechain changes, Sound's voice-level pan modulation, target timing, or real recorder storage.

Run from a matching firmware projection:

```sh
FX_REFERENCE_DIR=<overlay-reference> FX_ROUTING_SOURCE_DIR=<overlay-src-deluge> \
FX_AUDIO_SOURCE_DIR=<matching-projected-src-deluge> \
  sh <overlay-reference>/level_pan/run.sh <output-directory>
```
