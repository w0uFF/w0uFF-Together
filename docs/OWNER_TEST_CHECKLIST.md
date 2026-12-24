# Owner testing — one current build, not every intermediate build

Use the [main README](https://github.com/w0uFF/w0uFF-Together/blob/main/README.md) for the latest verified native DLL and separate Godot preview. Do not download every older candidate. Windows compilation and portable fixtures do not certify live behavior.

## Native mod — short solo/private practice first

1. Close the game completely. Install the latest release DLL into the game's actual `ChainedTogether/Binaries/Win64` directory and verify its SHA-256 against the release's `SHA256SUMS.txt`. After launching, check the DEV label. If the menu disagrees with the release, use the local loaded-build diagnostics where available. Do not ignore security warnings.
2. Flight: user-controlled enable toggle, N start/stop, W/A/S/D camera-relative direction and correct left/right, Space/Ctrl vertical, Shift temporary boost, scroll and manual speed. Free Camera is separate.
3. Training: browser search and one nearby known rescue point. Check & Teleport only when the live safety checks succeed. Personal Ghost Practice: save one short attempt, reset to the same start, compare its visual ghost. Optionally select that saved archive explicitly. Do not treat the HUD as official race ranking.
4. Speedrun: enable practice timer, create a manual split, F9 start/split, F10 reset, then export and re-import a practice .lss. Check name/trigger editing and that cancelled imports leave the draft unchanged.
5. The most useful calibration sample: with a vanilla practice profile and no Fly or teleport, **Character Logs → Start calibration capture**. Record 15–30 seconds of normal movement, a regular jump and a pad contact (an attempted boost is helpful but not required). Stop, Export CSV, then Copy latest CSV path. Send the one CSV privately. Do not record an entire map.
6. Optional chain lifecycle observation: in a normal private chained session, use Settings → Runtime diagnostics → Copy loaded build diagnostics (the Local chain state tree is read-only). If comparing with an existing unchained profile, capture it separately after normal restart; do not mutate a running session. This is diagnostic only and does not enable live Unchained.
7. Optionally move one HUD widget, restart, and confirm its position was restored. Race/B-Hop, remembered launcher choice and actual private multiplayer behavior can be verified afterwards. No public/ranked testing; do not claim native runtime acceptance from compilation alone.

## Godot and TAS research

- Keep the same permanent Godot BAT. Use F3 to watch the synthetic verified route and F4/R to race its noncolliding reference ghost at the common start. Use the private audio import only if desired; the source package contains no audio assets.
- Optional playback stepping, local input history/CSV export and 3D catalogue navigation are documented in the [Godot README](https://github.com/w0uFF/w0uFF-Together/blob/dev/godot-practice-simulator/godot/README.md) when published.
- The one existing private geometry export v2 is the missing dependency near the 397 m pad; run that once and send its archive privately. No additional native exports are needed until that result is examined.
- Synthetic laboratory timings are measurements of the Godot model, not claims about the commercial game's exact physics, real-map skips or records.

All official human runs must follow the relevant category rules and be performed in the unmodified game, separately from practice and TAS experiments.