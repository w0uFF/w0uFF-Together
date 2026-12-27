# Publish the GitHub Wiki (owner only)

The player guide can already be read [here](Home.md). The native GitHub Wiki is a separate Git repository and requires an initial page created in GitHub.

1. Sign in to GitHub as a repository maintainer.
2. Open the [Wiki](https://github.com/w0uFF/w0uFF-Together/wiki) and click **Create the first page**. Set its title to **Home** and body to exactly:
   ```
   <!-- WOUFF-WIKI-INITIAL-PAGE -->
   ```
   Save the page. If the Wiki already exists, do not delete or change it just to use this publisher.
3. Download these two files from the same directory into one folder:
   - [Publish-Wiki.bat](Publish-Wiki.bat)
   - [Publish-Wiki.ps1](Publish-Wiki.ps1)
4. With Git for Windows and its credential helper installed, double-click **Publish-Wiki.bat**. Git may prompt for its own sign-in. Never enter a token into this script.
5. Read the displayed plan and type the requested confirmation. The script publishes only the pinned player pages to the Wiki. It never force-pushes, deletes Wiki pages or writes to the main project repository.

The publisher replaces **Home** only if it is empty or contains exactly the placeholder above, and only after explicit confirmation. An existing page with different content aborts the entire publication. Unrelated pages remain untouched. Existing identical pages are skipped.

The BAT uses a process-only PowerShell execution policy. It does not change Windows settings. Inspect the scripts before running them; if an organization blocks them, follow its approved procedure.

Once verified, open the [published Wiki](https://github.com/w0uFF/w0uFF-Together/wiki).
