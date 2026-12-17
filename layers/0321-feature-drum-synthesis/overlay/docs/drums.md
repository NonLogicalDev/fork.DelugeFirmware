# DR1 drum synthesis

DR1 is a sample-free drum oscillator. Its models are Kick, Snare, Clap, Closed Hat, Open Hat, Maraca, Rim, Claves,
Crash, Cowbell, Tom, Conga, Synth Kick, Synth Snare and Kickall. Shape them with oscillator controls, envelopes, filters and
effects, then sequence them like other Kit sounds.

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

The first horizontal page shows **MODE | OSC | TRAN | INIT**. Press Select on **Init** to reset the selected model.

Use **Transpose** to shift the played note. Clap calls it **Tone**. The five Rack-based models also have a tuning
control on the next page. You can automate it or assign it to a MIDI knob independently of the notes.

- **Kickall → Tune Hz:** Set the base frequency from 27.5 to 123.471 Hz. Each step raises the pitch by about 1.58%
  clockwise. That adds 0.43 Hz at the bottom and 0.71 Hz at 45 Hz. The display rounds to one decimal place.
  Set Transpose to 0 and turn Pitch bend to 0
  to hear the base pitch on a Kit row. Transpose +12 doubles the frequency without changing Tune.
- **Kick, Synth Kick, Snare and Synth Snare → Freq st:** Turn Select to shift the base pitch by one semitone per step,
  from −48 to +48. At 0, the Kit pitches are about 52 Hz for kicks and 183 Hz for snares. This uses the range of
  [Rack’s Frequency knob][panel] with a different center for each drum family.

The next controls shape the hit:

- **Kick:** Raise **Punch** to add pitch sweep (0–12.5), self-modulation (12.5–25), then overdrive (25–50).
  Use **Tone** to brighten the resonator and let more of the strike through.
- **Synth Kick:** Raise **Punch** to deepen the sweep up to 25, then lengthen it above 25. Raise **Tone** to hear
  more of the beater and upper harmonics.
- **Snare** and **Synth Snare**
  - **Snap:** Emphasize upper shell resonances on Snare. On Synth Snare, deepen the pitch sweep and change how the
    oscillators reset.
  - **Noise:** Move from shell alone to wires alone. Start at 25 so that you can hear both.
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

### Start from the model defaults

Choose a model, then press **Select** on **Init** in the DR1 menu. Browsing models keeps your settings. Init changes
the shared oscillator controls, so save the sound first if you want to keep them. It skips automated lanes and leaves
Transpose, Level, modulation assignments and the main sound envelope alone.
The display shows **Drum reset** after a full reset or **Kept automation** if any lane was skipped.

- **Kick, Synth Kick, Snare and Synth Snare:** Init sets Decay and both macros to 25, Accent to 40 and Freq to 0.
  With Transpose at 0, a Kit row plays a kick near 52 Hz or a snare near 183 Hz.
- **Kickall:** Init sets Tune to 45 Hz, Shape to 6, Time to 4, Pitch bend to 14.5 and Decay to 15.00.
- **Clap through Conga:** Init centers the three macros and Strike Time at 25 and sets Accent to 40.

### Shape percussion

On Clap, hats, Maraca, Rim, Claves, Crash, Cowbell, Tom and Conga, **Strike Time** sets how long the initial
burst, pitch bend or attack boost lasts. Raise Attack, Burst or Punch before changing Strike Time. At zero
attack strength there is no transient to stretch. Use **Accent** for the strength of the whole hit.

**Decay** controls the tail separately. Ten steps up double its length. Ten down halve it. These times show
when the body drops by 60 dB at Decay 25, before the Deluge envelope and effects:

| Model | Time | Try this |
| --- | ---: | --- |
| Clap | 320 ms | Raise Burst and shorten Strike Time to separate the three strikes. |
| Closed Hat | 105 ms | Lower Metal for a noise tick. Raise it for a ringing edge. |
| Open Hat | 640 ms | Lengthen Decay and shorten Strike Time for a sharp opening. |
| Maraca | 150 ms | Sweep Color from filtered noise to a bright hiss. |
| Rim | 110 ms | Raise Punch for a sharper pitch drop. |
| Claves | 180 ms | Lower Color for a hollow knock. |
| Crash | 1,450 ms | Lower Metal to soften the pitched ring. |
| Cowbell | 480 ms | Sweep Metal between the low and high tones. |
| Tom | 620 ms | Start with Punch at zero, then add bend to taste. |
| Conga | 370 ms | Raise Color to bring out the upper resonance. |

### Shape a Plaits hit

- **Accent** sets the strength of the next strike. Pad velocity still controls the Deluge voice.
- **Synth Kick:** Set Tone to 30 and Decay to 20. Turn Punch from 0 to 25 for more pitch drop. Continue toward
  50 for a longer sweep. The oscillator gets cleaner as you increase Decay.
