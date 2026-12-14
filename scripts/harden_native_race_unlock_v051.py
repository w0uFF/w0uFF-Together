#!/usr/bin/env python3
"""v0.5.1: harden the native Race unlock scan.

The v0.5.0 GObjects walk used a sanity cap of 200,000 objects; the live game has
~210k (verified in-game), so total=-1 and the loop never ran ('Race lobby widget:
not found' with zero faults). Fixes + observability:

- raise scan cap to 3M (probe sanity bound is 4M)
- resolve UW_Lobby_C::StaticClass() once, cache it; report whether resolution succeeded
- store objects-scanned count from the last walk for diagnostics
"""
from pathlib import Path

root = Path("w0uFF-Together")
gui_p = root / "src/gui/gui.cpp"
s = gui_p.read_text(encoding="utf-8")


def patch(old, new, name):
    global s
    n = s.count(old)
    if n != 1:
        raise AssertionError(f"{name}: expected 1 anchor, got {n}")
    s = s.replace(old, new, 1)


# ------------------------------------------------------ snapshot struct ------
patch("""        bool race_lobby_widget_found    = false;
        bool race_mode_active           = false;
        unsigned long play_button_forced_frames = 0;""",
      """        bool race_lobby_widget_found    = false;
        bool race_mode_active           = false;
        unsigned long play_button_forced_frames = 0;
        int race_scan_objects          = -1; // v0.5.1: objects seen by last walk (negative = sanity fail)""",
      "SNAP_STRUCT_SCAN")

# ------------------------------------------------------------ atomics ----
patch("""    // v0.5.0: custom 1v1 staging removed; session/race diagnostics only.""",
      """    // v0.5.0: custom 1v1 staging removed; session/race diagnostics only.
    static std::atomic_int g_race_scan_objects{-1};          // last walk's object count (negative = sanity fail)""",
      "ATOMICS_SCAN")

# ------------------------------------------------------- scan helper --------
patch("""static void find_w_lobby_c(SDK::UObject** out) noexcept
{
    *out = nullptr;
    __try
    {
        auto& arr = *(SDK::UObject::GObjects);
        const int total = (arr.NumElements > 0 && arr.NumElements < 200000) ? arr.NumElements : -1;
        for (int i = 0; i < total; ++i)
        {
            auto* obj = arr.GetByIndex(i);
            if (obj && obj->Class == SDK::UW_Lobby_C::StaticClass())
            {
                *out = obj;
                return;
            }
        }
    }
    __except(EXCEPTION_EXECUTE_HANDLER)
    {
        g_race_widget_scan_faults.fetch_add(1, std::memory_order_relaxed);
    }
}""",
      """static SDK::UClass* s_race_lobby_class = nullptr;   // game-thread only (snapshot_body context)
static bool         s_race_lobby_class_tried = false;

static void find_w_lobby_c(SDK::UObject** out) noexcept
{
    *out = nullptr;
    __try
    {
        auto& arr = *(SDK::UObject::GObjects);
        // v0.5.1: the live game holds ~210k objects (probe cap is 4M), so a low
        // sanity bound silently disabled this walk entirely.
        const int total = (arr.NumElements > 0 && arr.NumElements < 3000000) ? arr.NumElements : -1;
        g_race_scan_objects.store(total, std::memory_order_relaxed);
        if (!s_race_lobby_class_tried)
        {
            s_race_lobby_class = SDK::UW_Lobby_C::StaticClass(); // cached by the dumper impl; may be null pre-load
            s_race_lobby_class_tried = true;
        }
        for (int i = 0; total > 0 && i < total; ++i)
        {
            auto* obj = arr.GetByIndex(i);
            if (obj && s_race_lobby_class && obj->Class == s_race_lobby_class)
            {
                *out = obj;
                return;
            }
        }
    }
    __except(EXCEPTION_EXECUTE_HANDLER)
    {
        g_race_widget_scan_faults.fetch_add(1, std::memory_order_relaxed);
    }
}""",
      "SCAN_HELPER")

# --------------------------------------------------- diagnostics UI ---------
patch("""                        ImGui::Text("Race lobby widget: %s | race mode active: %s | Start forced frames: %lu",
                            s_snap.race_lobby_widget_found ? "FOUND" : "not found",
                            s_snap.race_mode_active ? "YES" : "no",
                            (unsigned long)s_snap.play_button_forced_frames);""",
      """                        ImGui::Text("Race lobby widget: %s | race mode active: %s | Start forced frames: %lu",
                            s_snap.race_lobby_widget_found ? "FOUND" : "not found",
                            s_snap.race_mode_active ? "YES" : "no",
                            (unsigned long)s_snap.play_button_forced_frames);
                        ImGui::Text("Race unlock internals: last walk scanned %d objects | UW_Lobby_C class resolved: %s",
                            g_race_scan_objects.load(std::memory_order_relaxed),
                            s_race_lobby_class_tried ? (s_race_lobby_class ? "YES" : "NO") : "not tried");""",
      "DIAG_SCAN_LINE")

gui_p.write_text(s, encoding="utf-8")
print("v0.5.1: race scan cap fixed to 3M; class resolution + walk-size diagnostics added")
