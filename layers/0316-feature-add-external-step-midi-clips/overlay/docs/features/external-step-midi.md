# Step a MIDI Clip from an external controller

External Step lets a Session MIDI-Out Clip advance from MIDI messages instead of the Song clock. Enable **NL External Step
MIDI Clips** in Community Features; it defaults to Off.

## Set up the Clip

1. Open a MIDI-Out Clip and enter its sound editor's **Clock** menu.
2. Set **Mode** to **External Step**, then choose a **Step Size**: quarter, eighth, sixteenth, or thirty-second note.
3. Select **Step Input**. Hold **Learn** and send a MIDI Note, Control Change, or Program Change from the controller.
4. Optionally repeat with **Reset Input** using a different control. To remove a binding, select it and press
   **Shift + Learn**.
5. Launch the Clip and press **Play**. The first Step message plays position zero; later messages advance by the chosen
   size. Reset stops the Clip's owned notes and makes the next Step play position zero again.

Inputs match the sending MIDI device, physical channel, message type, and number. Notes rearm on release; CC messages
step when they rise from below 64 to 64 or higher and rearm below 64. Each matching Program Change is a step. Several
Clips may share a control, but one Clip cannot use the same control for both Step and Reset.

## What to expect

- **Status** shows whether the Clip is ready, waiting, missing an input, in conflict, or unsupported. A Step input is
  required; Reset is optional. Existing MIDI Learn and mapped controls take priority over conflicting bindings.
- Use a forward Session MIDI-Out Clip whose loop length divides evenly by the step size. Audio, internal Synth, Kit,
  CV, and Arranger Clips do not use External Step.
- Notes and MIDI CC automation run on pulse boundaries. Off-grid events wait for the next pulse without changing the
  saved notes. Smooth automation, swing between pulses, arpeggiators, and MPE timing are not provided in this mode.
- A qualified clock loss stops the Clip's owned notes and keeps its position; the next pulse continues from that
  position. Stop or Reset returns it to the start.

Mode, size, and bindings are saved with the Clip. Songs that use External Step require firmware that supports its
local save schema. If the Community Feature is turned Off, a saved External Step Clip waits rather than silently
following Song tempo; set its Clock mode to Song to use it normally.
