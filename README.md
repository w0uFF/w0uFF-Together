# w0uFF Together

**An updated and expanded version of [UnchainedTogether](https://github.com/xiaoxiao921/UnchainedTogether) by [xiaoxiao921](https://github.com/xiaoxiao921), with new features and improvements for Chained Together.**

w0uFF Together includes a **Practice Studio** for practicing cuts, moving around the map and unlocking Race mode for 1 to 4 players.

**Platform:** Windows x64 · DirectX 12

**Latest development build:** [dev-36-3](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-3), compiled against the current game SDK. Windows compilation and portable tests passed; in-game verification is pending.
> [!IMPORTANT]
> This mod is in active development. Native Race mode is playable, including the user-tested solo races, 1v1 races and custom countdown. Experimental features and modified B-Hop Race compatibility remain under development.

## Installation

1. **Download `d3d12.dll`** from the [latest GitHub Release](https://github.com/w0uFF/w0uFF-Together/releases).  
   **Direct download (dev-36-3):** [d3d12.dll](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-3/d3d12.dll) · [Previous dev-36-2 build](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-2)
2. Open your Chained Together game folder:
   ```text
   Steam\steamapps\common\ChainedTogether\ChainedTogether\Binaries\Win64
   ```
   In Steam, you can find the game directory via **Chained Together → Properties → Installed Files → Browse**.
3. **Copy `d3d12.dll` into the `Win64` folder.** If the file already exists, back it up before replacing it.
4. Launch the game with dx12 through Steam.
5. Press **`INSERT`** in-game to open the w0uFF Together menu.

> [!NOTE]
> Close the game before replacing the DLL. Previous builds remain available from the [Releases page](https://github.com/w0uFF/w0uFF-Together/releases).

## Features

- **Practice / checkpoints:** Save positions and teleport back to practice difficult cuts. Development builds also include work on custom checkpoint management.
- **Fly mode:** Direct Flight tab activation, default **`N`** hotkey, adjustable speed and vertical movement (**`Space`** up / **`Ctrl`** down). **dev-36-3 candidate:** uses the native authoritative controller path and displays the actual Fly flag. Normal solo or consenting private co-op host practice only; disabled in Race. In-game verification pending.
- **Free camera and visuals:** Additional exploration and diagnostic tools, configurable from the mod menu.
- **Native Race Mode unlock:** The stock game keeps the lobby Start button greyed out in a Race lobby until four players have joined. The detected host can enable **Race & B-Hop → Private practice with consenting players** and **Race 1–4 (vanilla B-Hop)**; lobbies with 1–4 players can then start natively — solo time trials and 1v1 races use the game's own scoring, countdown and end screen.
- The previous custom "05 1v1 Lobby" staging tab (experimental Steam P2P handshake) has been removed; its diagnostics now live under **Settings → Runtime diagnostics**.

Features may vary by development release. Check the release notes and verify new controls in-game before relying on them.

## dev-36-3 development update

- Current SDK compatibility: Windows x64 binary compiled and verified. Native Fly host control and capsule-coordinate teleport candidate require in-game verification.
- Race 1–4: private lobby host readiness for real selected players. Solo Race, 1v1 Race and the custom countdown have been confirmed working in-game by w0uFF. The standalone B-Hop/Race PAK combination is confirmed working in solo Race; the integrated DLL peer compatibility checks are still under development. Three- and four-player combinations need additional verification.
- B-Hop profiles: Vanilla (off), GPT Strict Revert, and JnkProd (Claude). Profile installation and authenticated peer compatibility are still being integrated; modified Race launches remain locked.
- Character CSV telemetry: opt-in, bounded capture of local position, velocity, acceleration, jump, wing, and ground-contact observations. Inferred events are not a full engine trace.
- Race countdown: confirmed working in-game by w0uFF at two hours. Now in Race & B-Hop, with a quick slider, typed minutes and a maximum-duration button (up to 2,147,483,647 seconds, subject to runtime validation). Race settings can be edited only by the detected host.
- Checkpoints: direct Enable checkpoints in Training, native capsule/sphere placement and velocity reset. Existing saved locations may require recalibration; the status reports observed arrival.
- **Experimental:** Unchained, pending runtime verification.

All releases remain development builds. Use a private, consenting lobby or local practice only; official competitive or leaderboard use requires approval from the relevant moderators.

[Exact compiled source and checksums](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-3) · [Build checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51487874410) · [Integration status](https://github.com/w0uFF/w0uFF-Together/blob/release/current-sdk-preview/next/STATUS.md).

## Controls

| Key | Action |
| --- | --- |
| `INSERT` | Open or close the mod menu |
| `N` | Toggle Fly (default binding; host/local practice, runtime testing pending) |
| `Z` | Save current position (when Teleport is enabled) |
| `Q` | Recall last saved position (when Teleport is enabled) |
| `F8` | Repeat the selected calibrated cut (when Teleport is enabled) |
| `Space` / `Ctrl` | Fly up / down in builds that include the updated Fly controls |

Fly controls are available directly in **Flight**, checkpoint activation directly in **Training**. Other module controls remain under **Settings** in this build. Existing custom keybindings may override defaults.

## Builds and downloads

Windows development builds are published through **[GitHub Releases](https://github.com/w0uFF/w0uFF-Together/releases)** after automated checks succeed. A prerelease may include:

- `d3d12.dll` — Windows x64 mod binary
- `rebuilt-source.zip` — reconstructed GPL source
- `SHA256SUMS.txt` — hashes for file integrity verification

**A successful automated build does not mean every feature has been verified in-game.** Development releases are marked experimental.

## Credits and licensing

w0uFF Together is based on **[UnchainedTogether](https://github.com/xiaoxiao921/UnchainedTogether)**, originally created by **xiaoxiao921**. Thanks to the original author for making this project possible.

w0uFF Together retains and extends GPL-licensed code from the original project and includes additional work by w0uFF. The alternative B-Hop approach is credited to **JnkProd (Claude)**. See the repository's `LICENSE` and `NOTICE.md` for the GPL-3.0 terms, attribution and notices for included third-party components.

## Feedback and issues

Found a bug or a broken feature? [Open a GitHub issue](https://github.com/w0uFF/w0uFF-Together/issues) and include the release tag, game version, steps to reproduce and any relevant screenshots or error messages.
