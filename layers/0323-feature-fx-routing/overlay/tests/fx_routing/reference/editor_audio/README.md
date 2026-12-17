# Audio routing editor host probe

Run `run.sh` from a configured firmware projection with `FX_REFERENCE_DIR`, `FX_ROUTING_SOURCE_DIR`,
`FX_AUDIO_SOURCE_DIR`, and `FX_PROCESSOR_SOURCE_DIR` set to the matching test, routing and projected source trees.
Set `FX_AUDIO_OWNER_REFERENCE=1` when using the detached-owner scratch projection.

Set `FX_MENU_NAVIGATION_TEST=1` to exercise the actual editor handler's native-menu navigation. The probe checks that
Back and a native Select-close return to Module Actions when Edit opened the menu, while direct double-tap entry returns
to the grid. A nested Back stays in the native menu until the original depth is reached. Menu and Sound Editor behavior
are typed host stand-ins; a refused Edit is checked to leave Module Actions open. Cancelling Color returns to Module
Actions for processors or to the grid for Input and Output; confirming an Input color changes the host owner's patch.
This is not firmware menu rendering,
hardware input or real-device validation. The ordinary probe mode
keeps its unrelated menu objects guarded and continues to exercise its existing editor scenarios.

`FX_EDITOR_SOURCE` may point to a generated editor source for a negative control. Leaving it unset compiles the current
editor from `FX_ROUTING_SOURCE_DIR`.

Set `FX_CATEGORY_NAVIGATION_TEST=1` together with `FX_MENU_NAVIGATION_TEST=1` to check Add-browser category return. The
probe seeds only the editor's draft using a test-guarded friend, without publishing routing or changing history. It checks
both categories, each single-category filter, the selected category becoming unavailable, and the reopened module list.
These are host-handler tests; the display and device controls are not tested.

Set `FX_PAD_MOVEMENT_TEST=1` together with `FX_MENU_NAVIGATION_TEST=1` to check actual pad rendering and movement. It
checks parameter and endpoint highlights through repeated turns, rejected edge and overlap moves, physical release at
the original pad, selection after release, the next-tap rule, and page navigation. Sound Editor and rendering services
remain host stand-ins; the physical LEDs and hardware encoders are not tested.

Set `FX_CABLE_HIGHLIGHT_TEST=1` together with `FX_MENU_NAVIGATION_TEST=1` to select existing cables through the actual
handler without publishing an edit. The probe checks both release orders, selected endpoint brightness, other pads
remaining dim, cross-page endpoint highlighting, and Back returning to the grid before a second Back closes the editor.
`FX_CABLE_BACK_TEST=1` skips brightness assertions so the old Back behavior can be tested independently.
