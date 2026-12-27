# w0uFF Together — development branch

For installation, supported game versions, feature guides and approved Public downloads, see the [main README](https://github.com/w0uFF/w0uFF-Together#readme).

**Need help?** [Player Guide (Wiki)](https://github.com/w0uFF/w0uFF-Together/wiki) | [Troubleshooting](https://github.com/w0uFF/w0uFF-Together/wiki/Troubleshooting). Both links are at the top of the mod menu.

**OBS Game Capture:** If the mod HUD is missing from your recording, open Game Capture Properties and enable **Capture third-party overlays (such as Steam)**. Check the preview or a short test recording before your run. See the [official OBS guide](https://obsproject.com/kb/game-capture-source).

## Current candidate

- Speedrun uses Game Time (IGT). The native clock supplies seconds; subseconds are estimated from game world time and cannot run ahead of the native second.
- LiveSplit imports and exports Game Time (IGT) and Real Time (RTA) separately. If only RTA comparisons are available, the split list shows RTA; the main timer stays IGT. RTA delta requires an observed native start. Old IGT and RTA archives stay untouched.
- The timer HUD shows confirmed Fly activations and mod teleports. Native Race teleports are not counted. Assisted runs do not set new clean split records.
- At a completed run, the timer shows Game Time (IGT) and Real Time (RTA) separately. RTA uses the observed native start and monotonic wall time; if that start was missed, RTA is unavailable. IGT records remain unchanged.
- Dashboard shows enabled features. Binary cards use green when enabled and purple when disabled; compact buttons show green ON / gray OFF.
- Settings cards use independent columns and stack on narrow windows. Profiles keep all actions visible with concise feedback.
- Ghost lists with up to 5 matching entries appear inline; larger lists open in Ghost Library. The checkpoint browser and library use a single scroll region.
- Speedrun controls wrap when needed; Advanced settings appear before the long split list.
- Open Practice Studio captures mouse clicks, scrolling and raw mouse input; closing the menu restores normal game input. Actual game verification is required.
- Training has a single Start/Stop Fly action, custom speed and slider, and mouse-wheel speed instructions. Race presets are 15, 30 (default), 60 and 120 minutes.
- Settings contains Full map reload, profiles and Discord Rich Presence. Training no longer contains global reset behavior.
- Skip game intro is ON by default. It adds a startup-video skip request on the next launch through the Wouff launcher; works independently of gameplay settings. Actual game startup behavior requires verification.
- Ghost Trash expires after 24 hours; older entries get a fresh grace period. Empty Trash requires confirmation. Active archives and Exports are untouched.
- Windows CI and in-game verification are required before Public promotion.

Source and licensing: see [LICENSE](LICENSE) and [NOTICE](NOTICE.md).
