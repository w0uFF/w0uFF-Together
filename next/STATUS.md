# Current SDK compatibility branch

## Verified releases and current candidate

- Latest published native preview: [dev-36-18](https://github.com/w0uFF/w0uFF-Together/releases/tag/dev-36-18), exact Windows x64 build and source checksums verified. Native runtime acceptance is separate.
- Dev-36-16 combines LiveSplit import/editing and opt-in detailed calibration capture. Dev-36-15 was not published because the existing overlay precompiled header removes the Windows COM `interface` macro; scoped include fixes passed complete Windows build validation. Actual in-game import, split editing and telemetry remain unverified.
- Dev-36-18 persists the four normalized HUD placements across launches using a strict bounded atomic local config, and supports automatic compatible ghost archive selection plus explicit selection of up to ten recent archives. Full Windows/portable CI 51535103320 and independent LiveSplit fixture 51535103202 passed; published exact DLL SHA-256 6ccab0391a45161ba7dc4a9c98381e790651daa3c7da9881579d5e00c22293c7. Runtime tests pending.\n- Dev-36-17 adds session-only placement for the input, race, ghost and timer HUDs, plus explicit loaded module path/on-disk checksum diagnostics. Both complete Windows and portable tests passed; the independent LiveSplit fixture passed under the overlay NOMINMAX/COM configuration.
- Owner-confirmed native Fly activation and Race/B-Hop tab separation in earlier builds. The later Fly speed, checkpoint browser/checked teleport, launch profile, input overlay, minimap, ghost pose history and speedrun timer still require owner in-game testing. No claim of animated native ghosts or official IGT replacement.
- Fly is host/local-character practice only. Teleport and other practice features preserve explicit checks. Modified Race B-Hop requires verified matching player profiles; no unverified multiplayer capability inference.
- Startup Launcher selects known PAK profiles, supports Remember My Choice and explicit Restart with Launcher. Actual Steam Play automatic wrapper, live Unchained and fresh in-game session restart remain unverified; use the validated startup workflow rather than replacing original game files.
- Native telemetry is local/read-only and frame sampled; detailed calibration is a separate opt-in mode. Frame samples do not establish native physics substep ordering.
- No raw cooked assets or game executable in tracked source. Godot research lives on its own branch and uses the permanent separate BAT. Human leaderboard attempts must be made in vanilla according to category rules.

See the [current practice roadmap](https://github.com/w0uFF/w0uFF-Together/blob/dev/current-sdk-race-controls/docs/WOUFF_PRACTICE_ROADMAP.md) and [published README](https://github.com/w0uFF/w0uFF-Together/blob/main/README.md).
