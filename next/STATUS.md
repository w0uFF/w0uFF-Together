# Current SDK compatibility branch
This branch is a build candidate, not an accepted release. Existing latest remains untouched.
- Updated generated SDK from owner-provided dump (Steam build 27499314), reconstructed with pinned hash. No cooked assets or raw game executable committed.
- Fly uses the native flag plus physics capsule instead of assuming CharacterMovement. Standalone practice only until private peer consent is verified; runtime pending.
- Character CSV logging collects bounded per-tick physics and state samples. The event flags are observations, not proof of causality or physics substep traces.
- Race 1–4 host readiness needs all selected characters. User's standalone Race PAK confirmed 1v1; integration remains runtime unverified.
- B-Hop choices: Vanilla (off), GPT Strict Revert, JnkProd (Claude). PAK selection requires restart; integrated modified Race remains locked pending real authenticated lobby capability transport. A plain PAK has no existing capability transport; do not pretend its presence is remotely verified.
- Experimental: Unchained (separate GS_Game-only PAK, five attachment functions verified statically), countdown initial duration requested 1–120 min (server applies before start, runtime pending).
- No public match manipulation; private consenting practice only. No official leaderboard use without approval.
