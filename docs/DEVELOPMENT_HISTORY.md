# Development history

Technical release notes and verification evidence. These entries describe the state at publication; use the current README for user instructions.

## 0.9.2-beta.11 — AutoSplit controls

- Place Enable AutoSplit beside Enable timer and Enable splits. The runtime control disables automatic checkpoints and native finish while preserving manual splits, existing timing history, and configured routes. Defaults on; persists in profiles.
- Keep separate Match automatic gates on import control to preserve file import behavior.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/52021951281) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52021952090) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52021951951) · [Installer fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52021951283) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-89-metadata.json). In-game test required before Public.

## 0.9.2-beta.10 — Combined Dev launcher, ghost sliders and Lava Retry

- Add opt-in Dev/Public launcher channels, Public by default, with persisted selection and no automatic downgrade.
- In Lava mode, only the verified native Retry button uses the same full reload as Reset Game. Back to menu, Local Co-op and disabled Full Reset retain vanilla behavior.
- Coalesce changes to the ghost playback cap; archive validation runs once after editing rather than every slider frame. The old automatic cap is removed; one simultaneous limit applies to both selection modes.
- Audited all existing slider call sites: HUD layout uses debounce/deactivation, retention saves on release, split radius uses a local draft, Race/Fly use atomic settings, and debug sliders use local geometry. Only the two ghost-cap sliders performed repeated archive restaging.
- Rename the import matching checkbox to Enable AutoSplit while keeping an explicit import-time tooltip.
- Public is unchanged until explicit owner approval of this exact build.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/52018580809) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52018580085) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52018581017) · [Installer fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52018580260) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-88-metadata.json). Real game/Discord verification remains required.

## 0.9.2-beta.7 — Combined Discord and Local Co-op update

- Always use the original game Reset Game handler in local split-screen/co-op, before any full-reload changes.
- Preserve the existing Full Reset preference and behavior in solo, online co-op, and Race.
- Show the native run clock in Discord activity, with time remaining in Race; use Hell To Heaven and The Corporate Ladder for map names.
- Public channel promotion: beta.6 was an internal candidate only; this release combines both fixes.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/52014885306) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52014885010) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52014885076) · [Installer fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52014885233) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-85-metadata.json). Real game/Discord verification remains required.

## 0.9.2-beta.5 — Discord startup settings

- Remove the non-clickable first-launch Discord popup altogether. Rich Presence starts enabled by default; existing explicit Off settings are preserved.
- Settings/Config retains the switch and explains what is shared. Discord controls global activity visibility; individual game visibility is separate.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/52013583490) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52013587928) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52013596212) · [Installer fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52013601381) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-83-metadata.json). Real game/Discord verification remains required.

## 0.9.2-beta.4 — Discord Rich Presence

- Chained Together Speedrun Rich Presence: map, game mode, group, current height, run peak, native run elapsed or Race countdown, active FLYING flag and assisted training status.
- Explicit one-time choice, saved independently of gameplay presets; Discord privacy remains controlled by the local client. The mod uses only local documented RPC and the game process ID. No server, login, account IDs, names or invite secrets.
- Model tests validate peak/reset, timing and player counts; Windows CI exercises framed handshake, READY, activity acknowledgement, ping/pong and clearing with a mock pipe.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/52011304039) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52011312207) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52011321336) · [Installer fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52011327426) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-82-metadata.json). Real Discord visibility requires in-game verification.

## 0.9.2-beta.3 — Clear timing history scope

- Choose Original map, The Corporate Ladder or Both maps with one click, then confirm the explicit choice. No intermediate checkbox or submit.
- Both-map history reset validates all selected drafts before changing either. Non-targeted plans, checkpoints, and linked LiveSplit files stay intact; saved local plans have independent backups.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/52008374469) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52008465911) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52008473612) · [Installer fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52008482385) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-81-metadata.json). Confirmation UI needs in-game validation.

## 0.9.2-beta.2 — Corporate Ladder split labels

- Short route labels follow the original map style; the final split is Lightbringer.
- Legacy Corporate labels and imported plans normalize automatically; PBs, best segments, attempts, checkpoint gates, and clear-history state are retained.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/52007119409) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52007128040) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52007133708) · [Installer fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52007139734) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-80-metadata.json). Corporate Finish trigger remains experimental pending game validation.

