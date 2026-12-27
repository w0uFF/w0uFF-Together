# Publish the GitHub Wiki (owner only)

The player guide can already be read [here](Home.md). The native GitHub Wiki is a separate Git repository and requires an initial page created in GitHub.

1. Sign in to GitHub as a repository maintainer.
2. Open the [Wiki](https://github.com/w0uFF/w0uFF-Together/wiki). If it is empty, click **Create the first page** and save **Home** with its default welcome text. If the Wiki already exists, do not delete or change it to use this publisher.
3. [Download Publish-Wiki.bat](https://github.com/w0uFF/w0uFF-Together/raw/refs/heads/docs/player-wiki/docs/wiki/Publish-Wiki.bat), then inspect and double-click it. Git for Windows and its credential helper are required. Git may prompt for its own sign-in; never enter a token into this script. The BAT includes the [PowerShell publisher](Publish-Wiki.ps1).
4. Read the displayed plan and type the requested confirmation. The script publishes only the pinned player pages to the Wiki. It never force-pushes, deletes Wiki pages or writes to the main project repository.

The publisher replaces **Home** only if it is empty, contains the exact default GitHub welcome text, or contains the approved placeholder, and only after explicit confirmation. An existing page with different content aborts the entire publication. Unrelated pages remain untouched. Existing identical pages are skipped.

The BAT uses a process-only PowerShell execution policy. It does not change Windows settings. Inspect the scripts before running them; if an organization blocks them, follow its approved procedure.

Once verified, open the [published Wiki](https://github.com/w0uFF/w0uFF-Together/wiki).
