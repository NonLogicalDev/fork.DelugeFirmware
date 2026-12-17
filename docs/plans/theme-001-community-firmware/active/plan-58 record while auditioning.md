# Record while auditioning

## Integration

- Existing model: Record normally toggles on release. Record plus a pad starts resampling, and Record while auditioning
  a Kit row can open the drum creator. The preview-only lifecycle tracks note starts and releases.
- Desired behavior: during playback, a plain Record press in Instrument Clip or Keyboard view starts or stops note
  recording immediately without stopping playback or the sounding audition. Capture already-held eligible notes at
  the recording boundary without sounding them again. Preserve preview-only notes and clip recording eligibility.
- Interface: retain Shift + Record for resampling. Preserve stopped-transport behavior, including Kit drum creation.
  Only claim the gesture in the eligible performance views during playback; handle either order of pad and Record.
- Ownership: a separate feature layer after the preview-only note-input layer. Keep the current drum and scale work
  untouched. Document the shortcut and its conflicts, and add a self-contained deviation contract.
- Checks: test melodic and Kit pads, chords, velocity, record-off with held notes, release order, preview-only notes,
  inactive or disarmed clips, recording quantization, looping, resampling, card-routine deferral, and stopped transport.
  Replay the layer stack, compile the Release target, and leave physical behavior for device verification.

## Implementation notes

- Intercept the eligible Record press before the current UI handles it; otherwise a held Kit pad opens the drum creator.
  Mark the press consumed so its release does not toggle recording twice, and so a following pad does not start output
  recording. Do not claim Shift + Record, stopped transport, or an ineligible clip.
- When starting, use the existing recording lifecycle to find active, non-preview notes without a recorded note-on.
  Add their note-ons at the current clip position with the existing note-recording path and mark only successful starts.
  Keyboard state is keyed by note and includes generated chord notes; the Clip view tracks audition rows separately.
- When stopping, finish recorded held notes while recording is still enabled, without sending audition note-offs. Clear
  only their recorded status, not their active or preview status, so a later pad release cannot add an unmatched end.
- Resolve Kit keyboard notes to Kit rows without changing the selected row or leaving the Clip scroll modified. Avoid
  calling the audition-on path to create held notes: that path also sounds and selects the row. Validate allocation and
  clip transitions before treating a note as captured.

## Current validation

- The separate feature layer implements the Record press, held-note boundaries, and failed-insertion reporting. A
  focused host lifecycle test and ARM compiler checks pass. A fresh layer replay matches the built source. The Release
  build passes with the existing RWX linker warning. The shortcut catalog validates and its 19 tests pass.
- Local `deluge-r38.bin` SHA-256: `424c8f5c31d480741b0ebf2eb4619acaab464b2275b745c38b0bc0c3f49edf89`.
- Device checks remain necessary for press order, audible continuity, Kit and chord behavior, Clip transitions,
  count-in, resampling, loops, quantization, and held notes when recording stops. The build has not been copied to SD.
