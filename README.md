# w0uFF Together — development branch

For installation, supported game versions, feature guides and approved Public downloads, see the [main README](https://github.com/w0uFF/w0uFF-Together#readme).

**Need help?** [Player Guide (Wiki)](https://github.com/w0uFF/w0uFF-Together/wiki) | [Troubleshooting](https://github.com/w0uFF/w0uFF-Together/wiki/Troubleshooting). Both links are at the top of the mod menu. They request Steam Overlay when available, otherwise your default browser.

## Current candidate

- Speedrun uses Game Time (IGT). The native clock supplies seconds; subseconds are estimated from game world time and cannot run ahead of the native second.
- LiveSplit imports and exports Game Time (IGT) and Real Time (RTA) separately. If only RTA comparisons are available, the split list shows RTA; the main timer stays IGT. RTA delta requires an observed native start. Old IGT and RTA archives stay untouched.
- The timer HUD shows confirmed Fly activations and mod teleports. Native Race teleports are not counted. Assisted runs do not set new clean split records.
- At a completed run, the timer shows Game Time (IGT) and Real Time (RTA) separately. RTA uses the observed native start and monotonic wall time; if that start was missed, RTA is unavailable. IGT records remain unchanged.
- Dashboard shows enabled features. Binary cards use green when enabled and purple when disabled; compact buttons show green ON / gray OFF.
- Menus use centered, responsive layouts. Training, Race, Settings, Speedrun and Ghosts keep related controls together; HUD cards keep their existing grid. Full map reload is green when selected, purple for the original game reset.
- Ghost lists with up to 5 matching entries appear inline; larger lists open in Ghost Library. The checkpoint browser and library use a single scroll region.
- Speedrun controls wrap when needed; Advanced settings appear before the long split list.
- Open Practice Studio captures mouse clicks, scrolling and raw mouse input; closing the menu restores normal game input. Actual game verification is required.
- Training has a single Start/Stop Fly action, custom speed and slider, and mouse-wheel speed instructions. Race presets are 15, 30 (default), 60 and 120 minutes.
- Settings contains Full map reload, profiles and Discord Rich Presence. Training no longer contains global reset behavior.
- Skip game intro is ON by default. On Steam build 27499314, the launcher temporarily moves only the two startup logo videos and restores them on exit. OFF and Vanilla keep the original intro. If interrupted, the launcher restores the originals before the next launch.
- Ghost Trash expires after 24 hours; older entries get a fresh grace period. Empty Trash requires confirmation. Active archives and Exports are untouched.
- Windows CI and in-game verification are required before Public promotion.

Source and licensing: see [LICENSE](LICENSE) and [NOTICE](NOTICE.md).
