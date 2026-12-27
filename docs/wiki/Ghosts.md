# Ghosts

[← Home](Home.md)

## Record your own run

1. Press **Insert** and open **Ghosts**.
2. Enable **Record each run** (on by default).
3. Start a new run through the game.
4. Leave or restart to save the recording according to your save filter.

If a local player pose was missing at GO, recording cannot start for that attempt. Retry on the next run.

## Play your recordings

1. Enable **Play selected ghosts**.
2. Select your recordings under **My ghosts** before GO. In Dev beta.26, the list appears beside Record/Play; use **View all ghosts** to open the full list.
3. Start a new run. Recording and playback can both be enabled.

**Max simultaneous ghosts** controls how many selected recordings play at once: 1–100, default 16. With more than the limit selected, only the first eligible selection up to the limit plays. Higher limits are experimental and may affect performance and memory.

Automatic best selection is optional. **Auto-pick best ghosts** (Dev beta.23) is in Play Ghost alongside **Max simultaneous ghosts**. Public beta.17 labels it **Auto-pick best ghosts only when none are selected**. Your selected ghosts always take priority.

Ghosts must match the exact map, game version and starting position. Official maps and individual Steam Workshop maps remain separate. Unknown Workshop maps cannot play ghosts safely.

## Appearance and live comparison

Under **Ghosts → Advanced settings → Recording & appearance** (Public beta.17) or **Ghost appearance** (Dev beta.23), use **Ghost display** to choose a 3D character or simplified marker, and **Ghost appearance** to choose translucent or solid. **Show ghost height cards** shows the live height difference (green ahead, red behind); up to 16 cards are displayed. **Show ghost session status** displays recording/playback state.

## Library

**Dev beta.27:** compact Record Ghost and Play Ghost cards are stacked on the left; inactive save-filter thresholds are greyed out. The wider library on the right previews up to five matching recordings, depending on available space. **View all ghosts** opens the full list without nested scrolling; **< Back** returns to Ghosts. Dev beta.20–25 used **Open Ghost Library**.

- **Import Ghost**: open a shared `.wghost` file. In Dev beta.20, **Importing...** appears while the file picker and import run in the background.
- **Export selected ghosts** (Public beta.17) / **Open selected files in Explorer** (Dev beta.26): select the original files in Windows Explorer for sharing; it does not create duplicate files.
- **Refresh archive list**: rescan the library when outside an active recording or playback session.
- **Open archive folder**: find the files on your PC.
- **Select all shown** / **Clear all selections** (Dev beta.26 onward): manage checked recordings across the current filters, not only the preview. Public beta.17 uses **Select all** / **Clear selection**.
- **Delete selected ghosts**: move selected recordings into Trash after confirmation. **Undo last deletion** is available for that operation.
- Star a recording to protect it from automatic cleanup. **Show favorites only** filters the list; it does not change the protected status.
- **Current SDK only** (Public beta.17) / **Current game version only** (Dev beta.26) filters recordings from incompatible game versions.

**Dev beta.24 onward:** a confirmed rescue teleport is intended to keep the current recording continuous when assisted recording is allowed. Live game verification is pending. In Dev beta.26, pausing Ghosts stops recording and keeps the partial run only if your save filter permits it; partial recordings are excluded from automatic best selection.

The library displays the run's player, map, peak height, time and RACE/WINGS tags when applicable. Assisted recordings are kept by default and labelled Assisted. They are excluded from automatic best selection. Enable **Cancel recording on Fly / manual teleport** (Public beta.17) or **Cancel on Fly / manual teleport** at the top of Record Ghost (Dev beta.26) if you prefer not to record assisted runs.

## Save only useful recordings

Open **Save recordings only if** in **Advanced settings → Recording & appearance** (Public beta.17) or in **Record Ghost** (Dev beta.23). Options include saving every run (default), a minimum peak height, a minimum duration, either condition or both.

The filter is checked when the run ends; a fall does not erase the peak height. If map-floor information is unavailable, the filter uses gained height instead.

**Save last short run anyway** keeps the most recent attempt that was skipped by the filter, without changing your other recordings.

## Cleanup

Under **Advanced settings → Ghost library cleanup**, automatic cleanup is off by default. Choose a retention period of 1–365 days (default 30). Favorites and selected/profile-selected recordings are protected. Cleanup runs outside gameplay and leaves Exports and Trash untouched in Public beta.17.

**Dev beta.18:** Trash now expires after 24 hours; existing Trash files receive a fresh 24-hour grace period. **Empty Trash** requires confirmation. These changes are not in Public beta.17.

[Next: Speedrun and LiveSplit →](Speedrun-and-LiveSplit.md)
