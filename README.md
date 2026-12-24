# w0uFF Together

**An updated and expanded version of [UnchainedTogether](https://github.com/xiaoxiao921/UnchainedTogether) by [xiaoxiao921](https://github.com/xiaoxiao921), with new features and improvements for Chained Together.**

w0uFF Together includes a **Practice Studio** for practicing cuts, moving around the map and unlocking Race mode for 1 to 4 players.

**Platform:** Windows x64 · DirectX 12

**Latest development build:** [dev-36-19](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-19), compiled against the current game SDK. Windows compilation and portable tests passed; in-game verification is pending. See the [short owner test checklist](https://github.com/w0uFF/w0uFF-Together/blob/dev/current-sdk-race-controls/docs/OWNER_TEST_CHECKLIST.md) rather than testing every intermediate build.
> [!IMPORTANT]
> This mod is in active development. Native Race mode is playable, including the user-tested solo races, 1v1 races and custom countdown. Experimental features and modified B-Hop Race compatibility remain under development.

## Installation

1. **Download `d3d12.dll`** from the [latest GitHub Release](https://github.com/w0uFF/w0uFF-Together/releases).  
   **Direct download (dev-36-19):** [d3d12.dll](https://github.com/w0uFF/w0uFF-Together/releases/download/dev-36-19/d3d12.dll) · [Previous dev-36-18 build](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-18)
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

- **Practice / checkpoints:** Save positions and teleport back to practice difficult cuts. Development builds also include work on custom checkpoint management.
- **Fly mode:** Enable Fly in Flight, choose Toggle or Hold, then use **`N`** by default. Camera-relative movement, adjustable speed (quick slider 100–3,000 cm/s; custom numeric field 100–100,000 cm/s), **`Space`** up / **`Ctrl`** down, mouse-wheel speed. Native Fly activation and vertical controls were confirmed in dev-36-3; the new movement, extended speed entry and stop controls require in-game testing. Host-owned character only in local or private practice, including Race practice. Non-host activation is blocked. Shift temporarily multiplies Fly speed by 1.5 without changing the configured base speed. Modified practice runs are not official records.
- **Free camera and visuals:** Free Camera has its own Flight toggle and default **`F7`** shortcut, with a binding conflict guard. Visuals contains Hitbox Debug and Coordinates HUD toggles.
- **Native Race Mode unlock:** The stock game keeps the lobby Start button greyed out in a Race lobby until four players have joined. The detected host can enable **Race → Race 1–4 (vanilla B-Hop)** without an extra confirmation checkbox; lobbies with 1–4 players can then start natively — solo time trials and 1v1 races use the game's own scoring, countdown and end screen.
- The previous custom "05 1v1 Lobby" staging tab (experimental Steam P2P handshake) has been removed; its diagnostics now live under **Settings → Runtime diagnostics**.

Features may vary by development release. Check the release notes and verify new controls in-game before relying on them.

## dev-36-19 development update

- **Local chain state (read-only):** Settings → Runtime diagnostics optionally shows bounded initial, replicated and connected reference counts, null/repeated/self references, local/game authority and observed attachment flags. The same observations are included when the owner explicitly copies loaded-build diagnostics. No raw object addresses or player identities are copied; no chain actors are spawned, destroyed or mutated. These observations will support reversible Unchained lifecycle research and are not proof of actual physical constraints.
- Previous native features remain unchanged. [Windows and ten portable build checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51540070533) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51540070516) · [Exact release/source/checksums](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-19). Native runtime validation still requires the owner's test.

## dev-36-18 development update

- **Persistent HUD layout:** optional normalized positions of the input overlay, Race minimap, ghost HUD and Speedrun timer are saved locally and restored on restart. The four independent feature enable switches remain independent; malformed configuration is preserved before replacement. Reset controls remain available.
- **Personal ghost archive selection:** scan up to 128 recent local archives by map, SDK and start proximity before loading compatible full recordings. Choose specific archives (up to ten), refresh or use automatic selection. Failed validation preserves the prior idle bank; archives are never deleted or rewritten. Ghosts remain local, collisionless HUD projections, not network participants.
- [Exact compiled source and checksums](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-18) · [Windows and portable build checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51535103320) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51535103202). Native runtime, including persistence across actual game launches, requires owner testing.

## dev-36-17 development update

- **Session HUD positioning:** optional normalized placement controls live in the relevant tabs (Visuals input overlay, Race height minimap, Training/Race personal ghosts, Speedrun timer). Default placement is preserved when it fits; custom positions are clamped to the display and each HUD can reset. Positions are session-only.
- **Loaded build diagnostics:** Settings → Runtime diagnostics → Copy loaded build diagnostics copies the exact module path resolved by the DLL's own address, its on-disk SHA-256 if readable, and local resolver/player-count observations. Nothing is sent automatically. This helps diagnose wrong Win64 folder or old DLC/DLL installs.
- [Exact compiled source and checksums](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-17) · [Windows and portable build checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51532373342) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51532373507). Native HUD interaction and prior feature runtime verification remain pending.

## dev-36-16 development update

- **LiveSplit import and split editing:** import bounded local .lss files, with optional explicitly selected Classic legacy reference-name mapping. The importer validates format and RealTime comparisons while refusing DTD. Failed or cancelled imports leave the draft unchanged. Edit selected split name, trigger and coordinates, reorder or remove splits. Changes reset comparisons explicitly; no-op edits are disabled and the saved plan remains on disk until saved.
- **Detailed character calibration:** the optional Start calibration capture records local body mass, position, angular velocity and game delta with availability flags, plus native jump, axes, Bouncing, floor and gravity parameters. Raw Space is sampled only while the game is foreground. Existing CSV columns retain their order and details are appended. Copy latest CSV path from the same tab.
- The scoped Windows COM header fixes passed complete Windows compilation. Dev-36-15 was not published. Native runtime and actual LiveSplit GUI validation remain pending; calibration samples are observational, not exact Chaos substep instrumentation.
- [Exact compiled source and checksums](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-16) · [Build checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51528054821) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51528054798).

