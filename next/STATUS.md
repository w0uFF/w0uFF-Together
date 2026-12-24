# Current SDK compatibility branch
**Published development prerelease:** [dev-36-1](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-1). [Windows build](https://github.com/w0uFF/w0uFF-Together/actions/runs/51476400811) and five portable suites passed. In-game verification pending; previous dev-35-1 preserved. The release tag points to exact compiled source `ec31f76a24359f89f01d7409c94c019a452a241c`.
- Updated generated SDK from owner-provided dump (Steam build 27499314), reconstructed with pinned hash. No cooked assets or raw game executable committed.
- Fly uses the native flag plus physics capsule instead of assuming CharacterMovement. Standalone practice only until private peer consent is verified; runtime pending.
- Character CSV logging collects bounded per-tick physics and state samples. The event flags are observations, not proof of causality or physics substep traces.
- Race 1–4 host readiness needs all selected characters. User's standalone Race PAK confirmed 1v1; integration remains runtime unverified.
- B-Hop choices: Vanilla (off), GPT Strict Revert, JnkProd (Claude). PAK selection requires restart; integrated modified Race remains locked pending real authenticated lobby capability transport. A plain PAK has no existing capability transport; do not pretend its presence is remotely verified.
- Experimental: Unchained (separate GS_Game-only PAK, five attachment functions verified statically), countdown initial duration requested 1–120 min (server applies before start, runtime pending).
- No public match manipulation; private consenting practice only. No official leaderboard use without approval.

## Runtime verification checklist
- Start DX12 with backed-up previous DLL; open INSERT menu and verify no crashes.
- Local practice: Fly toggle, movement, checkpoint and restore.
- Capture and export a character CSV; verify state and timestamp continuity.
- Private vanilla Race: start with 1, 2, 3 and 4 selected players; validate actual scoring and start/end flow.
- Experimental: initial countdown only, Unchained separate PAK only before a new match; retain player roster and scoring.
- Modified Race must remain locked until matching peer capability transport and profile installation are verified. No official records without moderator approval.
