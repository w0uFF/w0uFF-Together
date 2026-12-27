# Training and Flight

[← Home](Home.md)

## Practice checkpoints

1. Press **Insert**, then open **Training**.
2. Enable **Checkpoint shortcuts** if you want to save and recall your own positions.
3. Press **Z** to save your current position and **Q** to recall the last saved position (default bindings).
4. Open **Advanced settings → Checkpoints** (Public beta.17) or **Advanced settings → Cuts & saved positions** (Dev beta.22) to choose a known cut and capture its start. Press **F8** to repeat the selected cut (default).

**Dev beta.22:** the main Checkpoints card includes the **Save current position** and **Recall last position** shortcuts.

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

Choose **Slow**, **Normal** or **Fast** for a quick speed setting. **F7** is the default Free Camera shortcut when enabled.

- **Public beta.17:** custom speed, hold/toggle mode and Free Camera are under **Advanced settings → Flight**.
- **Dev beta.22:** the Flight card contains the hotkey, **Activation mode**, **Follow camera pitch**, speed slider, **Custom speed** and **Mouse wheel adjusts speed**. Free Camera has its own card.

Fly and mod teleports mark a speedrun as assisted; they do not produce new clean split records.

For reset behavior, see [Full map reload](HUD-Profiles-and-Discord.md#full-map-reload).

## Analyze movement

Open **Training → Advanced settings → Character logs**. Enable **Detailed physics (recommended)** and export the capture to CSV to study position and movement. Recording is opt-in.

**Dev beta.22:** **Enable Fly hotkey** is the Flight switch. Training Advanced contains only cuts and saved positions, B-Hop and character logs.

[Next: Race and B-Hop →](Race-and-B-Hop.md)
