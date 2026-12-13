#!/usr/bin/env python3
"""v0.5.0: remove the custom 1v1 staging; unlock native Race Mode for solo/1v1 lobbies.

Removals (custom 1v1 "duel" alpha):
  - features/{duel_policy,duel_wire,steam_p2p_transport,duel_lobby_controller,solo_race_panel}.hpp
  - gui.cpp: controller tick/draw block, '05 1v1 Lobby' menu tab, mod_cheats_allowed() gates

Additions (native Race unlock):
  - feature_registry.hpp: native_race_unlock module entry (OFF by default)
  - gui.cpp: throttled GObjects walk for UW_Lobby_C + per-frame call of the game's own
    UW_Lobby_C::CheatActivatePlayButton while a race-mode lobby has fewer than 4 players,
    with POD/SEH-isolated helpers and Settings-tab diagnostics.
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


# ---------------------------------------------------------------- includes ----
patch('#include "features/duel_lobby_controller.hpp"\n#include "features/custom_cut_panel.hpp"',
      '#include "features/custom_cut_panel.hpp"',
      "DUEL_INCLUDE")

patch('#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/GS_Game_classes.hpp"\n',
      '#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/GS_Game_classes.hpp"\n'
      '#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/W_Lobby_classes.hpp"\n',
      "W_LOBBY_INCLUDE")

# ------------------------------------------------------- snapshot struct ------
patch("""        bool duel_game_instance_valid = false;
        bool duel_hosting_online_session = false;
        int duel_players_in_session = 0;
        int duel_gamestate_players = 0;
        int duel_gi_players_in_session = 0;""",
      """        // Native session / Race unlock diagnostics (game-thread snapshot)
        bool session_gi_valid            = false;
        bool hosting_online_session      = false;
        int gi_players_in_session       = 0;
        int gamestate_player_states     = 0;
        bool race_lobby_widget_found    = false;
        bool race_mode_active           = false;
        unsigned long play_button_forced_frames = 0;""",
      "SNAP_STRUCT")

# ------------------------------------------------------------ atomics/gates ---
patch("""    static std::atomic_uint64_t g_duel_gi_read_faults{0};
    static std::atomic_bool g_duel_staged{false};
    static std::atomic_bool g_duel_cheats_allowed{true};
    static bool mod_cheats_allowed() noexcept
    {
        return !g_duel_staged.load(std::memory_order_acquire) ||
               g_duel_cheats_allowed.load(std::memory_order_acquire);
    }""",
      """    // v0.5.0: custom 1v1 staging removed; session/race diagnostics only.
    static std::atomic_uint64_t g_session_gi_read_faults{0};
    static std::atomic_uint64_t g_race_widget_scan_faults{0};
    static std::atomic_uint64_t g_race_apply_faults{0};""",
      "ATOMICS")



# ------------------------------------------------- session state (renamed) ---
patch("""static void snapshot_duel_game_instance(SDK::UWorld* world) noexcept
{
    g_snap.duel_game_instance_valid = false;
    g_snap.duel_hosting_online_session = false;
    g_snap.duel_players_in_session = 0;
    g_snap.duel_gamestate_players = 0;
    g_snap.duel_gi_players_in_session = 0;
    __try
    {
        auto* gi = world ? world->OwningGameInstance : nullptr;
        if (gi && gi->IsA(SDK::UCustomGI_C::StaticClass()))
        {
            auto* game_gi = reinterpret_cast<SDK::UCustomGI_C*>(gi);
            const int players = game_gi->PlayersInSession;
            if (players >= 0 && players <= 16)
            {
                g_snap.duel_game_instance_valid = true;
                g_snap.duel_hosting_online_session = game_gi->HostingOnlineSession;
                g_snap.duel_players_in_session = players;
                g_snap.duel_gi_players_in_session = players;
            }
        }
        auto* game_state = world ? world->GameState : nullptr;
        if (game_state && game_state->IsA(SDK::AGameStateBase::StaticClass()))
        {
            const int replicated_players = game_state->PlayerArray.Num();
            if (replicated_players >= 0 && replicated_players <= 16)
            {
                g_snap.duel_gamestate_players = replicated_players;
                // GameInstance can lag behind the replicated lobby roster.
                // This is only for alpha staging; authoritative gameplay
                // still requires verified Steam members and server state.
                if (replicated_players == 2 &&
                    g_snap.duel_players_in_session == 1)
                    g_snap.duel_players_in_session = 2;
            }
        }
    }
    __except(EXCEPTION_EXECUTE_HANDLER)
    {
        g_duel_gi_read_faults.fetch_add(1, std::memory_order_relaxed);
    }
}""",
      """static void snapshot_session_state(SDK::UWorld* world) noexcept
{
    g_snap.session_gi_valid = false;
    g_snap.hosting_online_session = false;
    g_snap.gi_players_in_session = 0;
    g_snap.gamestate_player_states = 0;
    __try
    {
        auto* gi = world ? world->OwningGameInstance : nullptr;
        if (gi && gi->IsA(SDK::UCustomGI_C::StaticClass()))
        {
            auto* game_gi = reinterpret_cast<SDK::UCustomGI_C*>(gi);
            const int players = game_gi->PlayersInSession;
            if (players >= 0 && players <= 16)
            {
                g_snap.session_gi_valid = true;
                g_snap.hosting_online_session = game_gi->HostingOnlineSession;
                g_snap.gi_players_in_session = players;
            }
        }
        auto* game_state = world ? world->GameState : nullptr;
        if (game_state && game_state->IsA(SDK::AGameStateBase::StaticClass()))
        {
            const int replicated_players = game_state->PlayerArray.Num();
            if (replicated_players >= 0 && replicated_players <= 16)
                g_snap.gamestate_player_states = replicated_players;
        }
    }
    __except(EXCEPTION_EXECUTE_HANDLER)
    {
        g_session_gi_read_faults.fetch_add(1, std::memory_order_relaxed);
    }
}

