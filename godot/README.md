# Wouff Practice Lab — research preview

The first Godot 4.8 Compatibility project is an interactive **Checkpoint Browser** prototype, not a playable physics replica yet. It loads a private derived map catalogue using a command-line argument, with synthetic placeholder landmarks if no catalogue is provided.

```bash
python tools/catalogue.py /path/to/L_Game02.json --sublevels /path/to/SubLevels.zip --output /private/path/catalogue.json
python -m unittest discover -s tools -p 'test_*.py'
godot --path project -- --catalogue=/private/path/catalogue.json
godot --headless --path project -- --catalogue=/private/path/catalogue.json --smoke
```

Actual private input: 21 levels, 133,867 exports, 239 rescue points, 3 visible checkpoints, 45 trampolines, 3 height markers. All 290 landmark root/component references resolved; the browser lists 287 landmarks excluding height origin markers. Native rescue target candidates use world sphere X/Y and arrow Z + 20 cm, but final character capsule clearance and teleport semantics still require in-game validation. No raw extracted assets or private catalogue are included in Git.

The interface has a vertical profile, category filter, search, clickable entries, scroll zoom and middle-drag pan. It intentionally does not teleport or claim a valid cut. Headless loading, filtering and selection passed; graphical verification and physics calibration remain pending. A permanent Windows test BAT will be provided when a runnable, verified package is ready.

See [ROADMAP.md](ROADMAP.md).
