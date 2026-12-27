# HUD and Settings

[← Home](Home.md)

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

| Mode | Button | Result with full map reload |
| --- | --- | --- |
| Solo / Online | Reset Game | Full map reload |
| Race | Restart Race | Full map reload; keeps custom duration |
| Lava | Retry (Game Over) | Full map reload |
| Local Co-op | Reset Game | Original game reset, unchanged |

Mode, characters, cosmetics, teams and player identities are restored where possible. Ghosts save according to their recording filter, and the timer starts with the next run. Do not mix the native reset implementation with the old standalone Full Reset PAK.

## Named profiles

Open **Settings** (Dev beta.18 onward) or **Profiles** (Public beta.17) to create, load or save a named configuration. Profiles store custom hotkeys, overlay positions, Ghost preferences and selections, and Detailed Physics capture preferences.

**Open profiles folder** opens the local folder containing readable JSON configuration files:

```text
ReturnOfModding/Profiles/<name>.json
```

Existing configurations migrate automatically; original files are kept. Close the game before manually copying or editing profile files.

The default configuration records ghosts; ghost playback and gameplay-assist modules remain off until enabled.

## Startup

**Dev beta.21:** **Settings → Startup → Skip game intro** is ON by default. On Steam build **27499314**, the full Wouff launcher temporarily substitutes the two verified startup logo videos. It restores the original files after exit, or on the next launch if interrupted. OFF and **Vanilla (all off)** use the originals. The standalone method was validated; the integrated game launch still needs live verification.

## Discord Rich Presence

Enabled by default. To turn it off, open **Settings → Discord Rich Presence → Enable Rich Presence** (Dev beta.18 onward) or **Profiles → Discord Rich Presence → Share live run activity on Discord** (Public beta.17). It shows the map, game mode, player count, current height, peak height, run time and FLYING status through the local Discord client. Previously disabled settings stay off.

**Dev beta.20:** the map name has its own line. Mode, party and run status share the next line; compact Discord cards may hide later statistics.

No extra account login is required. Player names are not included.

[Next: Troubleshooting →](Troubleshooting.md)
