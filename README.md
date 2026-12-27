<div align="center">

# w0uFF Together

### Practice. Refine. Race.

**A Windows practice toolkit for Chained Together.**

Record, share and compete against up to 100 configurable 3D ghosts (16 by default), unlock native Race Mode for **1–4 players (solo, 1v1, 2v1 or 2v2)**, and restore classic movement with selectable B-Hop profiles. Practice checkpoints and repeat cuts with Fly, teleport and Free Camera. Track your runs with a synchronized timer and LiveSplit splits, study movement with input and coordinate HUDs and detailed physics exports, save custom profiles, and manage components and updates through the startup launcher.

[![Windows x64](https://img.shields.io/badge/Windows-x64-0078D4?style=flat-square)](https://github.com/w0uFF/w0uFF-Together/releases)
[![DirectX 12](https://img.shields.io/badge/DirectX-12-107C10?style=flat-square)](https://github.com/w0uFF/w0uFF-Together/releases)
[![License](https://img.shields.io/badge/License-GPL--3.0-blue?style=flat-square)](LICENSE)
[![Development](https://img.shields.io/badge/Status-Active%20development-f59e0b?style=flat-square)](https://github.com/w0uFF/w0uFF-Together/releases)

<p align="center">
  <a href="https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-89/WouffTogether-Setup-0.9.2-beta.11.exe"><img src="docs/download-windows.svg" alt="Download Wouff Together for Windows" width="370"></a>
  &nbsp;
  <a href="#installation"><img src="docs/installation-guide.svg" alt="Open the installation guide" width="250"></a>
</p>

[**Manual downloads**](#downloads) · [**Features**](#features) · [**Quick start**](#quick-start) · [**Support**](#support)

</div>

> [!IMPORTANT]
> **Active development.** The mod targets the current Windows Steam build of Chained Together and uses DirectX 12. Public releases are experimental; features shown on the development branch may be newer than the downloadable beta. Use modified gameplay in solo or consensual private practice, not as evidence for an unmodified official leaderboard.

## Downloads

### Recommended download — full Windows setup

**[Download the full installer (.EXE)](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-89/WouffTogether-Setup-0.9.2-beta.11.exe)** · 0.9.2-beta.11 · Windows x64 / DirectX 12. The recommended EXE and the legacy updater-compatible EXE are byte-identical. The recommended setup includes the core DLL, startup launcher and optional PAK profiles. Close the game, run Install / Update, then launch from Steam.

### Alternative / manual downloads

**Public beta: [0.9.2-beta.11](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-89).** All release assets listed below have been uploaded and checksum-verified.

| File / package | What it does | Download |
| :--- | :--- | :--- |
| **`d3d12.dll`** | Core native Practice Studio: menu, practice tools, timer and visual overlays. Manual installation; does not include the startup launcher or independent PAKs. | [Download DLL](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-89/d3d12.dll) |
| **Race Unlock PAK** | Unlocks Race Mode for one to four players (solo, 1v1, 2v1 and 2v2). | [Download Race Unlock PAK](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-89/ChainedTogether-Race-1to4-GPT_P.pak) |
| **GPT Strict Revert PAK** | Exact pre-update jump-trace behavior, without map-specific exceptions. | [Download GPT Strict Revert PAK](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-89/ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak) |
| **JnkProd (Claude) B-Hop PAK** | Legacy B-Hop with additional collision validation on "The Corporate Ladder" (the new map). Choose one B-Hop PAK, not both. | [Download JnkProd PAK](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-89/JnkProd-BHop_P.pak) |
| **`SHA256SUMS.txt`** | Integrity checks for the exact published files. | [Download checksums](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-89/SHA256SUMS.txt) |
| **`rebuilt-source.zip`** | Corresponding GPL source for the native public build. | [Download source](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-89/rebuilt-source.zip) |

[**View all releases and previous versions →**](https://github.com/w0uFF/w0uFF-Together/releases)

## Features

The following describes **0.9.2-beta.11**. The Ghost library now supports an optional minimum height or duration for saved recordings, favorites and automatic cleanup. Named profiles use individual JSON files. The DirectX 12 GUI uses the game's backbuffer format and caps fully opaque GUI colors at alpha 254 for AMD compatibility; AMD in-game verification is pending. See the release notes for verified checks.

| Area | Features |
| :--- | :--- |
| **Race Mode** | Unlock native Race Mode for 1–4 players (solo, 1v1, 2v1, 2v2); adjustable countdown in hosted Race and Training Solo Race; Training Solo settings available before character possession (menu access awaiting playtest); optional height minimap visible only during active Race gameplay. |
| **Ghost practice** | Record and race up to 100 configurable personal or imported ghosts (16 by default), with animated 3D characters, live height comparisons and a shareable run library. |
| **Speedrun tools** | Independent real-time stopwatch synchronized to the native start, optional map-specific automatic splits, separate game timer comparison, LiveSplit import/export and adjustable hotkeys. |
| **Training** | Saved positions, repeatable cuts and a native checkpoint browser. |
| **Flight & camera** | Host-controlled Fly in local/private practice; camera-relative flight, adjustable speed; independent Free Camera. |
| **B-Hop** | Vanilla, GPT Strict Revert and JnkProd (Claude) options; profiles are selected before launch and require a restart to change. |
| **HUD** | Local input overlay, coordinates with height in meters, automatic HUD collision avoidance and movable panels; OBS capture support. |
| **Character logs** | Detailed physics/position capture and CSV export for studying movement and practice runs. |
| **Settings** | Named JSON configuration profiles with automatic legacy migration, custom hotkeys, saved HUD positions, Ghost preferences and selections, and Detailed Physics capture preferences. Default starts with Ghost recording on; playback and gameplay-assist modules remain off. |

### Ghost practice in detail

- **Record and race:** record your own attempt while competing against a previous run. **Enable Record Ghost** is on by default; **Enable Play Ghost** is off. Both can run at the same time.
- **Choose your opponents:** select saved ghosts, including imported `.wghost` files. One adjustable Max simultaneous ghosts setting (16 by default, up to 100) limits manual and automatic playback.
- **Compare in real time:** each ghost has its own color and live height difference. Green means you're ahead; red means you're behind.
- **See your ghosts in 3D:** animated characters with translucent or solid appearance in solo or hosted practice, or a simplified marker if you prefer. New recordings distinguish ladder climbing, short and tall ledge mantles, and swimming, and capture native mantle animation phase when available. Surface swimming and diving use distinct native animations; new swim recordings include the character mesh origin offset to improve placement in water. Older archives remain playable, with estimated animation timing and swim selection where necessary. Playback uses compatible loaded animations. Native 3D labels follow the model, with an outlined screen-space fallback behind detected obstacles and while the ghost or viewer is swimming. Existing recordings do not need to be recreated for the label change.
- **Share and manage runs:** import `.wghost` files or export selected recordings from the lobby. Export selects the original files in Explorer without creating duplicates or opening a modal game dialog. **Open archive folder** gives direct access to local recordings. Move unwanted ghosts to Trash and undo the last removal. Each run shows the player's name, map, maximum height and time, with RACE and WINGS tags when applicable.

- **Favorites and optional cleanup:** mark important recordings as favorites and filter the library to show them. Automatic cleanup is off by default; enable it only after protecting important recordings. Set a retention period of 1–365 days (default 30). Favorites and currently selected or profile-selected ghosts are protected. Cleanup runs outside gameplay and leaves existing Exports and Trash folders untouched.

Ghosts play only on the matching map, game version and starting position. Official maps and individual Steam Workshop maps are kept separate.

### Full Reset (experimental)

In the native pause menu, **Reset Game** reloads the entire official map, ending the current attempt and returning the connected players to the character-selection lobby. Press the game's normal **Play** button to start a new run. All level cycles reload; the DLL attempts to restore validated mode, character, clothes, chains, teams and player identities. In **Settings → Full reset**, select Original game reset or Reload full map and return to lobby. The host initiates the action; clients follow native session travel. In Race, use the native Restart Race button; it runs the same reset lifecycle, preserving the Race duration. In Lava, Retry uses this same full reset on supported official maps; Local Co-op retains the original game reset. The old attempt's ghost is finalized according to your save filter, and the next attempt's timer and automatic ghost recording wait for the game's start.

This beta supports the two official maps. In-game verification (solo and hosted multiplayer) is required. Remove previously installed experimental standalone Full Reset PAKs before testing; do not remove your chosen standard Race/B-Hop PAKs.

The archive list supports **Select all** for bulk export and reversible deletion; playback uses the first compatible selected ghosts up to your configurable Max simultaneous ghosts limit (1–100, default 16). A replay memory budget protects the game, and the compact comparison HUD displays up to 16 cards.

### Ghost recording save filter

Use **Save recordings only if** in the Ghosts menu to save every run (default), set a minimum peak height in metres, a minimum duration in minutes, or require either or both conditions. The filter is checked at the end of the run. A fall after reaching the required peak height still qualifies. If the map floor is unavailable, the height threshold uses gain from the recording start. Short runs that do not qualify are not written to disk; **Save last short run anyway** can retain the latest skipped attempt manually. Existing archives and imports are unaffected. Save your profile to retain the filter.

### LiveSplit and automatic timing saves

**Enable timer**, **Enable splits**, and **Enable AutoSplit** are grouped at the top. AutoSplit controls automatic gates without disabling manual splitting or modifying timing history; it is enabled by default. Import matching remains a separate setting. The redesigned **Speedrun** page puts Run controls first (Start, Split, Stop, Reset). The timer still starts automatically with the native game, passes automatically configured gates, and stops at the last split. Reset returns the clock to zero until the next native or manual start. Choose either official map in the lobby's Split plan section, without starting a game. Import, Load, Save and Export are directly available even if the split HUD is disabled. Switching maps preserves each map's draft; imports save the selected map's local plan by default. Manual controls are locked during active attempts with an explanatory status. The comparison table, attempt count, PB and sum of best precede the collapsible route editor, shortcuts and HUD settings. The HUD continuously displays the next PB target and updates the live delta when the segment starts losing time. Green and red distinguish pace, gold highlights improved segments, and blue marks a new PB. The reference PB is frozen at the start of the attempt so winning deltas stay visible after completion. Between gates, the target countdown is not a measurement of spatial progress. Native IGT is shown separately as a whole-second observation without a misleading RTA-versus-IGT delta. Split deltas appear only when PB comparison data exists. The HUD uses a bounded per-route name column width to keep long checkpoint names readable. Corporate Ladder uses concise route labels, ending with Lightbringer. Legacy names are recognized automatically without changing checkpoint gates or timing history. Clear timing history first offers Original map, The Corporate Ladder or Both maps, then a separate confirmation; each affected plan is backed up and linked LiveSplit files remain read-only. Discord Rich Presence is enabled by default without a first-launch popup; explicitly disabled settings remain disabled. It sends map/mode, player count, current height, run peak, timer and training flag over the local Discord client IPC; no accounts, player names, join secrets or third-party server are used. Disable anytime in Settings/Config.

Auto-save split times is on by default. Imported plans, attempts, best segments and completed personal-best times are saved even when the run is reset or the timer HUD is hidden. Disable the option in Speedrun to stop automatic writes; Save local plan remains available. Import selects a local LiveSplit file asynchronously. A linked file is read-only: the mod saves its own comparisons under practice_splits.

Export LiveSplit opens the native Save As dialog outside the game render thread, allowing a custom filename and location. The exporter writes the selected file atomically and asks before overwriting. **Clear timing history** resets the selected map's attempt count, PB and best segment times without removing the route or its gates. It saves the reset explicitly (even with auto-save off), keeps a backup of the previous saved plan, and prevents old comparisons from a linked file being restored on restart. The linked .lss file is not changed.

External installers can configure the named profile JSON with top-level keys, for example:

```json
{
  "splits_path": "C:\\Users\\runner\\Documents\\LiveSplits\\ChainedTogetherAny.lss",
  "splits_map": "L_Game02",
  "splits_match_legacy": false,
  "splits_auto_save": true
}
```

These are additive fields within an existing complete profile, not a standalone profile. Use L_Game02 for the original map or L_ReturnToHell_P for The Corporate Ladder. Set splits_match_legacy to true for recognized original-map automatic gates. For The Corporate Ladder, set splits_map to L_ReturnToHell_P; splits_match_corporate is true by default and maps recognized names automatically. Linked files load for the matching map, and saved comparisons are retained when the ordered segment names match.

**The Corporate Ladder autosplits:** The native reference contains 11 positional checkpoint rules from the supplied December 17, 2026 reference plus an experimental Finish event. Checkpoints use horizontal distance, a height tolerance, and a bypass-height fallback. Import the Corporate Ladder .lss or select Load map reference gates. The DLL understands the map-specific LiveSplit game title, but never executes ASL scripts. The source's Finish event was explicitly unverified; use manual Split if necessary. Timing uses the mod's independent RTA clock, not the ASL's whole-second GameTime.

### Settings profiles

Each named configuration is saved in `ReturnOfModding/Profiles/<name>.json`, with readable, separated category keys. Existing profiles migrate automatically without deleting the original configuration files. Use **Open profiles folder** in Settings/Config to locate or copy profiles while the game is closed.


## Installation

### Option A — Full setup (recommended)

[**Download Wouff Together 0.9.2-beta.11 (.EXE)**](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-89/WouffTogether-Setup-0.9.2-beta.11.exe) · [SHA-256 checksums](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-89/SHA256SUMS.txt)

1. Close Chained Together and run the [setup EXE](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-89/WouffTogether-Setup-0.9.2-beta.11.exe).
2. Run **Install / Update**. The installer locates Steam and the game, verifies its payload, preserves known previous files and configures the startup selector. Steam may close and reopen to apply the launch option.
3. Start Chained Together from Steam. The selector opens before the game and lets you choose the **DLL**, B-Hop profile and Race Unlock independently.
4. Choose **Play**. Press **Insert** in-game to open Practice Studio.

**Vanilla (all off)** selects no managed mod DLL or optional PAKs, while preserving your configuration and recordings. **Full (GPT B-Hop)** and **Full (Claude B-Hop)** select the DLL, Race Unlock and the corresponding B-Hop profile. You can edit any selection before clicking Play. Disable only the DLL if you want to play with the standalone Race or B-Hop PAKs. The launcher includes **Check for updates** with a visible status. Choose **Public** (default, owner-approved releases) or **Dev** (test builds); your explicit selection is remembered. Existing installations receive the new launcher through the usual update, without manually downloading another EXE. The selector opens each Steam launch. Select a compatible build; do not install a DLL intended for another game patch. The launcher checks for compatible updates and lets you choose **Update** or **Keep this version**. Current supported Steam build: 27499314.

### Option B — DLL only

1. Close the game.
2. Download [`d3d12.dll`](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-89/d3d12.dll) and [`SHA256SUMS.txt`](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-89/SHA256SUMS.txt).
3. In Steam, open **Chained Together → Properties → Installed Files → Browse**.
4. Open `ChainedTogether\Binaries\Win64` inside the installation directory. Back up any existing DLL of the same name before copying the downloaded file.
5. Launch with the Steam launch option `-dx12` and press **Insert**.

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

- [Race Unlock PAK](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-89/ChainedTogether-Race-1to4-GPT_P.pak)
- [GPT Strict Revert B-Hop PAK](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-89/ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak)
- [JnkProd (Claude) B-Hop PAK](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-89/JnkProd-BHop_P.pak)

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

| I want to… | Where to go |
| :--- | :--- |
| Practice a difficult jump | **Training** → Checkpoint Browser / save and recall a position |
| Fly or capture a cinematic view | **Flight** → Enable Fly / Free Camera |
| See my inputs or coordinates | **HUD** → Enable Input Overlay / Coordinates HUD |
| Run a private race | **Race** → Countdown and Height Map; select Race Mode in the game (Host a Game or Training mode (solo)) |
| Start a personal stopwatch | **Speedrun** → Enable Practice Timer; optional map splits |
| Race against a recorded attempt | **Ghosts** → check **Enable Record Ghost** to save your attempt and **Enable Play Ghost** to race selected ghosts before GO. Both can be enabled simultaneously; automatic best selection is optional. |
| Save my configuration | **Settings/Config** → create, load or save a named JSON profile; **Open profiles folder** |
| Skip saving short attempts | **Ghosts** → Save recordings only if (off by default) |
| Protect or clean old recordings | **Ghosts** → Favorite / Favorites only / Automatically clean old ghosts (off by default) |
| Analyze movement | **Character Logs** → record Detailed Physics and export the capture |

### Default controls

| Key | Action |
| :--- | :--- |
| `Insert` | Toggle Practice Studio menu |
| `N` | Fly toggle / hold, when enabled |
| `F7` | Free Camera, when enabled |
| `W A S D` | Camera-relative flight movement |
| `Space` / `Ctrl` | Ascend / descend in Fly |
| `Shift` | Temporary Fly speed boost |
| Mouse wheel | Adjust Fly base speed when enabled |
| `F8` | Repeat chosen practice cut |

Bindings and settings can vary with the installed version or saved profiles. Check the in-game menu before using an action. Open the mod menu to move supported HUDs with the mouse; panels reposition automatically when their displayed areas would overlap. Coordinates includes a compact H (height in meters).

### Recording in OBS

Open the properties of **Game Capture** and enable **Capture third-party overlays (such as Steam)** if the HUDs are missing from your recording.

## Support

Found a bug? [Open an issue](https://github.com/w0uFF/w0uFF-Together/issues) with the mod version shown in the menu, your game build, game mode, steps to reproduce and a screenshot or relevant log. The [development history](docs/DEVELOPMENT_HISTORY.md) contains technical checks and release notes.

The separate [Godot Practice Lab](https://github.com/w0uFF/w0uFF-Together/tree/dev/godot-practice-simulator/godot) is a paused research project and is not required for this mod.

## Credits & license

w0uFF Together is an independently branded adaptation of [UnchainedTogether](https://github.com/xiaoxiao921/UnchainedTogether) by [xiaoxiao921](https://github.com/xiaoxiao921), extended by **w0uFF**, with **ChatGPT** contributing to development, research, testing and documentation. The alternative B-Hop approach is credited to **JnkProd (Claude)**.

The native code is distributed under [GPL-3.0](LICENSE); see [NOTICE](NOTICE.md) for attribution. Third-party components retain their own licenses. Corresponding source accompanies public native releases. Chained Together and its original game assets belong to their respective rights holders. This project is unofficial and is not affiliated with the game developer.
