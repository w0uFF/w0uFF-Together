# Repository guidance

- Keep `README.md` in sync whenever a feature, default, menu label, installation step, or supported game version changes. The introductory paragraph must briefly cover every major feature area; the feature table and quick-start guide provide details.
- Update download links and the displayed beta only after the actual published binaries and checksums are verified. Distinguish tested behavior from experimental or unverified behavior; do not describe retired features as available.
- Preserve the prominent full Windows EXE download and installation guide, with separate DLL and PAK downloads as alternatives. Keep public-facing documentation and menu labels in English.
- Use **Beta 36-xx** in all user-facing version labels, including README hyperlink text, release titles and launcher UI. The recommended downloadable installer must be named `WouffTogether-Setup-Beta-36-xx.exe`. Keep a byte-identical `DEV-` alias and existing `dev-` release tags only where required for updater compatibility; direct user-facing links to the Beta filename. Include both checksums in new releases.
