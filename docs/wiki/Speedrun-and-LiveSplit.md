# Speedrun and LiveSplit

[← Home](Home.md)

## Start timing

Open **Speedrun** before a new run.

- **Enable timer** shows the selected timing method (Dev beta.27) or game time (Public beta.17).
- **Enable splits** adds split tracking using a map-specific plan.
- **Enable AutoSplit** advances splits at configured gates. It is on by default; disable it for manual splitting.

These are independent controls. In Dev beta.27, choose **Timing method → Real Time (RTA)** (default) or **Game Time (IGT)**. The timer digits remain aligned as milliseconds change. Method changes during a run apply to the next attempt.

Available actions in the menu include **Start**, **Split**, **Stop** and **Reset**. Reset returns the timer to zero and waits for the next start. Default shortcuts: **Page Up** starts/stops the timer or starts/advances a split attempt; **Page Down** resets the attempt. Change them under **Advanced settings → Keyboard shortcuts**.

## Game Time vs Real Time

| Clock | Meaning |
| --- | --- |
| Real Time (RTA) | Local monotonic elapsed time from the observed native start (GO), including Alt-Tab time |
| Game Time (IGT) | Native game time; subseconds are estimated from the game world clock |

Both final times freeze at completion. If GO was missed or the wall-clock origin was lost, RTA is unavailable; the mod never substitutes IGT as RTA.

**Public beta.17:** the main timer and split history use IGT only; older RTA records remain separate.

**Dev beta.27:** the selected timing method controls the main timer, PB, deltas and comparisons. IGT and RTA are never mixed. **Save both timing methods** is ON by default. Turn it off to save only the selected method; existing records for the other clock stay intact. Both preferences are saved in profiles.

**Dev beta.26:** pausing all session mods hides an already running timer without stopping its timing. The Speedrun category switch itself requires the current timer to stop or the attempt to finish first.

## Split plans

1. In **Splits & history** (Public beta.17) or **Split map & auto-save** (Dev beta.23), choose **Hell To Heaven** or **The Corporate Ladder** in the lobby.
2. Choose **Load map reference gates** or **Import LiveSplit (.lss)**. In Dev beta.23 these actions are under **Split plans**.
3. Enable **Match automatic gates on import** if you want matching imported split names to use the map's built-in gates.
4. Start your run. Use manual splits for unmapped gates.

The Corporate Ladder includes 11 native checkpoint rules with bypass detection. **Lightbringer** auto-splits at the game's native finish signal when AutoSplit is enabled and all preceding splits are complete. ASL scripts are not executed.

Manage individual gates under **Advanced settings → Edit split route**. Use the correct map's plan; the two official maps have separate plans and records.

## Read the HUD

- Green: ahead of PB.
- Red: behind PB.
- Neutral: equal or not eligible for a clean comparison.
- Gold: best segment. The numeric delta shows the time gained or lost.

The HUD includes previous segment, sum of best segments and best possible time when comparison data exists.

**Fly used** and **Teleport used** count actual Fly activations and successful teleports during the run, not enabled hotkeys. Native Race teleports are excluded. Assisted runs do not set new clean split records.

**Dev beta.27:** the Teleport used counter includes confirmed native rescue teleports; native Race teleports remain excluded. The timer and recording are intended to continue across a rescue without creating a new attempt. Native rescue count and continuity still need live game verification.

## Import and export LiveSplit files

Import `.lss` files through **Import LiveSplit (.lss)**.

- **Public beta.17:** RTA-only files import their split names and route, not IGT records.
- **Dev beta.27:** Game Time and Real Time PBs and best segments import separately. Select RTA to use RTA-only comparisons; RTA records are never converted into IGT.

**Export LiveSplit (.lss)** saves the plan to a filename and location you choose. Dev beta.20 onward exports both Game Time and Real Time values when present. A linked external file stays read-only. The HUD does not need to be enabled to manage plans.

## Save or clear records

**Auto-save split times** is on by default. Records are saved even when the HUD is hidden or the timer is reset. Disable automatic saving if you prefer **Save local plan**.

**Clear timing history (both methods)** (Dev beta.27) offers Hell To Heaven, The Corporate Ladder or both. It requires confirmation and backs up the old plan. It clears both clocks for the chosen map(s), not just the selected timing method. Routes, checkpoints, linked `.lss` files and older archives stay intact.

## Leaderboards (Dev beta.25 onward)

In Dev beta.27, the dashboard shows up to three official ranks and IGT for Solo and Duo on **Hell To Heaven** and **The Corporate Ladder**, with a smaller preview when space is limited. The default selection is **Any% Restricted / Main / v1.7.3+**.

Click Solo or Duo, or **View leaderboards**, to see the top 50 ranks. Filter by map, players, category, device and game version. Click a runner to open the linked run video when available, otherwise the official run page. **Open Speedrun.com** opens the official game page; **Copy exact board link** copies the selected board. Use **Settings → External links → Open links in** to choose Steam Overlay or Browser.

Results refresh in the background every 15 minutes while viewed. **Refresh** is limited to once per minute. A confirmed empty board, such as The Corporate Ladder Duo at release, displays **No verified run yet for this selection**. Cached results show their age; an unavailable board does not mean there are no runs.

Source: [Speedrun.com](https://www.speedrun.com/Chained_Together) (CC BY-NC 4.0). Local split records are not uploaded. Speedrun.com remains the authoritative source.

[Next: HUD and Settings →](HUD-Profiles-and-Discord.md)