// ===== v0.5.0: native Race Mode unlock (solo / 1v1 lobbies) ===================
// The stock lobby greys out its Start button until the selected mode's player
// requirement is met; the current Race build wants four players (2v2). While a
// race-mode lobby exists with fewer participants we call the game's own
// development path UW_Lobby_C::CheatActivatePlayButton() every frame so solo and
// 1v1 lobbies can start. The widget instance only lives while the lobby screen is
// shown, so a throttled GObjects walk discovers it without touching gameplay
// actors; all UE access stays SEH-isolated in POD-only helpers (game thread).
static void find_w_lobby_c(SDK::UObject** out) noexcept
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
}

static void apply_race_unlock(SDK::UObject* lobby) noexcept
{
    __try
    {
        auto* w = reinterpret_cast<SDK::UW_Lobby_C*>(lobby);
        if (!w) return;
        bool race_now = false;
        int players = 0;
        w->is_race_mode(&race_now);
        g_snap.race_mode_active = race_now;
        // Prefer the replicated roster; GameInstance can lag behind.
        players = (g_snap.gamestate_player_states > 0) ? g_snap.gamestate_player_states : g_snap.gi_players_in_session;
        if (!race_now || players >= 4) return;
        w->CheatActivatePlayButton();
        ++g_snap.play_button_forced_frames;
    }
    __except(EXCEPTION_EXECUTE_HANDLER)
    {
        g_race_apply_faults.fetch_add(1, std::memory_order_relaxed);
    }
}""",
      "SNAP_SESSION_RENAME")

# ----------------------------------------------- snapshot_body call site ------
patch("        snapshot_duel_game_instance(World);",
      """        snapshot_session_state(World);

        // v0.5.0 native Race unlock (solo / 1v1): throttled lobby-widget discovery,
        // per-frame Start-button enable while a race-mode lobby is underpopulated.
        g_snap.race_lobby_widget_found = false;
        if (!wouff::feature_registry::enabled(wouff::feature_id::native_race_unlock))
            g_snap.race_mode_active = false;
        else
        {
            static SDK::UObject* race_lobby_cached = nullptr;  // game-thread only (snapshot_body)
            static int           race_rescan_in    = 0;       // ticks until next full walk
            if (!race_lobby_cached || --race_rescan_in <= 0)
            {
                SDK::UObject* found = nullptr;
                find_w_lobby_c(&found);
                race_lobby_cached = found;
                g_snap.race_lobby_widget_found = (found != nullptr);
                // Keep rescanning at a bounded rate while the lobby is absent.
                race_rescan_in = found ? 30 : 15;
            }
            if (race_lobby_cached)
            {
                apply_race_unlock(race_lobby_cached);
                g_snap.race_lobby_widget_found = true;
            }
        }""",
      "SNAPBODY_RACE")

# ------------------------------------------- teleport consume gate ------------
patch("                pending && g_pawn && mod_cheats_allowed() &&\n"
      "                wouff::feature_registry::enabled(wouff::feature_id::teleport))",
      "                pending && g_pawn &&\n"
      "                wouff::feature_registry::enabled(wouff::feature_id::teleport))",
      "TP_CONSUME_GATE")

# ------------------------------------------------------ freecam staging ------
patch("\t\t\t// ---- \u5199\u8bf7\u6c42\uff1a\u81ea\u7531\u89c6\u89d2 ----\n"
      "\t\t\tstatic bool s_duel_freecam_on = false;\n"
      "\t\t\tif (!mod_cheats_allowed() && s_duel_freecam_on &&\n"
      "\t\t\t    g_player_controller && g_player_controller->CheatManager)\n"
      "\t\t\t{\n"
      "\t\t\t    g_player_controller->CheatManager->ToggleDebugCamera();\n"
      "\t\t\t    s_duel_freecam_on = false;\n"
      "\t\t\t}\n"
      "\t\t\tif (g_freecam_request.exchange(false))\n"
      "\t\t\t{\n"
      "\t\t\t\tif (g_player_controller && mod_cheats_allowed() &&\n"
      "                    wouff::feature_registry::enabled(wouff::feature_id::free_camera))",
      "\t\t\t// ---- \u5199\u8bf7\u6c42\uff1a\u81ea\u7531\u89c6\u89d2 ----\n"
      "\t\t\tstatic bool s_freecam_on = false;\n"
      "\t\t\tif (g_freecam_request.exchange(false))\n"
      "\t\t\t{\n"
      "\t\t\t\tif (g_player_controller && wouff::feature_registry::enabled(wouff::feature_id::free_camera))",
      "FREECAM_STAGING")

patch("\t\t\t\t    s_duel_freecam_on = !s_duel_freecam_on;",
      "\t\t\t\t    s_freecam_on = !s_freecam_on;",
      "FREECAM_RENAME_A")

# ----------------------------------------------------------- fly gate --------
patch("\t\t\tif (!mod_cheats_allowed()) g_wouff_fly_mode_state.store(false, std::memory_order_release);\n"
      "            const bool effective_fly = mod_cheats_allowed() &&\n",
      "            const bool effective_fly = \n",
      "FLY_GATE")

# --------------------------------------- F8 repeat gate (snapshot_body) -------
patch("        if (g_repeat_checkpoint_request.exchange(false) &&\n"
      "            mod_cheats_allowed() &&\n"
      "            wouff::feature_registry::enabled(wouff::feature_id::teleport) &&",
      "        if (g_repeat_checkpoint_request.exchange(false) &&\n"
      "            wouff::feature_registry::enabled(wouff::feature_id::teleport) &&",
      "F8_REPEAT_GATE")

# ------------------------------------------- controller block removal ---------
patch("\t\tstatic game_snapshot_t s_snap{};\n"
      "\t\t    static bool s_snap_valid = false;\n"
      "    static wouff::duel::lobby_controller s_duel_lobby;\n"
      "    static bool s_duel_was_staged = false;\n",
      "\t\tstatic game_snapshot_t s_snap{};\n"
      "\t\t    static bool s_snap_valid = false;\n",
      "DUEL_STATIC")

patch("""        // Host/guest networking runs on renderer only; Unreal session info
        // comes from the game-thread POD snapshot.
        s_duel_lobby.tick(s_snap.duel_game_instance_valid,
            s_snap.duel_hosting_online_session, s_snap.duel_players_in_session);
        const bool staged_now = s_duel_lobby.staged();
        if (staged_now && !s_duel_was_staged)
        {
            // Force all pre-existing Fly/requested cheat actions OFF on entry.
            g_wouff_fly_mode_state.store(false, std::memory_order_release);
            g_freecam_request.store(false, std::memory_order_release);
            g_repeat_checkpoint_request.store(false, std::memory_order_release);
        }
        s_duel_was_staged = staged_now;
        g_duel_cheats_allowed.store(s_duel_lobby.mod_cheats_allowed(), std::memory_order_release);
        g_duel_staged.store(staged_now, std::memory_order_release);

