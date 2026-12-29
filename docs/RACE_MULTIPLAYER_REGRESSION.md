# Race multiplayer regression — candidate, 2026-12-29

Owner report: two players, laptop at 60 FPS, both host assignments tried. After Restart Race the guest appeared as the black placeholder. Guest also saw nonfunctional floor teleporter markers (functional native markers remain correct), different pad height, and an abnormal interaction with the fast moving wall. Players still collide; owner requires no player-player collision in every Race format while preserving environmental collisions. Other online game modes were not tested.

## Candidate scope

- Full reload used to finish after a single selection restore attempt, regardless of guest actor association and success. Wait for the complete matched roster and authoritative associated lobby actors inside the original deadline. Preserve valid choices changed while waiting; no automatic Play or delayed writes after the next run begins. Flush dormancy and update the real lobby actors, including character name. Do not clear the new world's legitimate `BeginLevelsLoaded` notification. Restore mode/countdown once, not every frame. Leave native local-coop reset unchanged.
- Guest Race only: suppress the mesh/decal presentation of explicitly `bIsDebug` native teleporters using a bounded streamed-level walk. Functional teleporters are not edited. No collider, destination, claim state or overlap changes. Restore original changed presentation when the feature is inactive.
- Detailed local CSV appends native replicated/resync locations, teleport flags, moving-object flag, desync duration and hard-snap thresholds; also records the four character collision components' actual channels, enabled modes, blocking/overlap masks and physics state. No player names, no network/velocity/collision writes. This is diagnostic evidence for pad/wall and player collisions, not a confirmed physics fix.

## Acceptance on two PCs

Both players use the same verified build, same B-Hop PAK choice, no Fly/TP assists. Start with a fresh Race and repeat after Restart Race. Check both players' actual selected characters, native teleporter visibility and functionality. Record both clients with Character Telemetry → Detailed physics → Start recording; repeat the same pad (plain bounce and correctly timed jump separately), moving wall and intentional player contact; stop and save both CSVs. Record host/guest roles and FPS cap. Swap hosts; then compare at matched FPS, not only laptop 60 vs host high FPS. Avoid promoting physics changes until the native authority, collision masks and event differences distinguish causal mechanisms. Test Race 1v1, 3-player and 4-player configurations, plus normal online reset and local-coop native reset, before treating the multiplayer behavior as confirmed.

Portable policy tests passed; the generated SDK declarations support the read-only fields and visual APIs. Two-PC runtime validation remains outstanding; the owner explicitly approved Public availability before the multiplayer playtest.
