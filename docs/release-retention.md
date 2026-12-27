# Release retention: 3 Public / 5 Dev

The release list is not the updater catalog. Retain the latest three actual managed Public releases (from the identical Public and main V1 manifests), the latest five actual managed Dev releases not in Public history, and any extra live compatible candidate, explicit pin, README/workflow dependency, draft or immutable release. Compare build numbers numerically. Only `dev-N-N` tags are managed; all other tags and releases remain untouched.

## Enable safely

1. Merge this maintenance change only after a new Dev package is published and verified. The manual workflow defaults to a read-only plan. Before enabling apply, ensure both active publication workflows use the same `wouff-release-maintenance` Actions concurrency group. This branch changes Public metadata synchronization; the current and future Dev packaging workflow generator on `release/dev` must use that group too.
2. **Every external publisher/promotion must cooperate with the maintenance ref lock**: atomically create `refs/heads/maintenance/release-retention-lock` before any release, channel pointer or related metadata write, refuse if the ref already exists, and delete only your own lock after finishing. Do not force-update or forcibly clear the ref. A stale lock requires explicit verified recovery after checking the original writer is no longer active. GitHub Actions concurrency alone cannot coordinate direct API/connector writers. If an external publisher cannot acquire and release the lock, use the deliberate pause protocol below instead, or move publication into an Actions workflow in the shared group. The maintenance script also checks for queued/in-progress publication workflows and refuses when the publication group is absent.
3. Review any extra historical links (Wiki/external docs) or dependencies beyond current README/docs and workflows. Use `--pin dev-N-N` when running the script directly. Enable only by deliberately committing `scripts/release-retention-enabled` on main with the exact single line `WOUFF_RELEASE_RETENTION_V1` and final newline (no file is supplied by this change). The main push runs a read-only plan first; apply is enabled only by this marker. The workflow then runs after successful package/promotion metadata completion and weekly, or manually with Apply. An absent, disabled or malformed marker cannot enable deletion. The apply job uses the exact main commit tested by the plan and verifies the live marker and head again before taking the lock.

## External publisher pause protocol

For connector-only publication (which cannot delete the lock ref):

1. If retention is enabled, commit `scripts/release-retention-enabled` containing exactly `DISABLED\n` on main. This commit is the pause request, not a publication. Do not edit the manifests or releases yet.
2. Wait for any running/queued retention apply to finish or fail closed; verify the lock ref `maintenance/release-retention-lock` is absent (HTTP 404). Disabled marker prevents any new automatic apply from starting, and an older queued plan fails its live-head/marker check. Verify the marker remains disabled. Do not bypass an existing lock.
3. Perform the package or pointer promotion and independently verify release assets, both manifest heads and README links. Only after all writes are complete, deliberately re-enable the marker with its exact line. This triggers a new plan and safe apply. Never re-enable while an external publisher is still writing.

This pause approach avoids needing a connector-only ref deletion. Longer term, route Dev manifest publication and Public promotion through the shared-group Actions workflows, so operators need not pause/re-enable manually. Initial installation keeps the marker absent, so the first push can only plan.

## What the apply transaction does

- Snapshot exact channel/source heads, identical Public/main manifests, all releases and tag refs; validate live per-Steam-build setup/DLL checksums and candidate. Protect pins, current and prior packages, and all per-build maxima.
- Preserve exact original `rebuilt-source.zip`, checksum file, all distinct PAK bytes (content-addressed), and release metadata + original Git target in a non-latest prerelease `historical-source-archive`. This is not a game installer. Verify source ZIP integrity, SHA-256/size, uploaded SHA-256/size and actual redownloaded bytes. A fast-forward-only `archive/release-history` uses small merge commits retaining old Git targets and their ancestry without adding ZIP binaries to Git. Annotated/missing refs that cannot be proven are blocked. Existing mismatched archive assets fail closed, never overwritten.
- Independently redownload every candidate backup, cross-check metadata against exact original release and tag target, verify every archived source/PAK/checksum asset and Git reachability. Substitute only historical release-note links in `docs/DEVELOPMENT_HISTORY.md` with verified archive metadata links and add a corresponding-source archive link to live READMEs. Actual download links remain pinned. Use fast-forward-only per-branch commits; if a race or partial update occurs, stop before destructive cleanup.
- **Never prune V1 identity rows.** Existing launcher versions identify the installed DLL exclusively by V1 rows; absent identity means “Unlisted mod version. No automatic update offered.” Exact checked source for all 50 pre-beta26 V1 releases uses one of two known max-newer-compatible selectors; all build-specific update URLs use the legacy installer alias. Apply rechecks all current and archived tag source selectors, including any newly published version, and models every installed identity and compatible Steam build. Keeping the highest compatible candidate alive is sufficient for these legacy clients; they cannot select a retired historical row. Unknown selectors abort. A manifest comment clarifies that retired V1 rows are historical identities, not a catalog of still-downloadable packages; all original values are preserved byte-for-byte. Existing V1 parser caps 257 lines / 65,536 bytes; plan a future compatible identity migration before reaching that ceiling.
- Re-read every live head, channel identity, retained plan, publication gate and tag/release ID after backup. Delete only explicit managed candidates, by exact release ID and matching original tag ref, after all archive checks pass. Verify 404 for each removed release/ref, then recompute retention. If a failure leaves an orphan tag after a release was removed, only delete it on retry when its metadata, original target and archived assets are independently proven; unproven orphan tags remain. No force-push.

Old updater manifests keep their installed-version identification rows even though a retired release is no longer offered as an update. Current and previous retained installers stay downloadable exactly as before. The source archive is public and discoverable from README, satisfying corresponding-source access; no large ZIP is checked into Git.

## Manual commands

```sh
python3 -m unittest discover -s scripts -p test_release_retention.py -v
python3 scripts/release_retention.py # read-only
python3 scripts/release_retention.py --archive-tag dev-36-58 # backup only
# Apply only after coordinated gate rollout and verified successful publication:
python3 scripts/release_retention.py --apply-retention
```

The developer may pass explicit `--pin` tags to retain additional dependencies. Automatic workflow apply is disabled by default until the exact main marker is committed. Do not enable it prior to successful beta26 publication and coordinated publishing.