""", "", "DUEL_TICK_BLOCK")

# ------------------------------------------------------ menu tab removal -----
patch('                    if (ImGui::Selectable("05  1v1 Lobby", selected_tab==4)) selected_tab=4;\n',
      '', "TAB_SELECTABLE")

patch("""                    const auto tick_calls = g_tick_calls.load(std::memory_order_relaxed);
                    if (selected_tab==4)
                    {
                        s_duel_lobby.draw(s_snap.duel_game_instance_valid,
                            s_snap.duel_hosting_online_session, s_snap.duel_players_in_session);
                        // Update the cross-thread cheat permission immediately
                        // following any host checkbox or open/leave transition.
                        g_duel_cheats_allowed.store(s_duel_lobby.mod_cheats_allowed(), std::memory_order_release);
                        g_duel_staged.store(s_duel_lobby.staged(), std::memory_order_release);
                    }
                    else if (selected_tab==3)""",
      """                    const auto tick_calls = g_tick_calls.load(std::memory_order_relaxed);
                    if (selected_tab==3)""",
      "TAB_CONTENT")

# ------------------------------------------- settings diagnostics -------------
patch("""                        ImGui::Text("1v1 lobby GI: %s, hosting: %s, players: %d",
                            s_snap.duel_game_instance_valid ? "YES" : "NO",
                            s_snap.duel_hosting_online_session ? "YES" : "NO",
                            s_snap.duel_players_in_session);
                        ImGui::Text("1v1 raw GI count: %d, GameState PlayerStates: %d",
                            s_snap.duel_gi_players_in_session, s_snap.duel_gamestate_players);
                        ImGui::Text("1v1 lobby GI read exceptions: %llu",
                            static_cast<unsigned long long>(g_duel_gi_read_faults.load(std::memory_order_relaxed)));""",
      """                        ImGui::Text("Session GI / hosting online session: %s / %s",
                            s_snap.session_gi_valid ? "YES" : "NO",
                            s_snap.hosting_online_session ? "YES" : "NO");
                        ImGui::Text("Players in session (GI): %d, GameState PlayerStates: %d",
                            s_snap.gi_players_in_session, s_snap.gamestate_player_states);
                        ImGui::Text("Race lobby widget: %s | race mode active: %s | Start forced frames: %lu",
                            s_snap.race_lobby_widget_found ? "FOUND" : "not found",
                            s_snap.race_mode_active ? "YES" : "no",
                            (unsigned long)s_snap.play_button_forced_frames);
                        ImGui::Text("Session GI read exceptions: %llu | race widget scan/apply faults: %llu / %llu",
                            static_cast<unsigned long long>(g_session_gi_read_faults.load(std::memory_order_relaxed)),
                            static_cast<unsigned long long>(g_race_widget_scan_faults.load(std::memory_order_relaxed)),
                            static_cast<unsigned long long>(g_race_apply_faults.load(std::memory_order_relaxed)));""",
      "DIAG_TEXT")

# -------------------------------------------------- hotkey gate removal ------
patch("        if (mod_cheats_allowed() && msg == WM_KEYUP && wparam != 0 &&\n"
      "            wparam == g_repeat_checkpoint_hotkey.get_vk_value() &&",
      "        if (msg == WM_KEYUP && wparam != 0 &&\n"
      "            wparam == g_repeat_checkpoint_hotkey.get_vk_value() &&",
      "HOTKEY_F8_GATE")

patch("\t\tif (mod_cheats_allowed() && wouff::feature_registry::enabled(wouff::feature_id::teleport) && msg == WM_KEYUP && wparam == g_wouff_tp_to_latest_saved_position.get_vk_value() && g_latest_saved_position)",
      "\t\tif (wouff::feature_registry::enabled(wouff::feature_id::teleport) && msg == WM_KEYUP && wparam == g_wouff_tp_to_latest_saved_position.get_vk_value() && g_latest_saved_position)",
      "HOTKEY_TP_GATE")

patch("        if (msg == WM_MOUSEWHEEL && !m_is_open &&\n"
      "            mod_cheats_allowed() &&\n",
      "        if (msg == WM_MOUSEWHEEL && !m_is_open &&\n",
      "HOTKEY_WHEEL_GATE")

patch("\t\tif (mod_cheats_allowed() && wouff::feature_registry::enabled(wouff::feature_id::fly_mode) && msg == WM_KEYUP && wparam == g_wouff_fly_mode.get_vk_value())",
      "\t\tif (wouff::feature_registry::enabled(wouff::feature_id::fly_mode) && msg == WM_KEYUP && wparam == g_wouff_fly_mode.get_vk_value())",
      "HOTKEY_F7_GATE")

patch("\t\tif (mod_cheats_allowed() && wouff::feature_registry::enabled(wouff::feature_id::free_camera) && msg == WM_KEYUP && wparam == g_wouff_freecam_hotkey.get_vk_value())",
      "\t\tif (wouff::feature_registry::enabled(wouff::feature_id::free_camera) && msg == WM_KEYUP && wparam == g_wouff_freecam_hotkey.get_vk_value())",
      "HOTKEY_FREECAM_GATE")

# ------------------------------------------- custom cut lambda gate ----------
patch("""                                [](double x, double y, double z)
                                {
                                    if (mod_cheats_allowed())
                                        request_teleport(SDK::FVector{x,y,z});
                                });""",
      """                                [](double x, double y, double z)
                                {
                                    request_teleport(SDK::FVector{x,y,z});
                                });""",
      "CUT_PANEL_GATE")

# ------------------------------------------------- final self-checks ---------
for token in ("mod_cheats_allowed", "wouff::duel", "s_duel_lobby", "g_duel_staged",
              "g_duel_cheats_allowed", "snapshot_duel_game_instance", "1v1 Lobby"):
    assert s.count(token) == 0, f"leftover token in gui.cpp: {token} ({s.count(token)})"

gui_p.write_text(s, encoding="utf-8")

# ------------------------------------------------ delete duel feature headers -
feat = root / "src/features"
for name in ("duel_policy.hpp", "duel_wire.hpp", "steam_p2p_transport.hpp",
             "duel_lobby_controller.hpp", "solo_race_panel.hpp"):
    p = feat / name
    assert p.exists(), f"missing feature header to remove: {name}"
    p.unlink()

# --------------------------------------------------- feature registry entry --
reg_p = root / "src/features/feature_registry.hpp"
r = reg_p.read_text(encoding="utf-8")


def patch_r(old, new, name):
    global r
    n = r.count(old)
    if n != 1:
        raise AssertionError(f"{name}: expected 1 anchor, got {n}")
    r = r.replace(old, new, 1)


patch_r("""        coordinates_hud,
        count""",
      """        coordinates_hud,
        native_race_unlock,
        count""", "REG_ENUM")

patch_r('''        {feature_id::coordinates_hud,"coordinates_hud","Coordinates HUD", "New: on-screen position readout outside the menu.", false}''',
      '''        {feature_id::coordinates_hud,"coordinates_hud","Coordinates HUD", "New: on-screen position readout outside the menu.", false},
        {feature_id::native_race_unlock, "native_race_unlock", "Native race unlock", "Enable Start in native Race lobbies with fewer than 4 players (solo / 1v1).", false}''',
      "REG_ENTRY")

reg_p.write_text(r, encoding="utf-8")
print("v0.5.0: custom 1v1 staging removed; native Race Mode unlocked for solo/1v1 lobbies")
