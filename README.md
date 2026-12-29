# w0uFF Together — development branch

For installation, supported game versions, feature guides and approved Public downloads, see the [main README](https://github.com/w0uFF/w0uFF-Together#readme).

**Need help?** [Player Guide (Wiki)](https://github.com/w0uFF/w0uFF-Together/wiki) | [Troubleshooting](https://github.com/w0uFF/w0uFF-Together/wiki/Troubleshooting). The menu also links directly to Speedrun.com. All three links request Steam Overlay when available, otherwise your default browser.

## Current candidate

- Configure [launch choices and global preferences in JSON](docs/JSON_CONFIGURATION.md), including the exact preset, Race, B-Hop, DLL, startup logos, update channel, menu shortcuts, Discord and OBS routing. External tools can explicitly launch from this configuration without opening the chooser.

- **Dev candidate (not Public):** [OBS stream windows](docs/OBS_STREAM_WINDOWS.md) offer independent desktop capture for the timer/splits and input overlay, with OBS-only, in-game, both or off destinations. Windows/OBS verification is pending.

- Speedrun uses Game Time (IGT). The native clock supplies seconds; subseconds are estimated from game world time and cannot run ahead of the native second.
- LiveSplit imports and exports Game Time (IGT) and Real Time (RTA) separately. If only RTA comparisons are available, the split list shows RTA; the main timer stays IGT. RTA delta requires an observed native start. Old IGT and RTA archives stay untouched.
- The timer HUD counts confirmed Fly activations, mod teleports and native rescue teleports. Automatic Race teleports are excluded. Assisted runs do not set clean split records. Rescue teleports do not restart the timer or ghosts.
- At a completed run, the timer shows Game Time (IGT) and Real Time (RTA) separately. RTA uses the observed native start and monotonic wall time; if that start was missed, RTA is unavailable. IGT records remain unchanged.
- Dashboard shows enabled features in green. Disabled dashboard tiles are muted gray; binary settings cards use green when enabled and purple when disabled. Compact buttons show green ON / gray OFF.
- Menus use the full available width. Related controls are grouped within each card; the HUD keeps its original grid. Full map reload is green when selected and purple for the original game reset.
- Save settings and Load profile are available in the header. Rename a custom profile with the pencil next to its name. `Profiles/startup.json` now records the currently applied profile name, canonical ID, and preset filename, and detected B-Hop patch. This is separate from the profile selected for the next launch.
- Session mods can be switched off in the main menu or character-selection lobby and switched back on with your previous settings. Individual dashboard sections can be paused too. Hiding HUDs does not stop timers or recordings. Race/B-Hop PAKs require a restart; the launcher and startup preference remain unchanged.
- Discord shows the map on its own line, then mode, party, current height (run peak), and native game time.
- Leaderboards shows verified Speedrun.com records for both maps. The dashboard lists Solo and Duo world record holders for Any% Restricted / Main / v1.7.3+. The dedicated page supports category filters, verified rankings, background refresh and cached data. Source: Speedrun.com (CC BY-NC 4.0); no native game records are mixed in.
- Ghost lists with up to 5 matching entries appear inline; larger lists open in Ghost Library. The checkpoint browser and library use a single scroll region.
- Speedrun controls wrap when needed; Advanced settings appear before the long split list.
- Open Practice Studio captures mouse clicks, scrolling and raw mouse input; closing the menu restores normal game input. Actual game verification is required.
- Training has a single Start/Stop Fly action, custom speed and slider, and mouse-wheel speed instructions. Race presets are 15, 30 (default), 60 and 120 minutes.
- Settings starts with Menu shortcuts: either Insert or F1 opens/closes the menu by default. Change either key in Settings; existing primary bindings are kept. Settings also contains Full map reload, profiles and Discord Rich Presence. Training no longer contains global reset behavior.
- Skip game intro is ON by default. On Steam build 27499314, the launcher temporarily moves only the two startup logo videos and restores them on exit. OFF and Vanilla keep the original intro. If interrupted, the launcher restores the originals before the next launch.
- Ghost Trash expires after 24 hours; older entries get a fresh grace period. Empty Trash requires confirmation. Active archives and Exports are untouched.
- Windows CI and in-game verification are required before Public promotion.

Source and licensing: see [LICENSE](LICENSE) and [NOTICE](NOTICE.md).
