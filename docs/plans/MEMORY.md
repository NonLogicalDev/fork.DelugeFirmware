# Deluge layer project map

The [effects routing plan](theme-001-community-firmware/active/plan-59%20modular%20effects%20routing.md) records the
Audio-track implementation, its unclosed full-track reference and hardware checks, and the active extension to Synth
and Kit owners. The local definitions contain uncommitted work; verify their state before replaying or publishing.

The current 27 layers were composed and published to [layerctl/preview](https://github.com/NonLogicalDev/fork.DelugeFirmware/tree/layerctl/preview) on 2026-11-17. [Publication record](theme-001-community-firmware/active/plan-56%20Publish%20layerctl%20preview.md) contains the verified commit, replay checks and temporary workspace paths. This is a source preview, not a new firmware build. Default `main` and existing firmware workspaces were preserved. This map entry was checked against current definitions, layerctl replay and GitHub refs; older project evidence below was not re-audited.

Read [owner instructions](AGENTS.md) and verify [ownership](OWNERS.md) before owner work. [README](README.md) links the project records. The [conversion execution state](theme-002-deluge-conversion/EXEC_STATE.md) tracks the definitions, retained history, and completed upstream-source and script conversion. The [worktree inventory](_owner/state/worktrees.md) records both the source checkout and definition worktree. [Task zero](theme-000-meta/EXEC_STATE.md) maintains this plan home.

The definitions live in this repository’s `layers/`; original commit and branch metadata are in `provenance.json`, and feature notes are in `DEVIATIONS.md`. Layerctl is at https://github.com/bracesdev/layerctl; the existing local checkout is named `util.layerctl`.

Routing entry checked: 2026-12-13 against the current checkout, owner register, routing plan and user direction. The
older project entries retain their prior audit date of 2026-11-11 and may be stale. Recheck when the workstream or
checkout changes and before handing off substantial work.

The base layer includes the original local Nix environment as an overlay; see the [completed consolidation](theme-002-deluge-conversion/completed/plan-04%20Include%20Nix%20environment%20in%20base.md).

Layer commit messages use conventional subjects and a 90-character wrap target. The base casing hook is Perl; see the [message format](theme-002-deluge-conversion/completed/plan-06%20Format%20layer%20commit%20messages.md) and [hook conversion](theme-002-deluge-conversion/completed/plan-07%20Convert%20casing%20hook%20to%20Perl.md) plans.

The [firmware workstream](theme-001-community-firmware/EXEC_STATE.md) contains the Deluge feature plans moved from the learning owner, preserving their ownership and history.

The [v1.3.0 layer audit](theme-001-community-firmware/artifacts/v1.3.0-layer-audit.md) compares all 32 layers against the release and records partial overlaps and trial conflicts. The definitions now pin the v1.3.0 release.

The completed [v1.3.0 port](theme-001-community-firmware/completed/plan-52%20Port%20layers%20to%20v1.3.0.md) records the reconciled layers, checks, and hardware-test limitation. The ignored `.layerctl-worktree` link points to the reusable firmware projection.

The [keybinding catalog](../../keybindings/README.md) lives in this definitions repository, with data and scripts in separate directories. Its checks use `.layerctl-worktree`; all discovered handlers are accounted for, and 68 changed source files still need review.

The [layer dependency audit](theme-001-community-firmware/artifacts/layer-dependency-audit.md) records the checked prerequisites, independent Release builds, and remaining patch-context edges.
