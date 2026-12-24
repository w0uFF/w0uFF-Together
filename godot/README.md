# Wouff Practice Lab — research preview

The first Godot 4.8 Compatibility project is an interactive **Checkpoint Browser** prototype, plus the original-primitives Movement Lab, not a playable physics replica of the original game yet. It loads a private derived map catalogue using a command-line argument, with synthetic placeholder landmarks if no catalogue is provided.

```bash
python tools/catalogue.py /path/to/L_Game02.json --sublevels /path/to/SubLevels.zip --output /private/path/catalogue.json
python -m unittest discover -s tools -p 'test_*.py'
godot --path project -- --catalogue=/private/path/catalogue.json
godot --headless --path project -- --catalogue=/private/path/catalogue.json --smoke
```

Actual private input: 21 levels, 133,867 exports, 239 rescue points, 3 visible checkpoints, 45 trampolines, 3 height markers. All 290 landmark root/component references resolved; the browser lists 287 landmarks excluding height origin markers. Native rescue target candidates use world sphere X/Y and arrow Z + 20 cm, but final character capsule clearance and teleport semantics still require in-game validation. No raw extracted assets or private catalogue are included in Git.

The interface has a vertical profile, category filter, search, clickable entries, scroll zoom and middle-drag pan. It intentionally does not teleport or claim a valid cut. Headless loading, filtering and selection passed; graphical verification and physics calibration remain pending. The permanent [`Wouff-Godot-Test.bat`](https://github.com/w0uFF/w0uFF-Together/releases/download/godot-lab-dev-2/Wouff-Godot-Test.bat) is available in [Godot Lab dev 2](https://github.com/w0uFF/w0uFF-Together/releases/tag/godot-lab-dev-2). Windows download, SHA256, extraction and cache reuse passed end-to-end. Use dev 2, not dev 1's superseded launcher. Graphical playtesting remains required.

See [ROADMAP.md](ROADMAP.md).

## Movement Lab — research calibration

Open **Movement Lab** from the browser. The room is made of original primitives with an approximate player, ground, pad and elevated platforms. Vanilla blueprint-derived gravity (26 m/s²), jump delta (12.75 m/s) and pad impulse (30 m/s for the representative pad) provide initial parameters; horizontal acceleration, collision and native solver differences remain uncalibrated. Use WASD, Space, mouse; R resets, F5 records/saves, F6 replays, F2 returns to the browser. Input overlay displays actual per-tick controls, yaw/velocity and pad state. Recordings stay in `user://`.

A reset now recreates the player body and settles floor contact, instead of reusing stale collision state. Six Linux headless runs and four Windows headless runs (two processes, two repetitions each) matched exactly at 240 Hz with trajectory hash `86e98eae227c7139ed7cec1b95d2bbc174b0821c748bb2badddab33c05128601`. This is a controlled sandbox result, not a full arbitrary-route determinism guarantee or proof of Chaos equivalence.

```bash
godot --headless --path project res://Lab.tscn --fixed-fps 240 -- --smoke-lab
```

[Windows project verification run](https://github.com/w0uFF/w0uFF-Together/actions/runs/51512424688): nine Python tests, launcher bootstrap, original Godot binary digest, browser smoke, four replay hashes and source package passed. The launcher caches the verified official Godot engine and checks release ZIP SHA256 before extracting. No Steam modification or proprietary data in the public package. For the private map, place `private_catalogue.json` alongside the permanent BAT once. It is not a validated teleport catalogue.

[Corrected launcher verification](https://github.com/w0uFF/w0uFF-Together/actions/runs/51512985675) and [dev 2 publication / end-to-end verification](https://github.com/w0uFF/w0uFF-Together/actions/runs/51513457212) passed. Private owner kit includes the derived catalogue alongside the permanent BAT; public releases deliberately exclude this file. The owner-provided audio ZIP has 90 files (15 WAV, 75 Bink Audio). Audio inventory is private; no original game audio is shipped publicly.

## Collision research (next candidate)

`python tools/collision_catalogue.py /path/to/L_Game02.json --sublevels /path/to/SubLevels.zip --output-dir /private/path/collision` resolves local convex BodySetup elements and inventories mesh dependencies without publishing original assets. Current input yields 9,482 convex candidates (148,360 triangles), 47,558 static-mesh references to 2,167 unique packages; 114 explicit no-collision bodies are excluded and 387 non-convex elements remain unexported. Collision profiles and static-mesh/complex collision still need validation; none of these candidates is certified walkable.

[Godot Lab dev 3](https://github.com/w0uFF/w0uFF-Together/releases/tag/godot-lab-dev-3) adds an **Inspect nearby 3D** viewer for a selected landmark, using optional private `convex_candidates` data in the catalogue. It renders only a bounded local region and has orbit/zoom/radius controls. Headless loading of real private geometry (179 shapes, 6,276 triangles in the smoke region), empty catalogue behavior, browser regression, movement replay and all 13 Python tests passed on Linux. [Windows CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51514768544) and [publication/download-cache verification](https://github.com/w0uFF/w0uFF-Together/actions/runs/51514903413) passed. Keep the permanent BAT from dev 2; only the private catalogue may need updating. The 3D scene is visualization only, not a physical replica or teleport target.

## Personal ghost history — dev 4

[Godot Lab dev 4](https://github.com/w0uFF/w0uFF-Together/releases/tag/godot-lab-dev-4) adds personal ghost runs to the original-primitives Movement Lab. F5 records/saves input and sampled poses, F6 remains deterministic input playback, R resets to race the most recent archived runs, F7 toggles ghosts and F8 cycles the count (1/3/5/10). Ghosts are translucent, collisionless meshes, do not influence physics or occupy network slots, and have a live height-gap HUD. Up to ten recent pose files are loaded; records remain local and are not deleted. Ghost pose samples are 30 Hz (exact per-tick input replay is separate), with a 20-minute recording cap and validation of format, finite bounded coordinates and sample indexes.

Two Linux and two Windows ghost recordings had identical 113-sample paths; interpolated poses, invalid records, count and visibility tests passed. The physics digest remains identical to dev 2. [Windows project build](https://github.com/w0uFF/w0uFF-Together/actions/runs/51516484264) and [release/BAT end-to-end verification](https://github.com/w0uFF/w0uFF-Together/actions/runs/51516682966) passed. Keep the existing permanent BAT and private catalogue. The HUD is a research comparison of altitude and elapsed time, not an official race ranking or full-route TAS. Graphical testing is pending.

## Pad timing and route-search diagnostics

The decoded character logic has two relevant branches. A normal pad reset clears both body velocities before a delayed (0.01 s) impulse. A separate local-player fall probe runs only when alive, not climbing and vertical velocity is strictly below -200 cm/s. It sweeps a 20 cm sphere down to about 1.1 times capsule half-height; when its target implements the pad interface, it passes three times the interface-returned force to the bounce handler. The precise interface implementation for the representative pad is still missing, so do **not** substitute the actor's 3,000 cm/s override as a confirmed interface return. The jump input has independent grounding and hit-normal checks, including a 50 cm sphere trace extending 10 cm below its starting location and a strict impact-normal Z threshold of approximately 0.7. This supports a timing hypothesis but is not a measured native pad-boost window. A fall-probe diagnostic therefore requires an explicit independent interface force and never silently uses the map override.

The source-only `tools/surface_candidates.py` merges contiguous outward, coplanar top triangles into candidate support patches, excludes explicitly non-blocking profiles and uses an adjustable projected support radius. It calculates optimistic ballistic reachability with the decoded gravity/jump values and the lab's provisional horizontal speed, **without** certifying collision response, trajectory clearance, acceleration or any usable skip. It refuses to generate a candidate chain if the start is farther than 2.5 m from available candidate support.

Private-data trial around the representative CarRace 397 m pad: 10 local convex shapes, five candidate support patches and 20 optimistic graph edges, but the nearest support candidate is approximately 62 m away. **No candidate route** was produced. This is a useful coverage failure, not a cut; the actual floor/static-mesh collision packages are necessary before optimizing the route. The owner received a targeted 18-mesh exporter and map inventory tool; both Windows PowerShell variants passed eight synthetic checks in [the exporter fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51517400910). Actual game extraction is pending. The target pad Blueprint's interface implementation is an additional calibration dependency.

25 Python tests passed on Linux, and [Windows project verification](https://github.com/w0uFF/w0uFF-Together/actions/runs/51518238258) passed with those tests and the existing Godot smoke regressions. Real game assets, candidate coordinates and private exports remain unpublished.

## Scripted pad timing demonstration — dev 5

[Godot Lab dev 5](https://github.com/w0uFF/w0uFF-Together/releases/tag/godot-lab-dev-5) adds F9 to replay the measured best synthetic pad jump, and F10 to compare the no-jump baseline. The overlay displays the actual replayed inputs (not an autonomous AI). An 18-trial sweep tested one-tick jumps from eight ticks before through eight ticks after baseline contact, plus the no-jump baseline. Two Linux executions and Windows produced the same best-sequence digest `865b07694e6ac6bfb7328858254515d37ddb8498ea3ee08a82e2e4d5558ab753`. In this primitive 240 Hz laboratory only, contact is tick 318, best jump tick 321, baseline apex 18.171 m, boosted apex 35.982 m. This is **not a measured native game pad-boost window** and not a certified cut. [Windows build](https://github.com/w0uFF/w0uFF-Together/actions/runs/51519867116) and [release/BAT end-to-end verification](https://github.com/w0uFF/w0uFF-Together/actions/runs/51520136482) passed, preserving the existing single permanent BAT and user recordings.

The private geometry exporter v2 offers the same 18 mesh packages plus the missing pad interface Blueprint in one export; [Windows fixtures](https://github.com/w0uFF/w0uFF-Together/actions/runs/51519594872) passed on PowerShell 5 and 7. Actual extraction and native calibration are still required.

## Native-inspired air-control experiment — dev 6

[Godot Lab dev 6](https://github.com/w0uFF/w0uFF-Together/releases/tag/godot-lab-dev-6) introduces F11 to toggle an optional projected-velocity air-control model based on decoded movement logic. The acceleration gate changes with vertical velocity and preserves existing horizontal momentum. The default laboratory remains unchanged; F9/F10 retain the original synthetic comparison. This model does not reproduce the entire Unreal Chaos solver or certify native B-Hop timing. Two executions per platform were deterministic; Linux and Windows agreed at millimetre precision (raw float hashes differ). [Windows build](https://github.com/w0uFF/w0uFF-Together/actions/runs/51523493046) and [release/BAT end-to-end verification](https://github.com/w0uFF/w0uFF-Together/actions/runs/51523670955) passed. Keep the existing permanent BAT. Real native calibration and graphical testing remain pending.

## Coupled rigid-body diagnostic — dev 7

[Godot Lab dev 7](https://github.com/w0uFF/w0uFF-Together/releases/tag/godot-lab-dev-7) adds a separate diagnostic accessible from the browser. The observed 300 kg sphere, 76 kg capsule, 64 cm offset, disabled automatic gravity and sphere-only gravity force are represented with an approximate Godot pin joint and collisionless original primitives. Compare sphere-only and both-body acceleration for one second, and vary the assumed sphere radius. Both Linux and Windows measured 19.74506 versus 24.74712 m/s (ratio 0.797873, matching the ideal 300/376 mass ratio); two radii gave the same isolated result. This is not a measurement of native game gravity, contact behavior or Chaos constraints. [Windows build](https://github.com/w0uFF/w0uFF-Together/actions/runs/51525617972) and [release/BAT end-to-end verification](https://github.com/w0uFF/w0uFF-Together/actions/runs/51525866299) passed; existing replay/ghost/pad/air tests remain unchanged. The permanent BAT updates the preview.
