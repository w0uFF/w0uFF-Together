# w0uFF Together

**An updated and expanded version of [UnchainedTogether](https://github.com/xiaoxiao921/UnchainedTogether) by [xiaoxiao921](https://github.com/xiaoxiao921), with new features and improvements for Chained Together.**

w0uFF Together includes a **Practice Studio** for practicing cuts, moving around the map and unlocking Race mode for 1 to 4 players.

**Platform:** Windows x64 · DirectX 12

> [!IMPORTANT]
> This mod is in active development. Native Race mode is playable, including the user-tested solo races, 1v1 races and custom countdown. Experimental features and modified B-Hop Race compatibility remain under development.

## Installation

1. **Download `d3d12.dll`** from the [current native development release (DEV-36-26)](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-26).  
   **Direct download (dev-36-26):** [d3d12.dll](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-26/d3d12.dll)
2. Open your Chained Together game folder:
   ```text
   Steam\steamapps\common\ChainedTogether\ChainedTogether\Binaries\Win64
   ```
   In Steam, you can find the game directory via **Chained Together → Properties → Installed Files → Browse**.
3. **Copy `d3d12.dll` into the `Win64` folder.** If the file already exists, back it up before replacing it.

   Completely close the game before replacing the DLL. In PowerShell opened in that exact `Win64` folder, run `Get-FileHash -LiteralPath .\d3d12.dll -Algorithm SHA256` and compare it with the release's `SHA256SUMS.txt`. After launching, verify the `DEV-...` identifier in Wouff Together. A matching checksum confirms file integrity, not a reason to ignore a security warning.
4. Launch the game with dx12 through Steam.
5. Press **`INSERT`** in-game to open the w0uFF Together menu.

> [!NOTE]
> Close the game before replacing the DLL. Previous builds remain available from the [Releases page](https://github.com/w0uFF/w0uFF-Together/releases).

## Features

- **Practice / checkpoints:** Save positions and teleport back to practice difficult cuts. In Training, open the Checkpoint Browser to search native rescue points and choose a destination. Explicit checkpoint browser clicks do not require arming the checkpoint hotkeys.
- **Fly mode:** Enable Fly in Flight, choose Toggle or Hold, then use **`N`** by default. Camera-relative movement, adjustable speed (quick slider 100–3,000 cm/s; custom numeric field 100–100,000 cm/s), **`Space`** up / **`Ctrl`** down, mouse-wheel speed. Host-owned character only in local or private practice, including Race practice. Non-host activation is blocked. Shift temporarily multiplies Fly speed by 1.5 without changing the configured base speed. Modified practice runs are not official records.
- **Free camera and visuals:** Free Camera has its own Flight toggle and default **`F7`** shortcut, with a binding conflict guard. Visuals contains Hitbox Debug and Coordinates HUD toggles.
- **Race:** Private 1–4 player races use the native game scoring, countdown and end screen. Select the Race startup profile if needed for smaller multiplayer lobbies. DEV-36-26 adds a native **Solo Mode → Race Mode** candidate; direct solo launch still needs in-game validation.
- The previous custom "05 1v1 Lobby" staging tab (experimental Steam P2P handshake) has been removed; its diagnostics now live under **Settings → Runtime diagnostics**.

- **B-Hop profiles:** Vanilla, GPT Strict Revert and JnkProd (Claude). Use the startup selector with the private profile support kit, or B-Hop → Apply & Restart. Remember My Choice skips the selector, and Show Launcher on Next Launch reopens it. Steam Play integration requires a one-time launch option and real Steam verification. Live profile switching is not implemented.
- **Personal Ghost Practice:** Prepare **Record next run + ghosts** or **Play ghosts next run** before starting. Compare up to ten compatible saved local runs as visual markers, matched to the actual map and start position.
- **Speedrun:** Independent stopwatch synchronized to the native start, including Race countdown. Optional automatic map-specific positional splits, personal comparisons and LiveSplit import/export.
- **Settings profiles:** Load Default or Speedrun Training, save your own named settings, and choose a profile to restore at startup.
- **Visuals:** Optional input overlay and customizable HUD positioning. In OBS Game Capture properties, enable **Capture third-party overlays (such as Steam)** to include Wouff Together HUDs in recordings.

Features may vary by release. Read the [release notes](https://github.com/w0uFF/w0uFF-Together/releases) for available features. Use local or private consenting practice only; official runs must follow the category rules.

## Controls

| Key | Action |
| --- | --- |
| `INSERT` | Open or close the mod menu |
| `N` | Fly toggle/hold (when Enable Fly hotkey is selected) |
| `F7` | Free Camera (when enabled; default binding) |
| `W/A/S/D` | Camera-relative Fly movement |
| `Z` | Save current position (when Teleport is enabled) |
| `Q` | Recall last saved position (when Teleport is enabled) |
| `F8` | Repeat the selected calibrated cut (when Teleport is enabled) |
| `Space` / `Ctrl` | Fly up / down |
| `Shift` | Temporary Fly speed boost (1.5×) |
| Mouse wheel | Adjust Fly base speed across 100–100,000 cm/s |

Activate each feature in its own tab: **Training**, **Flight**, **Visuals**, **Race**, **B-Hop**, or **Speedrun**. Settings contains general options and runtime diagnostics. The menu header displays the loaded build identifier. Existing custom keybindings may override defaults.

## Builds and downloads

Windows development builds are published through **[GitHub Releases](https://github.com/w0uFF/w0uFF-Together/releases)** after automated checks succeed. A prerelease may include:

- `d3d12.dll` — Windows x64 mod binary
- `rebuilt-source.zip` — reconstructed GPL source
- `SHA256SUMS.txt` — hashes for file integrity verification

**A successful automated build does not mean every feature has been verified in-game.** Development releases are marked experimental.

## Separate Godot Practice Lab

The [Godot Lab](https://github.com/w0uFF/w0uFF-Together/tree/dev/godot-practice-simulator/godot) is a separate, paused research project. It is not needed to install or use this mod.

For technical changes and test evidence, see [Development history](docs/DEVELOPMENT_HISTORY.md).

## Credits and licensing

w0uFF Together is based on **[UnchainedTogether](https://github.com/xiaoxiao921/UnchainedTogether)**, originally created by **xiaoxiao921**. Thanks to the original author for making this project possible.

w0uFF Together retains and extends GPL-licensed code from the original project and includes additional work by w0uFF. The alternative B-Hop approach is credited to **JnkProd (Claude)**. See the repository's `LICENSE` and `NOTICE.md` for the GPL-3.0 terms, attribution and notices for included third-party components.

## Feedback and issues

Found a bug or a broken feature? [Open a GitHub issue](https://github.com/w0uFF/w0uFF-Together/issues) and include the release tag, game version, steps to reproduce and any relevant screenshots or error messages.