## 0.9.2-beta.1 — Speedrun HUD clarity

- Start the 0.9.2 Speedrun Studio cycle. The native IGT line shows only observed seconds; the HUD's delta refers exclusively to PB comparisons once a comparison exists.
- Stable map-specific HUD width improves long split names. Save local plan distinguishes the internal plan from exported .lss files.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/52005027835) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52005036173) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52005042151) · [Installer fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52005047791) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-79-metadata.json). HUD appearance requires in-game verification.

## 0.9.1-beta.20 — The Corporate Ladder autosplits

- Native independent reference derived from the supplied December 17, 2026 checkpoint data: 11 horizontal/height rules with bypass support and experimental Finish from verified SDK GameState flags (no external ASL execution or fixed memory pointers).
- Corporate map-specific .lss game title accepted only for its intended map. Default recognized corporate name matching, native preset and optional profile opt-out preserve original-map support and linked comparisons.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/52001599709) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52001606493) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52001612342) · [Installer fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52001621570) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-78-metadata.json). All gates and especially Finish require in-game validation.

## 0.9.1-beta.19 — LiveSplit export and timing history

- Asynchronous native Save As chooses a local .lss filename and location; atomic writer refuses invalid destinations and unauthorized replacement. The game render thread never waits for the file picker.
- Clear timing history preserves the selected map's route and gates, clears attempt count/PB/best segments, backs up the old plan and retains the reset across linked source reloads. Other maps and original linked files remain unchanged.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/52000388739) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52000395163) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52000406057) · [Installer fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/52000411672) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-77-metadata.json). Native Save As interaction requires in-game verification.

## 0.9.1-beta.18 — Speedrun controls and lobby split management

- Advanced Speedrun menu now prioritizes native-synchronized timer controls, map selection, file management and the comparison table. Technical route editing, hotkeys and HUD placement are separate collapsible sections.
- Import and manage the two official maps before starting gameplay. Per-map drafts remain separate and auto-save persists imported routes. A stale picker result is rejected if the map or timer context changes.
- Explicit Start, Split, Stop and Reset controls, while preserving automatic native start and matching gates. Reset waits at zero, and the final split stops the timer. Live PB delta, target countdown, gold best segments and a frozen comparison baseline preserve meaningful deltas even after a new PB.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51997671205) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51997683313) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51997688078) · [Installer fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51997696333) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-76-metadata.json). In-game validation remains required.

## 0.9.1-beta.17 — Configurable ghosts and LiveSplit persistence

- Configurable playback capacity from 1 to 100 (16 default), independent of bulk management, with a staged memory budget and gradual 3D spawning.
- LiveSplit file picker and parsing moved off the render thread; profile-linked local .lss source, map identity, read-only source, migration of old profiles, and automatic saving of attempts, best segments and completed PBs by default. Linked matching routes preserve saved comparison timings.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51993527666) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51993537175) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51993547825) · [Installer fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51993555518) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-75-metadata.json). In-game validation remains required.

## 0.9.1-beta.16 — Race Reset and Launcher Improvements

- Host-only Restart Race reveals the existing native reload button; full map reload, original confirmation, manual Play and countdown/ghost boundaries remain the same. The launcher displays optional plain-text update summaries. Bulk archive selection and export are no longer tied to the 16-ghost playback limit. Removes the custom Loading overlay at the owner’s request.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51989610381) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51989618740) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51989632871) · [Installer fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51989641191) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-74-metadata.json). In-game behavior still requires validation.

## 0.9.1-beta.15 — Full Reset Loading Status

- A centered animated loading panel remains on rendered frames until the native character-selection lobby is visible. The full-reset travel, manual Play and original confirmation remain unchanged.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51985933179) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51985938417) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51985944140) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-73-metadata.json). In-game visual handoff still requires validation.

## 0.9.1-beta.14 — Simplified Full Reset

- Single native Reset Game action reloads the map and returns to character selection; the player starts the next run with Play. Removes the redundant second button and automatic launch logic, maps legacy reset behavior to the full reload, preserves the original confirmation dialogue, releases the loading screen at lobby arrival and keeps the original reset opt-out.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51982604837) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51982611268) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51982618282) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-72-metadata.json). Windows build, portable fixtures and release packaging verified; in-game behavior requires validation.

## 0.9.1-beta.13 — Full Reset follow-up

