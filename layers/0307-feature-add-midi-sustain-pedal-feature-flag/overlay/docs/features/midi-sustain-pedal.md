# MIDI sustain pedal

Enable **NL MIDI Sustain Pedal** in Community Features to use an incoming CC64 pedal with an internal Synth, including a
DX7 sound. The setting defaults to Off.

- Pedal values **64–127** hold notes after their keys are released.
- Pedal values **0–63** release the notes held by the pedal. Keys still held continue to sound.

MIDI Learn retains priority, and a learned CC64 control can continue to receive its value. Disabling the feature or
stopping or changing the receiving Synth clears held pedal notes.

This controls live external MIDI input to internal Synths. It does not record pedal events, add half-pedal behavior, or
change external MIDI-output tracks. Clip recording keeps the physical key-release timing.
