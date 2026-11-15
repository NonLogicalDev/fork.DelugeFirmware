# Audit layer dependencies

Identify actual patch and code prerequisites for each firmware layer. Replace inherited sequencing edges with direct dependencies that preserve independently usable layers. Keep layer order and firmware behavior unchanged.

- [x] Compare every layer patch against the base and earlier layers.
- [x] Inspect source and test relationships beyond patch overlap; selective firmware builds are in progress.
- [x] Update manifests and regenerate the dependency graph and color key.
- [x] Replay the full stack, check selective layer combinations, and compare the firmware tree.

## Current work

- The catalog data is now in `keybindings/`; its scripts are in `scripts/keybindings/`. All 19 tests and record validation pass, and origin tags reproduce exactly.
- Checked every declared dependency closure with an isolated Git object store and three-way patch application. A candidate with narrower patch contexts removes unrelated edges and reproduces the complete prior firmware tree.
- A selective build exposed an incorrectly placed one-context hunk in the preview-recording layer. Restored full context to the affected functions. A selective Release build with keyboard chord detection, shared colours, preview-only recording, and envelope controls then passed. Release builds for reduced scale-menu and Kit choke-group combinations passed, as did the selective host UnitTests suite. Further standalone ruler and Velocity Drums builds are running after removing a formatting-only dependency.

The scale-menu patch still needs the Audio Clip undo-logger layer because it modifies the helper introduced there. Some other edges reflect exact patch context; do not remove them without proving the reduced combination applies and compiles.

## Result

The [dependency audit](../artifacts/layer-dependency-audit.md) records the corrected edges, selective builds, exact tree comparison, and remaining patch-context prerequisites. The catalog move, separate Mermaid color key, and removal of the graph helper were verified in the same change.