- Native lobby discovery accepts the stock no-owner creation path. Local choices use verified local controllers, native lobby actors and GameState arrays; online restoration uses player identities. Removed four-character initialization gate for auto restart. Native asynchronous and fresh-world loading screens bridge the transition without indefinite manual waiting. Last reset-stage diagnostic added.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51978919466) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51978924857) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51978931754) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-71-metadata.json). Windows build, portable fixtures and release packaging verified; in-game autoplay, skin preservation and loading screen still require verification.

## 0.9.1-beta.12 — Full Reset and Ghost Library UX

- Experimental native full-map reset through the DLL, with mode/player choice restoration, an optional native return-to-character-selection button, actual loading phase status, and original reset fallback. Full map reload boundaries synchronize practice timer and automatic ghost recording. Favorites now use a star and the list filter is separate from auto-clean.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51976050925) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51976059176) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51976075588) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-70-metadata.json). Windows compilation, portable tests, source reconstruction and all release assets verified; native widget behavior, travel, cosmetics, and multiplayer await actual in-game validation.

## 0.9.1-beta.11 — Ghost Recording Save Filter

- Optional minimum peak height or elapsed duration, with independent either/both modes; default remains saving every recording. Evaluation runs before archive creation, uses the maximum recorded height, and permits manual saving of the latest skipped recording. Existing profiles load default settings without modification; named profiles persist the new filter. No changes to existing archive data, recording/playback state machine, PAKs or automatic cleanup.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51866602403) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51866602381) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51866602366) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-69-metadata.json). Windows compilation, 14 portable tests, source reconstruction and all eight assets verified. Actual in-game save filtering awaits playtest.

## 0.9.1-beta.10 — JSON Profiles, Favorites & Ghost Cleanup

- Store one JSON per named configuration, preserving legacy V1–V6 files and previously nested JSON files through additive migration. Export opens Explorer with original selected archives instead of copying them. Optional age-based cleanup is disabled by default; global favorites, active selections and saved profile selections are protected. Cleanup runs outside gameplay and does not traverse Exports or Trash.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51862891605) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51862891593) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51862891590) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-68-metadata.json). Windows compilation, 14 portable tests, source reconstruction and all eight assets verified. In-game profile migration, Explorer selection and cleanup await playtest; beta.8 DX12 fixes are retained.

## 0.9.1-beta.8 — DirectX 12 GUI Compatibility

- Read the actual backbuffer format and use it consistently for ImGui and the render target. Log resource and pipeline formats, avoid incompatible submissions after a format change, and restart the game if the overlay is disabled by a format change. Clamp exactly opaque vertex alpha from 255 to 254 as an extra compatibility workaround, preserving RGB and existing lower alpha levels.
- [Final native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51855244241) · [Unchanged Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51853424971) · [Unchanged LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51853425001) · [Verified release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-66-metadata.json). The renderer-only final change passed Windows and portable tests; the other fixtures passed on the preceding candidate with unchanged inputs. Local alpha testing, source reconstruction and all eight assets verified. AMD runtime verification remains pending.

## 0.9.1-beta.7 — Race-only Height Minimap

- Gate the height minimap on the authoritative native Race game mode, both when collecting the snapshot and when rendering; clear the mode state on failed reads and world transitions. The height-map preview is hidden outside Race. Existing Ghost recording/playback, B-Hop physics and Race timer behavior remain unchanged.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51847666987) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51847667047) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51847667001) · [Verified release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-65-metadata.json). All three workflows, the local Race rule tests, source reconstruction and eight release assets passed validation. Actual Race/non-Race display awaits playtest.

## 0.9.1-beta.6 — Underwater Ghost Labels

- Use the existing outlined screen-space label when the ghost or local viewer swims, rather than relying on native text rendering through the water surface. Normal world-space and occlusion-aware label behavior resumes outside water. No recorded trajectory, archive format, or model animation changes; existing recordings remain usable.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51825520934) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51825520846) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51825520921) · [Verified release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-64-metadata.json). Windows, portable tests, source reconstruction and all eight assets verified. Beta.5 climb and swim animations verified in game; underwater labels await playtest.

## 0.9.1-beta.5 — Swimming Ghosts & Solo Race Settings

