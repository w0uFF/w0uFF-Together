# OBS stream windows (Dev candidate)

Open **Wouff Together → HUD**. The Timer and Input overlay cards each have their own **Display** choice.

- **Off** disables that HUD.
- **In game** keeps the original screen HUD.
- **OBS only** opens its own desktop capture window and hides it in the game.
- **Both** shows the HUD in the game and in its desktop window.

In OBS add a **Window Capture** source, then select **Wouff Together - Timer and Splits** or **Wouff Together - Input Overlay**. Capture them independently. For a window behind the active game, try the Windows 10 capture method. Do not minimize the capture windows. They are not always on top, and opening them does not activate them. Move or resize by dragging the usual title bar or border. Position and size save locally.

Choose a dark background, Green screen (add the OBS Chroma Key filter) or experimental transparent desktop background. OBS alpha capture compatibility depends on the capture method; use the green-key option if transparency does not capture correctly. If a capture window fails or is closed, the HUD falls back to the original in-game display. The card provides **Open / reopen capture window**. This ensures you don't silently lose your timer. Set Display to Off to disable it instead.

The desktop capture reuses the actual HUD drawing, including timer/split comparisons and input state; it has no second timer or input hook. The desktop timer updates up to 30 Hz and the input capture up to 60 Hz to keep the separate CPU worker light. Input indicators are cleared when the game loses focus or samples become stale. The native run timer and existing assist/record rules are unchanged. Existing settings keep their default in-game destination. The normal all-OFF startup/profile behavior is unchanged; desktop destination/background/geometry are saved independently on this PC.

Acceptance: portable raster and routing tests completed locally; native Windows build and HWND fixture pending. Actual OBS Window Capture and in-game appearance/performance require the owner to test on Windows.
