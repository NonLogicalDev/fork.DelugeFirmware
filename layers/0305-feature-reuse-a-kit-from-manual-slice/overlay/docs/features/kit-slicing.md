# Add samples and slices to a Kit

You can add a folder or another set of slices above an existing Kit row.

1. Select the topmost assigned Sound Drum row. The selected row may already contain a sound, but no assigned row may
   be above it.
2. In the sample browser, select the file or folder and choose **Load all**, **Slice**, or **Manual slice** as
   appropriate.
3. For slicing, set the boundaries or region count and confirm. The selected row becomes the first new sound; later
   sounds are added above it. Rows below it stay unchanged.

## Choose slice playback

In either Slicer mode, use the top three pads in the far-right status column to choose **Default**, **All Cut**, or
**All Once**, from top to bottom. Alternatively, press **Select** to open the **Auto**, **Cut**, **Once** confirmation
menu. Turn Select to highlight a choice and press it to apply the choice and confirm. Back closes the menu without
changing the pending selection or slice positions.

- **Default / Auto:** Slices longer than two seconds use the device's default sample mode; shorter slices use Once.
- **All Cut:** Every slice uses Cut.
- **All Once:** Every slice uses Once.

The choice applies to this batch, not the device default or existing rows. Confirmed slices use names such as `A-01`
and `A-02`; the next batch uses the next available series, such as `B-01`. Cancelling a manual preview does not rename
the row and restores its previous playback mode.
