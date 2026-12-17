# Supersaw

Choose **Oscillator 1 or 2 → Type** in subtractive or ring modulation mode. The two options follow Analog Saw.

| Type | OLED / 7SEG | Pulse Width pad | Wave Index pad |
| --- | --- | --- | --- |
| Supersaw | S / SSAW | Saws | Spread |
| JP Supersaw | J / JPSA | Mix | Detune |

## Supersaw

For a first patch, use a blank subtractive synth with oscillator 2 turned down. Leave Unison at 1.

- **Saws** (Pulse Width pad): turn Select to choose 1–7 saws. Start at 7. Turn down to 1 to hear the centre saw alone.
- **Spread** (Wave Index pad): start at 25. Raise it for stronger beating and more detuned sound. At 0 all saws
  run at the same pitch. Spread has no audible effect with one saw.
- **Retrigger Phase**: set a phase for a repeatable attack. Turn retrigger off for a freer sound.
- For a moving pad, patch a slow LFO to Spread. For a lead, try 3 saws and Spread around 18.

## JP Supersaw

Start at **Mix 25.00** and **Detune 15**. The stack always runs seven saws.

- **Mix** changes the six side saws together. At 0 only the centre is audible. At 50 each side saw matches the centre.
  Hold Select and turn for fine adjustments.
- **Detune** changes pitch separation without changing Mix. At 0 all seven run at the same pitch.
  Try 8 for a slow shimmer or 30 for a broad lead. With Mix at 0, Detune has no audible effect.
- **Retrigger Phase** resets all seven ramps together. Turn it off for a less uniform attack.

## Shared controls

The controls reuse the existing automation, modulation and MIDI assignments. For the first variant, the Pulse Width lane runs
backwards: zero selects seven saws and maximum selects one. Turning Select on Saws shows the actual count.
Changing oscillator type keeps the two lane values. Oscillator 2 cannot hard-sync a Supersaw to oscillator 1.

Each unison part runs its own stack. Reduce Unison or the saw count if voices drop out. Save a separate preset for
firmware without Supersaw support.

## Source

The first variant is Mark Adams's [Deluge Supersaw](https://github.com/SynthstromAudible/DelugeFirmware/pull/5198), based on
Adam Szabo's measurements of the Roland JP-8000. It is not the Access Virus HyperSaw. The centre stays in tune.
Side saws enter from the outer pair inward. Spread changes the side levels and the square of Spread sets detuning.
The engine normalizes gain and reduces aliasing at saw resets when pitch and CPU load permit.

This fork shows the saw count directly, labels Spread, disables ineffective oscillator sync and retains the DR1 controls.

JP Supersaw uses the [39C3 presentation](https://media.ccc.de/v/39c3-from-silicon-to-darude-sand-storm-breaking-famous-synthesizer-dsps)
as a reference. It runs seven 24-bit ramps at 88.2 kHz before high-pass filtering and downsampling to 44.1 kHz.
The filter, gain compensation and knob curves are approximations, not a bit-exact recreation of the Roland hardware.
