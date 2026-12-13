# Feature guide audit

- Goal: Give each player-facing feature a usable guide and make its layer message link to that guide. Explain every
  new shortcut, its context, and its effect. Wrap Markdown near 120 characters and use bullets where they help.
- Scope: Layer-owned overlays and commit messages. Preserve firmware behavior, layer ownership, and existing guides.
- Work: Review the current layers against their implementation and behavior contracts. Add or correct guides in their
  owning layers, including explicit Back and Shift + Back instructions for Kit row reorder.
- Validation: The final layer replay passed. Every layer-owned Markdown file matches the projected copy, every guide
  index link resolves, and each feature layer links to a user guide. Firmware source matches the r34 build, excluding
  generated Python caches. Physical device checks remain separate.
- Build: r34 was compiled before the documentation-only edits and copied to the SD card as `deluge.bin`; the former
  r31 image was moved to the card's `FWS` directory.