- Use exact native swim sequences for surface and underwater motion. V7 archives capture the water state and bounded character mesh origin offset during swimming; older archives remain readable, with heuristic swim selection. Recorded positions and height comparisons are unchanged. Permit Training Solo countdown menu access before pawn possession when the GameState and local controller have authority, one active player is present and no remote connection exists; multiplayer guests remain restricted.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51815919242) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51815919225) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51815919226) · [Verified release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-63-metadata.json). Windows, portable tests, source reconstruction and all eight assets verified. Beta.4 Training Solo countdown, new-archive running and ladder/ledge animations verified in game; beta.5 water visibility and Training Solo menu access await playtest.

## 0.9.1-beta.4 — Ghosts, HUD & Training Race

- Improved mantle playback using native montage phase (V6; older archives remain readable), restored ladder animation preference, and guarded locomotion against stale slide states. Corrected local Training Solo race authority checks, preserving multiplayer guest restrictions. Added compact coordinate height and automatic HUD panel collision avoidance. Separated game-thread snapshot publication from expensive ghost processing, with fresh local input data and bounded timer interpolation.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51811849568) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51811849456) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51811849435) · [Verified release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-62-metadata.json). Native Windows build, portable tests, exact source and eight release asset hashes verified. In-game animation, standalone countdown and HUD refresh/layout await user verification. Beta.3 Explorer export was confirmed in-game.

## 0.9.1-beta.3 — Ghost Animation & Sharing Fixes

- Distinguish the two native ledge mantle montage states from ladder climbing in fresh recordings; single-play matching sequences and bridge brief locomotion-to-idle gaps. A previously recorded V5 archive was validated without changing it. Keep native labels when unobstructed; use an outlined screen projection when a visibility trace detects occlusion. Export selected archives in the background to Exports and open Explorer, without a modal save dialog inside the game; add Open archive folder.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51801768682) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51801768663) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51801768639) · [Verified release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-61-metadata.json). All eight uploaded files and installer payload checked; new mantle playback, occluded labels and Explorer export await in-game testing.

## 0.9.1-beta.2 — Training Race & Ghost Labels

- Standalone Training Race countdown waits for the first valid native value, preserves elapsed time and exposes the observed remaining seconds. Native world-space labels attach to ghost meshes, retaining the original screen-space fallback; the input overlay control is now **Enable Input Overlay**.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51725452488) · [Unchanged installer fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51723887315) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51725452444) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51725452492) · [Verified release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-60-metadata.json). In-game standalone countdown and label appearance/synchronization remain to be tested.

## 0.9.1-beta.1 — Ghost Animations & 16 Opponents

- V5 archives capture compact native animation state; legacy archives remain readable and Classic ladder climbing can be estimated. Matching loaded clips are used with ordinary locomotion fallback. 16 selected ghosts maximum (10 automatic by default); new Full GPT and Full Claude startup presets retain independent component selection.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51723887316) · [Installer fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51723887315) · [Profile fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51721691890) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51721691951) · [Verified release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-59-metadata.json). In-game animation accuracy and performance at 16 ghosts await feedback.

## 0.9.0-beta.1 — Ghost Profiles & Library Stability

- Semantic public version labels with a backward-compatible update manifest and preserved internal build IDs. Ghost settings and selections persist in named profiles; Record is enabled by default, Play is not. Detailed Physics preferences are saved separately from recording actions. True-solo native visuals, ordinary ghost animations, and safer reversible library edits are included. Translucent/solid display replaces the unreliable opacity slider; existing archives are retained.
- [Native CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51719717398) · [Installer and migration fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51719717498) · [Launcher fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51718526699) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51718526653) · [Verified release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-58-metadata.json). True-solo appearance, profile restoration and repeated deletion await in-game feedback.

## Beta 36-53 packaging correction

- Beta 36-51 and 36-52 were superseded because they contained an earlier native module. The corrected [Beta 36-53 release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-53-metadata.json) uses byte-verified source reconstruction and a compiled-version gate. Existing installations retain their configuration and ghost archives when updating.

## dev-36-21 development update

- Input overlay restyled with wheel pulses, circular mouse-motion display (raw input or explicitly labelled camera fallback), correct Jump Held indicator and default bottom-right placement. HUD headers draggable with saved normalized positions. Height minimap preactivable, duplicated Race startup controls removed, console hidden by default, telemetry simplified with Explorer reveal. Existing profile launcher remains compatible.
- [Windows and portable checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51580972456) · [23 profile checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51580972441) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51580972478) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-21-metadata.json). Independent auto-start stopwatch is not in this release.