- **Synth Snare:** Start with Noise at 15 and adjust Snap for the shell attack. Raise Noise to add wires.
  At maximum Noise the shell is silent, so Snap has no effect. The wires hold for 40–70 ms before they decay.

### Kickall

Choose **DR1 → Model → Kickall** (**KALL** on 7SEG). Press **Select** on **Init**. At Transpose 0, the pitch
sweeps down to 45 Hz from about 289 Hz. The pitch envelope decays in 86.9 ms and the volume envelope in about 247 ms.
Init sets Pitch bend to 14.50. Turn Select for whole units or hold Select and turn for 0.01 steps.
Press **Init** again to recall the exact settings after turning the knobs.

- **Pitch bend** controls how far the pitch rises above the tuned note. Set it to 0 for a steady tone.
  At 12 the peak offset is 138 Hz. At 25 it is 1,250 Hz. High settings produce a pronounced electronic chirp.
- **Time** controls how quickly the pitch falls back. Try 0 for a click, 1 for a short thump or 5 for a longer sweep.
  The range is 7.5 ms to one second. Time has no audible effect when Pitch bend is zero.
- **Shape** changes the sine into a progressively squarer wave. Turn it up for more harmonics.
- **Decay** controls loudness independently of the pitch sweep. It ranges from 75 ms to four seconds after the attack.

### Automate a detail or assign a MIDI knob

1. Select the Synth or Kit Sound row. For a Kit, turn Affect Entire off.
2. Open **Oscillator 1 → DR1** and highlight the detail in the horizontal menu.
3. Choose the operation:
   - **Draw automation:** Press **Clip** to show the lane on the pads. Press **Clip** again to return.
   - **Record a movement:** With the clip recording, turn Select or move an assigned MIDI knob.
   - **Learn MIDI CC:** Hold **Learn**, move the external knob, then release **Learn**.
   - **Remove a mapping:** Press **Shift + Learn**. This leaves the automation intact.
   - **Clear the lane:** Press **Shift + Select**. This leaves the MIDI assignment intact.

Save the Song to keep the automation. Init skips automated controls. There are no new grid shortcuts.
In Automation View, scroll past Noise to find the details for the selected model.

| Automation lane | DR1 menu |
| --- | --- |
| DR1 Accent | Accent on all models except Kickall |
| DR1 Strike | Strike Time on Clap through Conga |
| Kickall Time | Time on Kickall |
| Kickall Tune | Tune Hz on Kickall |
| DR1 Frequency | Freq st on both kick and snare pairs |

Set a nonzero Pitch Bend to hear Kickall Time. To hear Accent on a Plaits
model, play repeated notes: the engine reads the trigger strength at the start of each hit.

### Compare the two Plaits pairs

On the KICK or SNARE row of an existing 000-ENGINE Kit, leave Transpose at 0 and Decay at 25. Compare Punch
or Snap at 0, 25 and 50 with Tone or Noise at 25. For a shorter hit, try Decay around 10. To compare the
synthetic versions, scroll to **Synth Kick** (SKIK) or **Synth Snare** (SSNR) after Conga in the Model list.
Changing Model keeps the control settings. Save a copy if you want to keep both versions.

### Decay and fine adjustment

The horizontal menu shows a bar like Snap. Turn Select to see the exact value.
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
| 6 | Feedback | Tone, Noise, Bright, Metal or Shape |
| 7 | Wave Index | Punch, Snap, Burst, Attack or Pitch bend |

For these shortcuts, DR1 reuses existing oscillator parameters. Automation and modulation can therefore use the existing
parameter routes, and automation lanes may show the original oscillator parameter names. Ordinary oscillators retain
their usual Pulse Width behavior; see [Fine Pulse Width adjustment](features/pulse-width-precision.md).

Color uses the Oscillator 1 carrier-feedback parameter. When DR1 is selected in subtractive mode, eligible modulation
sources such as Velocity can target it. On a Kit Sound Drum, the normal restriction on Note as a modulation source
still applies.

## How the models work

Each active oscillator has its own drum state. A note trigger resets its phase, body decay, transient, and filter
state. The oscillator then generates a one-shot at the Deluge's 44.1 kHz sample rate. Deluge's voice still handles
velocity, gain, filtering, note-off, and choking; DR1's internal decay is not a replacement for the sound's amplitude
envelope.

- **Kick:** A short pulse excites a resonant filter. A separate six-millisecond pulse raises the initial frequency.
  Part of the resonator output feeds back into its tuning. Punch also drives a soft clipper.
