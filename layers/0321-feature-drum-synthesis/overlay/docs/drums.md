# DR1 drum synthesis

DR1 is a sample-free drum oscillator. Its models are Kick, Snare, Clap, Closed Hat, Open Hat, Maraca, Rim, Claves,
Crash, Cowbell, Tom, and Conga. Shape them with oscillator controls, envelopes, filters, and effects, then sequence
them like other Kit sounds.

## Make a drum sound

1. Select a sound row in a Kit and open its sound editor.
2. Open Oscillator 1 Type: hold **Shift** and press the pad in the third grid column from the left and the third row
   from the bottom.
3. Select **DR1** as the oscillator type. Press **Select** on DR1 to open its horizontal menu.
4. Select **Model**, then choose a drum model.
5. Audition the row and adjust its controls in the DR1 menu. Save the Kit or Song to keep your changes.

DR1 is available on Oscillator 1 in subtractive mode. The models generate their own sound; they do not require a sample.
If DR1 is not in the Type list, check the sound's synthesis mode and oscillator number.

## Shape the sound

The horizontal menu contains Model, Level, Transpose, Decay, and two controls whose names depend on the model. Clap
calls Transpose **Tone**. The last two controls appear as follows:

- **Kick**
  - **Punch:** Changes the pitch sweep and attack.
  - **Drive:** Adds body and distortion.
- **Snare**
  - **Snap:** Changes the attack and drum body.
  - **Noise:** Changes the balance of drum body and snare noise.
- **Clap**
  - **Burst:** Changes the strength of the initial strikes.
  - **Bright:** Changes the noise tone.
- **Closed Hat and Open Hat**
  - **Attack:** Changes the initial transient.
  - **Metal:** Changes the balance of noise and metallic tone.
- **Maraca:** Attack changes the transient; Color changes the filtered noise.
- **Rim and Claves:** Punch changes the initial pitch and noise; Color changes the overtone.
- **Crash:** Attack changes the transient; Metal changes the balance of noise and metallic tone.
- **Cowbell:** Attack changes the transient; Metal changes the balance of its two pitched components.
- **Tom and Conga:** Punch changes the pitch transient; Color changes the overtone.

The models respond differently to the same controls. For example, a Closed Hat decays faster than an Open Hat at the
same Decay setting. Clap's Tone changes its filtered noise rather than tuning a pitched drum body.

### Decay and fine adjustment

Decay controls the length of the generated hit. Its range is **0.00–50.00**. Turn Select to change it by one unit, or
hold Select while turning it to adjust by 0.01. Lower values make the hit shorter; higher values make it longer. For a
tight snare, try reducing Decay below 25.00.

The sound's amplitude envelope also affects how long the result is audible. If changing Decay does not produce the
expected result, check the sound's envelope and effects as well. Delay and reverb can continue after the generated hit
ends.

## Grid shortcuts

Hold **Shift** and use the Oscillator 1 shortcut pads in the third grid column from the left. Rows are counted from the
bottom. The grid and the DR1 menu edit the same underlying controls.

| Row | Oscillator shortcut | DR1 function |
| --- | --- | --- |
| 1 | Level | Oscillator level |
| 2 | Transpose | Pitch, or Tone for Clap |
| 3 | Type | Select DR1 and open its menu |
| 4 | Pulse Width | Decay |
| 6 | Feedback | Drive, Noise, Bright, or Metal |
| 7 | Wave Index | Punch, Snap, Burst, or Attack |

DR1 reuses existing oscillator parameters for its controls. Automation and modulation can therefore use the existing
parameter routes, and automation lanes may show the original oscillator parameter names. Ordinary oscillators retain
their usual Pulse Width behavior; see [Fine Pulse Width adjustment](features/pulse-width-precision.md).

## How the models work

Each active oscillator has its own drum state. A note trigger resets its phase, body decay, transient, and filter
state. The oscillator then generates a one-shot at the Deluge's 44.1 kHz sample rate. Deluge's voice still handles
velocity, gain, filtering, note-off, and choking; DR1's internal decay is not a replacement for the sound's amplitude
envelope.