## dev-36-20 development update

- Mode-independent local authoritative Fly and TP, independent browser clicks, installed B-Hop hash detection, direct Apply & Restart, next-launch chooser, and startup wrapper. Private owner profile support package delivered separately; actual Steam/playtest required. Fresh Run and live switching deferred.
- [Windows / portable checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51573378476) · [23 profile fixture checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51573378586) · [LiveSplit](https://github.com/w0uFF/w0uFF-Together/actions/runs/51573378521) · [Release](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-20-metadata.json).

## dev-36-19 development update

- **Local chain state (read-only):** Settings → Runtime diagnostics optionally shows bounded initial, replicated and connected reference counts, null/repeated/self references, local/game authority and observed attachment flags. The same observations are included when the owner explicitly copies loaded-build diagnostics. No raw object addresses or player identities are copied; no chain actors are spawned, destroyed or mutated. These observations will support reversible Unchained lifecycle research and are not proof of actual physical constraints.
- Previous native features remain unchanged. [Windows and ten portable build checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51540070533) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51540070516) · [Exact release/source/checksums](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-19-metadata.json). Native runtime validation still requires the owner's test.

## dev-36-18 development update

- **Persistent HUD layout:** optional normalized positions of the input overlay, Race minimap, ghost HUD and Speedrun timer are saved locally and restored on restart. The four independent feature enable switches remain independent; malformed configuration is preserved before replacement. Reset controls remain available.
- **Personal ghost archive selection:** scan up to 128 recent local archives by map, SDK and start proximity before loading compatible full recordings. Choose specific archives (up to ten), refresh or use automatic selection. Failed validation preserves the prior idle bank; archives are never deleted or rewritten. Ghosts remain local, collisionless HUD projections, not network participants.
- [Exact compiled source and checksums](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-18-metadata.json) · [Windows and portable build checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51535103320) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51535103202). Native runtime, including persistence across actual game launches, requires owner testing.

## dev-36-17 development update

- **Session HUD positioning:** optional normalized placement controls live in the relevant tabs (Visuals input overlay, Race height minimap, Training/Race personal ghosts, Speedrun timer). Default placement is preserved when it fits; custom positions are clamped to the display and each HUD can reset. Positions are session-only.
- **Loaded build diagnostics:** Settings → Runtime diagnostics → Copy loaded build diagnostics copies the exact module path resolved by the DLL's own address, its on-disk SHA-256 if readable, and local resolver/player-count observations. Nothing is sent automatically. This helps diagnose wrong Win64 folder or old DLC/DLL installs.
- [Exact compiled source and checksums](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-17-metadata.json) · [Windows and portable build checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51532373342) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51532373507). Native HUD interaction and prior feature runtime verification remain pending.

## dev-36-16 development update

