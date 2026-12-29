# JSON configuration

`ChainedTogether/Binaries/Win64/ReturnOfModding/Profiles/startup.json` is the configuration index. Saved named presets remain individual JSON files in that folder. Existing presets and legacy preferences are preserved. For a custom ROM root, use the matching `rom_modding_root_folder` environment variable.

## Editable launch choices

Keep `schema_version` at 2. Edit `startup_profile` and `next_launch`. Do not edit the observed active-profile or patch metadata to request a change.

```json
{
  "schema_version": 2,
  "startup_profile": "Default",
  "apply_current_settings": false,
  "next_launch": {
    "mod_enabled": true,
    "race_enabled": false,
    "bhop_patch": "gpt",
    "skip_game_intro": true,
    "update_channel": "Public"
  },
  "global_preferences": {
    "menu_primary_vk": 45,
    "menu_secondary_vk": 112,
    "menu_open_at_startup": false,
    "discord_rich_presence": true,
    "external_links": "steam_overlay",
    "timer_destination": "in_game",
    "input_overlay_destination": "in_game",
    "timer_capture_background": "dark",
    "input_overlay_capture_background": "dark",
    "timer_window": [0, 0, 0, 0],
    "input_overlay_window": [0, 0, 0, 0],
    "ghost_favorites_only": false,
    "ghost_auto_cleanup": false,
    "ghost_retention_days": 30,
    "diagnostic_console_visible": null
  }
}
```

B-Hop accepts `vanilla`, `gpt` or `claude`. `unknown` is not a request. Race and DLL choices are independent. `skip_game_intro` is a JSON boolean, and only affects the two startup logo videos when the Wouff DLL is enabled. Global keys are Windows virtual-key codes; use distinct keys that do not conflict with the selected preset's actions. Links accept `steam_overlay` or `browser`. HUD destinations accept `in_game`, `obs_only` or `both`; the per-preset HUD enable flags still control Off. Capture backgrounds accept `dark`, `green_screen` or `transparent`. Desktop window arrays are [x, y, width, height]; [0,0,0,0] uses the default. Ghost auto-cleanup is destructive if deliberately enabled; existing saved and favorite ghosts stay protected. Null means unavailable; console visibility is applied only to a console owned by this process.

## External tool: apply the JSON without a chooser

With the game closed, stage the launch choices without starting the game:

```powershell
& "$GameRoot\ChainedTogether\Binaries\Win64\WouffProfileLauncher\v3\Start-Wouff-Profile.ps1" -GameRoot $GameRoot -StageOnly -UseJson
```

The game needs pre-launch staging to change a PAK. Skipping the original splash videos also needs the existing wrapper because they must be handled before Unreal starts. To stage and launch without a graphical chooser, call the installed wrapper with the game executable and normal arguments:

```powershell
& "$GameRoot\ChainedTogether\Binaries\Win64\WouffProfileLauncher\v3\WouffSteamLauncher.exe" --launch-configured "$GameRoot\ChainedTogether.exe" -dx12
```

Alternatively put `--launch-configured` immediately before `%command%` in an existing Wouff Steam wrapper launch option. This explicit configured mode does not present the chooser or automatically check for updates. Invalid values stop configuration rather than silently selecting Vanilla. Without a wrapper, a direct game launch cannot remove its own pre-start logos. An observed top-level `bhop_patch` remains distinct from `next_launch.bhop_patch`.

## Gameplay presets

The same startup.json also records `current_settings`, a complete snapshot of the current gameplay settings. To edit and restore that snapshot directly on the next launch, set `apply_current_settings` to `true`; it takes precedence over the named startup preset. Default is false, preserving the existing clean startup rule. Edit only while the game is closed. To switch back to a named preset set it to false. The current snapshot is not run-integrity evidence.

Use the existing named profile JSON files to set gameplay preferences: Fly, Training, HUD and layout, Race duration, Reset, Ghosts, timers and splits, action hotkeys, hitboxes and telemetry. Set `startup_profile` to the exact preset name to load it at startup. `Default` and `Speedrun Training` are built-ins. One-shot actions (start recording, teleport now, restart immediately) are not persistent configuration; assistance and run status are not editable evidence. Change files with the game closed. Global preferences do not change when a different practice preset loads.

Race mods are temporarily Dev-only. On Public, the effective `next_launch.race_enabled` is false. The updated launcher backs up the known Race PAK before starting the game; third-party launch tools must likewise remove the approved Race PAK from active Paks with the game closed. Native Race, B-Hop profiles, and Ghost recording remain available. No third-party launcher is required for DLL-only installations.
