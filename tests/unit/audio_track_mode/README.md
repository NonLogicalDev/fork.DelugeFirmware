# Audio track mode menu host test

From the projected firmware root, run:

```sh
c++ -std=c++20 -Wall -Wextra -Werror -I tests/unit/audio_track_mode/include -I src/deluge \
  tests/unit/audio_track_mode/audio_track_mode_test.cpp -o /tmp/deluge-audio-track-mode-test
/tmp/deluge-audio-track-mode-test
```

The test compiles the production menu against a small fake Audio output. It checks all mode changes, the offset passed
to the existing mode control, no-op changes, and the full and short option names. It does not test real monitoring,
display rendering, Song serialization, or the firmware's Audio output implementation.
