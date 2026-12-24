# Wouff Practice Lab — research preview

The first Godot 4.8 Compatibility project is an interactive **Checkpoint Browser** prototype, plus the original-primitives Movement Lab, not a playable physics replica of the original game yet. It loads a private derived map catalogue using a command-line argument, with synthetic placeholder landmarks if no catalogue is provided.

```bash
python tools/catalogue.py /path/to/L_Game02.json --sublevels /path/to/SubLevels.zip --output /private/path/catalogue.json
python -m unittest discover -s tools -p 'test_*.py'
godot --path project -- --catalogue=/private/path/catalogue.json
godot --headless --path project -- --catalogue=/private/path/catalogue.json --smoke
```

Actual private input: 21 levels, 133,867 exports, 239 rescue points, 3 visible checkpoints, 45 trampolines, 3 height markers. All 290 landmark root/component references resolved; the browser lists 287 landmarks excluding height origin markers. Native rescue target candidates use world sphere X/Y and arrow Z + 20 cm, but final character capsule clearance and teleport semantics still require in-game validation. No raw extracted assets or private catalogue are included in Git.

The interface has a vertical profile, category filter, search, clickable entries, scroll zoom and middle-drag pan. It intentionally does not teleport or claim a valid cut. Headless loading, filtering and selection passed; graphical verification and physics calibration remain pending. A permanent `Wouff-Godot-Test.bat` is implemented and its Windows bootstrap passed. The first release is being prepared; end-to-end download/cache and graphical playtesting are still distinct gates.

See [ROADMAP.md](ROADMAP.md).

## Movement Lab — research calibration

Open **Movement Lab** from the browser. The room is made of original primitives with an approximate player, ground, pad and elevated platforms. Vanilla blueprint-derived gravity (26 m/s²), jump delta (12.75 m/s) and pad impulse (30 m/s for the representative pad) provide initial parameters; horizontal acceleration, collision and native solver differences remain uncalibrated. Use WASD, Space, mouse; R resets, F5 records/saves, F6 replays, F2 returns to the browser. Input overlay displays actual per-tick controls, yaw/velocity and pad state. Recordings stay in `user://`.

A reset now recreates the player body and settles floor contact, instead of reusing stale collision state. Six Linux headless runs and four Windows headless runs (two processes, two repetitions each) matched exactly at 240 Hz with trajectory hash `86e98eae227c7139ed7cec1b95d2bbc174b0821c748bb2badddab33c05128601`. This is a controlled sandbox result, not a full arbitrary-route determinism guarantee or proof of Chaos equivalence.

```bash
godot --headless --path project res://Lab.tscn --fixed-fps 240 -- --smoke-lab
```

[Windows verification run](https://github.com/w0uFF/w0uFF-Together/actions/runs/51512424688): nine Python tests, launcher bootstrap, original Godot binary digest, browser smoke, four replay hashes and source package passed. The launcher caches the verified official Godot engine and checks release ZIP SHA256 before extracting. No Steam modification or proprietary data in the public package. For the private map, place `private_catalogue.json` alongside the permanent BAT once. It is not a validated teleport catalogue.