- **LiveSplit import and split editing:** import bounded local .lss files, with optional explicitly selected Classic legacy reference-name mapping. The importer validates format and RealTime comparisons while refusing DTD. Failed or cancelled imports leave the draft unchanged. Edit selected split name, trigger and coordinates, reorder or remove splits. Changes reset comparisons explicitly; no-op edits are disabled and the saved plan remains on disk until saved.
- **Detailed character calibration:** the optional Start calibration capture records local body mass, position, angular velocity and game delta with availability flags, plus native jump, axes, Bouncing, floor and gravity parameters. Raw Space is sampled only while the game is foreground. Existing CSV columns retain their order and details are appended. Copy latest CSV path from the same tab.
- The scoped Windows COM header fixes passed complete Windows compilation. Dev-36-15 was not published. Native runtime and actual LiveSplit GUI validation remain pending; calibration samples are observational, not exact Chaos substep instrumentation.
- [Exact compiled source and checksums](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-16-metadata.json) · [Build checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51528054821) · [LiveSplit fixture](https://github.com/w0uFF/w0uFF-Together/actions/runs/51528054798).

## dev-36-14 development update

- **Speedrun practice timer:** a separate Speedrun tab with optional F9 start/split and F10 reset, rebindable shortcuts, start on movement, manual or height/sphere position splits, local plans and personal-best/segment comparisons. Export LiveSplit-compatible `.lss` with practice RealTime only; native game IGT remains a distinct observed value. The optional Classic gates are a [legacy reference](https://gist.github.com/wRadion/6a015c7373e54c6dcd48f978a3ab6378), not verified for this SDK build. LSS import and direct segment editing are not yet in this release. Native game and LiveSplit GUI testing remain pending.
- [Exact compiled source and checksums](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-14-metadata.json) · [Build checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51522416715).

## dev-36-13 development update

- **Personal Ghost Practice:** open Training or Race, arm a local run (and compatible personal ghosts), close the menu and move. Stop & save stores a bounded local pose archive; return to the same start (within 2 m) to compare up to ten recent compatible runs. Map and SDK identity are checked, but PAK physics may differ. Projected visual markers and a separate ghost comparison HUD, plus smaller dots on the Race height minimap, do not create actors, collide, simulate inputs, affect network players or alter scores. Fly, teleport and context changes cancel active recording. The native session / archive and mutation tests and Windows build passed; real game recording, archive reload, rendering and multiplayer roster still need testing. Ghost markers are not animated character models yet.

- **Local Input Overlay:** enable it in Visuals to display physical WASD, jump, Shift/Ctrl and mouse button states alongside observed native movement axes, jump, sprint, ground state, speed and camera orientation. The overlay collects no key states when disabled/unfocused and stores nothing. It never simulates input. The Windows build and portable checks passed; rendering, focus changes and native readings still need in-game testing.

- **Race height minimap:** opt in during an active, authoritative host Race in local or private consenting practice. The HUD shows up to four active character-pawn markers and relative altitude in metres. Only existing replicated positions are read, no extra actors or network writes are used, and the toggle clears when the running world changes. Altitude gaps are not official score or race placement. The portable layout checks and Windows build passed; test actual roster visibility and rendering in-game.

- **Restart with Launcher:** available in Race, B-Hop and Experimental after registering the private v2 startup kit by launching its BAT once. The DLL verifies the exact registered scripts and waits for a readiness acknowledgement before requesting a normal game close. The launcher waits for the game to exit before applying a choice. Remember My Choice still works; explicit restart opens the chooser. [52 Windows PowerShell fixture checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51517749618) passed; game/Steam UI lifecycle still requires manual testing. The normal Steam Play button is not configured automatically.

- **Experimental Checkpoint Browser:** open it from Training to scan the current loaded levels on the game thread. Search and filter native rescue points/visible checkpoints, inspect their altitude and the vertical X/Z view. Select a native rescue point and use **Check & Teleport** in local, non-Race host practice with checkpoints enabled and Fly off. Before a relocation, the game thread re-resolves the actor, checks its native capsule location, walkable floor and capsule clearance. Visible checkpoints without a resolved rescue destination are not eligible. The precise result and rejection reason are displayed; runtime behavior and loaded-world coverage still require in-game testing. Existing saved-position TP remains unchanged.

- **Fly speed:** quick slider plus numeric input up to 100,000 cm/s, with proportional wheel steps at high speed. Start with moderate speeds; high-speed movement still needs in-game validation.

- Current SDK compatibility: Windows x64 binary compiled and verified. Native Fly host activation and vertical movement are user-confirmed; dev-36-5 checks actual game mode and local host authority, and keeps Fly local to the host-owned character. dev-36-6 corrects the reversed lateral movement axis reported by w0uFF. Camera-relative movement, stop controls, current-mode eligibility and capsule-coordinate teleport still require in-game verification.
- Race 1–4: private lobby host readiness for real selected players. Solo Race, 1v1 Race and the custom countdown have been confirmed working in-game by w0uFF. The standalone B-Hop/Race PAK combination is confirmed working in solo Race; the integrated DLL peer compatibility checks are still under development. Three- and four-player combinations need additional verification.
- B-Hop profiles: Vanilla (off), GPT Strict Revert, and JnkProd (Claude). Race host profile and normal B-Hop preferences have separate tabs and requested state. The cooked PAK is still global until restart with the profile launcher. Direct Steam Play integration, live mode-specific application and authenticated peer compatibility remain pending; modified Race launches remain locked.
- Character CSV telemetry: opt-in, bounded capture of local position, velocity, acceleration, jump, wing, and ground-contact observations. Inferred events are not a full engine trace.
- Race countdown: confirmed working in-game by w0uFF at two hours. Now first in the Race host settings, with a quick slider, typed minutes and a maximum-duration button. Input saturates at 60–2,147,483,647 seconds; huge numeric input cannot wrap to the minimum. Race settings can be edited only by the detected host. Active player records exclude inactive, spectator, bot and repeated pointer entries; raw records remain visible. Exact real-player count still requires in-game verification.
- Checkpoints: direct Enable checkpoints in Training, native capsule/sphere placement and velocity reset. Existing saved locations may require recalibration; the status reports observed arrival.
- **Experimental:** Unchained, pending runtime verification.

All releases remain development builds. Use a private, consenting lobby or local practice only; official competitive or leaderboard use requires approval from the relevant moderators.

[Exact compiled source and checksums](https://github.com/w0uFF/w0uFF-Together/releases/download/historical-source-archive/dev-36-13-metadata.json) · [Build checks](https://github.com/w0uFF/w0uFF-Together/actions/runs/51521464112) · [Integration status](https://github.com/w0uFF/w0uFF-Together/blob/dev/current-sdk-race-controls/next/STATUS.md).


## DEV-36-22 — Independent RTA (2026-12-24)
- Exact source `aed594669ce78d2478fb1be2fd6a18b6f4d859c4`; [Windows/portable CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51585040573); DLL SHA-256 `651870c897b4b233226ccfbf3cc0ce665ccc621c2e743b5123dedd3211683f69`. Owner confirmed simple stopwatch usable, while positional splits still needed manual start.
- Native IGT is read independently; it is integer-valued, not a subsecond reference clock.

## DEV-36-24 — Named settings and automatic splits
- Exact source `71d3302c593c06da8f2aa52a8e7c8431028bc7ab`; [Windows/portable CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51588394996); DLL SHA-256 `a5528fa2c8d1eabb832632536c8114b51dc958a44426bb3d4dcd9c6206e74caa`.
- Explicit named settings files, Default and Speedrun Training, validated atomic writes, no transient movement/recording actions restored; automatic map-specific gate selection and native stopwatch origin. Race observes countdown separately. Menu preview and retained times are included. Owner in-game settings/splits validation remains pending.
- Owner confirmed OBS Game Capture includes HUDs with Capture third-party overlays enabled. No capture-mode code change needed.

## DEV-36-26 — Native menu and prearmed ghost candidate
- Exact source `61099ca7a83807e3c2344899ed33b5bd2b50ff43`; [Windows/portable CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51590602903); DLL SHA-256 `f0449710220d9c5dcac9bef906572d66d9543dd7c9476ce71409fdb3876e3c31`.
- Passive ImGui pointer routing, scoped native main-menu settings flag check and SoloPlay Race dropdown. Ghost archives staged before native start and filtered by map/SDK/pose, with explicit missed-start handling. Runtime menu, solo Race and ghost acceptance pending.
- Fresh Run map reload is deferred by owner; no Reset Game modifications were introduced in these builds.
- Current priority: correct native timer start in all modes, replace timer hotkey defaults with Page Up/Down, standalone installer, and frame-pacing investigation. No Godot or pad-boost expansion.

- 0.9.2-beta.29 (DEV-37-2): menu shortcuts and Settings discoverability; exact base Public dev-37-1, source 56011ce11ef820ccdfe28ad33768403f6e853fc6, Windows native CI 52419885178, profile 52420148715, installer 52420093906, LiveSplit 52420102763. DLL SHA-256 725546f4e8d39d9e4e25957d515ca77b0949be5545002dc5a036dafcd67efaa5; installer f4eec83d1f76d7cb16120f782bf04a7cb00c583e403df1b1bc0b5663eb7e7236. Native gameplay verification pending.

## DEV-37-3 — 0.9.3-beta.1 (Dev only)

## Dev-only OBS capture test

- **HUD → Timer / Input overlay → Display:** Off, In game, OBS only or Both. Each overlay has its own separate, resizable desktop window; OBS only hides the original HUD in the game.
- In OBS, add **Window Capture** and select **Wouff Together - Timer and Splits** or **Wouff Together - Input Overlay**. Use the Windows 10 capture method for covered windows, without minimizing the capture windows.
- Dark background, green screen (OBS Chroma Key), and experimental transparent desktop mode. Desktop position and size save locally.
- Timer captures at up to 30 Hz; input captures at up to 60 Hz. Both use the same rendered data, not a second run clock or second input sampler.
- Existing menu shortcuts, practice, assists, timer/split and record rules stay intact.

The current supported Steam build is **27499314**. Portable tests, actual native Windows HWND/ImGui fixture and x64 build passed. Actual Chained Together gameplay, OBS window capture and FPS/latency remain human verification gates. Public stays on 0.9.2-beta.29; this candidate is Dev only.

Exact source: `704998ec95a783f06e42737db00074d961c39d94`.

## DEV-37-4 — 0.9.3-beta.2 (Dev only)

## Menu shortcuts polish (Dev only)

- Open **Settings → Menu shortcuts** to change either of your two menu shortcuts. F1 and Insert are the defaults; your custom bindings remain saved.
- Compact primary/secondary keycaps, adjacent Restore defaults control, and aligned startup toggle replace the oversized buttons and redundant active line.
- The card reuses the established Studio style. It wraps naturally at narrow widths without introducing nested scroll or stretching keycaps.
- Actual pinned-font ImGui layout and mouse-interaction tests pass on Linux and Windows at 720p, 2K, ultrawide and minimum menu widths. Native Windows x64 build, Discord IPC fixture and installer verification also pass.
- No gameplay, OBS, input binding, installer or other feature changes.

Supported Steam build: **27499314**. The preview is a rendered ImGui fixture; live game verification remains pending. Public remains on 0.9.3-beta.1.

Exact source: `aab79a1a8a2355ced2e959339caf04521891f5c8`.

## DEV-37-5 — 0.9.3-beta.3 (Dev only)

## Race multiplayer candidate (Dev only)

- Restart Race waits for the full matched lobby and associated guest actors before restoring selections. Native local-co-op reset remains unchanged.
- Hide only explicitly debug-marked floor teleport visuals on Race guests; functional native teleporters are untouched.
- Detailed Character Telemetry captures replicated and local position, resync, pad/obstacle-related flags and player collision component channels/masks. No changes to movement physics, obstacle collisions or player collision yet.
- Windows and portable tests, installer fixtures and exact asset hashes verified. Two-PC Race test is needed before any Public promotion.

Supported Steam build: **27499314**. Public remains on 0.9.3-beta.2.

Exact source: `60b5d1b746db13ee89f423ef53c8433ef56a59bd`.

- 0.9.3-beta.6 (DEV-37-8): exact combined Race and profile release. Source `0113b7f3a0bd4331a94f598df426cf4b7a9c631d`; DLL SHA-256 `4767cd96124e0593775526c7fcd71196925161350faabc795fde9080ae3cf539`; installer SHA-256 `497f749c85f83abdc4e00ef438bfc7960420be883c2a33ab97058ac4312f2dfc`. Both channels use the exact same candidate; multiplayer runtime verification pending.

- 0.9.3-beta.8 (DEV-37-10): JSON configuration release. Source `14f894ce878a073c354aa44b6402e80cfdc8d59a`; DLL SHA-256 `288e6a6a22d69e560b515165b5753ea088e507bb38acbeedc077c0beacc38946`; installer SHA-256 `f6cdfcf9c0bf044919d82d447e0357c9a98760db8da7ff9a03b9cde169b78dc7`. Both channels use the exact same candidate; live gameplay verification pending.

- 0.9.3-beta.9 (DEV-37-11): performance and Race availability release. Source `bd75b4dc2e90aa1b1a40a9e00b87cd59f3cbddcb`; DLL SHA-256 `747a4a935f68a60f538bb4380a38a815ef3c3a8a3066c2c384bb4cd0852ed6de`; installer SHA-256 `7c044411898f40b3bb24cff77e1de7637558900ba7f788505d5f17e7f96a12ac`. Both channels use the exact same candidate; live gameplay verification pending.

- 0.9.4-beta.1 (DEV-38-1): Dev performance audit, source `0677dcae713671ff3141317741ba5ac3a70584c3`; DLL SHA-256 `9e298054ecaa9b48000537ac8d295a4a280c57053fff70d3a6e04693c9fbd20f`; installer SHA-256 `8cf834d9bb7d3775dd267ac238f7c490e84c25f8b7f8ead9c5dffc462a3832da`. Live verification pending; Public unchanged.
