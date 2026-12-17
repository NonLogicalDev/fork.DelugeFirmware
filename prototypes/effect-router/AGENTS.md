# Prototype Instructions

## Routing prototype

- Use the real 16 by 8 Deluge pad matrix. Pads show solid colours, not text, icons, or drawn cables. Show selected and
  connected states through brightness, not borders. A held pad may have an outline for the browser's latch gesture.
- Keep ordinary lit pads slightly dimmer than selected or connected pads.
- Light only the selected or held pad and pads actually connected to it. Light a whole module only while it is added or
  replaced, not merely because one of its pads is selected.
- Allow changing a module's color independently of its type and connections. Preview the whole module while choosing.
- Give each automatable module parameter its own pad. A first tap shows its connections; a second tap opens its
  horizontal menu at that parameter. Control connections target that pad directly. Non-automatable settings remain in
  the menu without their own grid pads.
- A first tap on any module pad highlights its connected pads and lists its connections, including connections on other
  pages. Turn Select to scroll the list. A second tap opens editing for that pad or its module when settings exist.
- Show the connection count as `C[1]` on the pad heading line, so it does not take a row from the connection list.
- Provide a Delete control in the prototype for the selected module or connection.
- Provide an Undo control for committed module, cable, color, connection-level, and parameter edits. Selection and
  cancelled changes must not create undo entries; restoring a deleted module must restore its connections.
- Use the ZOIA module flow: select a category, then a module. Add and Replace share the same browser.
- During Add, show the selected empty pad in white while choosing a category. While browsing modules for Add or Replace,
  preview the selected module's footprint on the grid; mark a placement that does not fit in red.
- Input and Output are modules with at most one instance each. Distinguish proposed modules from implemented effects.
- Hide module types from Add and Replace when their instance limit is reached, except the module being replaced.
- Show planned routing module names in red on the prototype LCD, including module lists and selected module screens.
  This red is a prototype annotation, not a claim that the monochrome hardware can display it. Do not add a PLAN label
  or other prototype-only wording to the LCD.
- Show the fixed Audio Clip processing path as the initial design sketch. The shared reverb send sums to mono and branches
  before the dry track's final level, pan, and compression; it is not an inline reverb effect.
- Place Input at the left and Output at the right of the first page's top row in the default layout.
- Show the module name and Deluge-style horizontal parameter tiles. This prototype does not process audio.
- Put Edit first in the module actions menu. It opens the module's horizontal parameter menu, including settings that do
  not have grid pads. Back returns to module actions; a module with no editable settings stays in the actions menu.
- Model audio and control connections separately. Audio connects audio outputs to audio inputs and displays dB;
  control connects control outputs to parameters and displays signed percentages. Reject incompatible connections.
- The connection screen uses two compact endpoint columns, a direction arrow, a moderately sized value, and a scale.
  Keep endpoint text small enough for longer module and parameter names.
- Prototype separate left and right audio ports on stereo modules, without Split and Join modules. Preserve independent
  connection levels. Per-channel routing is not implemented in the current firmware.
- Shift-click a pad in the preview to hold it; Shift-click it again to release it. On one page, selecting or creating a
  connection requires the held gesture. To connect across pages, select an endpoint, turn Vertical to another page,
  and select the other endpoint. Back cancels the pending connection. This is a prototype interaction.
- Without a held module pad, Vertical changes pages. The rightmost sidebar column marks pages with modules and the
  current page; show pages in groups of eight. A pending cross-page connection stays visible on the OLED.
- With any module pad held, Horizontal moves the module left or right and Vertical moves it up or down. Keep its
  connections intact, reject overlaps and grid-edge moves, and make movement undoable.
- Routing is work in progress: no backward compatibility is required between its local work-in-progress builds. Preserve
  the normal fixed effects path for songs that have no routing data.

Run the local server yourself and open the preview in the browser available to this environment. Do not give the user server-start instructions when you can run it.

Before making substantial visual changes, use the Product Design plugin's `get-context` skill when the visual source is unclear or no longer matches the current goal. When the user gives durable prototype-specific design feedback, preferences, or decisions, record them in `AGENTS.md`.

When implementing from a selected generated mock, treat that image as the source of truth for layout, component anatomy, density, spacing, color, typography, visible content, and hierarchy.

Build app UI in `src/`. Keep `.openai/hosting.json`, `worker/index.js`, `scripts/prepare-sites-build.mjs`, and `tests/sites-worker.test.mjs` intact so the same local prototype can be handed to Sites. Before a Sites handoff, run `npm run build` and `npm run test:sites`; the build must leave `dist/client/index.html`, `dist/server/index.js`, and `dist/.openai/hosting.json`.
