# Audio track mode menu

## Integration

- The Audio Clip menu exposes Audio Source, while Player, Sampler, and Looper/FX are selected elsewhere.
- Add a mode item beside Audio Source so the existing track mode is discoverable from the Audio Clip menu.
- Reuse the existing mode change and monitoring behavior. Preserve existing shortcuts, saved modes, and other menus.
- Keep this in a separate feature layer and document the controls and their behavior in a self-contained contract.

## Validation

- Verify each mode can be selected, changes monitoring through the existing path, and survives save and reload.
- Verify OLED and 7-segment labels, existing shortcuts, and the full layer replay and firmware build.
- Physical monitoring and menu interaction require testing on a Deluge.

## Assignment

- `/root/track_paths`: completed the separate layer, guide, replay, host test, and Release build.

## Result

- The full layer replay passed. The Release build completed with the existing RWX LOAD segment warning.
- `build/audio-mode-menu-check3/build/Release/deluge.bin` SHA-256: `4a586188ef31e1463cc77ddb3e9d29a7c3bed45971519d89e85308594697eef6`.
- The host fixture covers all nine start and end mode pairs and verifies unchanged mode produces no call. The fixture
  was added after the firmware projection was created; it does not change the built firmware.
- OLED and 7-segment display, audible monitoring, and real Song save and reload need device verification.
