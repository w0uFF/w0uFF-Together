# Runtime performance audit (DEV-38-1)
## First pass
- Record-only sessions no longer execute native playback authority checks or repeatedly clear all 100 native visual slots. Destruction remains one-time after playback or authority loss; world travel invalidates the cache.
- Input overlay publishes each valid live sample, or one invalidation on disable/loss of focus. Hidden/paused HUD does not request binding or camera samples.
- Diagnostics-only chain observations run while Studio is open, not during normal play.
- Share the map-floor lookup across consumers within each native tick (no lower sampling rate).
- Keep Rich Presence peak and assist data while disabled, but skip string formatting.
- Split map/state checks no longer copy complete plans, histories and comparison vectors. The renderer moves its existing local view into the selected clock comparison rather than cloning it. Timing and gate detection unchanged.
- Complete snapshot mailbox avoids copying an unchanged revision. Always offers latest complete snapshot to a deliberate hotkey read.
- Profile JSON compares the captured typed settings before serialization; global preferences are polled at 4 Hz while the menu is closed, immediately in-menu. Existing external-edit checks and atomic writes remain.
- Native ProcessEvent hook uses a single readiness/thread check prior to its existing matching logic. Native reset/teleport authority checks unchanged.
- Empty HUD submissions were already skipped in the DX12 renderer; do not remove the necessary active ImGui/Lua callbacks or bypass fence safety.
## Measurement
In Settings / Advanced / Frame pacing diagnostics: use Record 10-second performance audit, close Studio within 2 seconds, play normally, reopen and Copy subsystem audit. Compare same map, same spot/path, same FPS cap and camera, and single settings changes. Stage timing is CPU only; Present interval measures observed frame time, not pure GPU. Try Session Off, Record only, playback one ghost, normal HUD, and optional OBS capture separately. All sample counts, timestamps and archive formats stay unchanged. Profiling scopes do not read a clock or allocate when disarmed.
## Remaining candidates requiring profiled evidence
Active skeletal ghosts/render projections scale with visible ghost count; preserve full fidelity until measured. Archive finalization and split autosave are occasional synchronous file operations; investigate moving only safe immutable writes off the render thread if measured stalls justify it. Native actor proximity debug may scan substantial actor sets; keep current exact behavior until tested membership caching. Profile Discord, timer, Lua and OBS separately; never disable user-requested features to inflate benchmark results.
No claim of a live FPS gain until paired in-game measurements. Native Windows compilation and portable regressions must pass before a Dev candidate is published.
