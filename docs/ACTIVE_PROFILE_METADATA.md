# Active profile metadata

In the Wouff Together configuration folder, open `Profiles/startup.json`. The mod updates this file atomically whenever it successfully loads or saves a profile, creates one, renames the loaded profile, deletes it, or starts. For example:

```json
{
  "schema_version": 2,
  "startup_profile": "Default",
  "active_profile": "My preset",
  "active_profile_id": "my preset",
  "active_profile_file": "My preset.json",
  "active_profile_kind": "saved"
}
```

- `startup_profile` is the profile chosen for the next launch. Editing the active fields does not load a preset.
- `active_profile` and `active_profile_id` identify the last successfully applied runtime profile. The ID is the case-insensitive profile key, not an immutable UUID; it changes when the profile is renamed.
- `active_profile_file` is the exact filename relative to `Profiles/`; built-in presets have no separate file.
- `active_profile_kind` is `saved`, `built_in` or `unsaved`. When no saved profile is active, the three active fields are `null`.

The metadata does not change individual gameplay settings or the existing startup policy. A legacy schema-2 file is still accepted; the new keys are populated on the next launch. The marker may be stale while the game is closed and is refreshed at startup.
