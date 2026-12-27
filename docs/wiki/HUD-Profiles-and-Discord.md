# HUD and Settings

[← Home](Home.md)

## Session controls (Dev beta.26)

**Session mods: ON/OFF** pauses or resumes runtime features without changing your saved settings, even during a local run. **Details** shows active features and any real blocker.

- Pausing keeps an active timer running invisibly, stops Ghost playback, saves partial recordings according to your filter, and stops telemetry. It waits for pending actions or map reloads and safely stops mod Fly. Exit Free Camera if requested.
- Resuming restores previous settings. New automatic Ghost recordings or split attempts wait for the next run when the current start was missed.
- Each category has its own switch. HUD hides overlays without stopping timing or recording. Ghosts stops playback or saves a partial recording. Training requires Fly, Free Camera and telemetry to stop first. Stop the active timer or finish the attempt before pausing Speedrun.
- The current Race countdown is not changed by pausing. Loaded Race/B-Hop PAKs and native menu changes may remain active until restart. Turn off Race/B-Hop in the launcher and restart to remove them.

Restarting reloads the configured profile. Resume session mods before saving or loading a profile.

## HUD

Open **HUD** from the dashboard. Enable the overlays you need:

- **Timer**: selected timing method and split information (Dev beta.27), or game time (Public beta.17).
- **Input overlay**: Dev beta.27 keeps the compact keyboard/mouse layout with your actual native bindings. It updates live on rebind (including ZQSD). Shared physical keys such as Use/Pull appear once; a wheel Jump bind uses its mouse indicator. Unknown bindings are not replaced with guessed defaults.
- **Coordinates**: position and height in meters.
- **Height minimap**: player height during Race.
- **Ghost height cards**: current height comparison with playback ghosts.
- **Ghost status**: current recording/playback status.

Open the mod menu and drag a visible overlay to reposition it. Positions are saved automatically. Panels can reposition to avoid overlap. In Dev beta.27, choose an enabled overlay under **HUD → HUD placement**, then use **Custom placement**, **Horizontal**, **Vertical** or **Reset default placement**. Disabled overlays are not offered in the selector.

For OBS, open **Game Capture** properties and enable **Capture third-party overlays (such as Steam)** if the HUD is missing from your recording.

## Full map reload

Open **Settings → Full map reload** (Dev beta.18 onward) or **Training → Full map reload** (Public beta.17). Choose full map reload or the original game reset. The host can reload either official map, resetting obstacles and returning players to character selection. Press **Play** again to begin a fresh run.

With Full map reload enabled:

- Solo / Online: Reset Game uses Full map reload.
- Added Restart Race Button To Race Mode With Full map reload
- Lava: Retry (Game Over) uses Full map reload.
- Local Co-op: Reset Game keeps the original game reset.

Mode, characters, cosmetics, teams and player identities are restored where possible. Ghosts save according to their recording filter, and the timer starts with the next run. Do not mix the native reset implementation with the old standalone Full Reset PAK.

## Named profiles

Open **Settings** (Dev beta.18 onward) or **Profiles** (Public beta.17) to create, load or save a named configuration. Profiles store custom hotkeys, overlay positions, Ghost preferences and selections, and Detailed Physics capture preferences.

**Dev beta.24:** the shared header shows **Active profile**, **Save settings** and **Load profile**. Save settings updates the active custom profile; built-in profiles prompt for a new name. In Settings, the pencil button beside the profile selector renames a custom profile. Built-in profiles cannot be renamed.

**Open profiles folder** opens the local folder containing readable JSON configuration files:

```text
ReturnOfModding/Profiles/<name>.json
```

Existing configurations migrate automatically; original files are kept. Close the game before manually copying or editing profile files.

The default configuration records ghosts; ghost playback and gameplay-assist modules remain off until enabled.

## Startup

**Dev beta.26:** **Skip game intro** in the launcher and **Settings → Startup → Skip game intro** share the same preference, ON by default. Changes apply on the next launch. On Steam build **27499314**, the full Wouff launcher temporarily substitutes the two verified startup logo videos. It restores the original files after exit, or on the next launch if interrupted. OFF and **Vanilla (all off)** use the originals. The standalone method was validated; the integrated game launch still needs live verification.

## External links (Dev beta.27)

Under **Settings → External links → Open links in**, choose **Steam Overlay** (default, with browser fallback) or **Browser**. This global preference is saved independently of named profiles and applies to help, leaderboard and run-video links.

## Discord Rich Presence

Enabled by default. To turn it off, open **Settings → Discord Rich Presence → Enable Rich Presence** (Dev beta.18 onward) or **Profiles → Discord Rich Presence → Share live run activity on Discord** (Public beta.17). It shows the map, game mode, player count, current height, peak height, run time and FLYING status through the local Discord client. Previously disabled settings stay off.

**Dev beta.27:** the map name has its own line. The second line groups mode, party, current height, run peak and IGT. `[FLYING]` appears while Fly is active, `[Training]` after confirmed assistance, and `[Wings]` for actual equipped gameplay Wings. These markers appear before the mode. Compact Discord cards may hide later statistics.

No extra account login is required. Player names are not included.

[Next: Troubleshooting →](Troubleshooting.md)
