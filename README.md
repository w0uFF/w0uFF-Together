<div align="center">

# w0uFF Together

### Practice. Refine. Race.

**A Windows practice toolkit for Chained Together.**

Record, share and compete against up to 100 configurable 3D ghosts (16 by default), unlock native Race Mode for **1–4 players (solo, 1v1, 2v1 or 2v2)**, and restore classic movement with selectable B-Hop profiles. Practice checkpoints and repeat cuts with Fly, teleport and Free Camera. Track your runs with RTA or IGT and LiveSplit splits, view official Speedrun.com rankings, study movement with input and coordinate HUDs and detailed physics exports, capture the timer and input in independent OBS windows, save custom profiles (with an active-profile configuration marker), reload official maps, share live run activity on Discord, and manage components and updates through the startup launcher.

[![Windows x64](https://img.shields.io/badge/Windows-x64-0078D4?style=flat-square)](https://github.com/w0uFF/w0uFF-Together/releases)
[![DirectX 12](https://img.shields.io/badge/DirectX-12-107C10?style=flat-square)](https://github.com/w0uFF/w0uFF-Together/releases)
[![License](https://img.shields.io/badge/License-GPL--3.0-blue?style=flat-square)](LICENSE)
[![Development](https://img.shields.io/badge/Status-Active%20development-f59e0b?style=flat-square)](https://github.com/w0uFF/w0uFF-Together/releases)

<p align="center">
  <a href="https://github.com/w0uFF/w0uFF-Together/releases/download/dev-37-10/WouffTogether-Setup-0.9.3-beta.8.exe"><img src="docs/download-windows.svg" alt="Download Wouff Together for Windows" width="370"></a>
  &nbsp;
  <a href="#installation"><img src="docs/installation-guide.svg" alt="Open the installation guide" width="250"></a>
</p>

[**Player Guide**](https://github.com/w0uFF/w0uFF-Together/wiki) · [**Troubleshooting**](https://github.com/w0uFF/w0uFF-Together/wiki/Troubleshooting) · [**Manual downloads**](#downloads) · [**Features**](#features) · [**Quick start**](#quick-start) · [**Support**](#support)

</div>

> [!IMPORTANT]
> **Active development.** The mod targets the current Windows Steam build of Chained Together and uses DirectX 12. Public releases are experimental; features shown on the development branch may be newer than the downloadable beta. Use modified gameplay in solo or consensual private practice, not as evidence for an unmodified official leaderboard.

## Downloads

### Recommended download — full Windows setup

**[Download the full installer (.EXE)](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-37-10/WouffTogether-Setup-0.9.3-beta.8.exe)** · 0.9.3-beta.8 · Windows x64 / DirectX 12. The recommended EXE and the legacy updater-compatible EXE are byte-identical. The recommended setup includes the core DLL, startup launcher and optional PAK profiles. Close the game, run Install / Update, then launch from Steam.

### Alternative / manual downloads

**Public beta: [0.9.3-beta.8](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-37-10).** All release assets listed below have been uploaded and checksum-verified.

| File / package | What it does | Download |
| :--- | :--- | :--- |
| **`d3d12.dll`** | Core native Practice Studio: menu, practice tools, timer and visual overlays. Manual installation; does not include the startup launcher or independent PAKs. | [Download DLL](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-37-10/d3d12.dll) |
| **Race Unlock PAK** | Unlocks Race Mode for one to four players (solo, 1v1, 2v1 and 2v2). | [Download Race Unlock PAK](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-37-10/ChainedTogether-Race-1to4-GPT_P.pak) |
| **GPT Strict Revert PAK** | Exact pre-update jump-trace behavior, without map-specific exceptions. | [Download GPT Strict Revert PAK](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-37-10/ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak) |
| **JnkProd (Claude) B-Hop PAK** | Legacy B-Hop with additional collision validation on "The Corporate Ladder" (the new map). Choose one B-Hop PAK, not both. | [Download JnkProd PAK](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-37-10/JnkProd-BHop_P.pak) |
| **`SHA256SUMS.txt`** | Integrity checks for the exact published files. | [Download checksums](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-37-10/SHA256SUMS.txt) |
| **`rebuilt-source.zip`** | Corresponding GPL source for the native public build. | [Download source](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-37-10/rebuilt-source.zip) |

[**View all releases and previous versions →**](https://github.com/w0uFF/w0uFF-Together/releases)

## Features

Click any dashboard tile to open its settings. Each category shows its main controls first, with **Advanced settings** for more options. Use quick profile actions in the header and pause individual mod sections without losing your settings.

| Area | Features |
| :--- | :--- |
| **Race Mode** | Unlock native Race Mode for 1–4 players (solo, 1v1, 2v1, 2v2); custom Race duration and presets in hosted Race and Training Solo Race; Training Solo settings available before character possession (menu access awaiting playtest); optional height minimap visible only during active Race gameplay. |
| **Ghost practice** | Record and race up to 100 configurable personal or imported ghosts (16 by default), with animated 3D characters, live height comparisons and a shareable run library. |
| **Leaderboards** | Official Solo/Duo top 3 on both maps, full filtered rankings and run-video links from Speedrun.com. |
| **Speedrun tools** | Real Time (RTA, default), Game Time (IGT), separate PBs, automatic splits, LiveSplit import/export and adjustable hotkeys. |
| **Training** | Saved positions, repeatable cuts and a native checkpoint browser. |
| **Flight & camera** | Host-controlled Fly in local/private practice; camera-relative flight, adjustable speed; independent Free Camera. |
| **B-Hop** | Vanilla, GPT Strict Revert and JnkProd (Claude) options; profiles are selected before launch and require a restart to change. |
| **HUD** | Local input overlay, coordinates with height in meters, automatic HUD collision avoidance and movable panels; independent OBS-only or shared HUD capture windows. |
| **Character logs** | Detailed physics/position capture and CSV export for studying movement and practice runs. |
| **Settings** | Menu shortcuts (Insert / F1 by default, individually configurable), named JSON configuration profiles with automatic legacy migration, custom hotkeys, saved HUD positions, Ghost preferences and selections, and Detailed Physics capture preferences. Default starts with Ghost recording on; playback and gameplay-assist modules remain off. |

### Ghost practice in detail

- **Record & play:** record your own runs (on by default) and play saved or imported ghosts (off by default). Both options work together.
- **Playback:** select up to your configured limit (1–100, default 16). Solid, translucent or marker-only ghosts; animated climbing, ledge mantles and swimming. Each ghost shows its live height difference (green ahead, red behind). The HUD shows up to 16 ghosts.
- **Library:** import/export `.wghost` files, open the archive folder, select all, or move recordings to Trash with undo. Use **View all ghosts** for the full library. Trash expires after 24 hours. Run details include name, map, peak height, time and RACE/WINGS tags when applicable.
- **Favorites & cleanup:** filter favorites; optional cleanup is off by default. Retention: 1–365 days (default 30). Favorites and selected/profile-selected ghosts are protected. Automatic recording cleanup runs outside gameplay and leaves Exports untouched; Trash has its own 24-hour expiry.

Playback is limited to the matching map, game version and starting position. Official maps and individual Steam Workshop maps remain separate. Compatible older recordings remain playable.

### Ghost recording save filter

- **Save recordings only if:** save every run (default), or require a minimum peak height, duration, either condition or both. The filter is checked when the run ends.
- Peak height is retained after a fall; if map-floor data is unavailable, the filter uses height gained since recording began.
- **Save last short run anyway** keeps the latest skipped attempt. Other recordings remain unchanged. Save your profile to retain the filter.

### Full map reload

A full map reload resets the entire official map and all obstacles, then returns all connected players to the character-selection lobby. Press **Play** to begin a new run.

| Game mode | Button | Behavior |
| :--- | :--- | :--- |
| Solo / Online | **Reset Game** | Full map reload |
| Race | **Restart Race** | Full map reload; keeps the custom race duration. |
| Lava | **Retry** (Game Over) | Full map reload; replaces the original Retry behavior. |
| Local Co-op | **Reset Game** | Original game reset; unchanged. |

The host starts the full map reload. The mod restores mode, character, cosmetics, teams and player identities where possible. Ghosts save according to your filter; the timer and recording start with the next run.

In **Settings → Full map reload**, choose the full map reload or the original game reset. Both official maps are supported. Remove any old standalone Full Reset PAK; keep your Race/B-Hop PAKs.

### Speedrun & LiveSplit

- **Enable timer / Enable splits / Enable AutoSplit:** three separate controls. AutoSplit is on by default; manual splits remain available when it is off.
- **Timing method:** choose Real Time (RTA, default) or Game Time (IGT). RTA uses a monotonic clock; IGT follows the native game timer. Changes apply to the next attempt. Reset returns the timer to zero. **Save both timing methods** is ON by default; histories and comparisons remain separate.
- **Final results:** the timer displays Game Time (IGT) and Real Time (RTA). Both freeze at the finish. RTA includes Alt-Tab time and is unavailable if the native start was missed. IGT records remain separate.
- **Split plans:** choose either official map in the lobby; import, load, save or export plans even with the HUD disabled. Maps keep separate plans and history. Imported names can match automatic gates; import matching is a separate setting.
- **Live comparison:** green when ahead of the PB, red when behind, neutral when equal. Gold marks a best segment; the HUD shows numeric deltas, previous segment, sum of best and best possible time. Fly and manual teleport counts appear on the HUD and remain visible at the finish. Native Race teleports are excluded. Assisted runs do not set new clean split records.
- **Auto-save split times** is on by default. Attempts and best times persist even after reset or with the HUD hidden. Disable it for manual saving via **Save local plan**.
- **LiveSplit import/export:** preserves separate Game Time and Real Time comparisons. RTA-only files compare against RTA; IGT records compare against IGT. Export lets you choose the filename and location in Windows; linked .lss files stay read-only.
- **Clear timing history:** choose the first map (Hell To Heaven), The Corporate Ladder or both. Confirmation is required; the previous plan is backed up. Routes, checkpoints and linked .lss files stay intact.

### Discord Rich Presence

Enabled by default; disable in **Settings → Discord Rich Presence**. Shows the map on its own line, then mode, player count, status (Training, Flying or Wings), current height, peak height and elapsed run time. Previously disabled settings stay off. Uses the local Discord client; no external server, account login or player names.

### LiveSplit profile integration

External installers can configure the named profile JSON with top-level keys, for example:

```json
{
  "splits_path": "C:\\Users\\runner\\Documents\\LiveSplits\\ChainedTogetherAny.lss",
  "splits_map": "L_Game02",
  "splits_match_legacy": false,
  "splits_auto_save": true
}
```

Add these fields to an existing profile. Use `L_Game02` for Hell To Heaven or `L_ReturnToHell_P` for The Corporate Ladder. Set `splits_match_legacy` to true to match original-map gates; `splits_match_corporate` defaults to true. Linked files load on the matching map and retain comparisons when segment names match.

**The Corporate Ladder:** 11 native checkpoint rules with bypass detection. **Lightbringer** auto-splits at the game's native finish signal when AutoSplit is enabled and all preceding splits are complete. Import the matching .lss or use **Load map reference gates**. ASL scripts are not executed.

### Settings profiles

Each named configuration is saved in `ReturnOfModding/Profiles/<name>.json`, with readable, separated category keys. Existing profiles migrate automatically without deleting the original configuration files. Use **Open profiles folder** in Settings to locate or copy profiles while the game is closed.


## Installation

### Option A — Full setup (recommended)

[**Download Wouff Together 0.9.3-beta.8 (.EXE)**](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-37-10/WouffTogether-Setup-0.9.3-beta.8.exe) · [SHA-256 checksums](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-37-10/SHA256SUMS.txt)

1. Close Chained Together and run the [setup EXE](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-37-10/WouffTogether-Setup-0.9.3-beta.8.exe).
2. Run **Install / Update**. The installer locates Steam and the game, verifies its payload, preserves known previous files and configures the startup selector. Steam may close and reopen to apply the launch option.
3. Start Chained Together from Steam. The selector opens before the game and lets you choose the **DLL**, B-Hop profile and Race Unlock independently.
4. Choose **Play**. Press **Insert or F1** in-game to open Practice Studio by default. Go to **Settings → Menu shortcuts** to change either key.

**Vanilla (all off)** selects no managed mod DLL or optional PAKs, while preserving your configuration and recordings. **Full (GPT B-Hop)** and **Full (Claude B-Hop)** select the DLL, Race Unlock and the corresponding B-Hop profile. You can edit any selection before clicking Play. Disable only the DLL if you want to play with the standalone Race or B-Hop PAKs. The launcher includes **Check for updates** with a visible status. **Skip game intro** is ON by default; original startup videos are restored on exit. Launcher repair backs up an incomplete installation and recreates it with your confirmation. Three distinct verified DLL backups are retained. Choose **Public** (default, owner-approved releases) or **Dev** (test builds); your explicit selection is remembered. Existing installations receive the new launcher through the usual update, without manually downloading another EXE. The selector opens each Steam launch. Select a compatible build; do not install a DLL intended for another game patch. The launcher checks for compatible updates and lets you choose **Update** or **Keep this version**. Current supported Steam build: 27499314.

### Option B — DLL only

1. Close the game.
2. Download [`d3d12.dll`](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-37-10/d3d12.dll) and [`SHA256SUMS.txt`](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-37-10/SHA256SUMS.txt).
3. In Steam, open **Chained Together → Properties → Installed Files → Browse**.
4. Open `ChainedTogether\Binaries\Win64` inside the installation directory. Back up any existing DLL of the same name before copying the downloaded file.
5. Launch with the Steam launch option `-dx12` and press **Insert or F1**.

```text
Steam library\steamapps\common\ChainedTogether\
  ChainedTogether\
    Binaries\Win64\d3d12.dll
    Content\Paks\
```

With PowerShell in the DLL folder, check the exact SHA-256 against the release's checksum file:

```powershell
Get-FileHash -LiteralPath .\d3d12.dll -Algorithm SHA256
```

A matching hash verifies integrity, not trustworthiness. Do not ignore a security warning without investigating it.

### Option C — Optional PAKs only

Choose the component you want:

- [Race Unlock PAK](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-37-10/ChainedTogether-Race-1to4-GPT_P.pak)
- [GPT Strict Revert B-Hop PAK](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-37-10/ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak)
- [JnkProd (Claude) B-Hop PAK](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-37-10/JnkProd-BHop_P.pak)

Close the game, place the selected published `*_P.pak` under `ChainedTogether\Content\Paks`, and restart. Race and B-Hop are independent components. Install **only one** B-Hop variant at a time; Vanilla means no B-Hop override. The PAKs do not provide the native Practice Studio menu. Do not mix unknown or mismatched PAK versions.

### Which B-Hop profile should I choose?

Both fixes aim to restore pre-update bunny hopping, but they handle jump collision detection differently.

| Profile | How it works | When to choose it |
| :--- | :--- | :--- |
| **Vanilla** | Uses the current game's jump-trace rules, including blocking-hit and initial-overlap checks. | To keep the game's current movement unchanged. |
| **GPT Strict Revert** | Restores the historical `JumpTraceHits` logic exactly: a contact is accepted based on the upward impact normal exceeding `MaxWalkableSlope`. Removes the newer blocking-hit and initial-overlap conditions, without any map-specific exception. It does not change jump force, pads, wings or input. | To practice the original B-Hop behavior as faithfully as possible, including on the new map. |
| **JnkProd (Claude)** | Restores the historical slope-based logic, but adds a special case for The Corporate Ladder (`L_ReturnToHell_P`): it checks blocking contact, and for an initial overlap performs an additional downward sphere trace and validates the resulting surface normal. | To try the alternative approach with extra collision validation tailored to the new map. |

The distinction is verified from the two published PAKs' Blueprint logic. Neither profile is guaranteed to be faster or identical on every surface; test both on the same route if you want to compare their behavior. The game update also changed map geometry, so restoring the historical jump rule alone cannot guarantee identical movement everywhere.

With the full installer, select your preferred B-Hop profile before launching the game. With standalone PAKs, keep exactly one B-Hop variant installed and restart the game when switching. Race Unlock is independent and can be used alongside either profile. Use modified gameplay in private practice and follow the relevant speedrun category rules.

## Quick start

See the [Player Guide](https://github.com/w0uFF/w0uFF-Together/wiki) for controls, settings and troubleshooting.

| I want to… | Where to go |
| :--- | :--- |
| Practice a difficult jump | **Training** → Checkpoint Browser / save and recall a position |
| Fly or capture a cinematic view | **Training** → Flight; Free Camera under Advanced settings → Flight |
| See my inputs or coordinates | **HUD** → Input overlay / Coordinates |
| Run a private race | **Race** → Race duration / Race HUD; select Race Mode in the game (Host a Game or Training mode (solo)) |
| Track my speedrun time | **Speedrun** → Enable timer; optional splits and AutoSplit |
| Race against a recorded attempt | **Ghosts** → **Record each run** to save your attempt and **Play selected ghosts** to race selected ghosts before GO. Both can be enabled simultaneously; automatic best selection is optional. |
| Save my configuration | **Profiles** → create, load or save a named JSON profile; **Open profiles folder** |
| Skip saving short attempts | **Ghosts → Advanced settings → Recording & appearance** → Save recordings only if (save every run by default) |
| Protect or clean old recordings | **Ghosts** → Favorites; automatic cleanup (off by default) under Advanced settings |
| Analyze movement | **Training → Advanced settings → Character logs** → record Detailed Physics and export the capture |

### Default controls

| Key | Action |
| :--- | :--- |
| `Insert` or `F1` | Toggle Practice Studio menu (change in **Settings → Menu shortcuts**) |
| `N` | Fly toggle / hold, when enabled |
| `F7` | Free Camera, when enabled |
| `W A S D` | Camera-relative flight movement |
| `Space` / `Ctrl` | Ascend / descend in Fly |
| `Shift` | Temporary Fly speed boost |
| Mouse wheel | Adjust Fly base speed when enabled |
| `F8` | Repeat chosen practice cut |

Bindings and settings can vary with the installed version or saved profiles. Check the in-game menu before using an action. Open the mod menu to move supported HUDs with the mouse; panels reposition automatically when their displayed areas would overlap. Coordinates includes a compact H (height in meters).

### Recording in OBS

Open the **HUD** settings and choose **Display → OBS only** for the Timer or Input overlay to keep that HUD out of your game while showing it in a separate desktop window. **Both** displays it in the game and desktop window; **In game** keeps the original HUD and **Off** disables it.

In OBS, add **Window Capture**, then choose **Wouff Together - Timer and Splits** or **Wouff Together - Input Overlay**. Resize or move the desktop windows normally. Use the Windows 10 capture method if they are behind the game, and keep the windows open rather than minimized. Green screen + an OBS Chroma Key filter is the fallback if the experimental transparent mode is not captured correctly.

For the original in-game HUD, enable **Capture third-party overlays (such as Steam)** in OBS **Game Capture** properties when necessary. See the [OBS stream window guide](docs/OBS_STREAM_WINDOWS.md) for details.

## Support

Found a bug? [Open an issue](https://github.com/w0uFF/w0uFF-Together/issues) with the mod version shown in the menu, your game build, game mode, steps to reproduce and a screenshot or relevant log. Or contact w0uff on Discord. The [development history](docs/DEVELOPMENT_HISTORY.md) contains technical checks and release notes.

## Credits & license

w0uFF Together is an independently branded adaptation of [UnchainedTogether](https://github.com/xiaoxiao921/UnchainedTogether) by [xiaoxiao921](https://github.com/xiaoxiao921), extended by **w0uFF**, with **ChatGPT** contributing to development, research, testing and documentation. The alternative B-Hop approach is credited to **JnkProd (Claude)**.

The native code is distributed under [GPL-3.0](LICENSE); see [NOTICE](NOTICE.md) for attribution. Third-party components retain their own licenses. Corresponding source accompanies public native releases. [Historical corresponding source and release metadata](https://github.com/w0uFF/w0uFF-Together/releases/tag/historical-source-archive). Chained Together and its original game assets belong to their respective rights holders. This project is unofficial and is not affiliated with the game developer.


[JSON configuration and external tool launch](docs/JSON_CONFIGURATION.md).
