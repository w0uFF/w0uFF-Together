# Race and B-Hop

[← Home](Home.md)

## Race mode

Enable **Race Unlock** in the startup launcher. Native Race supports solo, 1v1, 2v1 and 2v2 play (1–4 players).

Select Race in the game's **Host a Game** or **Training mode (solo)** screen.

1. Press **Insert**, then open **Race**.
2. Under **Race duration**, use **Game default**, **15 min**, **30 min**, **60 min** or enter a custom duration in minutes.
3. Set the duration before the race starts. Changes in a running race apply to the next lobby.
4. Enable **Height minimap** under **Race HUD** (Public beta.17), or in **HUD** (Dev beta.27), to compare player heights.

Only the eligible local/private host can change the countdown. Your custom race duration stays the same when restarting with [Full map reload](HUD-Profiles-and-Discord.md#full-map-reload).

## B-Hop profiles

Select your profile in the startup launcher before entering the game.

| Profile | Difference |
| --- | --- |
| Vanilla | Current game movement; no override |
| GPT Strict Revert | Restores the historical jump contact check without map-specific exceptions |
| JnkProd (Claude) | Restores the earlier slope-based behavior with extra collision validation on The Corporate Ladder |

Neither restored profile guarantees faster movement on every surface. The game update also changed map geometry. Compare them on the same route.

Install only one B-Hop profile at a time. Race Unlock is independent and can be used alongside either profile. Changing a B-Hop profile requires a restart.

**Dev beta.18 onward:** presets are 15, 30 (default), 60 and 120 minutes, with a custom option. In Dev beta.27, Race contains countdown controls only. Use **HUD → HUD placement** for the minimap. B-Hop settings are in Training Advanced, not Race.

[Next: Ghosts →](Ghosts.md)
