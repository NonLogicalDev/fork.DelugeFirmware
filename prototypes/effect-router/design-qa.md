# Design review

- Source: `public/qa/reference.png`, the selected generated category-browser direction.
- Browser capture: `public/qa/browser.jpg`; source and capture were compared together at `public/qa/compare.html`.
- Source dimensions: 1487 × 1058 pixels. The saved browser capture is 748 × 1070 pixels; the review page scales both
  images to equal columns. The reference is a photographic device concept while this is a schematic
  interactive UI. The full device image is intentionally not reproduced.
- Category, parameter, Add, Replace, and connection screens were exercised in the in-app browser. Connection endpoint
  names and a one-step gain change were verified after the comparison capture. The prototype now distinguishes
  per-channel audio connections in dB from control-to-parameter connections in signed percent. Routing is simulated.
- Typography: both screens use a cyan monospace display; the prototype does not yet use the firmware pixel font.
- Layout: category rows, selected-row highlight, title, full 16 × 8 grid, and separate sidebar are represented. The
  browser initially clipped the matrix at ordinary height; the matrix was reduced and rechecked after the fix.
- Colour and content: the OLED is cyan on dark. The categories intentionally differ from the source concept to include
  Audio I/O; planned module examples are explicitly marked. Only EQ and Delay have working firmware routing today.
- Image quality: hardware body and logo are intentionally omitted; the pad controls are functional UI elements rather
  than a photograph. The parameter menu is an approximation, not a firmware framebuffer capture.

## Findings

- [P2] The current display is a schematic approximation, not a pixel-accurate 128 × 64 firmware rendering. Compare
  against a real framebuffer before using this prototype as an implementation-ready visual specification.
- [P2] The prototype enforces basic audio and control compatibility, but the examples, parameter availability and port
  topology are exploratory, not a validated implementation contract.
- [P2] The browser uses Shift-click to latch a pad and simulate simultaneous presses. It does not test the real
  multi-pad hardware gesture, allocation limits, feedback safety, or audio rendering.
- [P2] Separate L/R ports are exploratory. The current firmware graph routes stereo pairs, not independent mono cables;
  the prototype does not process audio or establish how per-channel routing interacts with stereo effects.

## Connection screen update

- Compared `public/qa/connection-reference.png` (1781 × 883) and `public/qa/connection.jpg` (384 × 192) side by side
  in `public/qa/connection-compare.html`. Both show EQ right output to Delay left input at -6 dB. The reference uses
  expanded names; the prototype uses the existing shorter endpoint labels. The prototype screenshot includes its
  simulated OLED frame; the reference is screen-only. Both were scaled to equal display width for comparison.
- The first comparison showed the value and endpoint labels were smaller than the approved direction. Increased them
  and captured the revised comparison. The current layout retains the two columns, arrow, divider, value, and scale.
- The scale uses the prototype's actual ranges, with a zero marker, rather than copying the reference's illustrative
  marker position. Audio level and signed control strength update the displayed value and meter. An `Env follower`
  to `Treb F` control example fit without clipping in the tested desktop preview.
- The endpoint text remains a system monospace font, not the Deluge bitmap font. The existing framebuffer-fidelity and
  hardware-input findings remain open; this is a working visual prototype, not firmware-ready rendering.

## Checklist

- Replace the font and display geometry with a framebuffer-accurate representation.
- Validate the full port types, parameter patchability and incompatible connection feedback against the firmware.
- Validate the intended simultaneous pad gesture on hardware.

final result: blocked