- **Snare:** A pulse excites five resonances at 1, 2, 3.18, 4.16 and 5.62 times the fundamental. Filtered,
  half-wave rectified noise has its own decay. Snap changes the relative strength of the resonances.
- **Synth Kick:** A pitch envelope bends a distorted sine. A filtered click and noise form the beater.
  A nonlinear gain stage shapes the body.
- **Synth Snare:** Two distorted oscillators run at a frequency ratio of 1:1.47. The initial pitch envelope also
  changes how they reset. Filtered noise holds briefly before it decays independently of the shell.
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
firmware that supports all 15 DR1 models.

Each voice generates its own pseudorandom noise. The output is softly limited at high levels, and a 16-sample crossfade reduces clicks when a voice is retriggered. These are synthesis
models, not emulations of particular drum machines.

### Source and lineage

The four kick and snare models adapt Emilie Gillet's MIT-licensed [Plaits drum code][plaits] at revision
`f4cfa7697095a28d292bff758beb51deb49b5a86`. The source files are `analog_bass_drum.h`, `synthetic_bass_drum.h`,
`analog_snare_drum.h` and `synthetic_snare_drum.h`. See [the port](../src/deluge/dsp/plaits_drums.h) for the license.

- The port keeps the triggered paths. It omits the free-running sustain oscillators. Deluge handles velocity and
  the voice envelope. DR1 limits peaks and smooths retriggers. It stops the four Plaits voices after
  50 ms of near silence or a short fade at 16 seconds. There is no second DR1 decay envelope.
- The port uses the Deluge sample rate, per-voice noise, local filter approximations and a polynomial sine instead of
  the Plaits tables and stmlib. It calculates control-dependent coefficients once per render block.
- The [Plaits bass drum engine][bass] maps Harmonics to Punch and Timbre to Tone. On the [snare][snr],
  Harmonics controls Noise and Timbre controls Snap. Morph sets Decay on both. Use Deluge patch amounts
  for modulation depth. The [Plaits voice][voice] bypasses the low-pass gate on these drum engines.
- The ten percussion models use DR1 synthesis. [SV Modular DrumKit][sv-drum] was a design
  comparison only.

[Kickall](../src/deluge/dsp/kickall.h) adapts [VCV Rack's Befaco Kickall][kickall] and the envelope and sine
functions in [plugin.hpp][plugin] under [GPL-3.0-or-later][license]. It uses a 10 ms amplitude attack, a 1.65 ms
pitch attack, cubic decay curves and a variable sine waveshaper. The pitch sweep uses Rack’s cubic Bend and
linear Time curves.

- Deluge notes trigger the envelopes and set the fundamental. Velocity and the sound envelope supply the final gain.
- The oscillator runs at eight times the sample rate. Three moving averages replace the ChowDSP downsampler.
  High Shape and Pitch bend settings can sound different, especially at high notes.

## Compatibility

The four experimental kick and snare trim lanes no longer affect playback. Old trim automation does not carry over.
Existing Kick and Snare rows use the new analog models and sound different without a Kit update.
All model numbers stay the same. Existing percussion rows can sound different because the macros now use their
full range. Try Init on a copy of an old row or load the updated example Kit.

DR1 is experimental. Check your sounds, save and reload your Kit or Song, and test the setup on your device before
relying on it in a performance. Projects that use DR1 require firmware that supports the oscillator.

[plaits]: https://github.com/pichenettes/eurorack/tree/f4cfa7697095a28d292bff758beb51deb49b5a86/plaits/dsp/drums
[sv-drum]: https://github.com/SVModular/DrumKit/blob/58755a32837522a64b6b886b764dbefc9a2b8fd3/src/controller/SBD.cpp
[panel]: https://github.com/VCVRack/AudibleInstruments/blob/v2/src/Plaits.cpp
[voice]: https://github.com/VCVRack/pichenettes-eurorack/blob/9739c0227708fab7a28b4efef7b27a9a1bc098d1/plaits/dsp/voice.cc
[kickall]: https://github.com/VCVRack/Befaco/blob/5774d41468be885902ea3bdd399f0872996b98a2/src/Kickall.cpp
[plugin]: https://github.com/VCVRack/Befaco/blob/5774d41468be885902ea3bdd399f0872996b98a2/src/plugin.hpp
[license]: https://github.com/VCVRack/Befaco/blob/5774d41468be885902ea3bdd399f0872996b98a2/LICENSE.md
[bass]: https://github.com/VCVRack/pichenettes-eurorack/blob/9739c0227708fab7a28b4efef7b27a9a1bc098d1/plaits/dsp/engine/bass_drum_engine.cc
[snr]: https://github.com/VCVRack/pichenettes-eurorack/blob/9739c0227708fab7a28b4efef7b27a9a1bc098d1/plaits/dsp/engine/snare_drum_engine.cc
