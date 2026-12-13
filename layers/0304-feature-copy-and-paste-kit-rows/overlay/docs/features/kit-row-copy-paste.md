# Copy and paste Kit rows

In Kit Clip View, copy a Sound Drum row to another row in the same Kit and Song.

1. Hold the source row's **Audition** pad and press **Learn** once to copy its sound without notes.
2. To include notes and row playback settings, press **Learn** a second time quickly while still holding that pad.
3. Hold the destination row's **Audition** pad, then press **Shift + Learn** to paste.

The sound copy includes sample bounds, loop settings, sound parameters, and MIDI mappings. An instrument-only paste
keeps the destination's notes and row defaults. A full paste replaces those as well. Subsequent changes to the source
and destination are independent.

An empty destination creates a row; an existing Sound Drum is replaced. MIDI and Gate rows are not supported. The
clipboard is not saved or shared across Kits or Songs, and it does not copy sound or row-parameter automation. A
successful paste clears Undo history.

Hold the destination Audition pad before pressing Shift + Learn. Pressing Shift + Learn first keeps the normal MIDI
unlearn behavior. When MIDI Learn is active, its Learn input takes priority over copy and paste.
