# Wouff Together — development roadmap

Owner-confirmed direction, December 24, 2026. All UI, public documentation and release notes are English. Builds remain experimental prereleases. Keep the UE mod and Godot simulator independent; do not merge proprietary extracted game assets into this repository.

## Current baseline
- dev-36-6: Fly confirmed on dev-36-5; Race and B-Hop tabs confirmed separately on dev-36-6. A/D correction and filtered player-state diagnostics require runtime confirmation. Solo Race, 1v1, two-hour custom timer, Free Camera and host Fly are owner-tested; 3/4-player behavior and TP need more testing.
- dev-36-7: custom Fly speed entry alongside quick slider, 100–100,000 cm/s; Shift and wheel; CI pending. Do not equate compilation with runtime validation.
- Vanilla Race host unlock: 1–4 real players, optional no player collision; retain host-only global Race rules. Non-host settings read-only. Independent normal B-Hop vs Race preferences, Vanilla, GPT Strict Revert and JnkProd (Claude; credit JnkProd). Cooked PAK currently global until restart, and modified Race is locked pending peer compatibility.
- Free Camera (F7) separate from Fly (N), in-tab arming and Toggle/Hold mode, QWERTY movement, Space/Ctrl vertical, wheel, Shift boost. Keep existing controls and all working features.
- UI activations belong in their own tabs; Settings general only. No redundant private practice checkbox. Clarify loaded build and actual native state.

## Priority 1: profile and practice usability
- Steam launch path: a reversible wrapper/launcher, without replacing the original executable, apply verified local PAK choices before game starts; Vanilla/GPT/JnkProd choices, Remember My Choice (skip UI next launch), one explicit Play button. A menu action Restart with Launcher returns to chooser. Verify Steam integration and rollback before publishing. Until supported, launcher requirement must be explicit, not falsely advertised as simple restart.
- Real live B-Hop switching is a later task. Normal non-Race profile and Race host-selected profile must be independent; on Race all equipped peers must apply the host's exact rules, and incompatible/missing peers must be shown by name; never claim compatibility before verified. Vanilla Race only requires host. Keep solo practice separate and do not mix profiles in a course.
- Live reversible Unchained: use native server attachment/constraint logic, retain roster; detach and reattach in-game. Experimental until owner test. Full Restart Map distinct from Quick Reset: reload same private session/map and reset obstacle timing, not just character position. Mirror Duo: true second local character, own physics and actual chain, mirrors movements/jumps to test and play solo. Spectator/commentator 5th slot, cycling observations/free camera, later.
- Host Fly in solo/private practice, including Race practice as agreed; leave clients unchanged. Race settings host-only, default vanilla, custom countdown slider and text saturated 60–2,147,483,647 seconds. No official records with mod-assisted movement.

## Priority 2: checkpoint browser
- Source checkpoints from the native rescue points (Beginner's highest-reached teleport), all visible checkpoints/fountains, pads and later validated cut locations. Data is private. Resolve actual native sphere/arrow destinations/rotations from level exports; validate walkable surfaces and safe capsule clearance before allowing teleport. Identify map, not just altitude. Separate original and Return to Hell.
- Dedicated attractive Checkpoint Browser window rather than a giant list in Settings. Vertical interactive map: zoom, pan, player location, all accessible safe points and labels, selection, search, altitude, section/map filters, and explicit Teleport. Default map auto-detected and browse other map without cross-map teleport. Local preview schematic first; actual thumbnails later if capture available.
- Named persistent personal checkpoints with description, editable saved locations, import/export map-scoped packs, default curated set independent of user saves; export allows owner to share new checkpoints. Mouse4 default checkpoint recall (confirm exact action before changing existing bindings). Training TP only when enabled, local or private host practice. Preserve working checkpoints and existing saves.

## Priority 3: speedrun tooling and ghosts
- Actual local input overlay (game input, not background key capture): WASD, jump, mouse movement, speed/ground state; optional and configurable. Character CSV telemetry with input/event timestamps and precise pad/jump analysis.
- Integrated Speedrun tab and LiveSplit-like timer, splits, PB comparisons, map-specific automatic triggers, import/export .lss if accurate; full map reset to synchronize obstacle cycles.
- Private Race minimap shows real players' locations/altitudes/color and delta; never query hidden information not legitimately replicated. On-screen HUD participants, true live rankings and gap where available. Non-player ghosts are not network participants, collisionless and clearly labeled.
- Record own runs with input + timed transforms/animation and map/version/rules; replay deterministically where possible, visually ghost paths otherwise. Race against one to ten PBs, last runs or TAS ghost, selectable opacity/color and clocks. Include them in practice minimap and HUD, no effect on physical simulation, lobby player count or rankings. Compare runs by split/position; no submission as human runs.
- TAS and Godot independent simulator branch: dev/godot-practice-simulator. See its roadmap for research, calibration and reference ghosts. New skips may be practiced and reproduced manually in vanilla runs; respect speedrun category/moderator rules, no automated/modified record submissions.

## Release gate
Every candidate: portable tests, verified Windows compilation and checksum, exact source archive, visible build identifier, English README and release notes; publish as separate prerelease without overwriting prior DLL. Owner test in-game; keep unverified features labeled. Validate old saved profiles and inputs. 
