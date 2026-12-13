# Publish layerctl preview

Authority: [owner register](../../OWNERS.md).

## Scope

- Publish the result of the current Deluge layer definitions to `layerctl/preview` on `NonLogicalDev/fork.DelugeFirmware`, as requested on 2026-11-17.
- Use the existing November layer repository, not the older September JJ checkout. Preserve definitions, source history, existing workspaces, public default branch and all other branches. No upstream refresh, firmware feature changes or flashing.
- Run layerctl with pinned sources into a fresh projection. Check successful replay and the resulting source identity before pushing only the preview branch. Use JJ for publication; explicit layerctl use permits its internal Git operations, not direct Git commands.

## Work

- Complete: /root composed, validated and published the preview. No implementation work remains.
- Complete: /root/layerctl_preview_audit verified current definitions, projection workflow and publication constraints, read-only.
- Current definitions contain 27 consolidated layers based on v1.3.0, pinned to `156500e7c4b756840bd4b116e70a3b27c27d64bb`. The definition checkout is `/Users/nonlogical/Projects/remote/github.com/NonLogicalDev/fork.DelugeFirmware-layerctl`.
- Acceptance: replay succeeds; projection is consistent with current definitions; remote `layerctl/preview` resolves to the verified composed commit; existing branch tips and firmware workspaces remain unchanged.

## Verification

- Definition branch `main` is `4a926d8f171ee105160b8789624b353cb4770e9a`. All 151 tracked working files match index blob hashes and modes; no untracked layer files. This check does not establish index-versus-HEAD equality.
- Installed layerctl identifies as `0.0.0-dev (3034ffcf7284d49112c703707de65b7141acea97)`.
- Fresh projection `preview-20261117` completed all 27 layers at `008dce11d4885dc476388ed424773e4a410979ab`, fingerprint `da0fc826bccc747425bbbb80fa55e83a3e40a9d3b9f88a17e50822c414e1e688`.
- Generated workspace: `/private/tmp/deluge-layerctl-preview-20261117`. Isolated JJ publishing checkout: `/private/tmp/deluge-layerctl-publish-20261117`. Both are temporary local paths, not durable backups.
- Independent `layerctl check` replay passed. Logs: `/private/tmp/deluge-layerctl-preview-20261117.log` and `/private/tmp/deluge-layerctl-preview-check-20261117.log`. The check verifies composition, not hardware behavior or an independent firmware rebuild.
- JJ dry-run showed only addition of `layerctl/preview`. HTTPS push stalled in `git credential-osxkeychain get` before transferring objects; that process was stopped and the isolated publishing remote switched to SSH. SSH push succeeded.
- GitHub API confirms `layerctl/preview` at `008dce11d4885dc476388ed424773e4a410979ab`. Default branch remains `main`, unchanged at `4a926d8f171ee105160b8789624b353cb4770e9a`. No PR, tag, release, firmware rebuild or flashing was performed.
- Published source: https://github.com/NonLogicalDev/fork.DelugeFirmware/tree/layerctl/preview . Existing definition and firmware workspaces were preserved. This local plan and project-map update are not included in the firmware preview; no direct Git checkpoint was run.
