# Current SDK compatibility branch

## Verified releases and current candidate

- Latest published native preview: [dev-36-14](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-14), exact Windows x64 build and source checksums verified. Native runtime acceptance is separate.
- Current dev-36-16 candidate combines LiveSplit import/editing and opt-in detailed calibration capture. The dev-36-15 build was not published because the existing overlay precompiled header removes the Windows COM `interface` macro; scoped include fixes are under complete Windows build validation. Do not install an unverified candidate.
- Owner-confirmed native Fly activation and Race/B-Hop tab separation in earlier builds. The later Fly speed, checkpoint browser/checked teleport, launch profile, input overlay, minimap, ghost pose history and speedrun timer still require owner in-game testing. No claim of animated native ghosts or official IGT replacement.
- Fly is host/local-character practice only. Teleport and other practice features preserve explicit checks. Modified Race B-Hop requires verified matching player profiles; no unverified multiplayer capability inference.
- Startup Launcher selects known PAK profiles, supports Remember My Choice and explicit Restart with Launcher. Actual Steam Play automatic wrapper, live Unchained and fresh in-game session restart remain unverified; use the validated startup workflow rather than replacing original game files.
- Native telemetry is local/read-only and frame sampled; detailed calibration is a separate opt-in mode. Frame samples do not establish native physics substep ordering.
- No raw cooked assets or game executable in tracked source. Godot research lives on its own branch and uses the permanent separate BAT. Human leaderboard attempts must be made in vanilla according to category rules.

See the [current practice roadmap](https://github.com/w0uFF/w0uFF-Together/blob/dev/current-sdk-race-controls/docs/WOUFF_PRACTICE_ROADMAP.md) and [published README](https://github.com/w0uFF/w0uFF-Together/blob/main/README.md).
