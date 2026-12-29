# Repository guidance

- Use concise, accessible English for players, including non-native speakers. Use short sentences, one topic per section, exact UI labels, clear defaults and practical limitations. Move implementation and test detail to development history.
- Keep `README.md` in sync whenever a feature, default, menu label, installation step, or supported game version changes. The introductory paragraph must briefly cover every major feature area; the feature table and quick-start guide provide details.
- Update download links and the displayed beta only after the actual published binaries and checksums are verified. Distinguish tested behavior from experimental or unverified behavior; do not describe retired features as available.
- Preserve the prominent full Windows EXE download and installation guide, with separate DLL and PAK downloads as alternatives. Keep public-facing documentation and menu labels in English.
- Public user-facing versions use semantic versioning: start at `0.9.0-beta.1`, increment the public patch/minor version for feature additions (for example `0.9.1-beta.1`), and the beta identifier for revisions within that version, and use `1.0.0` for the first stable release. Display the same public version in the launcher, in-game menu, README, guide, release title, and recommended installer filename (`WouffTogether-Setup-0.9.0-beta.1.exe`). Retain internal monotonic `DEV-36-xx` identifiers, tags, and byte-identical legacy installer aliases for existing updaters. The V1 update manifest keeps its five-field rows; add a `# WOUFF_PUBLIC_VERSION` comment mapping the build to its public version. Verify both installer hashes before publication.

## UI regression gate

- Reuse the Studio card, state toggle, status row and measured wrap helpers for every new Settings control. Compact keys, reset actions and toggles keep their natural measured widths; never stretch them just to fill a card. Use one page scroll, stable IDs, concise labels and visible feedback only when relevant.
- Test the actual rendered control, not a separate drawing or a numeric layout alone. Before a UI release, inspect the pinned-font ImGui fixture at 1280×720, 2560×1440, 3440×1440 and minimum menu width. Check every click target, wrapped row, long/capture state and text boundary. Add a reusable layout regression on failures. Report when a preview is a headless fixture rather than live gameplay.

## Release channels (owner-approved)

- `release/dev`: default destination for newly built and tested candidates. Publish verified packages as prereleases, update only the Dev manifest and Dev documentation, and never write them to the Public manifest without the owner's explicit instruction naming the build.
- `release/public`: only promote the exact Dev build explicitly approved by w0uFF; `main` mirrors the Public manifest for legacy launchers. Promotion must reuse the already verified GitHub release assets, exact DLL/EXE SHA-256 digests, source commit, and Steam build ID. Never rebuild a promoted package, never force a downgrade, and never silently switch a player's channel.
- The launcher defaults to Public, persists an explicit Dev selection, and updates only from the chosen channel. Dev can be unstable and is opt-in. The repository is public; Dev prereleases are discoverable, not access-restricted.
- Keep beta.7 as the first explicitly approved Public promotion; beta.6 was an internal candidate only. Future releases remain Dev until w0uFF explicitly approves promotion. Do not equate passing CI with owner approval.

