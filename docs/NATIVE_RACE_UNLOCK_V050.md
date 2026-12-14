# v0.5.0 — Native Race Mode unlock for solo / 1v1 lobbies (custom 1v1 staging removed)

## What changed

### Removed: custom "duel" 1v1 alpha
The experimental **`05 1v1 Lobby`** menu tab and its support code are gone. It was a
staging-only feature (disabled Start button, no gameplay activation — see
`DUEL_V048_TEST_PLAN.md`). Removed pieces:

- `src/features/duel_policy.hpp`, `duel_wire.hpp`, `steam_p2p_transport.hpp`,
  `duel_lobby_controller.hpp`, `solo_race_panel.hpp` (reference copies remain in the repo's
  top-level `duel/` folder as transform inputs for v0.4.8; they are no longer copied into
  the built source by any later step).
- gui.cpp: controller tick/draw block, menu tab + selectable, all
  `mod_cheats_allowed()` gates (their only purpose was gating cheat features while a staged
  1v1 lobby was active), and the staging-only freecam teardown branch.
- Diagnostics were **kept but renamed** to neutral session/race labels under
  Settings → Runtime diagnostics (`Session GI / hosting online session`, `Players in
  session (GI)`, GameState PlayerStates, plus new race-unlock counters).

The F8 calibrated-cut panel (`custom_cut_panel.hpp`) is a separate practice feature and was
left untouched. The repo's top-level `duel/` folder still feeds v0.4.8; the transform chain
remains append-only (v050 runs last, after v049).

### Added: native Race Mode unlock (`native_race_unlock`)
New module entry in `feature_registry.hpp`, **OFF by default** like every other module
(persisted per user via existing prefs). When enabled, on the game thread each tick of
`snapshot_body()`:

1. A throttled walk over `GUObjectArray` (via the Dumper-7 SDK's chunked
   `TUObjectArray::GetByIndex`) looks for a live instance whose class is
   `UW_Lobby_C`. The lobby widget only exists while the session/lobby screen is shown, so no
   gameplay actors are touched. Rescan cadence: every 30 ticks when found, every 15 ticks
   while absent; all UE access is SEH-isolated in POD-only helpers (project convention).
2. If found, it calls the game's own `UW_Lobby_C::is_race_mode()` and reads player counts
   already collected by the session-state snapshot (`UCustomGI_C::PlayersInSession` /
   `AGameStateBase::PlayerArray.Num()`, preferring the replicated roster).
3. While race mode is active **and fewer than 4 players are present**, it calls the game's
   own development path `UW_Lobby_C::CheatActivatePlayButton()` every frame, so the native
   Start button stays usable in solo and 1v1 lobbies instead of being re-greyed by the
   lobby widget's tick logic.

### Why this approach (SDK evidence)
From the game-build SDK (`Dumper-7_5.3.2...ChainedTogether`):

| System | Evidence |
|---|---|
| Lobby form / Start gating UI | `UW_CreateSession_C::RefreshGameMode`, `W_ComboBox_GameMode`, `W_ComboBox_NumPlayerSelect`; `UW_Lobby_C::W_PlayButton` (`UW_Button_C`) |
| Race state in game session | `AGS_Game_C::IsRaceMode`, `Update_Game_Mode`, `RaceModeCalculateWinnerCreateEndGameScreenSRV`, `UpdateRaceSnapshot`, `E_RaceWinReason` |
| Game's own dev start path | `UW_Lobby_C::CheatActivatePlayButton()` (no params), plus `ForceGameMode(E_Gamemodes)`, `is_race_mode(bool*)` — all UFUNCTIONs callable through the compiled-in Dumper-7 stubs |

The 4-player requirement lives in cooked lobby logic; calling the game's own activate path
per frame keeps us on supported code paths instead of inline-patching Blueprint bytecode.
If a future build re-greys or ignores that call, the next iteration adds direct visibility /
enabled-state manipulation on `W_PlayButton` (and its inner `UButton`) — diagnostics already
log every forced-enable so regressions are visible in Settings → Runtime diagnostics:

- `Race lobby widget: FOUND/not found | race mode active: YES/no | Start forced frames: N`
- fault counters for the GObjects scan and the per-frame apply step.

## Verification gates (user, in-game)

1. Solo session (no friends): select Race game mode natively → with **Native race unlock**
   enabled in Settings, Start is clickable; match starts, countdown runs, no crash on start/exit.
2. Private 2-player lobby: same flow for host and guest; both avatars spawn independently of
   the chain tethering rules the native game applies (native behavior — we do not detach chains).
3. With the module disabled in a race lobby with <4 players, Start stays greyed out exactly as stock.
4. Settings → Runtime diagnostics show `race mode active: YES` and an increasing
   "Start forced frames" counter while holding on the underpopulated race lobby; no growing
   fault counters during normal play (main menu / gameplay).

Until gates 1–2 pass in-game, this remains **experimental** per project convention.

## v0.5.1 follow-up (scan hardening)
First in-game test on a live solo race lobby reported `Race lobby widget: not found` with zero fault
counters while the reference probe showed ~210k objects — the scan's sanity cap was 200,000,
so `total = -1` and the walk loop never executed. v0.5.1 (`scripts/harden_native_race_unlock_v051.py`):

- raises the object-count cap to 3M (probe sanity bound is 4M),
- resolves/caches `UW_Lobby_C::StaticClass()` once and reports whether resolution succeeded,
- stores the last walk's scanned-object count, surfaced as a new diagnostics line:
  `Race unlock internals: last walk scanned N objects | UW_Lobby_C class resolved: YES/NO`.

