# OLED waveforms in sample editors

On OLED Deluges, the Sample Marker Editor and both Region and Manual Slicer show the visible sample waveform and its
relevant bounds. Horizontal scroll and zoom keep the display aligned with the pad waveform, including reversed samples.

Region Slicer shows the region count and divisions when they are far enough apart to read. Manual Slicer shows the
selected slice, slice count, and start value; its selected bounds are prominent and other slice starts appear as ticks.
The Sample Marker Editor shows the selected boundary and other available markers.

The display uses cached waveform peaks. If part of the waveform is not available yet, that part can remain blank until
a later redraw. The default display uses one peak range per OLED column; a firmware build can select a lower resolution.
