# Training and Flight

[← Home](Home.md)

## Practice checkpoints

1. Press **Insert**, then open **Training**.
2. Enable **Checkpoint shortcuts** if you want to save and recall your own positions.
3. Press **Z** to save your current position and **Q** to recall the last saved position (default bindings).
4. Open **Advanced settings → Checkpoints** to choose a known cut and capture its start. Press **F8** to repeat the selected cut.

For native checkpoints, choose **Open Checkpoint Browser**, select **Filter → Rescue points**, pick a destination and click **Check & teleport (experimental)**. This works independently of the checkpoint hotkey toggle. It requires local/private host authority and Fly to be off. Some visible checkpoints are landmarks, not rescue destinations.

## Fly

In **Training → Flight**, enable **Fly shortcut**. Use **Start Fly** or press **N** (default), then **Stop Fly** to return to normal movement. Fly is intended for solo or private host practice.

| Default input | Action |
| --- | --- |
| N | Toggle/hold Fly, when enabled |
| W A S D | Camera-relative movement |
| Space / Ctrl | Ascend / descend |
| Shift | Temporary speed boost |
| Mouse wheel | Adjust base speed, when enabled |

Choose **Slow**, **Normal** or **Fast** for a quick speed setting. Open **Training → Advanced settings → Flight** for custom speed, hold/toggle mode, Free Camera and more controls. **F7** is the default Free Camera shortcut when enabled.

Fly and mod teleports mark a speedrun as assisted; they do not produce new clean split records.

## Full map reload

**Training → Full map reload** lets you choose full map reload or the original game reset. The host can reload either official map, resetting obstacles and returning players to character selection. Press **Play** again to begin a fresh run.

| Mode | Button | Result with full map reload |
| --- | --- | --- |
| Solo / Online | Reset Game | Full map reload |
| Race | Restart Race | Full map reload; keeps custom duration |
| Lava | Retry (Game Over) | Full map reload |
| Local Co-op | Reset Game | Original game reset, unchanged |

Mode, characters, cosmetics, teams and player identities are restored where possible. Ghosts save according to their recording filter, and the timer starts with the next run. Do not mix the native reset implementation with the old standalone Full Reset PAK.

## Analyze movement

Open **Training → Advanced settings → Character logs**. Enable **Detailed physics (recommended)** and export the capture to CSV to study position and movement. Recording is opt-in.

**Dev beta.18:** the Fly controls have been simplified; full map reload has moved to **Settings**. The Public guide above continues to match beta.17.

[Next: Race and B-Hop →](Race-and-B-Hop.md)