- **Kick:** A pitched oscillator forms the body. A fast transient bends its pitch at the start and adds a short noise
  component. Punch controls the sweep and noise; Drive adds nonlinear shaping.
- **Snare:** Two pitched components create the drum skin. High-pass filtered noise supplies the snare wires. Snap
  changes the pitch transient and body; Noise shifts the mix toward the wires.
- **Clap:** Filtered noise is shaped by three transient bursts, spaced about 11 ms apart, and a decaying body. Tone
  changes the noise filter, Burst changes the strikes, and Bright changes the noise mix.
- **Closed and Open Hat:** Two inharmonic oscillators are multiplied to produce metallic sidebands, then mixed with
  noise and filtered. Metal controls the noise-to-metal balance; Attack changes the initial transient. The two models
  share this structure but use different decay rates.
- **Maraca:** Filtered noise forms a short shaker hit. Color changes its noise spectrum.
- **Rim and Claves:** Two pitched components and a short noise transient form the struck sound, with different tunings.
- **Crash:** Filtered noise and multiplied inharmonic oscillators form a longer metallic hit.
- **Cowbell:** Two pitched components combine into a metallic tone.
- **Tom and Conga:** A pitched body and overtone follow a short pitch bend, with different overtones and decay rates.

The `000-ENGINE` Kit follows the 16 row names and ordering of `000 TR-808`. Tom and Conga rows use tuned variants of
their respective models. The additional Kick, Snare, and Hat variations follow the 808 rows. The Kit is available at
[`examples/kits/000-ENGINE.XML`](../examples/kits/000-ENGINE.XML); copy it to the SD card's `KITS` folder. It requires
firmware that supports all 12 DR1 models.

The pitched components use a polynomial-shaped oscillator, and each voice generates its own pseudorandom noise. Decay
controls an exponential body envelope with a curve that gives shorter sounds more adjustment range. The output is
softly limited at high levels, and a 16-sample crossfade reduces clicks when a voice is retriggered. These are synthesis
models, not emulations of particular drum machines.

### Source and lineage

DR1 is an original implementation in [`src/deluge/dsp/drum_engine.h`](../src/deluge/dsp/drum_engine.h), not a direct
port. The initial review compared three existing engines:

- [Mutable Instruments Plaits Synthetic Bass Drum][plaits] informed the kick's general structure: a triggered oscillator
  with separate transient and body decay. DR1 uses its own polynomial oscillator and per-voice noise generator, and maps
  its controls to Deluge parameters. It does not include Plaits source, lookup tables, filters, or support libraries.
- [SV Modular DrumKit's synthetic bass drum][sv-drum] was a design comparison. Unlike its two-oscillator and two-ADSR
  design, DR1's kick uses one pitched oscillator, an internal transient and body decay, and the Deluge voice's existing
  envelope.
- [Befaco Kickall for VCV Rack][kickall] was also a comparison. DR1 does not use its Rack dependencies or 8×
  oversampling; it renders its oscillator once per output sample.

These comparisons do not mean DR1 reproduces the sound or control range of those engines. No external engine code or
samples were imported. DR1 is part of this firmware and is licensed under GPL-3.0-or-later.

## Compatibility

DR1 is experimental. Check your sounds, save and reload your Kit or Song, and test the setup on your device before
relying on it in a performance. Projects that use DR1 require firmware that supports the oscillator.

[plaits]: https://github.com/pichenettes/eurorack/blob/f4cfa7697095a28d292bff758beb51deb49b5a86/plaits/dsp/drums/synthetic_bass_drum.h
[sv-drum]: https://github.com/SVModular/DrumKit/blob/58755a32837522a64b6b886b764dbefc9a2b8fd3/src/controller/SBD.cpp
[kickall]: https://github.com/VCVRack/Befaco/blob/5774d41468be885902ea3bdd399f0872996b98a2/src/Kickall.cpp
