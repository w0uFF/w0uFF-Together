# HUD, Profiles and Discord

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

## Named profiles

Open **Profiles** to create, load or save a named configuration. Profiles store custom hotkeys, overlay positions, Ghost preferences and selections, and Detailed Physics capture preferences.

**Open profiles folder** opens the local folder containing readable JSON configuration files:

```text
ReturnOfModding/Profiles/<name>.json
```

Existing configurations migrate automatically; original files are kept. Close the game before manually copying or editing profile files.

The default configuration records ghosts; ghost playback and gameplay-assist modules remain off until enabled.

## Discord Rich Presence

Enabled by default. Turn it off under **Profiles → Discord Rich Presence → Share live run activity on Discord**. It shows the map, game mode, player count, current height, peak height, run time and FLYING status through the local Discord client. Previously disabled settings stay off.

No extra account login is required. Player names are not included.

**Dev beta.18:** the **Profiles** tile has become **Settings**, with profiles, Discord Rich Presence and full map reload in one place. Public beta.17 uses **Profiles** and places full map reload under Training.

[Next: Troubleshooting →](Troubleshooting.md)
