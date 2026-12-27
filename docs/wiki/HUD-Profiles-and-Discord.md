# HUD and Settings

[← Home](Home.md)

## Session controls (Dev beta.24)

- **Session mods: ON/OFF** on the dashboard pauses or resumes runtime mod features for the current session. It preserves your saved settings.
- Each dashboard category (Training, Race, Ghosts, Speedrun, HUD) has its own switch. Use **Resume section** on a paused category to restore its previous settings.
- Pause/resume gameplay features outside an active run, with Fly, Free Camera and active recording/playback stopped. Wait for any pending action or map reload. HUD can be hidden during a run without stopping timing or recording.
- Loaded Race/B-Hop PAKs and native menu changes may remain active until restart. Turn off Race/B-Hop in the launcher and restart to remove them. Skip game intro is a separate startup preference.
- Restarting reloads the configured profile. Resume session mods before saving or loading a profile.

## HUD

Open **HUD** from the dashboard. Enable the overlays you need:

- **Timer**: game time and split information.
- **Input overlay**: current local inputs.
- **Coordinates**: position and height in meters.
- **Height minimap**: player height during Race.
- **Ghost height cards**: current height comparison with playback ghosts.
- **Ghost status**: current recording/playback status.

Open the mod menu and drag a visible overlay to reposition it. Positions are saved automatically. Panels can reposition to avoid overlap. More placement options are available under **Advanced settings**.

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

**Dev beta.23:** **Settings → Startup → Skip game intro** is ON by default. On Steam build **27499314**, the full Wouff launcher temporarily substitutes the two verified startup logo videos. It restores the original files after exit, or on the next launch if interrupted. OFF and **Vanilla (all off)** use the originals. The standalone method was validated; the integrated game launch still needs live verification.

## Discord Rich Presence

Enabled by default. To turn it off, open **Settings → Discord Rich Presence → Enable Rich Presence** (Dev beta.18 onward) or **Profiles → Discord Rich Presence → Share live run activity on Discord** (Public beta.17). It shows the map, game mode, player count, current height, peak height, run time and FLYING status through the local Discord client. Previously disabled settings stay off.

**Dev beta.24:** the map name has its own line. The second line groups mode, party, current height, run peak and time: `Normal · Solo | 120m (Peak 150m) | IGT 02:45`. [FLYING] appears while Fly is active; [Training] identifies confirmed Fly or mod teleport use during the run. Compact Discord cards may hide later statistics.

No extra account login is required. Player names are not included.

[Next: Troubleshooting →](Troubleshooting.md)
