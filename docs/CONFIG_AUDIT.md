# Configuration coverage audit

The startup index contains editable `next_launch` (DLL, Race PAK, B-Hop PAK, skip intro, update channel), `startup_profile`, `apply_current_settings`, `current_settings`, and `global_preferences`. Named preset JSONs use the same validated settings serializer as current_settings. No startup changes are inferred from observed `bhop_patch`, active profile metadata, or run status.

| Existing settings area | JSON location |
| --- | --- |
| Launch profile / vanilla / GPT / Claude / Race / DLL / skip splash / channel | next_launch and startup_profile |
| Fly on/off, speed, wheel, pitch, hold/toggle; free camera and teleport enable | current_settings [FLY], [TRAINING] |
| Timer, splits, auto split/save, timing method, both timing methods, imported splits source/map/matching | current_settings [HUD] and split fields |
| Input overlay, timer, race minimap, ghost height/cards, coordinates, all custom placements | current_settings [HUD], [GHOSTS] |
| OBS routes and capture backgrounds, two desktop window rectangles | global_preferences |
| Race duration and native unlock | current_settings [RACE] |
| Full reset vs vanilla reset | current_settings [RESET] |
| Ghost record/play, picker limits, native marker/opacity, selection, compatible only, cancel on assists, minimum run filter | current_settings [GHOSTS] |
| Ghost favorites filter, auto cleanup and retention | global_preferences; favorite identity list is existing ghost_archive/library.json |
| All seven action keys | current_settings [HOTKEYS] |
| Both menu keys, menu opens at startup, Discord presence, external link destination, diagnostic console | global_preferences |
| Hitbox toggle, radius, segments, color, proximity and foot | current_settings [HITBOX] |
| Detailed telemetry preference | current_settings [TELEMETRY] |

Master pause/resume, start/stop Fly, individual teleport, record/capture, choose a saved rescue position, restart, delete/export/restore ghost, split now/reset and diagnostic traces are actions rather than settings. They must not be automatically executed by opening/editing a persistent profile. Actual run state and applied-patch detection are observations. Existing custom position and checkpoint files, split plans, ghost favorites and archives remain data files, not preset flags. The UI's session-only navigation/filter choices and temporary drafts are not recorded as gameplay or startup config. UI selection of a named startup preset opts out of current-settings restoration. Default keeps existing clean all-off startup; restoring current settings is opt-in.
