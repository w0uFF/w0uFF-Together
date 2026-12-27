# Troubleshooting

[← Home](Home.md)

| Problem | What to check |
| --- | --- |
| Launcher does not open | Close the game and rerun the recommended setup's **Install / Update**. Launch Chained Together through Steam. |
| Startup logos still play | Check **Settings → Startup → Skip game intro** (Dev beta.23 onward), or the matching launcher option in Dev beta.26, use the full Wouff launcher and verify Steam build 27499314. OFF and Vanilla use original videos. Integrated launch verification is pending. |
| Insert does not open the menu | Ensure the DLL is enabled in the startup launcher. Manual DLL installations need the `-dx12` launch option. Check whether the GUI shortcut was changed. |
| No update found | Check your selected Public/Dev channel and installed game build. A compatible build may not yet be available. Do not use a DLL from another game patch. |
| Fly or teleport unavailable | Enter solo practice or a private host session. Enable the relevant controls; guest clients cannot use host-only actions. Choose a valid rescue destination for teleport. |
| Race duration cannot be edited | Select Race in Training Solo or host a private Race lobby, before the race starts. |
| Session or category switch pending | In Dev beta.26, wait for the actual pending action or map reload. Exit Free Camera if requested. Training requires Fly, Free Camera and telemetry to stop; Speedrun requires the active timer to stop or finish. |
| Ghosts do not appear | Enable **Play selected ghosts**, select compatible recordings before GO, and check the map, game version and start position. |
| Ghost recording missing | Check **Record each run** and the **Save recordings only if** filter. If the last attempt was skipped, use **Save last short run anyway**. |
| Timer differs from real-world time | IGT follows the game clock. The final RTA includes time spent Alt-Tabbed, if the native start was observed. |
| RTA-only LiveSplit file | Public beta.17 imports the route but not RTA history. Dev beta.27 imports RTA PBs separately; select **Timing method → Real Time (RTA)**. A live RTA delta requires the native start (GO) to have been observed. |
| RTA unavailable | Start a new run from the lobby. RTA is unavailable if native GO was missed or its origin was lost; IGT remains separate. |
| AutoSplit misses a checkpoint | Choose the correct map, enable AutoSplit and match automatic gates on import. Use manual splits for unmapped gates. |
| Reset behavior is unexpected | Check [Full map reload](HUD-Profiles-and-Discord.md#full-map-reload) under **Settings** (Dev beta.18 onward) or **Training** (Public beta.17). Remove an old standalone Full Reset PAK, and keep Race/B-Hop components independent. Local Co-op uses the original game reset. |
| Input overlay shows Unknown | Dev beta.27 uses active native bindings. Enter a local run and apply your new controls. The overlay refreshes while playing; it does not invent a default binding. |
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

**Optional native teleport diagnostic (Dev beta.27):** open **Settings → Advanced settings → Native teleport diagnostic**. Click **Start native TP trace**, close the mod menu, use one native Teleport command, return and click **Copy TP trace**. The local trace records event flags for up to 45 seconds. Share it only if you want to report the issue.

The mod is in active development. Automated build and installer tests do not guarantee in-game compatibility on every system.

[Release notes](https://github.com/w0uFF/w0uFF-Together/releases) · [Main project](https://github.com/w0uFF/w0uFF-Together)
