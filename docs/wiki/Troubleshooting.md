# Troubleshooting

[← Home](Home.md)

| Problem | What to check |
| --- | --- |
| Launcher does not open | Close the game and rerun the recommended setup's **Install / Update**. Launch Chained Together through Steam. |
| Startup logos still play | In Dev beta.23 onward, check **Settings → Startup → Skip game intro**, use the full Wouff launcher and verify Steam build 27499314. OFF and Vanilla use original videos. Integrated launch verification is pending. |
| Insert does not open the menu | Ensure the DLL is enabled in the startup launcher. Manual DLL installations need the `-dx12` launch option. Check whether the GUI shortcut was changed. |
| No update found | Check your selected Public/Dev channel and installed game build. A compatible build may not yet be available. Do not use a DLL from another game patch. |
| Fly or teleport unavailable | Enter solo practice or a private host session. Enable the relevant controls; guest clients cannot use host-only actions. Choose a valid rescue destination for teleport. |
| Race duration cannot be edited | Select Race in Training Solo or host a private Race lobby, before the race starts. |
| Session or category switch unavailable | In Dev beta.24, finish or leave the active run, turn off Fly, exit Free Camera and stop active recording/playback. Wait for current actions and map reloads. Race countdown changes may require returning to the main menu. |
| Ghosts do not appear | Enable **Play selected ghosts**, select compatible recordings before GO, and check the map, game version and start position. |
| Ghost recording missing | Check **Record each run** and the **Save recordings only if** filter. If the last attempt was skipped, use **Save last short run anyway**. |
| Timer differs from real-world time | IGT follows the game clock. The final RTA includes time spent Alt-Tabbed, if the native start was observed. |
| RTA-only LiveSplit file | Public beta.17 imports the split route but not RTA history. Dev beta.20 imports RTA PBs and best segments separately. A live RTA delta requires the native start (GO) to have been observed. |
| AutoSplit misses a checkpoint | Choose the correct map, enable AutoSplit and match automatic gates on import. Use manual splits for unmapped gates. |
| Reset behavior is unexpected | Check [Full map reload](HUD-Profiles-and-Discord.md#full-map-reload) under **Settings** (Dev beta.18 onward) or **Training** (Public beta.17). Remove an old standalone Full Reset PAK, and keep Race/B-Hop components independent. Local Co-op uses the original game reset. |
| HUD missing from OBS | Enable **Capture third-party overlays (such as Steam)** in Game Capture. |
| Need to play unmodified | Select **Vanilla (all off)** in the launcher. Settings and saved recordings are preserved. |

## Report a bug

Open a [GitHub issue](https://github.com/w0uFF/w0uFF-Together/issues) with:

- Mod version displayed in the menu or launcher.
- Steam game build and selected game mode/map.
- Whether you use Public or Dev and which components are enabled.
- Steps to reproduce, expected result and actual result.
- Relevant screenshots or logs (do not include private information).

Or contact w0uff on Discord.

The mod is in active development. Automated build and installer tests do not guarantee in-game compatibility on every system.

[Release notes](https://github.com/w0uFF/w0uFF-Together/releases) · [Main project](https://github.com/w0uFF/w0uFF-Together)
