# Edit Audio Clip bounds

Turn on **Trim From Start Of Audio Clips** in Community Features to edit a Clip's playback Start and recover source
audio that you trimmed earlier. This is an Audio Clip View control, separate from the sample Waveform Editor.

1. Open the Audio Clip. Start is green and End is red.
2. Press the pad at the boundary you want to edit. The selected boundary blinks.
3. Turn **Select** to move it. Clockwise moves later in playback; counterclockwise moves earlier, including when the
   Clip is reversed.
4. Turn **Horizontal** to scroll. Hold and turn Horizontal to zoom. Scroll before Start to reveal recoverable audio,
   then move Start into it to include it again.

If both boundaries share a column, press that column to select Start, then press again to select End. If the next
column exists, you can press it to select End directly. With no boundary selected, Select retains its Audio Output
mode control, and Shift + Select retains Output assignment.

The edit changes the Clip's playback range and musical length, not the source file. One uninterrupted turn is one
Undo action: press **Back** to undo or **Shift + Back** to redo. Recording, count-in, storage activity, and unavailable
Undo memory can prevent an edit. You cannot move a boundary beyond the source or past the other boundary.
