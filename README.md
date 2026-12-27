# w0uFF Together — development branch

For installation, supported game versions, feature guides and approved Public downloads, see the [main README](https://github.com/w0uFF/w0uFF-Together#readme).

## Current candidate

- Speedrun uses Game Time (IGT). The native clock supplies seconds; subseconds are estimated from game world time and cannot run ahead of the native second.
- Previous Real Time (RTA) files stay in the original folder. Routes and triggers carry over; RTA and IGT times are never mixed. LiveSplit import and export use Game Time.
- The timer HUD shows confirmed Fly activations and mod teleports. Native Race teleports are not counted. Assisted runs do not set new clean split records.
- At a completed run, the timer shows Game Time (IGT) and Real Time (RTA) separately. RTA uses the observed native start and monotonic wall time; if that start was missed, RTA is unavailable. IGT records remain unchanged.
- One dashboard with fully clickable category tiles, quick controls and category-specific Advanced settings.
- Windows CI and in-game verification are required before Public promotion.

Source and licensing: see [LICENSE](LICENSE) and [NOTICE](NOTICE.md).
