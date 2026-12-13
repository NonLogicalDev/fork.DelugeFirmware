# Deluge layer owner guidance

Read [MEMORY.md](MEMORY.md) first and verify authority in [OWNERS.md](OWNERS.md). Keep the active Deluge plan and execution state current before changing definitions. Preserve the original source checkout, layer history, and provenance. Validate changes against the source and layerctl behavior. Keep checkpoints local and do not publish without a user request.

Explain new shortcuts and functionality from the player's perspective, or add a detailed guide under `docs/features/`. Use overlays for new files where practical. Keep local layers focused; fix defects in the layer that introduced them. Put upstream fixes in bugfix layers and shared prerequisites in foundation layers.

Follow the Markdown, documentation, and layer commit-message instructions in the repository root `AGENTS.md`.
