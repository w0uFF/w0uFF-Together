# Active profile metadata

In the Wouff Together configuration folder, open `Profiles/startup.json`. The mod updates this file atomically whenever it successfully loads or saves a profile, creates one, renames the loaded profile, deletes it, or starts. For example:

```json
{
  "schema_version": 2,
  "startup_profile": "Default",
  "active_profile": "My preset",
  "active_profile_id": "my preset",
  "active_profile_file": "My preset.json",
  "active_profile_kind": "saved",
  "bhop_patch": "gpt"
}
```

- `startup_profile` is the profile chosen for the next launch. Editing the active fields does not load a preset.
- `active_profile` and `active_profile_id` identify the last successfully applied runtime profile. The ID is the case-insensitive profile key, not an immutable UUID; it changes when the profile is renamed.
- `active_profile_file` is the exact filename relative to `Profiles/`; built-in presets have no separate file.
- `active_profile_kind` is `saved`, `built_in` or `unsaved`. When no saved profile is active, the three active fields are `null`.

The metadata does not change individual gameplay settings or the existing startup policy. A legacy schema-2 file is still accepted; the new keys are populated on the next launch. The marker may be stale while the game is closed and is refreshed at startup.

## B-Hop patch integration for external tools

`bhop_patch` identifies the Wouff B-Hop PAK detected at game startup: `vanilla` (no known Wouff B-Hop PAK), `gpt`, `claude`, or `unknown` (conflicting/unrecognized installation). It is observational, not a live PAK switch; unrelated third-party PAKs are not covered. The field may be stale while the game is closed.

To stage a patch from another tool, close the game and run the installed profile script, without opening the chooser or launching the game:

```powershell
& "$GameRoot\ChainedTogether\Binaries\Win64\WouffProfileLauncher\v3\Start-Wouff-Profile.ps1" -GameRoot $GameRoot -StageOnly -Selection "0 1 0"
```

Selection is three integers: Race (0/1), B-Hop (0 Vanilla, 1 GPT, 2 Claude), reserved (0). Set Race deliberately, then start the game normally only if staging succeeded. Editing the JSON alone cannot change a PAK that is already installed. No launch or DLL toggle is requested by StageOnly.
