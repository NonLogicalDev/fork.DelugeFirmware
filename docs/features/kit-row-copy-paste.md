# Copy and paste Kit rows

In Kit Clip View, copy one Sound Drum and choose what to paste each time. Stay in the same Kit and Song.

1. Hold the source **Audition** pad and press **Learn** once. Release both. **Kit row copied** confirms the copy.
2. Hold the destination **Audition** pad first, then press **Shift + Learn**. Release the pad and buttons.
3. Turn **Select** to choose an option. Press **Select** to paste or **Back** to cancel.

| Paste | Replaces | Keeps |
| --- | --- | --- |
| Instrument | Sound, including sample bounds, loops, parameters and MIDI mappings | Notes and row settings |
| Notes | Notes and their individual properties | Sound, automation and row settings |
| Everything | Sound, notes and row settings | Other rows in the Kit |

For example, to play a snare rhythm on a clap, copy the snare and choose **Notes** on the clap. The clap keeps its
loop length. Notes retain their timing. A shorter loop cuts off notes at its end. A longer loop does not repeat the
pattern. An empty source pattern clears the destination notes.

- **Notes** supports Undo. Stop arrangement recording before using it.
- **Instrument** and **Everything** can create a row on an empty pad. Both clear Undo history. Neither copies
  parameter automation. The copied sound and the original can be edited independently.
- Row settings include mute, loop length, direction, probability, iterance, fill and colour.
- MIDI and Gate rows are not supported. The clipboard is temporary.
- Pressing **Shift + Learn** before Audition starts MIDI unlearn instead. Active MIDI Learn takes priority.