## dev-36-14 development update

- **Speedrun practice timer:** a separate Speedrun tab with optional F9 start/split and F10 reset, rebindable shortcuts, start on movement, manual or height/sphere position splits, local plans and personal-best/segment comparisons. Export LiveSplit-compatible `.lss` with practice RealTime only; native game IGT remains a distinct observed value. The optional Classic gates are a [legacy reference](https://gist.github.com/wRadion/6a015c7373e54c6dcd48f978a3ab6378), not verified for this SDK build. LSS import and direct segment editing are not yet in this release. Native game and LiveSplit GUI testing remain pending.
- [Exact compiled source and checksums](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-14) · [Build checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51522416715).

## dev-36-13 development update

- **Personal Ghost Practice:** open Training or Race, arm a local run (and compatible personal ghosts), close the menu and move. Stop & save stores a bounded local pose archive; return to the same start (within 2 m) to compare up to ten recent compatible runs. Map and SDK identity are checked, but PAK physics may differ. Projected visual markers and a separate ghost comparison HUD, plus smaller dots on the Race height minimap, do not create actors, collide, simulate inputs, affect network players or alter scores. Fly, teleport and context changes cancel active recording. The native session / archive and mutation tests and Windows build passed; real game recording, archive reload, rendering and multiplayer roster still need testing. Ghost markers are not animated character models yet.

- **Local Input Overlay:** enable it in Visuals to display physical WASD, jump, Shift/Ctrl and mouse button states alongside observed native movement axes, jump, sprint, ground state, speed and camera orientation. The overlay collects no key states when disabled/unfocused and stores nothing. It never simulates input. The Windows build and portable checks passed; rendering, focus changes and native readings still need in-game testing.

- **Race height minimap:** opt in during an active, authoritative host Race in local or private consenting practice. The HUD shows up to four active character-pawn markers and relative altitude in metres. Only existing replicated positions are read, no extra actors or network writes are used, and the toggle clears when the running world changes. Altitude gaps are not official score or race placement. The portable layout checks and Windows build passed; test actual roster visibility and rendering in-game.

- **Restart with Launcher:** available in Race, B-Hop and Experimental after registering the private v2 startup kit by launching its BAT once. The DLL verifies the exact registered scripts and waits for a readiness acknowledgement before requesting a normal game close. The launcher waits for the game to exit before applying a choice. Remember My Choice still works; explicit restart opens the chooser. [52 Windows PowerShell fixture checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51517749618) passed; game/Steam UI lifecycle still requires manual testing. The normal Steam Play button is not configured automatically.

- **Experimental Checkpoint Browser:** open it from Training to scan the current loaded levels on the game thread. Search and filter native rescue points/visible checkpoints, inspect their altitude and the vertical X/Z view. Select a native rescue point and use **Check & Teleport** in local, non-Race host practice with checkpoints enabled and Fly off. Before a relocation, the game thread re-resolves the actor, checks its native capsule location, walkable floor and capsule clearance. Visible checkpoints without a resolved rescue destination are not eligible. The precise result and rejection reason are displayed; runtime behavior and loaded-world coverage still require in-game testing. Existing saved-position TP remains unchanged.

- **Fly speed:** quick slider plus numeric input up to 100,000 cm/s, with proportional wheel steps at high speed. Start with moderate speeds; high-speed movement still needs in-game validation.

- Current SDK compatibility: Windows x64 binary compiled and verified. Native Fly host activation and vertical movement are user-confirmed; dev-36-5 checks actual game mode and local host authority, and keeps Fly local to the host-owned character. dev-36-6 corrects the reversed lateral movement axis reported by w0uFF. Camera-relative movement, stop controls, current-mode eligibility and capsule-coordinate teleport still require in-game verification.
- Race 1–4: private lobby host readiness for real selected players. Solo Race, 1v1 Race and the custom countdown have been confirmed working in-game by w0uFF. The standalone B-Hop/Race PAK combination is confirmed working in solo Race; the integrated DLL peer compatibility checks are still under development. Three- and four-player combinations need additional verification.
- B-Hop profiles: Vanilla (off), GPT Strict Revert, and JnkProd (Claude). Race host profile and normal B-Hop preferences have separate tabs and requested state. The cooked PAK is still global until restart with the profile launcher. Direct Steam Play integration, live mode-specific application and authenticated peer compatibility remain pending; modified Race launches remain locked.
- Character CSV telemetry: opt-in, bounded capture of local position, velocity, acceleration, jump, wing, and ground-contact observations. Inferred events are not a full engine trace.
- Race countdown: confirmed working in-game by w0uFF at two hours. Now first in the Race host settings, with a quick slider, typed minutes and a maximum-duration button. Input saturates at 60–2,147,483,647 seconds; huge numeric input cannot wrap to the minimum. Race settings can be edited only by the detected host. Active player records exclude inactive, spectator, bot and repeated pointer entries; raw records remain visible. Exact real-player count still requires in-game verification.
- Checkpoints: direct Enable checkpoints in Training, native capsule/sphere placement and velocity reset. Existing saved locations may require recalibration; the status reports observed arrival.
- **Experimental:** Unchained, pending runtime verification.

All releases remain development builds. Use a private, consenting lobby or local practice only; official competitive or leaderboard use requires approval from the relevant moderators.

[Exact compiled source and checksums](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-13) · [Build checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51521464112) · [Integration status](https://github.com/w0uFF/w0uFF-Together/blob/dev/current-sdk-race-controls/next/STATUS.md).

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

Activate each feature in its own tab: **Training**, **Flight**, **Visuals**, **Race**, **B-Hop**, or **Speedrun**. Settings contains general options and runtime diagnostics. The menu header displays the loaded build identifier (DEV-36-17). Existing custom keybindings may override defaults.

## Builds and downloads

Windows development builds are published through **[GitHub Releases](https://github.com/w0uFF/w0uFF-Together/releases)** after automated checks succeed. A prerelease may include:

- `d3d12.dll` — Windows x64 mod binary
- `rebuilt-source.zip` — reconstructed GPL source
- `SHA256SUMS.txt` — hashes for file integrity verification

**A successful automated build does not mean every feature has been verified in-game.** Development releases are marked experimental.

## Separate Godot Practice Lab / TAS research

The [Godot branch](https://github.com/w0uFF/w0uFF-Together/tree/dev/godot-practice-simulator/godot) is an independent research preview with a private-catalogue checkpoint browser and a primitive movement calibration lab. It is not a full reproduction of the commercial game. Do not mix it into the DLL installation. Current verified preview: [Godot Lab dev 18](https://github.com/w0uFF/w0uFF-Together/releases/tag/godot-lab-dev-18), including the coupled-body diagnostic, historical-session fit, private WAV effect import, synthetic TAS/ghost comparison, clickable 3D research landmarks, slowed/single-tick playback, separate input histories with selected CSV export, explicit selection of personal ghost opponents, an executed-input keycap overlay, an actual-position synthetic practice minimap, and paired input/pose replay comparison (no audio/geometry assets bundled). Keep the existing permanent BAT. The native Windows x64 DLL and Godot preview have separate test and release paths. See the [Godot README](https://github.com/w0uFF/w0uFF-Together/blob/dev/godot-practice-simulator/godot/README.md).

## Credits and licensing

w0uFF Together is based on **[UnchainedTogether](https://github.com/xiaoxiao921/UnchainedTogether)**, originally created by **xiaoxiao921**. Thanks to the original author for making this project possible.

w0uFF Together retains and extends GPL-licensed code from the original project and includes additional work by w0uFF. The alternative B-Hop approach is credited to **JnkProd (Claude)**. See the repository's `LICENSE` and `NOTICE.md` for the GPL-3.0 terms, attribution and notices for included third-party components.

## Feedback and issues

Found a bug or a broken feature? [Open a GitHub issue](https://github.com/w0uFF/w0uFF-Together/issues) and include the release tag, game version, steps to reproduce and any relevant screenshots or error messages.
