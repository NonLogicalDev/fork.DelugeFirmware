# Song scale menu

Press **Shift + Scale** in a supported idle Clip, Keyboard, Automation, Session, Arranger, or Performance view to open
the Song's horizontal Root, Mode, and Filter menu.

1. Press **Synth**, **Kit**, or **MIDI** to select Root, Mode, or Filter, as in other horizontal menus.
2. Turn **Select** to change the selected value. Press **Back** to return to the view. On OLED, the full Mode name
   appears at the top when Mode is selected.

## Filter the Mode list

Filter limits which scales you can select; it does not change the current Song scale. The choices are:

- **All:** All enabled preset scales and the User scale, when available.
- **Modes:** Major (Ionian), Minor (Aeolian), Dorian, Phrygian, Lydian, Mixolydian, and Locrian.
- **Other 7:** The other seven-note presets, including Melodic Minor and Harmonic Minor.
- **6 Note:** Whole Tone and Blues.
- **5 Note:** Pentatonic Minor and Hirajoshi.
- **User:** The saved User scale, when available.

Disabled or otherwise unavailable scales remain unavailable within a filter. If no scale in the selected filter can be
used, turning Mode leaves the Song unchanged and shows `No scales`. The current scale remains visible even when the
filter excludes it. The filter stays selected while the firmware runs; it is not saved in the Song.

Root uses the existing Song root behavior: it preserves note pitches and can infer a different Mode from the notes.
Mode uses the existing preset and saved User scale rules. The menu shows the actual Song state; opening or closing it
does not change the key.

Pads and the Vertical encoder continue to operate in the underlying view, so Keyboard playing and normal scrolling
remain available. Release held pads and finish other editing gestures before changing Root or Mode. You can change the
filter without changing held notes. Kit Scale controls and the Velocity Drums profile gestures keep their existing
behavior.
