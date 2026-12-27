# Speedrun and LiveSplit

[← Home](Home.md)

## Start timing

Open **Speedrun** before a new run.

- **Enable timer** shows the synchronized game-time timer.
- **Enable splits** adds split tracking using a map-specific plan.
- **Enable AutoSplit** advances splits at configured gates. It is on by default; disable it for manual splitting.

These are independent controls. The timer follows the native game clock (IGT). Subseconds are estimated from game world time.

Available actions in the menu include **Start**, **Split**, **Stop** and **Reset**. Reset returns the timer to zero and waits for the next start. Default shortcuts: **Page Up** starts/stops the timer or starts/advances a split attempt; **Page Down** resets the attempt. Change them under **Advanced settings → Keyboard shortcuts**.

## Game Time vs Real Time

| Clock | Meaning |
| --- | --- |
| Game Time (IGT) | Native game time; used for the live timer and split history |
| Real Time (RTA) | Elapsed real-world time, including Alt-Tab time; measured from the observed native start |

Both final times freeze at completion in Public beta.17. RTA is unavailable if the native start was missed. IGT records remain separate from old RTA records.

## Split plans

1. In **Splits & history**, choose **Hell To Heaven** or **The Corporate Ladder** in the lobby.
2. Choose **Load map reference gates** or **Import LiveSplit (.lss)**.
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

**Fly used** and **Teleport used** count mod assistance during the run. Native Race teleports are excluded. Assisted runs do not set new clean split records.

## Import and export LiveSplit files

Import `.lss` files through **Import LiveSplit (.lss)**. Only Game Time values are used for IGT comparisons. An RTA-only file can import its split names and route, but its old RTA times are not converted into IGT records.

**Export LiveSplit (.lss)** saves the plan to a filename and location you choose. A linked external file stays read-only. You do not need to enable the HUD to manage plans in the lobby.

## Save or clear records

**Auto-save split times** is on by default. Records are saved even when the HUD is hidden or the timer is reset. Disable automatic saving if you prefer **Save local plan**.

**Clear timing history** offers Hell To Heaven, The Corporate Ladder or both. It requires confirmation and backs up the old plan. Routes, checkpoints and linked `.lss` files stay intact.

[Next: HUD and Settings →](HUD-Profiles-and-Discord.md)
