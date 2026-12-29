#include "gui.hpp"
#include "gui/native_full_reset.hpp"
#include "gui/stream_overlay_windows.hpp"
#include "features/feature_registry.hpp"
#include "features/session_master_policy.hpp"
#include "features/session_section_policy.hpp"
#include "features/studio_interface.hpp"
#include "features/dashboard_fixed_layout.hpp"
#include "features/dashboard_tile_summary.hpp"
#include "features/menu_shortcut_policy.hpp"
#include "gui/studio_menu_shortcuts.hpp"
#include "features/chain_probe.hpp"
#include "features/practice_checkpoints.hpp"
#include "features/teleport_mailbox.hpp"
#include "features/custom_cut_panel.hpp"
#include "features/character_telemetry.hpp"
#include "features/pak_asset_probe.hpp"
#include "features/race_rules.hpp"
#include "features/ghost_session.hpp"
#include "features/ghost_legacy_climb.hpp"
#include "features/practice_splits.hpp"
#include "features/livesplit_import.hpp"
#include "features/split_export_windows.hpp"
#include "features/hud_placement.hpp"
#include "features/settings_profiles_store.hpp"
#include "features/startup_intro_preference.hpp"
#include "features/global_preferences_json.hpp"
#include "features/ghost_import_job.hpp"
#include "features/ghost_library_policy.hpp"
#include "features/ghost_trash_policy.hpp"
#include <chrono>
#include <limits>
#include <initializer_list>
#include <type_traits>
#include "features/frame_metrics.hpp"
#include "features/performance_audit.hpp"
#include "features/input_overlay_sample.hpp"
#include "features/input_hud_layout.hpp"
#include "features/hud_snapshot_mailbox.hpp"
#include "features/discord_presence_rpc.hpp"
#include "features/wiki_link_policy.hpp"
#include "gui/speedrun_leaderboard_winhttp.hpp"
#include "features/speedrun_leaderboard_ui_model.hpp"
#include <ctime>

//Include just the files needed for faster compilation
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/CoreUObject_structs.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/CoreUObject_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/InputCore_structs.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/Engine_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/EnhancedInput_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/UnrealContainers.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/BP_Character_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/CustomGI_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/GS_Game_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/BP_RescuePoint_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/BP_Teleporter_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/BP_Height0_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/Checkpoint_BP_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/PC_Game_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/W_Lobby_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/SoloPlay_W_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/W_ComboBox_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/W_SettingsMain_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/PC_MainMenu_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/GM_MainMenu_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/Basic.hpp"
#include "gui/native_input_bindings.hpp"

#include "gui/renderer.hpp"
#include "hooks/hooking.hpp"
#include "lua/bindings/imgui_window.hpp"
#include "lua_extensions/lua_manager_extension.hpp"
#include "lua_extensions/lua_module_ext.hpp"

#include <codecvt>
#include <bcrypt.h>
// The existing PCH removes the COM 'interface' macro; common-dialog
// declarations also require it. Scope the SDK spelling to this include.
#pragma push_macro("interface")
#undef interface
#define interface struct
#include <commdlg.h>
#include <shlobj.h>
#include <shellapi.h>
#pragma pop_macro("interface")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#include "gui/ghost_import_windows.hpp"
#include <future>
#include <cstdio>
#include <cwchar>
#pragma comment(lib, "bcrypt.lib")
#include <gui/widgets/imgui_hotkey.hpp>
#include <input/hotkey.hpp>
#include <input/is_key_pressed.hpp>
#include <lua/lua_manager.hpp>
#include <memory/gm_address.hpp>
#include <misc/cpp/imgui_stdlib.h>
//#include <polyhook2/PE/IatHook.hpp>

CRITICAL_SECTION g_mutex = {0};

#define Lock()                          \
	{                                   \
		EnterCriticalSection(&g_mutex); \
	}

#define Unlock()                        \
	{                                   \
		LeaveCriticalSection(&g_mutex); \
	}

constexpr auto M_PI = 3.14159265358979323846;

namespace big
{
    ImFont* studio_summary_font() noexcept;
    static constexpr char wouff_build_id[]="DEV-38-1";
    static constexpr char wouff_display_build[]="0.9.4-beta.1";
    static wouff::hud_layout_settings g_hud_layout;
    // Display destination is a machine-local preference. Existing enable
    // switches remain authoritative for collection, timing and master gates.
    static wouff::stream_overlay_windows g_stream_windows;
    void stop_stream_overlay_windows() noexcept {g_stream_windows.stop();}
    static wouff::stream_route g_stream_routes[2]{wouff::stream_route::game,wouff::stream_route::game};
    static wouff::stream_background g_stream_backgrounds[2]{wouff::stream_background::dark,wouff::stream_background::dark};
    static bool g_stream_prefs_dirty=false;
    static constexpr unsigned stream_slot(wouff::stream_widget w){return static_cast<unsigned>(w);}
    static bool stream_to_game(wouff::stream_widget w){
        return wouff::stream_game_visible(g_stream_routes[stream_slot(w)],g_stream_windows.ready(w));
    }
    static bool stream_to_desktop(wouff::stream_widget w){
        return wouff::stream_external_requested(g_stream_routes[stream_slot(w)]);
    }
    static auto& input_hud_placement=g_hud_layout.input;
    static auto& race_hud_placement=g_hud_layout.race;
    static auto& ghost_hud_placement=g_hud_layout.ghost;
    static auto& ghost_cards_placement=g_hud_layout.race_cards;
    static auto& timer_hud_placement=g_hud_layout.timer;
    static auto& coordinates_hud_placement=g_hud_layout.coordinates;
    static bool g_hud_layout_loaded=false,g_hud_layout_dirty=false,g_hud_layout_save_failed=false;
    static ULONGLONG g_hud_layout_changed=0;
    static std::string g_hud_layout_status;

    static std::filesystem::path hud_layout_file(){
        return g_file_manager.get_project_file("./hud_layout_v3.txt").get_path();
    }
    static bool hud_regular_file(const std::filesystem::path& path){
        const auto attr=::GetFileAttributesW(path.c_str());
        return attr!=INVALID_FILE_ATTRIBUTES&&!(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT));
    }
    static std::optional<wouff::hud_layout_settings> read_hud_layout_file(const std::filesystem::path& path){
        if(!hud_regular_file(path))return {};
        std::error_code ec;
        const auto size=std::filesystem::file_size(path,ec);
        if(ec||size==0||size>512)return {};
        std::ifstream in(path,std::ios::binary);
        return in?wouff::read_hud_layout(in):std::nullopt;
    }
    static void ensure_hud_layout_loaded(){
        if(g_hud_layout_loaded)return;
        g_hud_layout_loaded=true;
        try{
            auto path=hud_layout_file();
            DWORD attrs=::GetFileAttributesW(path.c_str());
            if(attrs==INVALID_FILE_ATTRIBUTES&&(GetLastError()==ERROR_FILE_NOT_FOUND||GetLastError()==ERROR_PATH_NOT_FOUND)){
                path=g_file_manager.get_project_file("./hud_layout.txt").get_path();
                attrs=::GetFileAttributesW(path.c_str());
            }
            if(attrs==INVALID_FILE_ATTRIBUTES){
                const DWORD error=::GetLastError();
                g_hud_layout_status=(error==ERROR_FILE_NOT_FOUND||error==ERROR_PATH_NOT_FOUND)?"Default HUD positions.":"Saved HUD positions unavailable.";
                return;
            }
            const auto saved=read_hud_layout_file(path);
            if(saved){g_hud_layout=*saved;g_hud_layout_status="Loaded saved HUD positions.";}
            else {g_hud_layout_save_failed=true;g_hud_layout_status="Saved layout is invalid; defaults used. A changed layout will preserve the old file.";}
        }catch(...){g_hud_layout_status="Could not read HUD positions; defaults used.";}
    }
    static void mark_hud_layout_dirty(){
        g_hud_layout_dirty=true;g_hud_layout_changed=::GetTickCount64();
        g_hud_layout_save_failed=false;g_hud_layout_status="Saving HUD positions...";
    }
    static void flush_hud_layout(bool immediately=false){
        if(!g_hud_layout_dirty&&!immediately)return;
        if(!immediately&&::GetTickCount64()-g_hud_layout_changed<400)return;
        g_hud_layout_dirty=false;g_hud_layout_save_failed=true;
        try{
            const auto target=hud_layout_file();
            const auto suffix=L"."+std::to_wstring(::GetCurrentProcessId())+L"."+std::to_wstring(::GetTickCount64());
            const std::filesystem::path temporary(target.wstring()+L".tmp"+suffix);
            const auto attr=::GetFileAttributesW(target.c_str());
            const bool exists=attr!=INVALID_FILE_ATTRIBUTES;
            if(exists&&!hud_regular_file(target)){
                g_hud_layout_status="HUD layout path is not a regular file; not overwritten.";return;
            }
            if(!exists&&::GetLastError()!=ERROR_FILE_NOT_FOUND&&::GetLastError()!=ERROR_PATH_NOT_FOUND){
                g_hud_layout_status="HUD layout path unavailable.";return;
            }
            if(std::filesystem::exists(temporary)){g_hud_layout_status="HUD save staging name already exists.";return;}
            bool written=false;
            {
                std::ofstream out(temporary,std::ios::binary|std::ios::trunc);
                if(out&&wouff::write_hud_layout(out,g_hud_layout)){out.flush();written=out.good();out.close();written=written&&out.good();}
            }
            const auto staged=written?read_hud_layout_file(temporary):std::nullopt;
            if(!staged||!(*staged==g_hud_layout)){
                ::DeleteFileW(temporary.c_str());g_hud_layout_status="HUD save verification failed; old layout retained.";return;
            }
            BOOL committed=FALSE;
            if(exists&&!read_hud_layout_file(target)){
                // Preserve a malformed/unknown earlier layout, never silently discard it.
                const std::filesystem::path backup(target.wstring()+L".invalid"+suffix);
                if(!std::filesystem::exists(backup))committed=::ReplaceFileW(target.c_str(),temporary.c_str(),backup.c_str(),0,nullptr,nullptr);
            }else{
                committed=::MoveFileExW(temporary.c_str(),target.c_str(),(exists?MOVEFILE_REPLACE_EXISTING:0)|MOVEFILE_WRITE_THROUGH);
            }
            if(!committed){::DeleteFileW(temporary.c_str());g_hud_layout_status="HUD save failed; old layout retained.";return;}
            g_hud_layout_save_failed=false;g_hud_layout_status="HUD positions saved locally.";
        }catch(...){g_hud_layout_status="HUD save unavailable; current positions retained for this session.";}
    }
    static ImVec2 placed_hud(ImVec2 display,float width,float height,ImVec2 preferred,const wouff::hud_placement& choice){
        const auto p=wouff::hud_placement::locate(display.x,display.y,width,height,{preferred.x,preferred.y},choice);
        return {p.x,p.y};
    }
    static wouff::hud_layout_frame g_frame_hud_layout;
    // Only the header is interactive, and only while the mod menu is open.
    // Store normalized positions so saved layouts adapt to resolution changes.
    static ImVec2 draggable_hud(const char* id,ImVec2 display,float width,float height,ImVec2 preferred,wouff::hud_placement& choice,ImDrawList** canvas=nullptr){
        if(canvas)*canvas=nullptr;
        const auto requested=placed_hud(display,width,height,preferred,choice);
        const auto resolved=g_frame_hud_layout.resolve(display.x,display.y,width,height,{requested.x,requested.y});
        if(!resolved)return {};
        auto origin=ImVec2{resolved->x,resolved->y};
        if(canvas)*canvas=ImGui::GetBackgroundDrawList();
        static wouff::hud_placement* active=nullptr;
        static ImVec2 offset{};
        if(!g_gui||!g_gui->is_open()||!ImGui::IsMouseDown(ImGuiMouseButton_Left))active=nullptr;
        if(!g_gui||!g_gui->is_open()){
            g_frame_hud_layout.reserve({origin.x,origin.y},width,height);return origin;
        }
        ImGui::SetNextWindowPos(origin,ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(width,height),ImGuiCond_Always);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(0,0));
        const auto flags=ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoSavedSettings|
            ImGuiWindowFlags_NoNav|ImGuiWindowFlags_NoFocusOnAppearing|ImGuiWindowFlags_NoMove;
        if(ImGui::Begin(id,nullptr,flags)){
            if(ImGui::IsWindowAppearing())ImGui::SetWindowFocus();
            if(canvas)*canvas=ImGui::GetWindowDrawList();
            ImGui::InvisibleButton("drag",ImVec2(width,28.f));
            if(ImGui::IsItemActivated()){
                active=&choice;const auto mouse=ImGui::GetIO().MousePos;
                offset={mouse.x-origin.x,mouse.y-origin.y};
            }
            if(ImGui::IsItemHovered()||active==&choice)ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
            if(active==&choice&&ImGui::IsMouseDragging(ImGuiMouseButton_Left)){
                const auto mouse=ImGui::GetIO().MousePos;
                const auto next=wouff::hud_placement::from_position(display.x,display.y,width,height,{mouse.x-offset.x,mouse.y-offset.y});
                if(next.custom&&!(next==choice)){choice=next;mark_hud_layout_dirty();}
                const auto preferred_drag=placed_hud(display,width,height,preferred,choice);
                const auto adjusted_drag=g_frame_hud_layout.resolve(display.x,display.y,width,height,{preferred_drag.x,preferred_drag.y});
                if(adjusted_drag)origin={adjusted_drag->x,adjusted_drag->y};
                ImGui::SetWindowPos(origin);
            }
        }
        ImGui::End();ImGui::PopStyleVar();
        g_frame_hud_layout.reserve({origin.x,origin.y},width,height);
        return origin;
    }
    // One draw per widget. Both copies the in-game draw commands; OBS only
    // writes to a detached list which is never submitted to the game.
    struct stream_draw_target {
        wouff::stream_widget widget;
        ImDrawList detached{ImGui::GetDrawListSharedData()};
        ImDrawList* draw=nullptr;
        ImVec2 origin{};
        float width,height;
        unsigned first=0;
        bool external=false,in_game=false;
        stream_draw_target(wouff::stream_widget w,const char* id,ImVec2 display,float x,float y,
                           ImVec2 preferred,wouff::hud_placement& placement):widget(w),width(x),height(y){
            external=stream_to_desktop(w);
            if(stream_to_game(w)){
                origin=draggable_hud(id,display,width,height,preferred,placement,&draw);
                in_game=draw!=nullptr;
            }
            if(!draw&&external){
                wouff::prepare_stream_draw_list(detached,ImGui::GetIO().Fonts->TexID,{width+4.f,height+4.f});
                origin={2.f,2.f};draw=&detached;
            }
            if(draw)first=static_cast<unsigned>(draw->IdxBuffer.Size);
        }
        ~stream_draw_target() noexcept {
            if(draw&&external)g_stream_windows.capture(widget,*draw,first,origin,width,height);
        }
    };
    static void draw_hud_placement_controls(const char* label,wouff::hud_placement& placement){
        ImGui::PushID(label);
        ensure_hud_layout_loaded();
        bool changed=ImGui::Checkbox(label,&placement.custom);
        bool save_now=changed;
        if(placement.custom){
            changed=ImGui::SliderInt("Horizontal",&placement.horizontal,0,100,"%d%%")||changed;
            save_now=ImGui::IsItemDeactivatedAfterEdit()||save_now;
            changed=ImGui::SliderInt("Vertical",&placement.vertical,0,100,"%d%%")||changed;
            save_now=ImGui::IsItemDeactivatedAfterEdit()||save_now;
            if(ImGui::Button("Reset default placement")){placement.custom=false;changed=true;save_now=true;}
        }
        if(changed)mark_hud_layout_dirty();
        if(save_now&&g_hud_layout_dirty)flush_hud_layout(true);
        if(placement.custom||g_hud_layout_dirty||g_hud_layout_save_failed)ImGui::TextDisabled("%s",g_hud_layout_status.c_str());
        if(g_hud_layout_save_failed&&ImGui::Button("Save HUD layout now"))flush_hud_layout(true);
        ImGui::PopID();
    }

	static SDK::ABP_Character_C* g_pawn                = nullptr;
	static SDK::APlayerController* g_player_controller = nullptr;
	static SDK::UCustomGI_C* g_customgi                = nullptr;
	static SDK::AHUD* g_ahud                           = nullptr;

    // Unreal objects are read only on the game thread. Other threads receive
    // a synchronized copy of the POD snapshot, never UE object pointers.
	struct snap_line_t
	{
		SDK::FVector2D a, b;
	};

	struct snap_actor_t
	{
		char name[64]{};
		SDK::FVector pos{};
		int line_count = 0; // 0 或 12（hitbox 框线）
		snap_line_t lines[12]{};
	};

	struct checkpoint_preview_t {
        int actor_index=-1;
        int kind=0; // 1 rescue, 2 visible checkpoint
        SDK::FVector center{};
        SDK::FVector native_candidate{};
        bool native_candidate_valid=false;
    };
    struct race_height_player_t { int key=-1; double z=0; bool local=false; char name[96]{}; };
    static std::atomic_bool g_input_overlay_requested{false};
    static wouff::input_overlay_mailbox g_input_sample;
    static std::atomic_uint64_t g_input_sample_age{0},g_input_stale_frames{0},g_input_mailbox_misses{0};
    static std::atomic<ULONGLONG> g_input_wheel_up_until{0},g_input_wheel_down_until{0},g_mouse_raw_last{0};
    static std::atomic<int> g_mouse_raw_x{0},g_mouse_raw_y{0};
    static wouff::ghost_session g_ghost_session;
    static void save_completed_ghost(uint64_t completion,bool retry);
    static void stop_ghost_import() noexcept;
    static wouff::practice_timer g_practice_timer;
    static wouff::native_practice_timer g_basic_timer;
    static wouff::native_run_wall_timer g_real_timer;
    static wouff::run_assist_counter g_run_assist_counter;
    static wouff::native_run_continuity g_native_run_continuity;
    static std::atomic_bool g_speedrun_splits_enabled{false};
    static std::atomic_bool g_speedrun_autosplit_enabled{true};
    static bool g_split_auto_save=true; // render-owned preference
    static std::atomic_bool g_speedrun_enabled{false};
    static std::atomic_bool g_speedrun_timing_rta{true},g_save_both_timing_methods{true};
    static bool g_default_timing_rta=true,g_default_save_both_timing_methods=true;
    static std::atomic_int g_speedrun_action{0};
    static std::atomic_int g_ghost_command{0};
    static std::atomic_uint64_t g_ghost_discard_attempt{0};
    static std::atomic_int g_ghost_discard_result{0}; // 1 queued, 2 discarded, -1 stale request
    static wouff::ghost_prearm g_ghost_prearm;
    static wouff::ghost_auto_record g_ghost_auto;
    static std::atomic_bool g_ghost_auto_record_enabled{true};
    static std::atomic_uint32_t g_ghost_save_minimum{wouff::pack_ghost_save_filter({})};
    static std::atomic_bool g_ghost_auto_play_enabled{false};
    static std::atomic_bool g_ghost_cancel_on_assist{false};
    static std::atomic_bool g_ghost_native_live{false};
    static std::atomic_int g_ghost_pending{0};
    static std::atomic_bool g_ghost_missed_start{false};
    static wouff::ghost_limit_restage g_ghost_limit_restage; // render thread only
    static std::atomic_int g_ghost_playback_limit{static_cast<int>(wouff::ghost_default_active)};
    static std::atomic_bool g_ghost_height_hud{true};
    static std::atomic_bool g_ghost_native_mesh{true};
    static std::atomic_bool g_ghost_race_cards{true};
    static std::atomic<float> g_ghost_mesh_opacity{.82f};
    static std::atomic_int g_ghost_mesh_status{0},g_ghost_anim_bits{0};
    struct ghost_projection_t { int slot=0; bool scripted=false, visible=false; double lead_m=0,height_m=0; bool height_valid=false,lead_valid=false,native_mesh=false,native_label=false; SDK::FVector2D centre{},top{},bottom{},label_anchor{}; bool body=false,label_anchor_valid=false; };
    static std::atomic_bool g_race_height_enabled{false}; // Read-only local HUD; Race gameplay only.
    constexpr int kMaxCheckpointPreviews=512;
    static std::atomic_uint64_t g_checkpoint_scan_requested{0};
    static std::atomic_uint64_t g_rescue_preview_request{0}; // world index and actor index, not UE pointers
    static bool g_tp_last_moved=false; // game-thread-only result of the most recent mod teleport
    static std::atomic_int g_rescue_preview_status{0}; // idle/queued/arrived/blocked/stale/no floor/no room/native failed
    struct discord_presence_snapshot {
        char details[129]{},state[129]{};
        int64_t start=0,end=0;
        uint64_t sampled_ms=0;
        bool main_menu=false;
    };
    static wouff::discord_presence_client g_discord_presence;
    using section_id=wouff::session_section;
    static std::atomic_bool g_race_dev_channel{false};
    static bool section_on(section_id section) noexcept{return (section!=section_id::race||g_race_dev_channel.load())&&wouff::session_sections::enabled(section);}
    static std::atomic_int g_section_request{0}; // +/- (section + 1), game-thread approved except HUD
    static std::atomic_int g_section_rejected{0};
    static std::atomic_int g_master_mode{0}; // 0 active, 1 suspend requested, 2 suspended, 3 resume requested
    static std::atomic_int g_master_block{static_cast<int>(wouff::session_master_block::unavailable)};
    static std::array<std::atomic_int,4> g_section_blocks{
        static_cast<int>(wouff::session_master_block::unavailable),static_cast<int>(wouff::session_master_block::unavailable),
        static_cast<int>(wouff::session_master_block::unavailable),static_cast<int>(wouff::session_master_block::unavailable)};
    static wouff::session_master_block section_permission_snapshot(section_id section) noexcept{
        if(section==section_id::hud)return wouff::session_master_block::none;
        const auto index=static_cast<unsigned>(section);
        return index<g_section_blocks.size()?static_cast<wouff::session_master_block>(g_section_blocks[index].load(std::memory_order_acquire)):wouff::session_master_block::unavailable;
    }
    static wouff::session_master_flags g_master_saved; // game thread only; no profile or config writes
    static wouff::session_master_run_gate g_master_run_gate;
    static std::atomic_bool g_master_retaining_timer{false};
    static bool master_runtime_suspended() noexcept{return g_master_mode.load(std::memory_order_acquire)>=2;}
    static std::atomic_int g_discord_choice{1}; // enabled by default; explicit Off is retained
	struct game_snapshot_t
	{
		bool pawn_valid              = false;
		bool player_controller_valid = false;
        bool world_valid             = false;
        discord_presence_snapshot discord{};
        bool level_valid             = false;
        // Native session / Race unlock diagnostics (game-thread snapshot)
        bool session_gi_valid            = false;
        bool standalone_verified = false;
        bool spawn_without_lobby = false;
        int selected_game_mode = -1;
        bool hosting_online_session      = false;
        int gi_players_in_session       = 0;
        int gamestate_player_states     = 0;
        int active_player_states        = -1;
        bool race_countdown_editable=false,race_countdown_training_solo=false;
        bool race_countdown_game_authority=false;
        bool race_countdown_local_controller=false;
        bool race_countdown_local_pawn=false;
        bool race_countdown_no_remote=false;
        wouff::chain_probe_snapshot chain{};
        int race_hud_world=-1;
        int race_height_count=0;
        bool race_height_visible=false;
        bool race_height_mode=false;
        race_height_player_t race_height_players[4]{};
        bool input_overlay_valid=false;
        bool split_eligible=false;
        wouff::basic_timer_view basic_timer{};
        std::uint64_t basic_timer_sample_ms=0;
        char split_map[97]{};
        bool split_native_running=false,timer_hud_run_active=false,timer_hud_run_finished=false;
        wouff::run_assist_counts run_assists{};
        bool ghost_eligible=false;
        bool ghost_floor_valid=false,ghost_race=false;double ghost_floor_cm=0;
        char ghost_map[97]{};
        int ghost_projection_count=0;
        wouff::ghost_frame ghost_status{};
        ghost_projection_t ghost_projections[wouff::ghost_max_active]{};
        int checkpoint_world_index=-1;
        int checkpoint_count=0;
        int checkpoint_scan_status=0; // 0 not scanned, 1 complete, 2 truncated, -1 invalid
        uint64_t checkpoint_scan_sequence=0;
        bool checkpoint_origin_valid=false;
        double checkpoint_origin_z=0;
        checkpoint_preview_t checkpoint_previews[kMaxCheckpointPreviews]{};
        bool race_lobby_widget_found    = false;
        bool race_mode_active           = false;
        unsigned long play_button_forced_frames = 0;
        int race_scan_objects          = -1; // v0.5.1: objects seen by last walk (negative = sanity fail)
        int controller_source        = 0;  // 1: LocalPlayers, 2: GameplayStatics, 3: local level actor
        int pawn_source              = 0;  // 1: Pawn, 2: K2_GetPawn, 3: GetPlayerPawn, 4: GetPlayerCharacter, 5: matching actor
		bool customgi_valid          = false;
		bool ahud_valid              = false;
		bool gs_game_valid           = false;
		int gs_game_timer            = 0;
		SDK::FVector pawn_translation{};
		SDK::FVector pawn_location{};
        bool player_height_valid=false;
        double player_height_m=0.;
		// 脚底投影
		bool foot_on_screen = false;
		SDK::FVector2D foot_screen{};
		// debug 球：球心投影 + 像素半径
		bool sphere_center_on_screen = false;
		SDK::FVector2D sphere_center_screen{};
		float sphere_pixel_radius = 0;
		bool inside_sphere        = false;
		// 500m 内 actor 列表（GUI 列表 / hitbox 框）
		int actor_count = 0;
		snap_actor_t actors[64];
	};

	static game_snapshot_t g_snap{};
    static wouff::hud_snapshot_mailbox<game_snapshot_t> g_published_snapshot;
    static wouff::character_telemetry g_character_telemetry;
    static std::atomic_bool g_character_calibration_enabled{false};
    static bool g_character_detailed_capture=true; // preference only; never auto-start CSV capture
    // 0 manual, 1 wait for an idle native run, 2 armed, 3 capturing a run.
    static std::atomic_int g_character_capture_state{0};
    static std::atomic_int g_requested_race_bhop{0}; // 0=vanilla, 1=GPT strict, 2=JnkProd
    static std::atomic_int g_requested_normal_bhop{0}; // independent practice preference; cooked PAK changes require restart
    static std::atomic_int g_requested_race_seconds{0}; // 0 = vanilla duration
    static std::atomic_int g_race_timer_status{0};
    static std::atomic_int g_current_race_seconds{1800};
    static std::atomic_int g_race_remaining_seconds{0};
    static std::atomic_bool g_race_training_local{false};
    static std::atomic_int g_fly_runtime_status{0}; // 0 off, 1 active, 2 blocked, 3 no pawn/controller, 4 request not reflected
    static std::atomic_int g_fly_observed_mode{-1};
    static std::atomic_bool g_fly_host_authority{false};
    static std::atomic_int g_tp_runtime_status{0}; // 0 idle, 1 arrived, 2 blocked, 3 no components, 4 location not reached


    // g_snap is a game-thread-only staging object. The render/message
    // threads consume only committed copies; heavy UE/ghost work never holds
    // the publication lock.
    static bool snapshot_read(game_snapshot_t* out){return g_published_snapshot.read(*out);}
    static bool snapshot_try_read(game_snapshot_t* out){
        static std::uint64_t revision=0;
        bool contended=false;const bool ok=g_published_snapshot.try_read_new(*out,revision,&contended);
        if(contended)wouff::stale_snapshot_reads.fetch_add(1,std::memory_order_relaxed);
        return ok;
    }
    // Shared, validated position mailbox. Only the locally controlled pawn
    // is ever moved, and only from the game thread.
    static wouff::teleport_mailbox g_teleports;
    static std::atomic_bool g_repeat_checkpoint_request{false};
    static hotkey g_repeat_checkpoint_hotkey("wouff_repeat_checkpoint", VK_F8);

    static void request_teleport(const SDK::FVector& pos)
    {
        if (g_master_mode.load()!=0||!wouff::feature_registry::enabled(wouff::feature_id::teleport)) return;
        g_teleports.submit({pos.X, pos.Y, pos.Z});
    }

    static std::atomic_bool g_freecam_request{false};
    static std::atomic_int g_freecam_request_status{0}; // idle, queued, native toggle sent, unavailable (-1)
    static std::atomic_uint64_t g_tick_calls{0};
    static std::atomic_uint64_t g_snapshot_faults{0};
    static std::atomic_uint64_t g_resolver_faults{0};
    // v0.5.0: custom 1v1 staging removed; session/race diagnostics only.
    static std::atomic_int g_race_scan_objects{-1};          // last walk's object count (negative = sanity fail)
    static std::atomic_uint64_t g_session_gi_read_faults{0};
    static std::atomic_uint64_t g_race_widget_scan_faults{0};
    static std::atomic_uint64_t g_race_apply_faults{0};
    // v0.4.4 diagnostics: separate protected resolver calls. No actor selection changes.
    static std::atomic_uint64_t g_controller_route_faults[3]{};
    static std::atomic_uint64_t g_pawn_route_faults[5]{};
    static std::atomic_ulong g_controller_route_codes[3]{};
    static std::atomic_ulong g_pawn_route_codes[5]{};

    static void record_controller_exception(int route, unsigned long code) noexcept
    {
        g_resolver_faults.fetch_add(1, std::memory_order_relaxed);
        g_controller_route_faults[route].fetch_add(1, std::memory_order_relaxed);
        g_controller_route_codes[route].store(code, std::memory_order_relaxed);
    }

    static void record_pawn_exception(int route, unsigned long code) noexcept
    {
        g_resolver_faults.fetch_add(1, std::memory_order_relaxed);
        g_pawn_route_faults[route].fetch_add(1, std::memory_order_relaxed);
        g_pawn_route_codes[route].store(code, std::memory_order_relaxed);
    }


	static void snapshot_on_game_thread();

	static bool g_draw_g_pawn_foot_pos        = false;
	static bool g_draw_g_pawn_hitbox          = false;
	static bool g_draw_hitbox_proximity_based = false;

	static float g_draw_g_pawn_sphere_radius_hitbox   = 200;
	static int32_t g_draw_g_pawn_sphere_segment_count = 32;
	static ImVec4 g_draw_pawn_sphere_hitbox_color_edit{1, 1, 1, 1};
	static ImU32 g_draw_pawn_sphere_hitbox_color_final             = IM_COL32(255, 255, 255, 255);
	static std::optional<SDK::FVector> g_draw_pawn_sphere_position = {};

	static std::optional<SDK::FVector> g_latest_saved_position{};
	static hotkey g_wouff_save_current_position("wouff_save_current_position", 0x5A); // Z
	static hotkey g_wouff_tp_to_latest_saved_position("wouff_tp_to_latest_saved_position", 0x51); // Q
	static std::atomic_bool g_wouff_fly_mode_state{false};
	static hotkey g_wouff_fly_mode("wouff_fly_mode", 'N');
    // UI/input values are published atomically; only the game thread writes UE movement.
    static constexpr float kFlyMinSpeed = 100.f;
    static constexpr float kFlyMaxSpeed = 100000.f; // 1000 m/s; bounded to avoid unbounded physics input
    static std::atomic<float> g_fly_speed{600.f};
    static std::atomic<bool> g_fly_scroll_adjust{true};
    static std::atomic_bool g_fly_camera_pitch{true};
    static std::atomic_bool g_fly_hold_mode{false};
	// w0uFF: automatic-jump hotkeys and synthetic input removed; native jump only.

	static hotkey g_wouff_freecam_hotkey("wouff_freecam", VK_F7);
    static hotkey g_split_action_hotkey("wouff_practice_split",VK_PRIOR);
    static hotkey g_split_reset_hotkey("wouff_practice_reset",VK_NEXT);
    // The existing gui_toggle key remains the primary persisted binding.
    // The new independently persisted secondary default adds F1 on upgrade.
    static hotkey g_gui_toggle_secondary("gui_toggle_secondary",VK_F1);
    static std::atomic<unsigned> g_menu_capture_slot{0};
    static std::atomic<unsigned> g_menu_capture_result{0};
    static std::atomic<unsigned> g_menu_capture_pressed{0};
    static std::array<unsigned,7> menu_action_keys(){
        return {g_wouff_save_current_position.get_vk_value(),g_wouff_tp_to_latest_saved_position.get_vk_value(),
            g_repeat_checkpoint_hotkey.get_vk_value(),g_wouff_fly_mode.get_vk_value(),g_wouff_freecam_hotkey.get_vk_value(),
            g_split_action_hotkey.get_vk_value(),g_split_reset_hotkey.get_vk_value()};
    }
    static bool is_menu_shortcut(unsigned key){
        return wouff::menu_shortcut_matches(key,g_gui_toggle.get_vk_value(),g_gui_toggle_secondary.get_vk_value(),menu_action_keys());
    }
    static bool menu_shortcuts_ready(){
        if(hotkey::m_file_path.empty())return false;
        const auto* primary=hotkey::m_table.get("gui_toggle");
        const auto* secondary=hotkey::m_table.get("gui_toggle_secondary");
        return primary&&secondary&&primary->is_string()&&secondary->is_string();
    }
    static std::string menu_key_label(unsigned key){
        auto name=wouff::dashboard_key_name(key);
        if(!name.empty())return name;
        switch(key){
            case 0xba:return ";";case 0xbb:return "+";case 0xbc:return ",";case 0xbd:return "-";
            case 0xbe:return ".";case 0xbf:return "/";case 0xc0:return "`";
            case 0xdb:return "[";case 0xdc:return "Backslash";case 0xdd:return "]";case 0xde:return "'";
            default:return "Key "+std::to_string(key);
        }
    }
    static std::string menu_shortcut_summary(){
        const auto primary=g_gui_toggle.get_vk_value(),secondary=g_gui_toggle_secondary.get_vk_value();
        if(!primary&&(!secondary||wouff::menu_action_conflict(secondary,menu_action_keys())))return "Insert";
        if(!primary)return menu_key_label(secondary);
        if(!secondary||secondary==primary||wouff::menu_action_conflict(secondary,menu_action_keys()))return menu_key_label(primary);
        return menu_key_label(primary)+" / "+menu_key_label(secondary);
    }
    static void cancel_menu_capture(){
        g_menu_capture_slot.store(0);g_menu_capture_result.store(0);g_menu_capture_pressed.store(0);
    }
    static void draw_menu_shortcuts(bool* startup=nullptr){
        static std::string status;
        static bool status_error=false;
        if(!menu_shortcuts_ready()){ImGui::TextDisabled("Loading menu shortcuts...");return;}
        if(const auto result=g_menu_capture_result.exchange(0)){
            const auto key=result&0xffu,slot=result>>8;
            auto& target=slot==1?g_gui_toggle:g_gui_toggle_secondary;
            const auto other=(slot==1?g_gui_toggle_secondary:g_gui_toggle).get_vk_value();
            status_error=false;
            switch(wouff::validate_menu_rebind(key,other,menu_action_keys())){
                case wouff::menu_rebind_result::accepted:
                    target.set_vk_value(static_cast<uint8_t>(key));hotkey::save_hotkeys_if_needed();
                    status="Shortcut saved.";break;
                case wouff::menu_rebind_result::cancelled:status="Change cancelled.";break;
                case wouff::menu_rebind_result::duplicate:status="Already used by the other menu shortcut.";status_error=true;break;
                case wouff::menu_rebind_result::conflict:status="Already used by another mod action.";status_error=true;break;
                default:status="Choose a keyboard key, not a modifier.";status_error=true;break;
            }
        }
        const unsigned capture=g_menu_capture_slot.load();
        const auto primary=g_gui_toggle.get_vk_value(),secondary=g_gui_toggle_secondary.get_vk_value();
        const bool conflict=secondary&&secondary!=primary&&wouff::menu_action_conflict(secondary,menu_action_keys());
        const auto view=wouff::studio_menu_shortcut_view{menu_key_label(primary),menu_key_label(secondary),capture,
            startup!=nullptr,startup&&*startup,conflict};
        using A=wouff::studio_menu_shortcut_action;
        const auto action=wouff::draw_studio_menu_shortcuts(view);
        switch(action){
            case A::primary:case A::secondary:
                cancel_menu_capture();
                g_menu_capture_slot.store(action==A::primary?1u:2u);
                status_error=false;status.clear();break;
            case A::cancel:
                cancel_menu_capture();status_error=false;status="Change cancelled.";break;
            case A::restore:
                g_gui_toggle.set_vk_value(VK_INSERT);g_gui_toggle_secondary.set_vk_value(VK_F1);
                hotkey::save_hotkeys_if_needed();status_error=false;status="Defaults restored.";break;
            case A::toggle_startup:if(startup)*startup=!*startup;break;
            default:break;
        }
        if(g_menu_capture_slot.load()){
            ImGui::PushStyleColor(ImGuiCol_Text,ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            ImGui::TextWrapped("Press a key. Esc cancels.");ImGui::PopStyleColor();
        }else if(conflict&&!status_error){
            ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(1.f,.62f,.36f,1.f));
            ImGui::TextWrapped("Secondary key is already assigned. Choose an unused key.");
            ImGui::PopStyleColor();
        }else if(!status.empty()){
            ImGui::PushStyleColor(ImGuiCol_Text,status_error?ImVec4(1.f,.62f,.36f,1.f):ImVec4(.68f,.70f,.75f,1.f));
            ImGui::TextWrapped("%s",status.c_str());ImGui::PopStyleColor();
        }
    }

    static bool timer_modifier_only(unsigned key){
        return key==VK_SHIFT||key==VK_LSHIFT||key==VK_RSHIFT||key==VK_CONTROL||key==VK_LCONTROL||key==VK_RCONTROL||
            key==VK_MENU||key==VK_LMENU||key==VK_RMENU||key==VK_LWIN||key==VK_RWIN;
    }
    static bool normalize_timer_modifier_keys(){
        bool changed=false;
        if(timer_modifier_only(g_split_action_hotkey.get_vk_value())){g_split_action_hotkey.set_vk_value(VK_PRIOR);changed=true;}
        if(timer_modifier_only(g_split_reset_hotkey.get_vk_value())){g_split_reset_hotkey.set_vk_value(VK_NEXT);changed=true;}
        return changed;
    }
    static bool g_timer_keys_migration_pending=true;
    static bool split_key_conflicts(unsigned key,unsigned menu_key){
        return !key||timer_modifier_only(key)||key==menu_key||is_menu_shortcut(key)||key==g_wouff_save_current_position.get_vk_value()||key==g_wouff_tp_to_latest_saved_position.get_vk_value()||
            key==g_repeat_checkpoint_hotkey.get_vk_value()||key==g_wouff_fly_mode.get_vk_value()||key==g_wouff_freecam_hotkey.get_vk_value()||
            g_split_action_hotkey.get_vk_value()==g_split_reset_hotkey.get_vk_value();
    }

	
    // Named settings profiles are separate from launcher/PAK selection.
    // Only configuration is saved; Fly activation, teleport requests, recording
    // sessions, elapsed run time and actual game objects are never restored.
    static wouff::settings_profiles g_mod_profiles;
    // Profile import is UI-owned. Only a parsed, validated plan crosses to
    // the game thread, and it can be consumed only for its configured map.
    static wouff::split_source g_split_source;
    static uint64_t g_split_source_generation=0;
    static bool g_split_source_pending=false;
    static std::mutex g_prepared_split_mutex;
    static std::optional<wouff::split_plan> g_prepared_split_plan;
    static std::atomic_bool g_prepared_split_ready{false};
    static void set_split_profile_source(const wouff::split_source& source){
        g_split_source=source;++g_split_source_generation;g_split_source_pending=!source.path.empty();
        std::lock_guard lock(g_prepared_split_mutex);g_prepared_split_plan.reset();g_prepared_split_ready.store(false);
    }

    static bool g_ghost_auto_best=false,g_ghost_compatible_only=true;
    static std::atomic_bool g_ghost_profile_restage{false};
    static std::vector<wouff::ghost_profile_choice> g_ghost_profile_choices;
    static std::vector<wouff::ghost_profile_choice> capture_ghost_profile_choices();
    static bool g_mod_profiles_loaded=false,g_mod_profiles_writable=true;
    static std::string g_mod_profile_selected="Default",g_mod_profile_applied="Default",g_mod_profile_status;
    static std::filesystem::path mod_profile_file(){
        return g_file_manager.get_project_file("./settings_profiles_v6.txt").get_path();
    }
    static std::filesystem::path mod_profiles_directory(){
        return mod_profile_file().parent_path()/"Profiles";
    }
    static wouff::settings_profile_store mod_profile_store(){
        return wouff::settings_profile_store(mod_profiles_directory());
    }
    static std::array<hotkey*,7> mod_profile_keys(){
        return {{&g_wouff_fly_mode,&g_wouff_freecam_hotkey,&g_wouff_save_current_position,
            &g_wouff_tp_to_latest_saved_position,&g_repeat_checkpoint_hotkey,&g_split_action_hotkey,&g_split_reset_hotkey}};
    }
    static wouff::mod_settings capture_mod_settings(){
        static_assert(wouff::features.size()==6,"Profile feature schema must be versioned");
        wouff::mod_settings s;
        for(const auto& f:wouff::features)if(wouff::feature_registry::configured(f.id))
            s.feature_mask|=1u<<static_cast<unsigned>(f.id);
        s.input=g_input_overlay_requested.load();s.minimap=g_race_height_enabled.load();
        s.timer=g_speedrun_enabled.load();s.splits=g_speedrun_splits_enabled.load();s.splits_auto=g_speedrun_autosplit_enabled.load();s.timing_rta=g_speedrun_timing_rta.load();s.save_both_timing_methods=g_save_both_timing_methods.load();s.splits_source=g_split_source;s.splits_auto_save=g_split_auto_save;
        s.fly_speed=g_fly_speed.load();s.fly_scroll=g_fly_scroll_adjust.load();s.fly_pitch=g_fly_camera_pitch.load();s.fly_hold=g_fly_hold_mode.load();
        s.race_seconds=g_requested_race_seconds.load();s.ghost_playback_limit=g_ghost_playback_limit.load();s.ghost_limit=s.ghost_playback_limit;s.reset_behavior=native_full_reset::behavior();
        s.ghost_model=g_ghost_native_mesh.load();s.ghost_height=g_ghost_height_hud.load();s.ghost_cards=g_ghost_race_cards.load();s.ghost_opacity=g_ghost_mesh_opacity.load();s.ghost_cancel_on_assist=g_ghost_cancel_on_assist.load();
        s.ghost_save_minimum=wouff::unpack_ghost_save_filter(g_ghost_save_minimum.load());
        s.ghost_auto_record=g_ghost_auto_record_enabled.load();s.ghost_auto_play=g_ghost_auto_play_enabled.load();
        s.ghost_auto_best=g_ghost_auto_best;s.ghost_compatible_only=g_ghost_compatible_only;
        s.ghost_selection=capture_ghost_profile_choices();s.telemetry_detailed=g_character_detailed_capture;
        const auto keys=mod_profile_keys();
        for(size_t i=0;i<keys.size();++i)s.action_keys[i]=keys[i]->get_vk_value();
        s.hud=g_hud_layout;s.foot=g_draw_g_pawn_foot_pos;s.hitbox=g_draw_g_pawn_hitbox;s.nearby=g_draw_hitbox_proximity_based;
        s.radius=std::clamp(g_draw_g_pawn_sphere_radius_hitbox,1.f,5000.f);s.segments=std::clamp<int>(g_draw_g_pawn_sphere_segment_count,1,100);
        s.color={{g_draw_pawn_sphere_hitbox_color_edit.x,g_draw_pawn_sphere_hitbox_color_edit.y,g_draw_pawn_sphere_hitbox_color_edit.z,g_draw_pawn_sphere_hitbox_color_edit.w}};
        return s;
    }
    static bool mod_profile_hotkeys_ready(){
        if(hotkey::m_file_path.empty())return false;
        static constexpr const char* names[]={"wouff_fly_mode","wouff_freecam","wouff_save_current_position",
            "wouff_tp_to_latest_saved_position","wouff_repeat_checkpoint","wouff_practice_split","wouff_practice_reset"};
        for(auto name:names){auto* node=hotkey::m_table.get(name);if(!node||!node->is_string())return false;}
        return true;
    }
    static bool apply_mod_settings(const wouff::mod_settings& s){
        if(!wouff::valid_mod_settings(s)||!mod_profile_hotkeys_ready())return false;
        g_wouff_fly_mode_state.store(false);
        for(const auto& f:wouff::features)wouff::feature_registry::set(f.id,(s.feature_mask&(1u<<static_cast<unsigned>(f.id)))!=0);
        g_input_overlay_requested.store(s.input);g_race_height_enabled.store(s.minimap);
        g_speedrun_enabled.store(s.timer);g_speedrun_splits_enabled.store(s.splits);g_speedrun_autosplit_enabled.store(s.splits_auto);g_speedrun_timing_rta.store(s.timing_rta);g_save_both_timing_methods.store(s.save_both_timing_methods);g_practice_timer.set_timing_preferences(s.timing_rta,s.save_both_timing_methods);set_split_profile_source(s.splits_source);g_split_auto_save=s.splits_auto_save;g_practice_timer.set_auto_save(g_split_auto_save);
        g_fly_speed.store(s.fly_speed);g_fly_scroll_adjust.store(s.fly_scroll);g_fly_camera_pitch.store(s.fly_pitch);g_fly_hold_mode.store(s.fly_hold);
        g_requested_race_seconds.store(s.race_seconds);g_ghost_limit_restage.clear();g_ghost_playback_limit.store(s.ghost_playback_limit);native_full_reset::set_behavior(s.reset_behavior);
        g_ghost_native_mesh.store(s.ghost_model);g_ghost_height_hud.store(s.ghost_height);g_ghost_race_cards.store(s.ghost_cards);g_ghost_mesh_opacity.store(s.ghost_opacity);g_ghost_cancel_on_assist.store(s.ghost_cancel_on_assist);
        g_ghost_profile_restage.store(true);
        g_ghost_profile_choices=s.ghost_selection;g_character_detailed_capture=s.telemetry_detailed;
        g_ghost_auto_best=s.ghost_auto_best;g_ghost_compatible_only=s.ghost_compatible_only;
        g_ghost_save_minimum.store(wouff::pack_ghost_save_filter(s.ghost_save_minimum));
        g_ghost_auto_record_enabled.store(s.ghost_auto_record);g_ghost_auto_play_enabled.store(s.ghost_auto_play);
        const auto keys=mod_profile_keys();
        for(size_t i=0;i<keys.size();++i)keys[i]->set_vk_value(static_cast<uint8_t>(s.action_keys[i]));
        normalize_timer_modifier_keys();
        g_hud_layout=s.hud;mark_hud_layout_dirty();
        g_draw_g_pawn_foot_pos=s.foot;g_draw_g_pawn_hitbox=s.hitbox;g_draw_hitbox_proximity_based=s.nearby;
        g_draw_g_pawn_sphere_radius_hitbox=s.radius;g_draw_g_pawn_sphere_segment_count=s.segments;
        g_draw_pawn_sphere_hitbox_color_edit={s.color[0],s.color[1],s.color[2],s.color[3]};
        g_draw_pawn_sphere_hitbox_color_final=ImGui::ColorConvertFloat4ToU32(g_draw_pawn_sphere_hitbox_color_edit);
        return true;
    }
    static bool persist_mod_profiles(const wouff::settings_profiles& candidate){
        if(!g_mod_profiles_writable){g_mod_profile_status="Saved profiles are unreadable. Files have not been overwritten.";return false;}
        if(!mod_profile_store().persist(g_mod_profiles,candidate)){
            g_mod_profile_status="Could not save profiles; check files or external edits. Restart before retrying.";return false;
        }
        g_mod_profiles=candidate;g_mod_profile_status="Profile settings saved.";return true;
    }
    static int installed_bhop_profile_key();
    static void ensure_launch_json_initialized();
    static void resolve_race_channel();
    static bool sync_json_intro_choice(bool enabled);
    static std::string installed_movement_check();
    static std::string installed_base_fingerprint();
    static void sync_mod_active_profile_marker(bool named=true){
        if(!g_mod_profiles_writable)return;
        const std::optional<std::string> active=named?std::optional<std::string>{g_mod_profile_applied}:std::nullopt;
        if(!mod_profile_store().write_active_profile(active,installed_bhop_profile_key(),installed_movement_check(),installed_base_fingerprint()))
            g_mod_profile_status+=" Active profile metadata could not be saved.";
    }
    static bool g_current_json_writable=true;
    static std::optional<wouff::profile_json> g_current_json_saved;
    static void flush_current_settings_json(){
        if(!g_mod_profiles_loaded||!g_mod_profiles_writable||!g_current_json_writable||g_master_mode.load()!=0||g_ghost_profile_restage.load())return;
        static ULONGLONG next=0;const auto now=::GetTickCount64();if(now<next)return;next=now+350;
        if(!mod_profile_hotkeys_ready())return;
        try{
            static std::optional<wouff::mod_settings> verified_settings;
            const auto settings=capture_mod_settings();
            if(verified_settings&&*verified_settings==settings)return;
            const auto current=wouff::serialize_profile_json({"Current session",settings});
            if(!wouff::deserialize_profile_json(current))return;
            if(g_current_json_saved&&*g_current_json_saved==current){verified_settings=settings;return;}
            const auto path=mod_profile_store().startup_path();const auto meta=wouff::read_json_profile_file(path);
            if(!meta||!meta->is_object())return;
            if(g_current_json_saved?(!meta->contains("current_settings")||meta->at("current_settings")!=*g_current_json_saved):meta->contains("current_settings")){
                g_current_json_writable=false;LOG(WARNING)<<"Current settings JSON edited externally. Restart to apply.";return;
            }
            auto result=*meta;result["current_settings"]=current;
            if(!result.contains("apply_current_settings"))result["apply_current_settings"]=false;
            if(wouff::read_json_profile_file(path)==meta&&wouff::atomic_profile_json_write(path,result)){g_current_json_saved=current;verified_settings=settings;}
        }catch(...){}
    }
    static void ensure_mod_profiles_loaded(){
        if(g_mod_profiles_loaded||!mod_profile_hotkeys_ready())return;
        g_mod_profiles_loaded=true;
        resolve_race_channel();
        native_full_reset::set_race_dev_enabled(g_race_dev_channel.load());
        try{
            const auto store=mod_profile_store();
            std::optional<wouff::settings_profiles> data;
            if(store.marker_exists()){
                data=store.upgrade_layout();
            }else{
                auto path=mod_profile_file();auto attr=::GetFileAttributesW(path.c_str());
                for(const auto* fallback:{"./settings_profiles_v5.txt","./settings_profiles_v4.txt","./settings_profiles_v3.txt","./settings_profiles.txt"}){
                    if(attr!=INVALID_FILE_ATTRIBUTES||(GetLastError()!=ERROR_FILE_NOT_FOUND&&GetLastError()!=ERROR_PATH_NOT_FOUND))break;
                    path=g_file_manager.get_project_file(fallback).get_path();attr=::GetFileAttributesW(path.c_str());
                }
                if(attr!=INVALID_FILE_ATTRIBUTES){
                    if(!hud_regular_file(path)||std::filesystem::file_size(path)>2*1024*1024){g_mod_profiles_writable=false;g_mod_profile_status="Legacy profile file is unreadable. Preserved.";return;}
                    std::ifstream in(path,std::ios::binary);auto legacy=wouff::read_settings_profiles(in);
                    if(!legacy){g_mod_profiles_writable=false;g_mod_profile_status="Invalid legacy profile file preserved.";return;}
                    data=store.migrate(*legacy);
                    if(!data){data=std::move(legacy);g_mod_profiles_writable=false;g_mod_profile_status="JSON migration stopped; legacy profiles are preserved and usable for this session.";}
                    else g_mod_profile_status="Profiles migrated to individual JSON files. Legacy file preserved.";
                }else{
                    const auto error=::GetLastError();
                    if(error!=ERROR_FILE_NOT_FOUND&&error!=ERROR_PATH_NOT_FOUND){g_mod_profiles_writable=false;return;}
                    data=store.upgrade_layout();
                }
            }
            if(!data){g_mod_profiles_writable=false;g_mod_profile_status="Invalid profile JSON or folder. Files preserved.";return;}
            g_mod_profiles=*data;g_mod_profile_selected=data->startup;
            // Keep the existing global HUD/key preferences for an ordinary default launch.
            // A named startup profile expressly opts into restoring its full settings.
            bool restored_current=false;
            const auto metadata=wouff::read_json_profile_file(store.startup_path());
            if(metadata&&metadata->is_object()){
                if(metadata->contains("current_settings"))g_current_json_saved=metadata->at("current_settings");
                bool apply_current=false;
                if(metadata->contains("apply_current_settings")&&!wouff::profile_read_value(*metadata,"apply_current_settings",apply_current)){
                    g_current_json_writable=false;
                    g_mod_profile_status="Invalid apply_current_settings; retained default settings.";
                }else if(apply_current){
                    const auto preset=g_current_json_saved?wouff::deserialize_profile_json(*g_current_json_saved):std::nullopt;
                    if(preset&&apply_mod_settings(preset->settings)){restored_current=true;g_mod_profile_applied="Default";g_mod_profile_status="Current JSON settings restored.";}
                    else {g_current_json_writable=false;g_mod_profile_status="Invalid current settings; retained default settings.";}
                }
            }
            if(!restored_current&&g_current_json_writable&&wouff::profile_key(data->startup)!="default"&&apply_mod_settings(data->choose(data->startup)))
                g_mod_profile_applied=data->startup;
            sync_mod_active_profile_marker(!restored_current);
            ensure_launch_json_initialized();
        }catch(...){g_mod_profiles_writable=false;g_mod_profile_status="Could not load profiles; defaults retained.";}
    }
    // Place a following button beside the preceding one only if its full label fits.
    static void studio_center_group(float width,int count=1){
        const float gap=ImGui::GetStyle().ItemSpacing.x;
        const float offset=wouff::studio_group_offset(ImGui::GetContentRegionAvail().x,width,count,gap);
        ImGui::SetCursorPosX(ImGui::GetCursorPosX()+offset);
    }
    static void studio_next_item(float item_width){
        const auto& style=ImGui::GetStyle();
        const float right=ImGui::GetCursorScreenPos().x+ImGui::GetContentRegionAvail().x;
        if(wouff::studio_item_fits(ImGui::GetItemRectMax().x,right,item_width,style.ItemSpacing.x))ImGui::SameLine();
    }
    static void studio_next_button(const char* label){
        studio_next_item(ImGui::CalcTextSize(label,nullptr,true).x+2.f*ImGui::GetStyle().FramePadding.x);
    }
    static void studio_next_checkbox(const char* label){
        studio_next_item(ImGui::GetFrameHeight()+ImGui::GetStyle().ItemInnerSpacing.x+ImGui::CalcTextSize(label,nullptr,true).x);
    }
    // A wrapped auto-resizing popup otherwise derives its initial width from
    // a tiny widget, then wraps its own text around that width forever.
    static bool begin_profile_modal(const char* name,bool keep_centered=false){
        if(!ImGui::IsPopupOpen(name))return false;
        const auto* viewport=ImGui::GetMainViewport();
        const auto size=viewport->WorkSize;
        const float scale=ImGui::GetFontSize()/18.f;
        const auto layout=wouff::make_profile_dialog(size.x,size.y,scale);
        ImGui::SetNextWindowSizeConstraints({layout.width,0.f},{layout.width,layout.max_height});
        ImGui::SetNextWindowSize({layout.width,0.f},ImGuiCond_Appearing);
        ImGui::SetNextWindowPos(viewport->GetWorkCenter(),keep_centered?ImGuiCond_Always:ImGuiCond_Appearing,{.5f,.5f});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{layout.padding,layout.padding});
        const bool open=ImGui::BeginPopupModal(name,nullptr,ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove);
        ImGui::PopStyleVar();
        return open;
    }
    enum class profile_dialog_action {none,cancel,confirm};
    static profile_dialog_action profile_modal_buttons(const char* primary,bool destructive=false){
        ImGui::Spacing();
        const auto& style=ImGui::GetStyle();
        const float scale=ImGui::GetFontSize()/18.f;
        const float cancel_width=std::max(92.f*scale,ImGui::CalcTextSize("Cancel").x+2.f*style.FramePadding.x);
        const float primary_width=std::max(92.f*scale,ImGui::CalcTextSize(primary).x+2.f*style.FramePadding.x);
        const auto layout=wouff::make_profile_action_layout(ImGui::GetContentRegionAvail().x,cancel_width,primary_width,style.ItemSpacing.x);
        if(layout.same_row)ImGui::SetCursorPosX(ImGui::GetCursorPosX()+layout.offset);
        ImGui::PushStyleColor(ImGuiCol_Button,ImVec4(.25f,.28f,.33f,1.f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered,ImVec4(.34f,.38f,.44f,1.f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,ImVec4(.20f,.22f,.27f,1.f));
        const bool cancel=ImGui::Button("Cancel",{layout.cancel_width,32.f*scale});
        ImGui::PopStyleColor(3);
        if(destructive&&ImGui::IsWindowAppearing())ImGui::SetItemDefaultFocus();
        if(layout.same_row)ImGui::SameLine();
        if(destructive){
            ImGui::PushStyleColor(ImGuiCol_Button,ImVec4(.47f,.19f,.22f,1.f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered,ImVec4(.58f,.25f,.28f,1.f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive,ImVec4(.39f,.15f,.18f,1.f));
        }
        const bool confirm=ImGui::Button(primary,{layout.primary_width,32.f*scale});
        if(destructive)ImGui::PopStyleColor(3);
        return cancel?profile_dialog_action::cancel:confirm?profile_dialog_action::confirm:profile_dialog_action::none;
    }
    static bool save_mod_profile(const std::string& target){
        auto next=g_mod_profiles;
        if(next.builtin(target)||!next.find(target)||!next.upsert(target,capture_mod_settings(),true)){
            g_mod_profile_status="Could not update the selected profile.";return false;
        }
        if(!persist_mod_profiles(next))return false;
        g_mod_profile_applied=target;g_mod_profile_status="Saved: "+target+".";sync_mod_active_profile_marker();return true;
    }
    static bool create_mod_profile(const std::string& name){
        auto next=g_mod_profiles;
        if(!next.upsert(name,capture_mod_settings(),false)){
            g_mod_profile_status="Choose a unique, valid profile name.";return false;
        }
        if(!persist_mod_profiles(next))return false;
        g_mod_profile_applied=name;g_mod_profile_selected=name;
        g_mod_profile_status="Saved new profile: "+name+".";sync_mod_active_profile_marker();return true;
    }
    static bool load_mod_profile(const std::string& target){
        auto settings=g_mod_profiles.choose(target);
        if(wouff::profile_key(target)=="default"){settings.timing_rta=g_default_timing_rta;settings.save_both_timing_methods=g_default_save_both_timing_methods;}
        if(!g_mod_profiles.contains(target)||!apply_mod_settings(settings)){
            g_mod_profile_status="Profile unavailable; current settings retained.";return false;
        }
        g_mod_profile_applied=target;g_mod_profile_selected=target;
        g_mod_profile_status="Loaded: "+target+".";sync_mod_active_profile_marker();return true;
    }
    static bool rename_mod_profile(const std::string& old_name,const std::string& new_name){
        auto next=g_mod_profiles;
        if(!g_mod_profiles_writable){g_mod_profile_status="Saving unavailable. Files preserved.";return false;}
        if(next.builtin(old_name)){g_mod_profile_status="Built-in profiles cannot be renamed.";return false;}
        if(!wouff::valid_profile_name(new_name)){g_mod_profile_status="Enter a valid profile name without surrounding spaces.";return false;}
        if(wouff::profile_key(old_name)==wouff::profile_key(new_name)){
            g_mod_profile_status=old_name==new_name?"Enter a different name.":"Case-only renames are not supported.";return false;
        }
        if(next.contains(new_name)){g_mod_profile_status="That profile name is already in use.";return false;}
        if(!next.rename(old_name,new_name)){g_mod_profile_status="The selected profile is unavailable.";return false;}
        if(!mod_profile_store().rename_entry(g_mod_profiles,next,old_name,new_name)){
            g_mod_profile_status="Could not rename profile. Original settings are preserved; restart before retrying.";return false;
        }
        g_mod_profiles=next;
        wouff::retarget_profile_reference(g_mod_profile_applied,old_name,new_name);
        wouff::retarget_profile_reference(g_mod_profile_selected,old_name,new_name);
        g_mod_profile_status="Renamed: "+new_name+".";sync_mod_active_profile_marker(g_mod_profiles.contains(g_mod_profile_applied));return true;
    }
    static void draw_mod_profiles(){
        ensure_mod_profiles_loaded();
        ImGui::TextWrapped("Loaded: %s | Startup: %s",g_mod_profile_applied.c_str(),g_mod_profiles.startup.c_str());
        if(!g_mod_profiles_loaded){ImGui::TextDisabled("Waiting for input configuration.");return;}

        // Adjacent field/action when space permits; narrow cards stack the
        // controls naturally instead of clipping the selected profile name.
        const auto field_width=[&](const char* action){
            const auto& style=ImGui::GetStyle();
            const float available=ImGui::GetContentRegionAvail().x;
            const float action_width=ImGui::CalcTextSize(action).x+2.f*style.FramePadding.x;
            return wouff::studio_input_action_width(available,action_width,style.ItemSpacing.x);
        };
        ImGui::TextUnformatted("Selected profile");
        const auto& style=ImGui::GetStyle();
        const float pencil_width=ImGui::GetFrameHeight();
        const float load_width=ImGui::CalcTextSize("Load").x+2.f*style.FramePadding.x;
        ImGui::SetNextItemWidth(wouff::studio_input_action_width(ImGui::GetContentRegionAvail().x,pencil_width+load_width+style.ItemSpacing.x,style.ItemSpacing.x));
        if(ImGui::BeginCombo("##profile",g_mod_profile_selected.c_str())){
            const auto add=[](const char* name){
                if(ImGui::Selectable(name,g_mod_profile_selected==name)){
                    g_mod_profile_selected=name;
                    if(g_mod_profiles_writable)g_mod_profile_status.clear();
                }
            };
            add("Default");add("Speedrun Training");
            for(size_t i=0;i<g_mod_profiles.entries.size();++i){ImGui::PushID(static_cast<int>(i));add(g_mod_profiles.entries[i].name.c_str());ImGui::PopID();}
            ImGui::EndCombo();
        }
        if(ImGui::IsItemHovered())ImGui::SetTooltip("%s",g_mod_profile_selected.c_str());
        static std::string rename_target,rename_name,rename_error;
        const bool can_rename=g_mod_profiles_writable&&!g_mod_profiles.builtin(g_mod_profile_selected)&&g_mod_profiles.find(g_mod_profile_selected);
        studio_next_item(pencil_width);
        if(!can_rename)ImGui::BeginDisabled();
        const bool rename_clicked=ImGui::Button("##rename_profile",{pencil_width,pencil_width});
        const auto p=ImGui::GetItemRectMin();
        const float u=pencil_width/20.f;
        auto* draw=ImGui::GetWindowDrawList();
        const auto color=ImGui::GetColorU32(can_rename?ImGuiCol_Text:ImGuiCol_TextDisabled);
        draw->AddLine({p.x+6*u,p.y+14*u},{p.x+14*u,p.y+6*u},color,2.4f*u);
        draw->AddTriangleFilled({p.x+4*u,p.y+16*u},{p.x+5*u,p.y+11*u},{p.x+9*u,p.y+15*u},color);
        draw->AddLine({p.x+13*u,p.y+5*u},{p.x+15*u,p.y+7*u},color,2.f*u);
        if(!can_rename)ImGui::EndDisabled();
        if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)){
            ImGui::SetTooltip("%s",can_rename?"Rename profile":"Built-in profiles are read-only, or saving is unavailable.");
        }
        if(rename_clicked&&can_rename){
            rename_target=g_mod_profile_selected;rename_name=rename_target;rename_error.clear();ImGui::OpenPopup("Rename profile");
        }
        studio_next_button("Load");
        if(ImGui::Button("Load")){
            load_mod_profile(g_mod_profile_selected);
        }
        if(begin_profile_modal("Rename profile")){
            ImGui::TextWrapped("Rename %s",rename_target.c_str());
            ImGui::TextUnformatted("New profile name");
            if(ImGui::IsWindowAppearing())ImGui::SetKeyboardFocusHere();
            ImGui::SetNextItemWidth(-1.f);
            ImGui::InputTextWithHint("##rename_name","New name",&rename_name);
            const auto response=profile_modal_buttons("Rename");
            if(response==profile_dialog_action::confirm){
                if(rename_mod_profile(rename_target,rename_name)){rename_target.clear();rename_error.clear();ImGui::CloseCurrentPopup();}
                else rename_error=g_mod_profile_status;
            }
            if(response==profile_dialog_action::cancel)ImGui::CloseCurrentPopup();
            if(!rename_error.empty())ImGui::TextWrapped("%s",rename_error.c_str());
            ImGui::EndPopup();
        }
        if(ImGui::Button("Set as startup")){
            auto next=g_mod_profiles;next.startup=g_mod_profile_selected;
            if(next.startup==g_mod_profiles.startup||persist_mod_profiles(next)){
                const auto path=mod_profile_store().startup_path();const auto meta=wouff::read_json_profile_file(path);
                bool saved=false;
                if(meta&&meta->is_object()){
                    auto result=*meta;result["apply_current_settings"]=false;
                    saved=result==*meta||(wouff::read_json_profile_file(path)==meta&&wouff::atomic_profile_json_write(path,result));
                }
                g_mod_profile_status=saved?"Startup profile: "+g_mod_profile_selected+".":"Could not update startup JSON.";
            }
        }
        if(!g_mod_profiles.builtin(g_mod_profile_selected)){
            static std::string overwrite_target;
            const char* save_label=g_mod_profile_selected==g_mod_profile_applied?"Save changes###save_selected_profile":"Save to selected###save_selected_profile";
            studio_next_button(save_label);
            if(ImGui::Button(save_label)){
                if(g_mod_profile_selected==g_mod_profile_applied)save_mod_profile(g_mod_profile_selected);
                else{overwrite_target=g_mod_profile_selected;ImGui::OpenPopup("Overwrite selected profile?");}
            }
            if(ImGui::IsItemHovered())ImGui::SetTooltip("Save current mod settings to the selected profile, replacing its previous settings.");
            if(begin_profile_modal("Overwrite selected profile?")){
                ImGui::TextWrapped("Replace the saved settings in %s with your current settings? Loaded profile: %s.",overwrite_target.c_str(),g_mod_profile_applied.c_str());
                const auto response=profile_modal_buttons("Overwrite profile",true);
                if(response==profile_dialog_action::confirm){save_mod_profile(overwrite_target);overwrite_target.clear();ImGui::CloseCurrentPopup();}
                if(response==profile_dialog_action::cancel){overwrite_target.clear();ImGui::CloseCurrentPopup();}ImGui::EndPopup();
            }
            studio_next_button("Delete profile");
            const auto delete_button=[](const char* label){
                ImGui::PushStyleColor(ImGuiCol_Button,ImVec4(.47f,.19f,.22f,1.f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered,ImVec4(.58f,.25f,.28f,1.f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive,ImVec4(.39f,.15f,.18f,1.f));
                const bool clicked=ImGui::Button(label);ImGui::PopStyleColor(3);return clicked;
            };
            if(delete_button("Delete profile"))ImGui::OpenPopup("Delete settings profile?");
            if(begin_profile_modal("Delete settings profile?")){
                ImGui::TextWrapped("Delete %s? Current settings will remain as they are.",g_mod_profile_selected.c_str());
                const auto response=profile_modal_buttons("Delete",true);
                if(response==profile_dialog_action::confirm){
                    auto next=g_mod_profiles;
                    if(!next.remove(g_mod_profile_selected))g_mod_profile_status="Could not remove the selected profile.";
                    else if(persist_mod_profiles(next)){
                        g_mod_profile_status="Deleted: "+g_mod_profile_selected+". Current settings kept.";
                        if(g_mod_profile_applied==g_mod_profile_selected){g_mod_profile_applied="Custom (unsaved)";sync_mod_active_profile_marker(false);}
                        g_mod_profile_selected="Default";
                    }
                    ImGui::CloseCurrentPopup();
                }
                if(response==profile_dialog_action::cancel)ImGui::CloseCurrentPopup();ImGui::EndPopup();
            }
        }else{
            studio_next_item(ImGui::CalcTextSize("Built-in profile").x);
            ImGui::TextDisabled("Built-in profile");
        }

        ImGui::SeparatorText("New profile");
        static std::string new_name;
        ImGui::SetNextItemWidth(field_width("Save new profile"));
        ImGui::InputTextWithHint("##new_profile_name","Profile name",&new_name);
        studio_next_button("Save new profile");
        if(ImGui::Button("Save new profile")){
            if(create_mod_profile(new_name))new_name.clear();
        }
        if(ImGui::IsItemHovered())ImGui::SetTooltip("Create a profile from the current mod settings.");
        if(ImGui::Button("Open profiles folder")){
            const auto folder=mod_profiles_directory();
            if(wouff::ensure_profile_directory(folder)){
                const auto result=reinterpret_cast<INT_PTR>(::ShellExecuteW(nullptr,L"open",folder.c_str(),nullptr,nullptr,SW_SHOWNORMAL));
                g_mod_profile_status=result<=32?"Could not open profiles folder.":"Folder open request sent to Windows.";
            }else g_mod_profile_status="Profiles folder is unavailable.";
        }
        if(ImGui::IsItemHovered())ImGui::SetTooltip("Open saved profile files. Restart the game after external edits.");
        if(!g_mod_profile_status.empty())ImGui::TextWrapped("%s",g_mod_profile_status.c_str());
        if(!g_mod_profiles_writable)ImGui::TextWrapped("Profile files are preserved. Saving is unavailable until the file issue is fixed.");
    }

    struct shouldDrawActorInfo
	{
		size_t index;
		bool shouldDraw;
	};

	static std::unordered_map<size_t, shouldDrawActorInfo> g_shouldDraw;

	// 游戏主线程 tick hook：每帧驱动游戏状态快照（联机崩溃修复）
	static void hook_UEngine_UpdateTimeAndHandleMaxTickRate(void* this_)
	{
		big::g_hooking->get_original<hook_UEngine_UpdateTimeAndHandleMaxTickRate>()(this_);

		g_tick_calls.fetch_add(1, std::memory_order_relaxed);
        if(wouff::perf_audit.running())wouff::perf_audit.poll(::GetTickCount64());
        const auto start=wouff::perf_clock::now();
		snapshot_on_game_thread();
        wouff::record_snapshot_cpu(start);
	}

	static void hook_srand(unsigned int seed)
	{
	}

	static int hook_rand()
	{
		return 1337;
	}

	gui::gui()
	{
		// 游戏主线程 tick hook：每帧驱动游戏状态快照采集（联机崩溃修复，渲染线程不再遍历 UE 对象）
		static auto inside_UpdateTimeAndHandleMaxTickRate = gmAddress::scan("66 0F 5A C0 C6 05");
		if (inside_UpdateTimeAndHandleMaxTickRate)
        {
            static auto UpdateTimeAndHandleMaxTickRate = inside_UpdateTimeAndHandleMaxTickRate.offset(-0xCB);
            static auto hook_game_tick_ = big::hooking::detour_hook_helper::add<hook_UEngine_UpdateTimeAndHandleMaxTickRate>("game thread tick", UpdateTimeAndHandleMaxTickRate);
        }

		init_pref();
        g_discord_presence.start();

		g_renderer->add_dx_callback({[this]
		                             {
			                             dx_on_tick();
		                             },
		                             -5});

		g_renderer->add_wndproc_callback(
		    [this](HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
		    {
			    wndproc(hwnd, msg, wparam, lparam);
		    });

		g_renderer->add_init_callback(
		    [this]()
		    {
			    dx_init();
			    //g_renderer->rescale(g_gui->scale);
		    });

		g_gui = this;
	}

	gui::~gui()
	{
        g_stream_windows.stop();
        g_discord_presence.stop();
        g_character_telemetry.stop_and_wait();
        stop_ghost_import();
        // Best effort on orderly unloading; forced process termination cannot be guaranteed.
        try {
            if(g_ghost_command.exchange(0)!=4||!g_ghost_session.cancel_recording(g_ghost_discard_attempt.load()))
                g_ghost_session.stop();
            save_completed_ghost(g_ghost_session.status().completion,false);
        }catch(...){}
		g_gui = nullptr;
	}

	bool gui::is_open() const
	{
		return m_is_open;
	}

	void gui::toggle(bool toggle)
	{
		m_is_open = toggle;

		toggle_mouse();
	}

	void gui::dx_init()
	{
		static auto bgColor     = ImVec4(0.09f, 0.094f, 0.129f, .9f);
		static auto primary     = ImVec4(0.172f, 0.380f, 0.909f, 1.f);
		static auto secondary   = ImVec4(0.443f, 0.654f, 0.819f, 1.f);
		static auto whiteBroken = ImVec4(0.792f, 0.784f, 0.827f, 1.f);

		auto& style             = ImGui::GetStyle();
		style.WindowPadding     = ImVec2(15, 15);
		style.WindowRounding    = 10.f;
		style.WindowBorderSize  = 0.f;
		style.FramePadding      = ImVec2(5, 5);
		style.FrameRounding     = 4.0f;
		style.ItemSpacing       = ImVec2(12, 8);
		style.ItemInnerSpacing  = ImVec2(8, 6);
		style.IndentSpacing     = 25.0f;
		style.ScrollbarSize     = 15.0f;
		style.ScrollbarRounding = 9.0f;
		style.GrabMinSize       = 5.0f;
		style.GrabRounding      = 3.0f;
		style.ChildRounding     = 4.0f;

		auto& colors = style.Colors;
		//colors[ImGuiCol_Text]                 = ImGui::ColorConvertU32ToFloat4(g_gui->text_color);
		colors[ImGuiCol_TextDisabled] = ImVec4(0.24f, 0.23f, 0.29f, 1.00f);
		//colors[ImGuiCol_WindowBg]             = ImGui::ColorConvertU32ToFloat4(g_gui->background_color);
		//colors[ImGuiCol_ChildBg]              = ImGui::ColorConvertU32ToFloat4(g_gui->background_color);
		colors[ImGuiCol_PopupBg]              = ImVec4(0.07f, 0.07f, 0.09f, 1.00f);
		colors[ImGuiCol_Border]               = ImVec4(0.80f, 0.80f, 0.83f, 0.88f);
		colors[ImGuiCol_BorderShadow]         = ImVec4(0.92f, 0.91f, 0.88f, 0.00f);
		colors[ImGuiCol_FrameBg]              = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
		colors[ImGuiCol_FrameBgHovered]       = ImVec4(0.24f, 0.23f, 0.29f, 1.00f);
		colors[ImGuiCol_FrameBgActive]        = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
		colors[ImGuiCol_TitleBg]              = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
		colors[ImGuiCol_TitleBgCollapsed]     = ImVec4(1.00f, 0.98f, 0.95f, 0.75f);
		colors[ImGuiCol_TitleBgActive]        = ImVec4(0.07f, 0.07f, 0.09f, 1.00f);
		colors[ImGuiCol_MenuBarBg]            = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
		colors[ImGuiCol_ScrollbarBg]          = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
		colors[ImGuiCol_ScrollbarGrab]        = ImVec4(0.80f, 0.80f, 0.83f, 0.31f);
		colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
		colors[ImGuiCol_ScrollbarGrabActive]  = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);
		colors[ImGuiCol_CheckMark]            = ImVec4(1.00f, 0.98f, 0.95f, 0.61f);
		colors[ImGuiCol_SliderGrab]           = ImVec4(0.80f, 0.80f, 0.83f, 0.31f);
		colors[ImGuiCol_SliderGrabActive]     = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);
		colors[ImGuiCol_Button]               = ImVec4(0.24f, 0.23f, 0.29f, 1.00f);
		colors[ImGuiCol_ButtonHovered]        = ImVec4(0.24f, 0.23f, 0.29f, 1.00f);
		colors[ImGuiCol_ButtonActive]         = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
		colors[ImGuiCol_Header]               = ImVec4(0.30f, 0.29f, 0.32f, 1.00f);
		colors[ImGuiCol_HeaderHovered]        = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
		colors[ImGuiCol_HeaderActive]         = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);
		colors[ImGuiCol_ResizeGrip]           = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		colors[ImGuiCol_ResizeGripHovered]    = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
		colors[ImGuiCol_ResizeGripActive]     = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);
		colors[ImGuiCol_PlotLines]            = ImVec4(0.40f, 0.39f, 0.38f, 0.63f);
		colors[ImGuiCol_PlotLinesHovered]     = ImVec4(0.25f, 1.00f, 0.00f, 1.00f);
		colors[ImGuiCol_PlotHistogram]        = ImVec4(0.40f, 0.39f, 0.38f, 0.63f);
		colors[ImGuiCol_PlotHistogramHovered] = ImVec4(0.25f, 1.00f, 0.00f, 1.00f);
		colors[ImGuiCol_TextSelectedBg]       = ImVec4(0.25f, 1.00f, 0.00f, 0.43f);

        // w0uFF Together / Practice Studio — graphite + amethyst palette.
        style.WindowPadding = ImVec2(17, 15);
        style.FramePadding = ImVec2(10, 7);
        style.ItemSpacing = ImVec2(10, 10);
        style.WindowRounding = 12.0f;
        style.ChildRounding = 9.0f;
        style.FrameRounding = 7.0f;
        style.GrabRounding = 6.0f;
        style.ScrollbarRounding = 8.0f;
        style.WindowBorderSize = 1.0f;
        colors[ImGuiCol_WindowBg] = ImVec4(.054f,.059f,.094f, .97f);
        colors[ImGuiCol_ChildBg] = ImVec4(.073f,.078f,.120f,1.f);
        colors[ImGuiCol_Text] = ImVec4(.94f,.94f,.99f,1.f);
        colors[ImGuiCol_TextDisabled] = ImVec4(.54f,.57f,.68f,1.f);
        colors[ImGuiCol_Border] = ImVec4(.22f,.19f,.34f,1.f);
        colors[ImGuiCol_FrameBg] = ImVec4(.12f,.12f,.19f,1.f);
        colors[ImGuiCol_FrameBgHovered] = ImVec4(.20f,.17f,.33f,1.f);
        colors[ImGuiCol_FrameBgActive] = ImVec4(.28f,.19f,.49f,1.f);
        colors[ImGuiCol_CheckMark] = ImVec4(.73f,.48f,.99f,1.f);
        colors[ImGuiCol_Header] = ImVec4(.17f,.15f,.27f,1.f);
        colors[ImGuiCol_HeaderHovered] = ImVec4(.28f,.20f,.45f,1.f);
        colors[ImGuiCol_HeaderActive] = ImVec4(.41f,.23f,.66f,1.f);
        colors[ImGuiCol_Separator] = ImVec4(.23f,.19f,.37f,1.f);
        colors[ImGuiCol_Button] = ImVec4(.27f,.18f,.44f,1.f);
        colors[ImGuiCol_ButtonHovered] = ImVec4(.39f,.24f,.63f,1.f);
        colors[ImGuiCol_ButtonActive] = ImVec4(.53f,.32f,.79f,1.f);
        colors[ImGuiCol_TitleBg] = ImVec4(.08f,.07f,.13f,1.f);
        colors[ImGuiCol_TitleBgActive] = ImVec4(.12f,.09f,.20f,1.f);
        colors[ImGuiCol_ScrollbarBg] = ImVec4(.07f,.07f,.11f,1.f);
        colors[ImGuiCol_ScrollbarGrab] = ImVec4(.27f,.21f,.42f,1.f);
        colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(.43f,.30f,.62f,1.f);
        colors[ImGuiCol_SliderGrab] = ImVec4(.65f,.43f,.88f,1.f);
        colors[ImGuiCol_SliderGrabActive] = ImVec4(.77f,.52f,.97f,1.f);

		save_default_style();
	}

	static void SetPlayerPosition(SDK::ABP_Character_C* Pawn, SDK::FVector& new_position)
	{
        g_tp_last_moved=false;
        SDK::FHitResult sweep_hit{};
        if (!Pawn || !Pawn->Capsule || !Pawn->Sphere) { g_tp_runtime_status.store(3); return; }
        // The current Blueprint moves Capsule to NewLocation and Sphere to NewLocation - (0,0,65).
        // Its return flag is hard-coded false; confirm actual capsule position instead.
        const auto before=Pawn->Capsule->K2_GetComponentLocation();
        const SDK::FRotator current_rotation = Pawn->Capsule->K2_GetComponentRotation();
        Pawn->SetCharacterVelocity(SDK::FVector{0,0,0},true,true);
        Pawn->SetActorLocationAndRotation_UpdateTarget_(new_position, current_rotation, false, true, &sweep_hit);
        Pawn->SetCharacterVelocity(SDK::FVector{0,0,0},true,true);
        const auto actual=Pawn->Capsule->K2_GetComponentLocation();
        const auto dx=actual.X-new_position.X,dy=actual.Y-new_position.Y,dz=actual.Z-new_position.Z;
        const bool reached=dx*dx+dy*dy+dz*dz<=100.0;
        g_tp_last_moved=reached&&std::hypot(actual.X-before.X,actual.Y-before.Y,actual.Z-before.Z)>1.;
        g_tp_runtime_status.store(reached?1:4);
	}

	static void SetPlayerPosition(SDK::ABP_Character_C* Pawn, SDK::FVector3f& new_position)
	{
		SDK::FVector pos{new_position.X, new_position.Y, new_position.Z};
		SetPlayerPosition(Pawn, pos);
	}

	template<typename T>
	static void save_to_json_file(const std::filesystem::path& positions_file_path, nlohmann::json& json, T func)
	{
		std::ofstream file(positions_file_path);
		if (file.is_open())
		{
			file << json.dump(4);

			func();
		}
	}


    // Practice checkpoint presets are loaded/saved by the render/UI thread.
    // Coordinates originate exclusively from a consistent game-thread position snapshot.
    static bool load_practice_checkpoints(const std::filesystem::path& file_path,
        std::array<wouff::calibrated_cut, wouff::known_cuts.size()>& cuts)
    {
        std::ifstream file(file_path);
        if (!file.is_open())
            return false;
        try
        {
            nlohmann::json doc;
            file >> doc;
            if (!doc.is_object() || doc.value("schema_version", 0) != 1 ||
                !doc.contains("presets") || !doc["presets"].is_array())
                return false;

            // Never retain stale calibrations when reloading a file.
            auto fresh = wouff::make_practice_catalog();
            for (const auto& item : doc["presets"])
            {
                if (!item.is_object() || !item.contains("id") || !item["id"].is_string())
                    continue;
                const std::string id = item["id"].get<std::string>();
                if (!item.contains("position") || !item["position"].is_object())
                    continue;
                const auto& pos = item["position"];
                if (!pos.contains("X") || !pos.contains("Y") || !pos.contains("Z") ||
                    !pos["X"].is_number() || !pos["Y"].is_number() || !pos["Z"].is_number())
                    continue;
                const wouff::cut_position p{pos["X"].get<double>(), pos["Y"].get<double>(), pos["Z"].get<double>()};
                if (!p.valid())
                    continue;
                for (auto& cut : fresh)
                {
                    if (cut.reference.id == id)
                    {
                        cut.position = p;
                        break;
                    }
                }
            }
            cuts = fresh;
            return true;
        }
        catch (const std::exception& e)
        {
            LOG(WARNING) << "Invalid practice checkpoint file: " << e.what();
            return false;
        }
    }

    static bool save_practice_checkpoints(const std::filesystem::path& file_path,
        const std::array<wouff::calibrated_cut, wouff::known_cuts.size()>& cuts)
    {
        try
        {
            nlohmann::json doc;
            doc["schema_version"] = 1;
            doc["game"] = "Chained Together original main map";
            doc["status"] = "Positions saved by the player. Each preset only teleports the local character.";
            doc["presets"] = nlohmann::json::array();
            for (const auto& cut : cuts)
            {
                nlohmann::json position = nullptr;
                if (cut.position)
                    position = {{"X", cut.position->x}, {"Y", cut.position->y}, {"Z", cut.position->z}};
                doc["presets"].push_back({
                    {"id", std::string(cut.reference.id)}, {"area", std::string(cut.reference.area)},
                    {"title", std::string(cut.reference.title)}, {"description", std::string(cut.reference.description)},
                    {"guide", std::string(cut.reference.guide_url)},
                    {"evidence", std::string(cut.reference.evidence)},
                    {"solo", std::string(cut.reference.solo_tip)},
                    {"duo", std::string(cut.reference.duo_tip)},
                    {"position", position}});
            }
            std::filesystem::create_directories(file_path.parent_path());
            // Save to a temporary file; original stays untouched on write failure.
            auto temp_path = file_path;
            temp_path += ".tmp";
            {
                std::ofstream file(temp_path, std::ios::trunc);
                if (!file.is_open())
                    return false;
                file << doc.dump(2);
                file.flush();
                if (!file.good())
                    return false;
            }
            // Windows rename won't replace an existing destination. Use ReplaceFileW
            // to preserve the original unless replacement succeeds.
            if (std::filesystem::exists(file_path))
            {
                auto backup_path = file_path;
                backup_path += ".bak";
                if (!::ReplaceFileW(file_path.c_str(), temp_path.c_str(), backup_path.c_str(), 0, nullptr, nullptr))
                    return false;
            }
            else
                std::filesystem::rename(temp_path, file_path);
            return true;
        }
        catch (const std::exception& e)
        {
            LOG(ERROR) << "Cannot save practice checkpoints: " << e.what();
            return false;
        }
    }

	static SDK::FVector RotateCorner(SDK::FVector origin, SDK::FVector corner, float theta)
	{
		float x = corner.X - origin.X;
		float y = corner.Y - origin.Y;

		return {origin.X + (x * cos(theta) - y * sin(theta)), origin.Y + (x * sin(theta) + y * cos(theta)), corner.Z};
	}

	static constexpr float DegreesToRadians(float degrees)
	{
		return degrees * (M_PI / 180.0f);
	}

	static bool is_player_inside_sphere(const SDK::FVector& center, const SDK::FVector& player, double radius)
	{
		// Calculate the squared distance between the center and the player
		double distanceSquared =
		    std::pow(player.X - center.X, 2) + std::pow(player.Y - center.Y, 2) + std::pow(player.Z - center.Z, 2);

		// Calculate the squared radius
		double radiusSquared = std::pow(radius, 2);

		// Check if the squared distance is less than or equal to the squared radius
		return distanceSquared <= radiusSquared;
	}

	static void hook_event(SDK::UObject* obj, SDK::UFunction* func, void* idk)
	{
		big::g_hooking->get_original<hook_event>()(obj, func, idk);

		//if (fKey.KeyName.ToString() == "SpaceBar")
		{
			static std::unordered_set<std::string> allFuncs;
			const auto funcName = func->GetFullName();
			if (!allFuncs.contains(funcName))
			{
				LOG(INFO) << funcName;
				allFuncs.insert(funcName);
			}
		}
	}

	// 计算 actor 包围盒的 12 条边线并投影到屏幕坐标，存进快照条目。
	// 仅游戏主线程调用（不能碰 ImGui）；投影失败则 line_count 保持 0。
	static void collect_box_lines(SDK::APlayerController* playerController, SDK::AActor* actor, snap_actor_t* out)
	{
		out->line_count = 0;

		SDK::FVector origin, extent;
		actor->GetActorBounds(true, &origin, &extent, true);
		const auto rotation = actor->K2_GetActorRotation();
		float yaw           = DegreesToRadians(rotation.Yaw);

		// Define corners of the bounding box
		SDK::FVector t1 = {origin.X - extent.X, origin.Y - extent.Y, origin.Z + extent.Z};
		SDK::FVector t2 = {origin.X + extent.X, origin.Y - extent.Y, origin.Z + extent.Z};
		SDK::FVector t3 = {origin.X + extent.X, origin.Y + extent.Y, origin.Z + extent.Z};
		SDK::FVector t4 = {origin.X - extent.X, origin.Y + extent.Y, origin.Z + extent.Z};

		SDK::FVector b1 = {origin.X - extent.X, origin.Y - extent.Y, origin.Z - extent.Z};
		SDK::FVector b2 = {origin.X + extent.X, origin.Y - extent.Y, origin.Z - extent.Z};
		SDK::FVector b3 = {origin.X + extent.X, origin.Y - extent.Y, origin.Z - extent.Z};
		SDK::FVector b4 = {origin.X - extent.X, origin.Y + extent.Y, origin.Z - extent.Z};

		// Rotate corners around the origin
		t1 = RotateCorner(origin, t1, yaw);
		t2 = RotateCorner(origin, t2, yaw);
		t3 = RotateCorner(origin, t3, yaw);
		t4 = RotateCorner(origin, t4, yaw);

		b1 = RotateCorner(origin, b1, yaw);
		b2 = RotateCorner(origin, b2, yaw);
		b3 = RotateCorner(origin, b3, yaw);
		b4 = RotateCorner(origin, b4, yaw);

		// Project corners to screen space
		SDK::FVector2D ts1, ts2, ts3, ts4;
		SDK::FVector2D bs1, bs2, bs3, bs4;

		if (!playerController->ProjectWorldLocationToScreen(t1, &ts1, true) || !playerController->ProjectWorldLocationToScreen(t2, &ts2, true)
		    || !playerController->ProjectWorldLocationToScreen(t3, &ts3, true) || !playerController->ProjectWorldLocationToScreen(t4, &ts4, true)
		    || !playerController->ProjectWorldLocationToScreen(b1, &bs1, true) || !playerController->ProjectWorldLocationToScreen(b2, &bs2, true)
		    || !playerController->ProjectWorldLocationToScreen(b3, &bs3, true) || !playerController->ProjectWorldLocationToScreen(b4, &bs4, true))
		{
			return;
		}

		const SDK::FVector2D edges[12][2] =
		    {{ts1, ts2}, {ts2, ts3}, {ts3, ts4}, {ts4, ts1}, {bs1, bs2}, {bs2, bs3}, {bs3, bs4}, {bs4, bs1}, {ts1, bs1}, {ts2, bs2}, {ts3, bs3}, {ts4, bs4}};
		for (int i = 0; i < 12; i++)
		{
			out->lines[i].a = edges[i][0];
			out->lines[i].b = edges[i][1];
		}
		out->line_count = 12;
	}

    // Runtime regression in game v1.11.2: OwningGameInstance->LocalPlayers[0]
    // can be unavailable even after the rendering hook starts. Try the engine's
    // local-player API before any actor search. Never choose an arbitrary pawn
    // in co-op: each candidate must originate from local player index 0 or
    // explicitly belong to a locally controlled controller.
    static SDK::APlayerController* resolve_local_controller(SDK::UWorld* world, SDK::ULevel* level, int* source)
    {
        *source = 0;
        SDK::APlayerController* pc = nullptr;
        __try
        {
            if (world && world->OwningGameInstance)
            {
                const auto& local_players = world->OwningGameInstance->LocalPlayers;
                if (local_players.Num() > 0 && local_players[0])
                {
                    auto* candidate = local_players[0]->PlayerController;
                    if (candidate && candidate->IsA(SDK::APlayerController::StaticClass()))
                    {
                        pc = candidate;
                        *source = 1;
                    }
                }
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            record_controller_exception(0, static_cast<unsigned long>(GetExceptionCode()));
        }
        if (pc) return pc;

        // Prefer the engine's public player-index lookup over hard-coded SDK
        // member offsets. An exception here must not skip other fallback paths.
        __try
        {
            auto* candidate = SDK::UGameplayStatics::GetPlayerController(world, 0);
            if (candidate && candidate->IsA(SDK::APlayerController::StaticClass()))
            {
                pc = candidate;
                *source = 2;
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            record_controller_exception(1, static_cast<unsigned long>(GetExceptionCode()));
        }
        if (pc) return pc;

        // Last resort: a player controller positively identified as LOCAL.
        // Do not pick the first controller, which may be a teammate in co-op.
        __try
        {
            if (level)
            {
                for (SDK::AActor* actor : level->Actors)
                {
                    if (actor && actor->IsA(SDK::APlayerController::StaticClass()))
                    {
                        auto* candidate = static_cast<SDK::APlayerController*>(actor);
                        if (candidate->IsLocalPlayerController())
                        {
                            pc = candidate;
                            *source = 3;
                            break;
                        }
                    }
                }
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            record_controller_exception(2, static_cast<unsigned long>(GetExceptionCode()));
        }
        return pc;
    }

    static SDK::ABP_Character_C* resolve_local_pawn(SDK::UWorld* world,
                                                    SDK::ULevel* level,
                                                    SDK::APlayerController* pc,
                                                    int* source)
    {
        *source = 0;
        SDK::ABP_Character_C* pawn = nullptr;
        __try
        {
            if (pc && pc->Pawn && pc->Pawn->IsA(SDK::ABP_Character_C::StaticClass()))
            {
                pawn = static_cast<SDK::ABP_Character_C*>(pc->Pawn);
                *source = 1;
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            record_pawn_exception(0, static_cast<unsigned long>(GetExceptionCode()));
        }
        if (pawn) return pawn;

        __try
        {
            auto* candidate = pc ? pc->K2_GetPawn() : nullptr;
            if (candidate && candidate->IsA(SDK::ABP_Character_C::StaticClass()))
            {
                pawn = static_cast<SDK::ABP_Character_C*>(candidate);
                *source = 2;
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            record_pawn_exception(1, static_cast<unsigned long>(GetExceptionCode()));
        }
        if (pawn) return pawn;

        __try
        {
            auto* candidate = SDK::UGameplayStatics::GetPlayerPawn(world, 0);
            if (candidate && candidate->IsA(SDK::ABP_Character_C::StaticClass()))
            {
                pawn = static_cast<SDK::ABP_Character_C*>(candidate);
                *source = 3;
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            record_pawn_exception(2, static_cast<unsigned long>(GetExceptionCode()));
        }
        if (pawn) return pawn;

        __try
        {
            auto* candidate = SDK::UGameplayStatics::GetPlayerCharacter(world, 0);
            if (candidate && candidate->IsA(SDK::ABP_Character_C::StaticClass()))
            {
                // Generated SDK exposes ACharacter and ABP_Character_C as
                // unrelated C++ types; runtime IsA above validates this
                // same-address cast before the blueprint wrapper is used.
                pawn = reinterpret_cast<SDK::ABP_Character_C*>(candidate);
                *source = 4;
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            record_pawn_exception(3, static_cast<unsigned long>(GetExceptionCode()));
        }
        if (pawn) return pawn;

        __try
        {
            if (pc && level)
            {
                for (SDK::AActor* actor : level->Actors)
                {
                    if (actor && actor->IsA(SDK::ABP_Character_C::StaticClass()))
                    {
                        auto* candidate = static_cast<SDK::ABP_Character_C*>(actor);
                        if (candidate->Controller == pc)
                        {
                            pawn = candidate;
                            *source = 5;
                            break;
                        }
                    }
                }
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            record_pawn_exception(4, static_cast<unsigned long>(GetExceptionCode()));
        }
        return pawn;
    }

	// 快照主体：由 snapshot_on_game_thread 在 SEH 保护下调用。
	// 关卡切换/掉线/重生时游戏对象可能被销毁且内存被复用，解引用过期指针
	// 会导致异常；有 SEH 兜底时异常只会丢弃本帧快照，不再让整个进程崩溃
	// （此前三次联机崩溃均源于此处使用未校验的裸指针）。
	
    // Game version 1.11.2: verified in the user's working 2026-11-09
    // x64 d3d12.dll. It reads GWorld from GetModuleHandleA(0)+0x6FD1448.
    // Its subsequent world->OwningGameInstance and local-player offsets
    // match our generated SDK. Use this reference only while the expected
    // module layout is present; never select an arbitrary network pawn.
    static std::atomic_int g_world_acquisition_path{0}; // 1=reference 2=SDK
    static std::atomic_uint64_t g_reference_world_faults{0};
    // Read-only: GUObjectArray address extracted from exact working DLL.
    static std::atomic_int g_reference_object_count{-1};
    static std::atomic_uint64_t g_reference_object_probe_faults{0};
    static void probe_reference_objects() noexcept
    {
        __try
        {
            auto* base = reinterpret_cast<unsigned char*>(::GetModuleHandleW(nullptr));
            if (!base) return;
            const int num = *reinterpret_cast<const int*>(base + SDK::Offsets::GObjects + 0x14);
            g_reference_object_count.store(num > 0 && num < 4000000 ? num : -2, std::memory_order_relaxed);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            g_reference_object_probe_faults.fetch_add(1, std::memory_order_relaxed);
            g_reference_object_count.store(-3, std::memory_order_relaxed);
        }
    }


    static SDK::UWorld* resolve_reference_world()
    {
        SDK::UWorld* candidate = nullptr;
        __try
        {
            auto* image_base = reinterpret_cast<unsigned char*>(::GetModuleHandleW(nullptr));
            if (image_base)
            {
                candidate = *reinterpret_cast<SDK::UWorld**>(image_base + SDK::Offsets::GWorld);
                // The reference checks World+0x30, World+0x1B8. These fields
                // are PersistentLevel and OwningGameInstance in our SDK.
                if (candidate && candidate->PersistentLevel && candidate->OwningGameInstance)
                {
                    g_world_acquisition_path.store(1, std::memory_order_relaxed);
                    return candidate;
                }
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            g_reference_world_faults.fetch_add(1, std::memory_order_relaxed);
        }

        g_world_acquisition_path.store(2, std::memory_order_relaxed);
        return nullptr;
    }

// Isolate SEH into a POD-only helper; snapshot_body itself constructs
// C++ objects and MSVC refuses __try in functions requiring unwinding.
static void snapshot_session_state(SDK::UWorld* world) noexcept
{
    g_snap.session_gi_valid = false;
    g_snap.standalone_verified = false;
    g_snap.spawn_without_lobby = false;
    g_snap.selected_game_mode = -1;
    g_snap.hosting_online_session = false;
    g_snap.gi_players_in_session = 0;
    g_snap.gamestate_player_states = 0;
    g_snap.active_player_states = -1;
    __try
    {
        g_snap.standalone_verified = world && SDK::UKismetSystemLibrary::IsStandalone(world);
        auto* gi = world ? world->OwningGameInstance : nullptr;
        if (gi && gi->IsA(SDK::UCustomGI_C::StaticClass()))
        {
            auto* game_gi = reinterpret_cast<SDK::UCustomGI_C*>(gi);
            const int players = game_gi->PlayersInSession;
            if (players >= 0 && players <= 16)
            {
                g_snap.session_gi_valid = true;
                g_snap.hosting_online_session = game_gi->HostingOnlineSession;
                g_snap.spawn_without_lobby = game_gi->SpawnWithoutLobby;
                g_snap.selected_game_mode = static_cast<int>(game_gi->SelectedGameMode);
                g_snap.gi_players_in_session = players;
            }
        }
    }
    __except(EXCEPTION_EXECUTE_HANDLER)
    {
        g_session_gi_read_faults.fetch_add(1, std::memory_order_relaxed);
    }
    __try
    {
        auto* game_state = world ? world->GameState : nullptr;
        if (game_state && game_state->IsA(SDK::AGameStateBase::StaticClass()))
        {
            const int replicated_players = game_state->PlayerArray.Num();
            if (replicated_players >= 0 && replicated_players <= 16) {
                g_snap.gamestate_player_states = replicated_players;
                SDK::APlayerState* seen[16]{};
                int count=0;
                for(int i=0;i<replicated_players;++i){
                    auto* ps=game_state->PlayerArray[i];
                    if(!ps || ps->bIsInactive || ps->bIsSpectator || ps->bOnlySpectator || ps->bIsABot)continue;
                    bool duplicate=false;
                    for(int j=0;j<count;++j)if(seen[j]==ps)duplicate=true;
                    if(!duplicate)seen[count++]=ps;
                }
                g_snap.active_player_states=count;
            }
        }
    }
    __except(EXCEPTION_EXECUTE_HANDLER)
    {
        g_session_gi_read_faults.fetch_add(1, std::memory_order_relaxed);
    }
}



    static wouff::native_input_binding_reader g_native_input_bindings;
    static void read_native_input_bindings_cpp(SDK::APlayerController* controller,wouff::input_binding_set* out,uint64_t now) noexcept {
        try{g_native_input_bindings.read(controller,out,now,now<g_input_wheel_up_until.load(),now<g_input_wheel_down_until.load());}catch(...){*out={};g_native_input_bindings.clear();}
    }
    static void read_native_input_bindings(SDK::APlayerController* controller,wouff::input_binding_set* out,uint64_t now) noexcept {
        __try{read_native_input_bindings_cpp(controller,out,now);}
        __except(EXCEPTION_EXECUTE_HANDLER){*out={};g_native_input_bindings.clear();}
    }

    static bool local_game_focused() noexcept {
        const auto game=g_renderer?g_renderer->m_window_handle:nullptr;
        const auto focus=::GetForegroundWindow();
        const auto root=game?::GetAncestor(game,GA_ROOT):nullptr;
        return root&&focus&&::GetAncestor(focus,GA_ROOT)==root;
    }
    // Read game-owned values early on the game thread, independently of
    // the heavy world snapshot. No game pointers cross the render mailbox.
    // Single game-thread producer. Publish invalidation exactly once, not
    // an empty binding matrix twice per tick while the overlay is hidden.
    static void publish_input_sample(const wouff::input_overlay_sample& sample){
        static bool initialized=false,was_valid=false;
        if(!initialized||sample.input_overlay_valid||was_valid)g_input_sample.publish(sample);
        initialized=true;was_valid=sample.input_overlay_valid;
    }
    static void snapshot_input_overlay(SDK::ABP_Character_C* pawn,SDK::APlayerController* controller) noexcept {
        wouff::input_overlay_sample sample{};
        __try {
            if(g_input_overlay_requested.load()&&!master_runtime_suspended()&&section_on(section_id::hud)&&pawn&&controller&&pawn->IsLocallyControlled()){
                if(local_game_focused()){
                    const double forward=pawn->MoveForwardAxis,right=pawn->MoveRightAxis,speed=pawn->Speed;
                    const auto rotation=controller->GetControlRotation();
                    if(std::isfinite(forward)&&std::isfinite(right)&&std::isfinite(speed)&&
                        std::isfinite(rotation.Yaw)&&std::isfinite(rotation.Pitch)&&
                        std::abs(forward)<=2&&std::abs(right)<=2&&std::abs(speed)<=1e8){
                        sample.input_forward=forward;sample.input_right=right;sample.input_speed=speed;
                        sample.input_yaw=rotation.Yaw;sample.input_pitch=rotation.Pitch;
                        sample.input_grounded=pawn->Grounded;
                        sample.input_native_jump=controller->IsA(SDK::APC_Game_C::StaticClass())?
                            static_cast<SDK::APC_Game_C*>(controller)->IsPressingJump:false;
                        sample.captured_ms=::GetTickCount64();
                        read_native_input_bindings(controller,&sample.bindings,sample.captured_ms);
                        sample.input_overlay_valid=true;
                    }
                }
            }
        }__except(EXCEPTION_EXECUTE_HANDLER){sample={};}
        g_snap.input_overlay_valid=sample.input_overlay_valid;
        publish_input_sample(sample);
    }

    // Read only already-replicated, active player pawns. A PlayerState alone
    // is not a racer. Names and coordinates are copied as bounded POD values.
    template<class Array>
    static wouff::chain_reference_counts read_chain_refs(const Array& array,const void* self) noexcept {
        const int n=array.Num();
        const auto* data=array.GetDataPtr();
        if(!wouff::chain_array_header_valid(n,array.Max(),data!=nullptr))return {};
        std::uintptr_t values[wouff::chain_probe_max_refs]{};
        for(int i=0;i<n;++i)values[i]=reinterpret_cast<std::uintptr_t>(data[i]);
        return wouff::count_chain_references(values,n,reinterpret_cast<std::uintptr_t>(self));
    }

    // Local read-only observations, sampled on the game thread. No chain actor
    // dereference, no writes, no destroy/spawn/replication call and no identities.
    static void snapshot_chain_probe(SDK::AGS_Game_C* game,SDK::ABP_Character_C* local) noexcept {
        g_snap.chain={};
        __try {
            if(!game||!local||!local->IsLocallyControlled())return;
            wouff::chain_probe_snapshot observed{};
            observed.local_authority=local->HasAuthority();
            observed.game_authority=game->HasAuthority();
            observed.game_attached_flag=game->CharactersAreAttached;
            observed.game_begun=game->GameBegun;
            observed.pawn_chained_flag=local->Chained;
            observed.recently_teleported=local->IsRecentlyTeleported;
            observed.pulling_reference_present=local->PullingChain!=nullptr;
            observed.primary_chain_reference_present=local->BP_NewChain!=nullptr;
            observed.initial=read_chain_refs(local->InitialAttachedCharacters,local);
            observed.replicated=read_chain_refs(local->Rep_Attached_Characters,local);
            observed.connected=read_chain_refs(local->ConnectedChains,local);
            const auto& locations=game->ChainLocations;
            const int n=locations.Num();
            if(wouff::chain_array_header_valid(n,locations.Max(),locations.GetDataPtr()!=nullptr,64))
                observed.replicated_locations=n;
            observed.available=true;
            g_snap.chain=observed;
        }__except(EXCEPTION_EXECUTE_HANDLER){g_snap.chain={};}
    }

    static void snapshot_race_height(SDK::UWorld* world,SDK::AGS_Game_C* game,SDK::ABP_Character_C* local) noexcept {
        __try {
            g_snap.race_height_mode=world&&game&&wouff::race_height_mode_allowed(static_cast<int>(game->Selected_Game_Mode));
            if(!g_race_dev_channel.load()||!g_snap.race_height_mode||!local||!local->IsLocallyControlled()||!g_race_height_enabled.load()){
                g_snap.race_height_count=0;
                return;
            }
            const int world_id=world->Index;
            g_snap.race_hud_world=world_id;
            static ULONGLONG last_ms=0;
            static int last_world=-1;
            const auto now=::GetTickCount64();
            if(last_world==world_id && g_snap.race_height_count>0 && now-last_ms<50){
                g_snap.race_height_visible=true;
                return;
            }
            last_world=world_id;last_ms=now;
            g_snap.race_height_count=0;
            const auto local_position=local->K2_GetActorLocation();
            if(!std::isfinite(local_position.Z)||std::abs(local_position.Z)>1e8)return;
            auto& first=g_snap.race_height_players[0];
            first={};first.key=local->Index;first.z=local_position.Z;first.local=true;
            std::snprintf(first.name,sizeof(first.name),"You");
            SDK::APawn* seen[4]{local,nullptr,nullptr,nullptr};
            int count=1;
            const int records=game?game->PlayerArray.Num():0;
            const int bounded_records=records>=0&&records<=16?records:0;
            for(int i=0;i<bounded_records && count<4;++i){
                auto* ps=game->PlayerArray[i];
                if(!ps||ps->bIsInactive||ps->bIsSpectator||ps->bOnlySpectator||ps->bIsABot||ps->bFromPreviousLevel)continue;
                auto* pawn=ps->PawnPrivate;
                if(!pawn||pawn->PlayerState!=ps||!pawn->IsA(SDK::ABP_Character_C::StaticClass()))continue;
                bool duplicate=false;
                for(int j=0;j<count;++j)if(seen[j]==pawn)duplicate=true;
                if(duplicate)continue;
                const auto where=pawn->K2_GetActorLocation();
                if(!std::isfinite(where.Z)||std::abs(where.Z)>1e8)continue;
                auto& marker=g_snap.race_height_players[count];
                marker={};marker.key=pawn->Index;marker.z=where.Z;
                std::snprintf(marker.name,sizeof(marker.name),"Player %d",count+1);
                const auto& text=ps->PlayerNamePrivate;
                const int n=text.Num();
                if(n>1&&n<=128&&text.CStr()){
                    char converted[96]{};
                    const int length=std::min(n-1,24);
                    const int written=::WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text.CStr(),length,converted,sizeof(converted)-1,nullptr,nullptr);
                    if(written>0){
                        for(int c=0;c<written;++c)if(static_cast<unsigned char>(converted[c])<32)converted[c]=' ';
                        std::memcpy(marker.name,converted,static_cast<size_t>(written)+1);
                    }
                }
                seen[count++]=pawn;
            }
            g_snap.race_height_count=count;
            g_snap.race_height_visible=true;
        }__except(EXCEPTION_EXECUTE_HANDLER){
            g_snap.race_height_count=0;
            g_snap.race_height_mode=false;
            g_snap.race_height_visible=false;
        }
    }

// Resolve the requested native rescue again in the current world, never trust
// the render snapshot's location as a capsule destination. Use the character's
// own base-to-capsule calculation and clearance trace, then the existing
// host-practice teleport path. No speculative teleport into an empty space.
static int try_rescue_preview(SDK::UWorld* world, SDK::ABP_Character_C* pawn, uint64_t request, bool authorized) noexcept
{
    __try{
        if(!authorized)return 3;
        if(!world || !pawn || !pawn->HasAuthority() || !pawn->Capsule || !pawn->Sphere || pawn->FlyMode)return 3;
        const int request_world=static_cast<int>(request>>32);
        const int request_actor=static_cast<int>(request&0xffffffffull)-1;
        if(request_actor<0 || world->Index!=request_world || world->Levels.Num()<1 || world->Levels.Num()>128)return 4;
        auto* rescue_class=SDK::ABP_RescuePoint_C::StaticClass();
        if(!rescue_class)return 4;
        SDK::ABP_RescuePoint_C* rescue=nullptr;
        for(int l=0;l<world->Levels.Num() && !rescue;++l){
            auto* level=world->Levels[l];if(!level || level->Actors.Num()<0 || level->Actors.Num()>250000)continue;
            for(int i=0;i<level->Actors.Num();++i){
                auto* actor=level->Actors[i];
                if(actor && actor->Index==request_actor && actor->Class==rescue_class && !actor->bActorIsBeingDestroyed){
                    rescue=reinterpret_cast<SDK::ABP_RescuePoint_C*>(actor);break;
                }
            }
        }
        if(!rescue || !rescue->Arrow || !rescue->Sphere1)return 4;
        const auto sphere=rescue->Sphere1->K2_GetComponentLocation();
        const auto arrow=rescue->Arrow->K2_GetComponentLocation();
        if(!std::isfinite(sphere.X)||!std::isfinite(sphere.Y)||!std::isfinite(arrow.Z))return 4;
        const SDK::FVector base{sphere.X,sphere.Y,arrow.Z+20.0};
        const double half=pawn->Capsule->GetScaledCapsuleHalfHeight();
        if(!std::isfinite(half)||half<10||half>300)return 4;
        SDK::FVector target=pawn->GetCapsuleLocationFromBase(base,0.0);
        if(!std::isfinite(target.X)||!std::isfinite(target.Y)||!std::isfinite(target.Z))return 4;
        // Refuse to trust unexpected native return values.
        if(std::abs(target.X-base.X)>1 || std::abs(target.Y-base.Y)>1 || std::abs(target.Z-base.Z-half)>2)return 4;
        SDK::TArray<SDK::AActor*> ignore{};
        SDK::FHitResult floor{};
        SDK::FVector floor_end{target.X,target.Y,target.Z-half-150.0};
        const bool hit=SDK::UKismetSystemLibrary::LineTraceSingle(pawn,target,floor_end,SDK::ETraceTypeQuery::TraceTypeQuery1,false,ignore,SDK::EDrawDebugTrace::None,&floor,true,SDK::FLinearColor{},SDK::FLinearColor{},0.0f);
        if(!hit || !floor.bBlockingHit || floor.bStartPenetrating || !std::isfinite(floor.ImpactNormal.Z) || floor.ImpactNormal.Z<=0.7)return 5;
        bool room=false;
        pawn->CapsuleHasRoomCheck(pawn->Capsule,target,0.0,0.0,SDK::EDrawDebugTrace::None,ignore,&room);
        if(!room)return 6;
        SetPlayerPosition(pawn,target);
        return g_tp_runtime_status.load()==1?2:7;
    } __except(EXCEPTION_EXECUTE_HANDLER){return 7;}
}

// On-demand read-only enumeration of loaded level actors. A POD-only
// game-thread routine; never retain UE pointers across a world change.
static void scan_checkpoint_previews(SDK::UWorld* world) noexcept
{
    __try {
        const int world_index=world?world->Index:-1;
        if(g_snap.checkpoint_world_index!=world_index){
            g_snap.checkpoint_world_index=world_index;
            g_snap.checkpoint_count=0;g_snap.checkpoint_scan_status=0;
            g_snap.checkpoint_origin_valid=false;
        }
        const auto request=g_checkpoint_scan_requested.load();
        if(request==g_snap.checkpoint_scan_sequence)return;
        // The sequence and result publish together in the next complete game snapshot.
        g_snap.checkpoint_scan_sequence=request;
        g_snap.checkpoint_count=0;g_snap.checkpoint_scan_status=-1;g_snap.checkpoint_origin_valid=false;
        if(!world || world->Levels.Num()<1 || world->Levels.Num()>128)return;
        auto* rescue_class=SDK::ABP_RescuePoint_C::StaticClass();
        auto* height_class=SDK::ABP_Height0_C::StaticClass();
        auto* checkpoint_class=SDK::ACheckpoint_BP_C::StaticClass();
        if(!rescue_class||!height_class||!checkpoint_class)return;
        int origins=0;bool truncated=false;
        for(int l=0;l<world->Levels.Num();++l){
            auto* level=world->Levels[l];if(!level)continue;
            const auto num=level->Actors.Num();
            if(num<0 || num>250000){truncated=true;continue;}
            for(int i=0;i<num;++i){
                auto* actor=level->Actors[i];if(!actor || actor->bActorIsBeingDestroyed)continue;
                if(actor->Class==height_class){
                    auto* h=reinterpret_cast<SDK::ABP_Height0_C*>(actor);
                    if(h->DefaultSceneRoot){
                        const auto v=h->DefaultSceneRoot->K2_GetComponentLocation();
                        if(std::isfinite(v.Z)){g_snap.checkpoint_origin_z=v.Z;++origins;}
                    }
                    continue;
                }
                const int kind=actor->Class==rescue_class?1:actor->Class==checkpoint_class?2:0;
                if(!kind)continue;
                bool duplicate=false;for(int k=0;k<g_snap.checkpoint_count;++k)if(g_snap.checkpoint_previews[k].actor_index==actor->Index){duplicate=true;break;}
                if(duplicate)continue;
                if(g_snap.checkpoint_count>=kMaxCheckpointPreviews){truncated=true;continue;}
                const auto center=actor->K2_GetActorLocation();
                if(!std::isfinite(center.X)||!std::isfinite(center.Y)||!std::isfinite(center.Z))continue;
                auto& row=g_snap.checkpoint_previews[g_snap.checkpoint_count++];
                row={};row.actor_index=actor->Index;row.kind=kind;row.center=center;
                if(kind==1){
                    auto* rescue=reinterpret_cast<SDK::ABP_RescuePoint_C*>(actor);
                    if(rescue->Sphere1&&rescue->Arrow){
                        const auto sphere=rescue->Sphere1->K2_GetComponentLocation();
                        const auto arrow=rescue->Arrow->K2_GetComponentLocation();
                        if(std::isfinite(sphere.X)&&std::isfinite(sphere.Y)&&std::isfinite(arrow.Z)){
                            row.native_candidate=SDK::FVector{sphere.X,sphere.Y,arrow.Z+20.0};
                            row.native_candidate_valid=true;
                        }
                    }
                }
            }
        }
        g_snap.checkpoint_origin_valid=origins==1;
        g_snap.checkpoint_scan_status=truncated?2:1;
    } __except(EXCEPTION_EXECUTE_HANDLER){
        g_snap.checkpoint_count=0;g_snap.checkpoint_scan_status=-1;g_snap.checkpoint_origin_valid=false;
    }
}

// Local guest-only cleanup of explicitly debug-marked native teleporters.
// This never changes the capsule, destination, claim state or server actor.
struct race_debug_marker_record {
    SDK::ABP_Teleporter_C* actor{};
    SDK::USceneComponent* mesh{};SDK::USceneComponent* decal{};
    int actor_index=-1,mesh_index=-1,decal_index=-1;
    bool mesh_changed=false,decal_changed=false;
};
static race_debug_marker_record race_debug_markers[256]{};
static std::atomic_uint g_race_debug_markers_hidden{0};
static bool race_marker_object_current(SDK::UObject* object,int index) noexcept {
    auto& objects=*SDK::UObject::GObjects;
    return object&&index>=0&&index<objects.NumElements&&objects.GetByIndex(index)==object;
}
static void restore_race_debug_marker(race_debug_marker_record& r) {
    if(race_marker_object_current(r.actor,r.actor_index)&&!r.actor->bActorIsBeingDestroyed&&
        r.actor->Class==SDK::ABP_Teleporter_C::StaticClass()){
        if(r.mesh_changed&&r.actor->StaticMesh==r.mesh&&race_marker_object_current(r.mesh,r.mesh_index))r.mesh->SetHiddenInGame(false,false);
        if(r.decal_changed&&r.actor->Decal==r.decal&&race_marker_object_current(r.decal,r.decal_index))r.decal->SetHiddenInGame(false,false);
    }
    r={};
}
static void update_race_debug_markers(SDK::UWorld* world,SDK::AGS_Game_C* game) noexcept {
    if(!g_race_dev_channel.load())return;
    __try {
        static SDK::UWorld* last_world=nullptr;
        static int world_index=-1,level_cursor=0,actor_cursor=0,last_levels=-1;
        static ULONGLONG next_scan=0;
        if(last_world!=world||world_index!=(world?world->Index:-1)){
            // Old-level pointers are never dereferenced after map travel.
            for(auto& record:race_debug_markers)record={};
            last_world=world;world_index=world?world->Index:-1;level_cursor=actor_cursor=0;last_levels=-1;next_scan=0;
            g_race_debug_markers_hidden.store(0);
        }
        const bool active=world&&game&&world->GameState==game&&section_on(section_id::race)&&static_cast<int>(game->Selected_Game_Mode)==5&&wouff::hide_race_debug_marker(
            static_cast<int>(game->Selected_Game_Mode),!game->HasAuthority(),
            !master_runtime_suspended()&&section_on(section_id::race),true);
        if(!active){
            for(auto& record:race_debug_markers)if(record.actor)restore_race_debug_marker(record);
            g_race_debug_markers_hidden.store(0);level_cursor=actor_cursor=0;last_levels=-1;next_scan=0;return;
        }
        const int levels=world->Levels.Num();if(levels<1||levels>128)return;
        const auto now=::GetTickCount64();
        if(levels!=last_levels){last_levels=levels;level_cursor=actor_cursor=0;next_scan=0;}
        if(now<next_scan)return;
        auto* type=SDK::ABP_Teleporter_C::StaticClass();if(!type)return;
        // Bounded per-tick scan, independent of player FPS. Streaming levels
        // are covered on subsequent slices rather than one giant GObjects walk.
        int budget=1024;
        while(level_cursor<levels&&budget>0){
            auto* level=world->Levels[level_cursor];
            const int count=level?level->Actors.Num():0;
            if(count<0||count>250000||actor_cursor>=count){++level_cursor;actor_cursor=0;continue;}
            auto* raw=level->Actors[actor_cursor++];--budget;
            if(!raw||raw->Class!=type||raw->bActorIsBeingDestroyed)continue;
            auto* a=static_cast<SDK::ABP_Teleporter_C*>(raw);
            if(!a->bIsDebug)continue; // Native functional teleporters stay untouched.
            auto* mesh=static_cast<SDK::USceneComponent*>(a->StaticMesh);auto* decal=static_cast<SDK::USceneComponent*>(a->Decal);
            race_debug_marker_record* slot=nullptr;
            for(auto& record:race_debug_markers){
                if(record.actor==a&&record.actor_index==a->Index){slot=&record;break;}
                if(!record.actor&&!slot)slot=&record;
            }
            if(!slot)continue; // Never hide visuals we cannot restore.
            if(!slot->actor){
                if((!mesh||mesh->bHiddenInGame)&&(!decal||decal->bHiddenInGame))continue;
                *slot={a,mesh,decal,a->Index,mesh?mesh->Index:-1,decal?decal->Index:-1,
                    mesh&&!mesh->bHiddenInGame,decal&&!decal->bHiddenInGame};
            }
            if(slot->mesh_changed&&slot->mesh==mesh&&mesh&&!mesh->bHiddenInGame)mesh->SetHiddenInGame(true,false);
            if(slot->decal_changed&&slot->decal==decal&&decal&&!decal->bHiddenInGame)decal->SetHiddenInGame(true,false);
        }
        if(level_cursor>=levels){
            unsigned hidden=0;
            for(auto& record:race_debug_markers)if(record.actor){
                if(!race_marker_object_current(record.actor,record.actor_index)||record.actor->bActorIsBeingDestroyed||
                    record.actor->Class!=type){record={};continue;}
                if(!record.actor->bIsDebug){restore_race_debug_marker(record);continue;}
                ++hidden;
            }
            g_race_debug_markers_hidden.store(hidden);level_cursor=actor_cursor=0;next_scan=now+750;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER){g_race_debug_markers_hidden.store(0);}
}

// ===== v0.5.0: native Race Mode unlock (solo / 1v1 lobbies) ===================
// The stock lobby greys out its Start button until the selected mode's player
// requirement is met; the current Race build wants four players (2v2). While a
// race-mode lobby exists with fewer participants we call the game's own
// development path UW_Lobby_C::CheatActivatePlayButton() every frame so solo and
// 1v1 lobbies can start. The widget instance only lives while the lobby screen is
// shown, so a throttled GObjects walk discovers it without touching gameplay
// actors; all UE access stays SEH-isolated in POD-only helpers (game thread).
static SDK::UClass* s_race_lobby_class = nullptr;   // game-thread only (snapshot_body context)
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
            s_race_lobby_class_tried = (s_race_lobby_class != nullptr);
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
}


    // Main menu exclusively: augment the actual SoloPlay widget, and repair
    // the native Back route only if its IsInMainMenu flag contradicts its
    // verified owning controller and main-menu GameMode.
    static std::atomic_uint g_solo_race_option_count{0},g_native_menu_flag_repairs{0},g_native_menu_faults{0};
    static void update_native_main_menu(SDK::UWorld* world) noexcept {
        __try {
            static int world_index=-1,solo_index=-1,settings_index=-1,scan_wait=0;
            static SDK::UWorld* previous_world=nullptr;
            if(previous_world!=world||!world||(world_index!=world->Index)){
                previous_world=world;world_index=world?world->Index:-1;solo_index=settings_index=-1;scan_wait=0;
            }
            if(!world||!world->AuthorityGameMode||!world->AuthorityGameMode->IsA(SDK::AGM_MainMenu_C::StaticClass())||
                !world->OwningGameInstance||!world->OwningGameInstance->IsA(SDK::UCustomGI_C::StaticClass()))return;
            auto* gi=static_cast<SDK::UCustomGI_C*>(world->OwningGameInstance);
            if(gi->HostingOnlineSession)return;
            auto* solo_class=SDK::USoloPlay_W_C::StaticClass();
            auto* settings_class=SDK::UW_SettingsMain_C::StaticClass();
            auto* controller_class=SDK::APC_MainMenu_C::StaticClass();
            if(!controller_class)return;
            auto& arr=*(SDK::UObject::GObjects);
            const int total=arr.NumElements;
            if(total<=0||total>=3000000)return;
            const auto valid_visible=[&](SDK::UObject* obj,SDK::UClass* type)->bool{
                if(!obj||!type||obj->Class!=type)return false;
                auto* widget=static_cast<SDK::UUserWidget*>(obj);
                if(!widget->IsInViewport()||!widget->IsVisible())return false;
                auto* controller=widget->GetOwningPlayer();
                return controller&&controller->IsA(controller_class)&&controller->IsLocalPlayerController();
            };
            auto* solo=solo_index>=0&&solo_index<total?arr.GetByIndex(solo_index):nullptr;
            if(!valid_visible(solo,solo_class)){solo=nullptr;solo_index=-1;}
            auto* settings=settings_index>=0&&settings_index<total?arr.GetByIndex(settings_index):nullptr;
            if(!valid_visible(settings,settings_class)){settings=nullptr;settings_index=-1;}
            if((!solo&&!settings)&&(--scan_wait<=0)){
                scan_wait=45;
                for(int i=0;i<total;++i){
                    auto* obj=arr.GetByIndex(i);
                    if(!obj)continue;
                    if(!solo&&solo_class&&obj->Class==solo_class&&valid_visible(obj,solo_class)){solo=obj;solo_index=i;}
                    if(!settings&&settings_class&&obj->Class==settings_class&&valid_visible(obj,settings_class)){settings=obj;settings_index=i;}
                    if(solo||settings)break;
                }
            }
            if(settings){
                auto* menu=static_cast<SDK::UW_SettingsMain_C*>(settings);
                if(!menu->IsInMainMenu){
                    menu->IsInMainMenu=true;g_native_menu_flag_repairs.fetch_add(1,std::memory_order_relaxed);
                }
            }
            if(!solo)return;
            auto* menu=static_cast<SDK::USoloPlay_W_C*>(solo);
            auto* wrapper=menu->W_ComboBox_2;
            if(!wrapper||!wrapper->ComboBoxString_75)return;
            auto* box=wrapper->ComboBoxString_75;
            const SDK::FString race(L"Race Mode");
            auto index=box->FindOptionIndex(race);
            if(index<0){
                wrapper->AddOneOption(race);
                index=box->FindOptionIndex(race);
                if(index>=0)g_solo_race_option_count.fetch_add(1,std::memory_order_relaxed);
            }
            if(index<0||box->GetSelectedIndex()!=index)return;
            // Solo's native Play opens the selected map using the game instance's
            // selected mode. Clear a stale save via native mode change logic
            // (Lava branch) before assigning Race, whose saves are not supported.
            if(static_cast<int>(gi->SelectedGameMode)!=5){
                menu->Update_Game_Mode(SDK::FString(L"Lava Mode"));
                gi->SelectedGameMode=SDK::E_Gamemodes::NewEnumerator5;
                gi->SetPlayersInSession(1);
                if(menu->SaveBox)menu->SaveBox->SetVisibility(SDK::ESlateVisibility::Collapsed);
            }
        } __except(EXCEPTION_EXECUTE_HANDLER){g_native_menu_faults.fetch_add(1,std::memory_order_relaxed);}
    }

static void apply_race_unlock(SDK::UObject* lobby) noexcept
{
    __try
    {
        auto* w = reinterpret_cast<SDK::UW_Lobby_C*>(lobby);
        if (!w || native_full_reset::busy() || !w->IsInViewport() || !w->IsVisible() || !SDK::UKismetSystemLibrary::IsServer(w)) return;
        bool race_now = false;
        int players = 0;
        w->is_race_mode(&race_now);
        g_snap.race_mode_active = race_now;
        // Prefer the replicated roster; GameInstance can lag behind.
        players = (g_snap.gamestate_player_states > 0) ? g_snap.gamestate_player_states : g_snap.gi_players_in_session;
        if (!race_now || players < 1 || players > 4) return;
        int selected = 0;
        w->CountSelectedChars(&selected);
        if (selected != players) return;
        w->CheatActivatePlayButton();
        ++g_snap.play_button_forced_frames;
    }
    __except(EXCEPTION_EXECUTE_HANDLER)
    {
        g_race_apply_faults.fetch_add(1, std::memory_order_relaxed);
    }
}

        static void apply_race_duration(SDK::UWorld* world, SDK::APlayerController* controller, SDK::ABP_Character_C* pawn) noexcept
    {
        g_race_timer_status.store(0);g_race_training_local.store(false);g_race_remaining_seconds.store(0);
        g_snap.race_countdown_editable=false;
        g_snap.race_countdown_training_solo=false;
        g_snap.race_countdown_game_authority=false;
        g_snap.race_countdown_local_controller=false;
        g_snap.race_countdown_local_pawn=false;
        g_snap.race_countdown_no_remote=false;
        if(!g_race_dev_channel.load())return;
        __try {
            auto* gs=world ? world->GameState : nullptr;
            if(!gs || !gs->IsA(SDK::AGS_Game_C::StaticClass())) {
                // In the pre-game menu, keep the existing host/standalone configuration path.
                g_snap.race_countdown_editable=wouff::race_countdown_lobby_editable(
                    g_snap.standalone_verified,g_snap.session_gi_valid,g_snap.spawn_without_lobby,g_snap.hosting_online_session);
                return;
            }
            auto* game=static_cast<SDK::AGS_Game_C*>(gs);
            g_current_race_seconds.store(game->InitialCountdown);
            g_race_remaining_seconds.store(game->Timer);
            static wouff::race_countdown_session countdown;
            g_snap.race_countdown_game_authority=game->HasAuthority();
            g_snap.race_countdown_local_controller=controller&&controller->IsLocalPlayerController()&&controller->HasAuthority();
            g_snap.race_countdown_local_pawn=pawn&&pawn->IsLocallyControlled()&&pawn->HasAuthority();
            const auto* driver=world->NetDriver;
            g_snap.race_countdown_no_remote=!driver||(!driver->ServerConnection&&driver->ClientConnections.Num()==0);
            const auto access=wouff::resolve_race_countdown_access(g_snap.race_countdown_game_authority,
                g_snap.race_countdown_local_controller,g_snap.race_countdown_local_pawn,g_snap.active_player_states,
                g_snap.race_countdown_no_remote,g_snap.standalone_verified,g_snap.spawn_without_lobby,
                g_snap.session_gi_valid,g_snap.hosting_online_session);
            g_snap.race_countdown_editable=access.permitted;
            g_snap.race_countdown_training_solo=access.training_solo;
            g_race_training_local.store(access.training_solo);
            const auto update=countdown.observe(world->Index,game->Index,g_snap.race_countdown_game_authority,
                static_cast<int>(game->Selected_Game_Mode)==5,access.permitted,game->CharactersAreAttached,
                game->IsRaceScoreFinalised,game->InitialCountdown,game->Timer,section_on(section_id::race)?g_requested_race_seconds.load():0,access.training_solo,game->GameBegun);
            if(update.set_initial)game->InitialCountdown=update.initial;
            if(update.set_remaining){game->SetTimer(update.remaining);g_race_remaining_seconds.store(game->Timer);}
            if(update.set_initial||update.set_remaining)g_current_race_seconds.store(update.initial);
            g_race_timer_status.store(update.status);
        } __except(EXCEPTION_EXECUTE_HANDLER){g_race_timer_status.store(-1);}
    }

static wouff::telemetry_vec copy_vec(const SDK::FVector& v) noexcept { return {v.X,v.Y,v.Z}; }
    static void collect_calibration_details(SDK::UWorld* world,SDK::ABP_Character_C* p,wouff::character_sample* s) noexcept {
        __try {
            if(!world||!p||!p->Sphere||!p->Capsule)return;
            s->world_dt_s=SDK::UGameplayStatics::GetWorldDeltaSeconds(world);
            s->sphere_mass_kg=p->Sphere->GetMass();s->capsule_mass_kg=p->Capsule->GetMass();
            s->sphere_location=copy_vec(p->Sphere->K2_GetComponentLocation());
            s->capsule_location=copy_vec(p->Capsule->K2_GetComponentLocation());
            s->sphere_angular_deg_s=copy_vec(p->Sphere->GetPhysicsAngularVelocityInDegrees(SDK::FName{}));
            s->physics_details_valid=wouff::valid_calibration_details(*s);
        } __except(EXCEPTION_EXECUTE_HANDLER){s->physics_details_valid=false;}
    }
    static void read_race_collision_component(SDK::UPrimitiveComponent* component,wouff::collision_component_sample* result) noexcept {
        __try {
            if(!component)return;
            const auto& body=component->BodyInstance;
            const int channel=static_cast<int>(body.ObjectType),enabled=static_cast<int>(body.CollisionEnabled);
            if(channel<0||channel>=32||enabled<0||enabled>=6)return;
            const auto& responses=body.CollisionResponses.ResponseToChannels;
            static_assert(sizeof(responses)==32,"Unexpected collision response layout");
            // Read verified generated data, never change the body's channel or collision response here.
            const auto* bytes=reinterpret_cast<const unsigned char*>(&responses);
            std::uint32_t blocks=0,overlaps=0;
            for(unsigned k=0;k<32;++k){
                if(bytes[k]>2)return;
                if(bytes[k]==2)blocks|=(std::uint32_t{1}<<k);
                else if(bytes[k]==1)overlaps|=(std::uint32_t{1}<<k);
            }
            *result={channel,enabled,blocks,overlaps,true,component->IsSimulatingPhysics(SDK::FName{})};
        } __except(EXCEPTION_EXECUTE_HANDLER){*result={};}
    }
    static void collect_network_details(SDK::ABP_Character_C* p,wouff::character_sample* s) noexcept {
        __try {
            s->local_authority=p->HasAuthority();s->native_teleporting=p->IsTeleporting;
            s->recently_teleported=p->IsRecentlyTeleported;s->in_moving_object=p->InMovingObject;
            s->server_location=copy_vec(p->ServerRepLocation);s->resync_location=copy_vec(p->PlayerLocationResync);
            s->client_latency=p->ClientLatency;s->desync_duration=p->DesyncDuration;
            s->hard_snap_xy=p->HardSnapDistanceXY;s->hard_snap_z=p->HardSnapDistanceZ;
            s->hard_snap_z_velocity=p->HardSnapZVelocityDifference;
            const auto finite=[](const wouff::telemetry_vec& v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);};
            if(s->game_mode==5){
                read_race_collision_component(p->Capsule,&s->collision[0]);
                read_race_collision_component(p->Sphere,&s->collision[1]);
                read_race_collision_component(p->TeamCollisionCapsule,&s->collision[2]);
                read_race_collision_component(p->FakePawnCollision,&s->collision[3]);
            }
            s->network_details_valid=finite(s->server_location)&&finite(s->resync_location)&&
                std::isfinite(s->client_latency)&&std::isfinite(s->desync_duration)&&std::isfinite(s->hard_snap_xy)&&
                std::isfinite(s->hard_snap_z)&&std::isfinite(s->hard_snap_z_velocity);
        } __except(EXCEPTION_EXECUTE_HANDLER){s->network_details_valid=false;}
    }
    static void collect_character_sample(SDK::UWorld* world, wouff::character_sample* s) noexcept
    {
        s->tick = g_tick_calls.load(std::memory_order_relaxed);
        s->elapsed_us = static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
        s->game_mode = g_snap.selected_game_mode; s->players = g_snap.gamestate_player_states;
        __try {
            s->world_index=world ? world->Index : -1;
            auto* p=g_pawn;
            if(!p||!g_snap.pawn_valid||!p->IsLocallyControlled()) return;
            s->pawn_index=p->Index;
            s->ground_component_index=p->PrevGroundedComponentFloor ? p->PrevGroundedComponentFloor->Index : -1;
            s->location=copy_vec(g_snap.pawn_location);
            s->velocity=copy_vec(p->CharacterVelocity);
            s->previous_velocity=copy_vec(p->PreviousVelocity);
            s->acceleration=copy_vec(p->Acceleration);
            s->server_velocity=copy_vec(p->ServerRepVelocity);
            if(p->Capsule) s->capsule_velocity=copy_vec(p->Capsule->GetPhysicsLinearVelocity(SDK::FName{}));
            if(p->Sphere) s->sphere_velocity=copy_vec(p->Sphere->GetPhysicsLinearVelocity(SDK::FName{}));
            s->grounded=p->Grounded;s->grounded_temp=p->GroundedTemp;s->server_grounded=p->ServerRepGrounded;
            s->stopped_grounded=p->HasStoppedGrounded;s->jumping=p->IsJumping;s->jumped=p->hasJumped;
            s->wings=p->HasWings;s->fly=p->FlyMode;s->can_fix_ground=p->CanFixToGround;s->jump_debug=p->InJumpDebug;
            DWORD focus_pid=0;const auto focus=::GetForegroundWindow();
            s->input_focused=focus&&::GetWindowThreadProcessId(focus,&focus_pid)&&focus_pid==::GetCurrentProcessId();
            s->space_down=s->input_focused&&(::GetAsyncKeyState(VK_SPACE)&0x8000)!=0;
            if(g_player_controller&&g_player_controller->IsA(SDK::APC_Game_C::StaticClass())){
                s->native_jump_valid=true;s->native_jump_down=static_cast<SDK::APC_Game_C*>(g_player_controller)->IsPressingJump;
            }
            s->bouncing=p->Bouncing;s->sprinting=p->Sprinting;s->sliding=p->IsSliding;s->on_ice=p->OnIce;
            s->pawn_movement_mode=static_cast<int>(p->Pawn_Movement_Mode);
            s->move_forward=p->MoveForwardAxis;s->move_right=p->MoveRightAxis;
            s->gravity_force=p->GravityForce;s->gravity_error_scale=p->GravityErrorScale;
            s->air_control_shuffle=p->AirControlShuffle;s->move_magnitude=p->MoveMagnitude;
            s->floor_normal=copy_vec(p->FloorNormal);s->lerped_movement_force=copy_vec(p->LerpedMovementForce);
            s->jump_force=p->JumpForce;s->jump_time=p->JumpTime;s->jump_height=p->JumpHeight;
            s->walkable_slope=p->MaxWalkableSlope;s->speed=p->Speed;s->valid=true;
            if(g_character_calibration_enabled.load(std::memory_order_relaxed)){collect_calibration_details(world,p,s);collect_network_details(p,s);}
        } __except(EXCEPTION_EXECUTE_HANDLER) { s->valid=false; }
    }


    static bool try_ghost_player_name(SDK::ABP_Character_C* pawn,char* out,int capacity) noexcept {
        __try {
            if(!pawn||!pawn->PlayerState||capacity<2)return false;
            const auto& text=pawn->PlayerState->PlayerNamePrivate;
            if(text.Num()<2||text.Num()>128||!text.CStr())return false;
            const int n=::WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text.CStr(),text.Num()-1,out,capacity-1,nullptr,nullptr);
            if(n<=0)return false;out[n]=0;return true;
        }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
    static bool try_map_floor(SDK::AGS_Game_C* game,double* floor) noexcept {
        static SDK::AGS_Game_C* cached_game=nullptr;
        static uint64_t cached_tick=~uint64_t{0};
        static double cached_z=0.;static bool cached_valid=false;
        const auto tick=g_tick_calls.load(std::memory_order_relaxed);
        if(cached_game==game&&cached_tick==tick){if(cached_valid)*floor=cached_z;return cached_valid;}
        cached_game=game;cached_tick=tick;cached_valid=false;
        __try {
            if(!game||!game->MapLowestHeight)return false;
            const auto z=game->MapLowestHeight->K2_GetActorLocation().Z;
            if(!std::isfinite(z)||std::abs(z)>1e8)return false;
            cached_z=z;cached_valid=true;*floor=z;return true;
        }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }

    // Observe the actual native run, even if the Practice Timer and Coordinates
    // overlays are hidden. The Discord worker never dereferences game objects.
    static void snapshot_discord_presence(SDK::UWorld* world,SDK::AGS_Game_C* game,
            SDK::ABP_Character_C* pawn,int attempt_identity,bool manual_teleport,bool preserve_run=false){
        static wouff::discord_run_tracker tracker;
        static int map_epoch=-1;
        static std::string map;
        static std::optional<double> floor;
        static uint64_t next_floor=0;
        const auto now=::GetTickCount64();
        wouff::discord_run_sample sample;
        sample.unix_seconds=static_cast<int64_t>(std::time(nullptr));
        bool menu=false;
        if(world&&game&&attempt_identity>=0){
            if(map_epoch!=attempt_identity){map_epoch=attempt_identity;map=world->GetName();floor.reset();next_floor=0;}
            sample.world=attempt_identity;
            sample.map=game->InMod?std::string_view("Workshop"):std::string_view(map);
            sample.mode=static_cast<int>(game->Selected_Game_Mode);
            sample.players=g_snap.active_player_states>0?g_snap.active_player_states:
                g_snap.gi_players_in_session>0?g_snap.gi_players_in_session:(g_snap.standalone_verified&&pawn?1:-1);
            sample.seconds=game->Timer;
            sample.resetting=game->IsResetting&&!preserve_run;
            sample.finished=sample.mode==5?game->IsRaceScoreFinalised:(game->bHasPassedEndCinematic||game->EndCinematicAlreadyLaunched);
            sample.live=!sample.finished&&(preserve_run||(!sample.resetting&&game->CharactersAreAttached&&
                (sample.mode==5?sample.seconds>0:(game->GameBegun&&sample.seconds>=0))));
            if(pawn&&pawn->IsLocallyControlled()){
                sample.flying=pawn->FlyMode;sample.teleported=manual_teleport;sample.gameplay_wings=static_cast<bool>(pawn->HasWings);
                if(g_snap.player_height_valid)sample.height=g_snap.player_height_m;
                else{
                    if(now>=next_floor){double z=0.;if(try_map_floor(game,&z))floor=z;else floor.reset();next_floor=now+1000;}
                    if(floor)sample.height=wouff::ghost_height_m(g_snap.pawn_location.Z,*floor);
                }
            }
        }else{
            map_epoch=-1;floor.reset();next_floor=0;
            menu=world&&world->GetName()=="L_MainMenu";
        }
        tracker.update(sample);
        // Retain exact run peak/assist tracking even while Rich Presence is off.
        if(g_discord_choice.load()!=1){g_snap.discord={};return;}
        // Keep peak sampling each game tick; format compact, pointer-free data
        // only at 5 Hz. The IPC worker coalesces/rate limits outgoing updates.
        if(!g_snap.discord.sampled_ms||now-g_snap.discord.sampled_ms>=200||g_snap.discord.main_menu!=menu){
            auto a=tracker.format(sample);
            if(sample.world<0&&!menu)a.details=world?"In lobby":"Loading";
            discord_presence_snapshot next;
            std::snprintf(next.details,sizeof(next.details),"%s",a.details.c_str());
            std::snprintf(next.state,sizeof(next.state),"%s",a.state.c_str());
            next.start=a.start;next.end=a.end;next.sampled_ms=now;next.main_menu=menu;
            g_snap.discord=next;
        }
    }

    // A native visual is a plain Engine SkeletalMeshActor, never a game
    // character, player state or pawn. Opt-in and local session only.
    // The marker is retained on every failure, including unavailable assets.
    static constexpr ImU32 ghost_palette[]={IM_COL32(254,182,76,230),IM_COL32(91,212,237,230),IM_COL32(189,146,255,230),
        IM_COL32(111,224,162,230),IM_COL32(255,118,145,230),IM_COL32(165,189,255,230),IM_COL32(238,231,141,230),
        IM_COL32(73,201,190,230),IM_COL32(240,149,225,230),IM_COL32(191,223,116,230),IM_COL32(255,209,179,230),IM_COL32(130,176,94,230),IM_COL32(64,135,240,230),IM_COL32(232,97,230,230),IM_COL32(240,242,242,230),IM_COL32(237,138,56,230)};
    static_assert(std::size(ghost_palette)==wouff::ghost_default_active);
    static ImU32 ghost_slot_colour(int slot){
        if(slot<0)return ghost_palette[0];
        if(static_cast<size_t>(slot)<std::size(ghost_palette))return ghost_palette[slot];
        // Golden-angle spacing, with two saturation levels for higher slots.
        float r,g,b;const float hue=std::fmod(static_cast<float>(slot)*.61803398875f,1.f);
        ImGui::ColorConvertHSVtoRGB(hue,slot%2?.62f:.78f,slot%3?.95f:.82f,r,g,b);
        return IM_COL32(static_cast<int>(r*255.f),static_cast<int>(g*255.f),static_cast<int>(b*255.f),230);
    }

    struct native_ghost_part {
        SDK::USkeletalMeshComponent* component=nullptr;
        SDK::USkeletalMeshComponent* source=nullptr;
        int index=-1,source_index=-1;
        bool opaque=false;float opacity=-1.f;
    };
    struct native_ghost_slot {
        SDK::ASkeletalMeshActor* actor=nullptr;
        int index=-1;
        SDK::UTextRenderComponent* label=nullptr;int label_index=-1;
        bool label_attempted=false,label_blocked=false;double label_scale=-1.;
        SDK::UAnimationAsset* animation=nullptr;
        ULONGLONG renewed=0;bool blocked=false;float opacity=-1.f;
        double previous_x=0,previous_y=0,previous_z=0,heading=0,pitch=0,zoffset=0,mesh_yaw_offset=0;
        bool opaque=false;float anim_rate=1.f;
        wouff::ghost_motion_state motion{};
        wouff::ghost_animation_continuity continuity{};
        wouff::ghost_anim_kind displayed_motion=wouff::ghost_anim_kind::unknown;
        bool mantle_root_mode_saved=false;SDK::ERootMotionMode mantle_previous_root_mode=SDK::ERootMotionMode::NoRootMotionExtraction;
        ULONGLONG label_last_trace=0;bool label_occluded=false;
        std::array<native_ghost_part,8> parts{};std::size_t part_count=0;
        std::uint64_t previous_ms=0;
    };
    static native_ghost_slot g_native_ghost_slots[wouff::ghost_max_active]{};
    static SDK::UWorld* g_native_ghost_world=nullptr;
    static int g_native_ghost_world_index=-1;
    static SDK::UMaterialInterface* g_native_ghost_material=nullptr;
    static SDK::USkeletalMesh* g_native_ghost_asset=nullptr;
    static SDK::UAnimationAsset* g_native_ghost_idle=nullptr;
    static SDK::UAnimationAsset* g_native_ghost_run=nullptr;
    static SDK::UAnimationAsset* g_native_ghost_air=nullptr;
    static SDK::UAnimationAsset* g_native_ghost_fall=nullptr;
    static std::array<int,wouff::ghost_anim_count> g_native_ghost_anim_scores{};
    static std::array<SDK::UAnimationAsset*,wouff::ghost_anim_count> g_native_ghost_extra{};
    static std::array<SDK::UAnimationAsset*,wouff::ghost_swim_clip_count> g_native_ghost_swim{};
    struct ghost_mantle_segment {SDK::UAnimationAsset* animation=nullptr;float start=0,from=0,to=0,rate=1;int loops=1;};
    struct ghost_mantle_track {std::array<ghost_mantle_segment,8> segments{};int count=0;float length=0;};
    static std::array<ghost_mantle_track,wouff::ghost_anim_count> g_mantle_tracks{};
    static ULONGLONG g_native_ghost_scan_finished=0;
    static int g_native_ghost_scan_passes=0;
    static bool g_native_ghost_assets_checked=false;
    static int g_native_ghost_scan_index=0;
    static SDK::ASkeletalMeshActor* valid_visual_actor(native_ghost_slot& slot){
        if(!slot.actor||slot.index<0)return nullptr;
        auto* obj=SDK::UObject::GObjects->GetByIndex(slot.index);
        if(obj!=slot.actor||!obj->IsA(SDK::ASkeletalMeshActor::StaticClass())||slot.actor->IsActorBeingDestroyed())return nullptr;
        return slot.actor;
    }
    static void remove_visual(native_ghost_slot& slot){
        if(auto* actor=valid_visual_actor(slot)){
            actor->SetActorHiddenInGame(true);
            actor->K2_DestroyActor();
        }
        slot={};
    }
    static bool visual_material_ok(SDK::UMaterialInterface* material){
        if(!material)return false;
        auto* base=material->GetBaseMaterial();
        if(!base||!base->bUsedWithSkeletalMesh||static_cast<int>(base->MaterialDomain)!=0)return false;
        return material->GetBlendMode()==SDK::EBlendMode::BLEND_Translucent;
    }
    static void prepare_visual_assets(SDK::USkeletalMeshComponent* source){
        auto* mesh=source?source->GetSkeletalMeshAsset():nullptr;
        if(!mesh)return;
        if(g_native_ghost_asset!=mesh){
            for(auto& slot:g_native_ghost_slots)remove_visual(slot);
            g_native_ghost_asset=mesh;g_native_ghost_assets_checked=false;g_native_ghost_scan_index=0;
            g_native_ghost_material=nullptr;g_native_ghost_idle=nullptr;g_native_ghost_run=nullptr;g_native_ghost_air=nullptr;g_native_ghost_fall=nullptr;g_native_ghost_anim_scores.fill(0);g_native_ghost_extra.fill(nullptr);g_native_ghost_swim.fill(nullptr);g_mantle_tracks.fill({});g_native_ghost_scan_passes=0;g_ghost_anim_bits.store(0);
        }
        if(g_native_ghost_assets_checked){
            // Locomotion clips may load only after the first actual movement.
            // Re-scan in bounded batches, without throwing away working clips.
            if(g_native_ghost_scan_passes>=4)return;
            if(::GetTickCount64()-g_native_ghost_scan_finished<3500)return;
            g_native_ghost_assets_checked=false;g_native_ghost_scan_index=0;
        }
        // Discover only already-loaded Unreal objects in bounded batches.
        // No asset extraction, package loading or full-table walk at GO.
        auto& objects=*(SDK::UObject::GObjects);
        const auto count=objects.Num();
        if(count<=0||count>3000000)return;
        auto* mat_class=SDK::UMaterial::StaticClass();
        auto* anim_class=SDK::UAnimSequence::StaticClass();
        auto* montage_class=SDK::UAnimMontage::StaticClass();
        const auto end=std::min(count,g_native_ghost_scan_index+1024);
        for(;g_native_ghost_scan_index<end;++g_native_ghost_scan_index){
            auto* obj=objects.GetByIndex(g_native_ghost_scan_index);
            if(!obj)continue;
            if(!g_native_ghost_material&&obj->Class==mat_class&&obj->GetName()=="M_Josh_transparent_001"){
                auto* m=static_cast<SDK::UMaterialInterface*>(obj);
                if(visual_material_ok(m))g_native_ghost_material=m;
            }else if(obj->Class==montage_class){
                // The actual ledge climb is a one-shot montage, not the looped ladder clip.
                auto* montage=static_cast<SDK::UAnimMontage*>(obj);
                const auto kind=wouff::ghost_mantle_kind(obj->GetName());
                if(!wouff::ghost_is_mantle(kind)||montage->Skeleton!=mesh->GetSkeleton())continue;
                const auto index=static_cast<std::size_t>(kind);
                if(g_native_ghost_anim_scores[index]>=2000)continue;
                const auto& tracks=montage->SlotAnimTracks;
                if(tracks.Num()<1||tracks.Num()>16)continue;
                ghost_mantle_track best{};float best_coverage=0.f;
                const float duration=montage->GetPlayLength();
                if(!std::isfinite(duration)||duration<=0.f||duration>60.f)continue;
                for(int t=0;t<tracks.Num();++t){
                    const auto& segments=tracks[t].AnimTrack.AnimSegments;
                    if(segments.Num()<1||segments.Num()>8)continue;
                    ghost_mantle_track candidate{};candidate.length=duration;float coverage=0.f;
                    for(int i=0;i<segments.Num();++i){
                        const auto& segment=segments[i];
                        auto* sequence=segment.AnimReference;
                        if(!sequence||sequence->Class!=anim_class||sequence->Skeleton!=mesh->GetSkeleton())continue;
                        const float start=segment.StartPos,from=segment.AnimStartTime,to=segment.AnimEndTime,rate=segment.AnimPlayRate;
                        if(!std::isfinite(start)||!std::isfinite(from)||!std::isfinite(to)||!std::isfinite(rate)||start<0.f||from<0.f||to<=from||std::abs(rate)<.01f||segment.LoopingCount<1||segment.LoopingCount>16||to>sequence->GetPlayLength()+.05f)continue;
                        candidate.segments[candidate.count++]={sequence,start,from,to,rate,segment.LoopingCount};
                        coverage+=(to-from)/std::abs(rate)*segment.LoopingCount;
                    }
                    if(candidate.count&&coverage>best_coverage){best=candidate;best_coverage=coverage;}
                }
                if(best.count){g_mantle_tracks[index]=best;g_native_ghost_extra[index]=best.segments[0].animation;g_native_ghost_anim_scores[index]=2000;}
            }else if(obj->Class==anim_class){
                auto* anim=static_cast<SDK::UAnimationAsset*>(obj);
                if(anim->Skeleton!=mesh->GetSkeleton())continue;
                const auto name=obj->GetName();
                if(anim->GetPlayLength()<=0.f)continue;
                for(std::size_t i=0;i<wouff::ghost_swim_clip_count;++i)
                    if(name==wouff::ghost_swim_clip_names[i])g_native_ghost_swim[i]=anim;
                SDK::UAnimationAsset** slots[]={&g_native_ghost_idle,&g_native_ghost_run,&g_native_ghost_air,&g_native_ghost_fall};
                for(std::size_t i=0;i<wouff::ghost_anim_count;++i){
                    const auto score=wouff::ghost_animation_score(name,static_cast<wouff::ghost_anim_kind>(i));
                    if(score>g_native_ghost_anim_scores[i]){g_native_ghost_anim_scores[i]=score;if(i<4)*slots[i]=anim;else g_native_ghost_extra[i]=anim;}
                }
            }
        }
        if(g_native_ghost_scan_index>=count){
            g_native_ghost_assets_checked=true;g_native_ghost_scan_finished=::GetTickCount64();++g_native_ghost_scan_passes;
            int bits=(g_native_ghost_idle?1:0)|(g_native_ghost_run?2:0)|(g_native_ghost_air?4:0)|(g_native_ghost_fall?8:0);
            for(std::size_t i=4;i<wouff::ghost_anim_count;++i)if(g_native_ghost_extra[i])bits|=1<<i;
            g_ghost_anim_bits.store(bits);
        }
    }
    static void update_visual_material(SDK::UMeshComponent* component,int colour_slot,float opacity){
        static constexpr SDK::FLinearColor colours[]={{1.f,.65f,.2f,1.f},{.32f,.83f,1.f,1.f},{.74f,.57f,1.f,1.f},{.42f,1.f,.63f,1.f},{1.f,.36f,.51f,1.f},{.64f,.74f,1.f,1.f},{.95f,.91f,.52f,1.f},{.29f,.79f,.75f,1.f},{.94f,.57f,.87f,1.f},{.75f,.88f,.43f,1.f},{1.f,.82f,.7f,1.f},{.51f,.69f,.37f,1.f},{.25f,.53f,.94f,1.f},{.91f,.38f,.9f,1.f},{.94f,.95f,.95f,1.f},{.93f,.54f,.22f,1.f}};
        static_assert(std::size(colours)==wouff::ghost_default_active);
        SDK::FLinearColor tint{};
        if(colour_slot>=0&&static_cast<size_t>(colour_slot)<std::size(colours))tint=colours[colour_slot];
        else{const auto c=ghost_slot_colour(colour_slot);tint.R=(c&255u)/255.f;tint.G=((c>>8)&255u)/255.f;tint.B=((c>>16)&255u)/255.f;}
        tint.A=opacity;
        static const auto tint_name=SDK::UKismetStringLibrary::Conv_StringToName(SDK::FString(L"Tint"));
        static const auto color_name=SDK::UKismetStringLibrary::Conv_StringToName(SDK::FString(L"Color"));
        static const auto opacity_name=SDK::UKismetStringLibrary::Conv_StringToName(SDK::FString(L"Opacity"));
        static const auto alpha_name=SDK::UKismetStringLibrary::Conv_StringToName(SDK::FString(L"Alpha"));
        static const auto opacity_multiplier=SDK::UKismetStringLibrary::Conv_StringToName(SDK::FString(L"OpacityMultiplier"));
        static const auto ghost_opacity=SDK::UKismetStringLibrary::Conv_StringToName(SDK::FString(L"GhostOpacity"));
        static const auto transparency=SDK::UKismetStringLibrary::Conv_StringToName(SDK::FString(L"Transparency"));
        const int count=component->GetNumMaterials();
        for(int i=0;i<count&&i<32;++i){
            auto* material=component->GetMaterial(i);
            if(!material||!material->IsA(SDK::UMaterialInstanceDynamic::StaticClass()))continue;
            auto* mid=static_cast<SDK::UMaterialInstanceDynamic*>(material);
            mid->SetVectorParameterValue(tint_name,tint);mid->SetVectorParameterValue(color_name,tint);
            mid->SetScalarParameterValue(opacity_name,opacity);mid->SetScalarParameterValue(alpha_name,opacity);
            mid->SetScalarParameterValue(opacity_multiplier,opacity);mid->SetScalarParameterValue(ghost_opacity,opacity);
            mid->SetScalarParameterValue(transparency,1.f-opacity);
        }
    }
    template<class MaterialState>
    static bool set_ghost_materials(SDK::UMeshComponent* component,SDK::UMeshComponent* source,MaterialState& slot,int colour_slot,float opacity,bool initialize=false){
        if(!component||!source)return false;
        const int count=component->GetNumMaterials();
        if(count<1||count>32)return false;
        const bool opaque=opacity>=.999f;
        if(initialize||opaque!=slot.opaque){
            if(opaque&&source->GetNumMaterials()!=count)return false;
            for(int i=0;i<count;++i){
                // Original materials are never altered; only assigned to the ghost.
                if(opaque){auto* mat=source->GetMaterial(i);if(!mat)return false;component->SetMaterial(i,mat);}
                else if(!component->CreateDynamicMaterialInstance(i,g_native_ghost_material,SDK::FName{}))return false;
            }
        }
        slot.opaque=opaque;slot.opacity=opacity;
        if(!opaque)update_visual_material(component,colour_slot,opacity);
        return true;
    }
    // The game's AddCloth Blueprint attaches modular skeletal meshes directly
    // to the body and makes them follow its leader pose. Recreate only those
    // cosmetic follower components; never spawn a gameplay character or chain.
    static void attach_ghost_followers(SDK::ASkeletalMeshActor* actor,SDK::USkeletalMeshComponent* body,SDK::USkeletalMeshComponent* source,native_ghost_slot& slot,int colour_slot,float opacity){
        if(!actor||!body||!source)return;
        const auto& children=source->AttachChildren;
        if(children.Num()<0||children.Num()>64)return;
        auto* owner=source->GetOwner();
        auto* cls=SDK::USkeletalMeshComponent::StaticClass();
        for(int i=0;i<children.Num()&&slot.part_count<slot.parts.size();++i){
            auto* child=children[i];
            if(!child||!child->IsA(cls)||!child->IsVisible()||child->GetOwner()!=owner)continue;
            auto* original=static_cast<SDK::USkeletalMeshComponent*>(child);
            if(original->LeaderPoseComponent.Get()!=source||original->GetAttachParent()!=source)continue;
            auto* mesh=original->GetSkeletalMeshAsset();
            if(!mesh||original->GetNumMaterials()<1||original->GetNumMaterials()>32)continue;
            const auto relative=original->GetRelativeTransform();
            auto* raw=actor->AddComponentByClass(cls,true,relative,true);
            if(!raw||!raw->IsA(cls))continue;
            auto* copy=static_cast<SDK::USkeletalMeshComponent*>(raw);
            copy->SetIsReplicated(false);copy->SetGenerateOverlapEvents(false);copy->SetCollisionEnabled(SDK::ECollisionEnabled::NoCollision);
            copy->SetCastShadow(false);copy->SetSkeletalMeshAsset(mesh);
            actor->FinishAddComponent(copy,true,relative);
            copy->SetGenerateOverlapEvents(false);copy->SetCollisionEnabled(SDK::ECollisionEnabled::NoCollision);copy->SetSimulatePhysics(false);
            if(!copy->K2_AttachToComponent(body,original->GetAttachSocketName(),SDK::EAttachmentRule::KeepRelative,SDK::EAttachmentRule::KeepRelative,SDK::EAttachmentRule::KeepRelative,false)){
                copy->K2_DestroyComponent(copy);continue;
            }
            copy->K2_SetRelativeTransform(relative,false,nullptr,true);
            copy->SetLeaderPoseComponent(body,true,false);
            copy->SetComponentTickEnabled(false);
            native_ghost_part part{copy,original,copy->Index,original->Index};
            if(!set_ghost_materials(copy,original,part,colour_slot,opacity,true)){copy->K2_DestroyComponent(copy);continue;}
            if(copy->GetCollisionEnabled()!=SDK::ECollisionEnabled::NoCollision){copy->K2_DestroyComponent(copy);continue;}
            copy->SetVisibility(true,false);copy->SetHiddenInGame(false,false);
            slot.parts[slot.part_count++]=part;
        }
    }
    static SDK::ASkeletalMeshActor* spawn_visual(SDK::UWorld* world,native_ghost_slot& slot,const SDK::FVector& loc,const SDK::FRotator& rot,const SDK::FVector& scale,int colour_slot,SDK::USkeletalMeshComponent* source){
        auto* cls=SDK::ASkeletalMeshActor::StaticClass();
        if(!cls)return nullptr;
        auto* defaults=SDK::ASkeletalMeshActor::GetDefaultObj();
        // Fail closed on any unexpectedly replicating class.
        if(!defaults||defaults->bReplicates)return nullptr;
        const auto transform=SDK::UKismetMathLibrary::MakeTransform(loc,rot,scale);
        auto* raw=SDK::UGameplayStatics::BeginDeferredActorSpawnFromClass(world,cls,transform,
            SDK::ESpawnActorCollisionHandlingMethod::AlwaysSpawn,nullptr,SDK::ESpawnActorScaleMethod::OverrideRootScale);
        if(!raw||raw->Class!=cls)return nullptr;
        auto* actor=static_cast<SDK::ASkeletalMeshActor*>(raw);
        slot.actor=actor;slot.index=actor->Index;
        actor->SetActorHiddenInGame(true);actor->SetReplicates(false);actor->SetReplicateMovement(false);
        actor->SetActorEnableCollision(false);actor->SetActorTickEnabled(false);actor->bShouldDoAnimNotifies=false;
        if(SDK::UGameplayStatics::FinishSpawningActor(actor,transform,SDK::ESpawnActorScaleMethod::OverrideRootScale)!=actor){remove_visual(slot);return nullptr;}
        actor->SetLifeSpan(3.f);
        auto* component=actor->SkeletalMeshComponent;
        if(!component||actor->bReplicates||actor->GetActorEnableCollision()){remove_visual(slot);return nullptr;}
        component->SetIsReplicated(false);component->SetGenerateOverlapEvents(false);component->SetCollisionEnabled(SDK::ECollisionEnabled::NoCollision);
        component->SetSimulatePhysics(false);component->SetCastShadow(false);
        component->SetSkeletalMeshAsset(g_native_ghost_asset);
        component->SetGenerateOverlapEvents(false);component->SetCollisionEnabled(SDK::ECollisionEnabled::NoCollision);
        const auto count=component->GetNumMaterials();
        if(count<1||count>32||component->GetCollisionEnabled()!=SDK::ECollisionEnabled::NoCollision){remove_visual(slot);return nullptr;}
        // A 100% setting assigns original game materials; all translucent
        // parameter changes are applied only to per-ghost material instances.
        if(!set_ghost_materials(component,source,slot,colour_slot,g_ghost_mesh_opacity.load(),true)){remove_visual(slot);return nullptr;}
        component->bEnableUpdateRateOptimizations=false;
        component->VisibilityBasedAnimTickOption=SDK::EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
        component->SetComponentTickEnabled(true);
        component->SetAnimationMode(SDK::EAnimationMode::AnimationSingleNode,true);
        component->PlayAnimation(g_native_ghost_idle,true);slot.animation=g_native_ghost_idle;
        attach_ghost_followers(actor,component,source,slot,colour_slot,slot.opacity);
        actor->SetActorHiddenInGame(false);slot.renewed=::GetTickCount64();return actor;
    }
    // Native world-space text rides the same actor as the 3D ghost. Rendering
    // uses Unreal's current camera, not an earlier screen-space snapshot.
    // The simplified marker path remains available if native text cannot load.
    static bool update_native_ghost_label(SDK::ASkeletalMeshActor* actor,native_ghost_slot& slot,
        const wouff::ghost_marker& marker,const SDK::FVector& scale,double half_height,
        const SDK::FVector& eye,double fov,int viewport_width,SDK::ABP_Character_C* pawn,bool force_screen){
        if(!actor||!actor->SkeletalMeshComponent||slot.label_blocked)return false;
        auto& objects=*(SDK::UObject::GObjects);
        if(slot.label&&objects.GetByIndex(slot.label_index)!=slot.label){slot.label=nullptr;slot.label_blocked=true;return false;}
        if(force_screen){
            if(slot.label&&slot.label->IsVisible())slot.label->SetVisibility(false,false);
            return false;
        }
        if(!slot.label){
            if(slot.label_attempted)return false;
            slot.label_attempted=true;
            auto* cls=SDK::UTextRenderComponent::StaticClass();
            auto* defaults=SDK::UTextRenderComponent::GetDefaultObj();
            if(!cls||!defaults||!defaults->Font||!defaults->TextMaterial||!std::isfinite(scale.Z)||std::abs(scale.Z)<.01)return false;
            const SDK::FVector local{0.,0.,(half_height-slot.zoffset+24.)/scale.Z};
            const auto relative=SDK::UKismetMathLibrary::MakeTransform(local,SDK::FRotator{},SDK::FVector{1.,1.,1.});
            auto* raw=actor->AddComponentByClass(cls,true,relative,true);
            if(!raw||!raw->IsA(cls))return false;
            auto* label=static_cast<SDK::UTextRenderComponent*>(raw);
            label->SetVisibility(false,false);label->SetHiddenInGame(true,false);
            label->SetIsReplicated(false);label->SetGenerateOverlapEvents(false);label->SetCollisionEnabled(SDK::ECollisionEnabled::NoCollision);
            label->SetCastShadow(false);label->SetComponentTickEnabled(false);
            wchar_t name[32]{};std::swprintf(name,std::size(name),marker.scripted?L"TAS ghost %d":L"Ghost %d",marker.slot+1);
            label->SetText(SDK::UKismetTextLibrary::Conv_StringToText(SDK::FString(name)));
            label->SetHorizontalAlignment(SDK::EHorizTextAligment::EHTA_Center);
            label->SetVerticalAlignment(SDK::EVerticalTextAligment::EVRTA_TextCenter);
            const auto c=ghost_slot_colour(marker.slot);SDK::FColor rgb{};
            rgb.R=static_cast<uint8_t>((c>>IM_COL32_R_SHIFT)&255u);rgb.G=static_cast<uint8_t>((c>>IM_COL32_G_SHIFT)&255u);
            rgb.B=static_cast<uint8_t>((c>>IM_COL32_B_SHIFT)&255u);rgb.A=255;
            label->SetTextRenderColor(rgb);label->SetWorldSize(26.f);
            actor->FinishAddComponent(label,true,relative);
            if(!label->K2_AttachToComponent(actor->SkeletalMeshComponent,SDK::FName{},SDK::EAttachmentRule::KeepRelative,
                SDK::EAttachmentRule::KeepRelative,SDK::EAttachmentRule::KeepRelative,false)){
                label->K2_DestroyComponent(label);return false;
            }
            label->SetAbsolute(false,true,true);
            label->SetGenerateOverlapEvents(false);label->SetCollisionEnabled(SDK::ECollisionEnabled::NoCollision);
            if(label->GetCollisionEnabled()!=SDK::ECollisionEnabled::NoCollision||!label->Font||!label->TextMaterial){
                label->K2_DestroyComponent(label);return false;
            }
            slot.label=label;slot.label_index=label->Index;
        }
        auto* label=slot.label;
        const auto origin=label->K2_GetComponentLocation();
        const auto distance=std::hypot(eye.X-origin.X,eye.Y-origin.Y,eye.Z-origin.Z);
        const auto size=wouff::ghost_label_scale(distance,fov,viewport_width);
        if(!size){
            if(label->IsVisible())label->SetVisibility(false,false);
            return false;
        }
        // Native text is depth-tested. Keep the synchronous world-space label
        // in clear sight, and use the screen overlay only when geometry blocks it.
        const auto now=::GetTickCount64();
        if(pawn&&(!slot.label_last_trace||now-slot.label_last_trace>=50)){
            SDK::TArray<SDK::AActor*> ignore{};SDK::FHitResult hit{};
            slot.label_occluded=SDK::UKismetSystemLibrary::LineTraceSingle(pawn,eye,origin,
                SDK::ETraceTypeQuery::TraceTypeQuery1,false,ignore,SDK::EDrawDebugTrace::None,&hit,true,
                SDK::FLinearColor{},SDK::FLinearColor{},0.f)&&hit.bBlockingHit;
            slot.label_last_trace=now;
        }
        if(slot.label_occluded){label->SetVisibility(false,false);return false;}
        const auto billboard=SDK::UKismetMathLibrary::FindLookAtRotation(origin,eye);
        if(!std::isfinite(billboard.Yaw)||!std::isfinite(billboard.Pitch)){
            label->SetVisibility(false,false);return false;
        }
        label->K2_SetWorldRotation(billboard,false,nullptr,true);
        if(slot.label_scale<0.||std::abs(*size-slot.label_scale)>std::max(.03,slot.label_scale*.04)){
            label->SetWorldScale3D(SDK::FVector{*size,*size,*size});slot.label_scale=*size;
        }
        if(!label->IsVisible()){label->SetHiddenInGame(false,false);label->SetVisibility(true,false);}
        return true;
    }
    static bool guarded_update_native_ghost_label(SDK::ASkeletalMeshActor* actor,native_ghost_slot& slot,
        const wouff::ghost_marker& marker,const SDK::FVector& scale,double half_height,
        const SDK::FVector& eye,double fov,int viewport_width,SDK::ABP_Character_C* pawn,bool force_screen) noexcept {
        __try{return update_native_ghost_label(actor,slot,marker,scale,half_height,eye,fov,viewport_width,pawn,force_screen);}
        __except(EXCEPTION_EXECUTE_HANDLER){slot.label_blocked=true;return false;}
    }
    static SDK::UAnimationAsset* ghost_mantle_animation(const wouff::ghost_pose& pose,wouff::ghost_anim_kind kind,float* clip_position){
        if(!wouff::ghost_is_mantle(kind)||!clip_position)return nullptr;
        const auto index=static_cast<std::size_t>(kind);const auto& track=g_mantle_tracks[index];
        const auto phase=pose.mantle_position_ms>=0?static_cast<float>(pose.mantle_position_ms)/1000.f:
            pose.inferred_mantle_progress>=0.f?pose.inferred_mantle_progress*track.length:-1.f;
        if(track.count&&phase>=0.f){
            // Select the native montage segment containing the recorded position.
            const float p=std::clamp(phase,0.f,track.length);const ghost_mantle_segment* chosen=nullptr;
            for(int i=0;i<track.count;++i){const auto& segment=track.segments[i];if(segment.start<=p&&(!chosen||segment.start>chosen->start))chosen=&segment;}
            if(!chosen)chosen=&track.segments[0];
            const float span=chosen->to-chosen->from,travel=std::clamp((p-chosen->start)*std::abs(chosen->rate),0.f,span*chosen->loops);
            const float within=travel>=span*chosen->loops?span:std::fmod(travel,span);
            *clip_position=chosen->rate>0.f?chosen->from+within:chosen->to-within;
            return chosen->animation;
        }
        auto* fallback=g_native_ghost_extra[index];
        if(fallback&&pose.inferred_mantle_progress>=0.f){*clip_position=std::clamp(pose.inferred_mantle_progress,0.f,1.f)*fallback->GetPlayLength();return fallback;}
        return nullptr;
    }
    static bool g_native_visual_cleanup_pending=false; // game-thread only
    static void cleanup_native_visuals_if_needed(){
        if(!g_native_visual_cleanup_pending)return;
        for(auto& slot:g_native_ghost_slots)remove_visual(slot);
        g_native_visual_cleanup_pending=false;
    }
    static void update_native_ghost_visuals(SDK::UWorld* world,SDK::ABP_Character_C* pawn){
        // On level travel do not dereference previous-world objects. Their
        // short lifespan and world teardown own cleanup.
        if(g_native_ghost_world!=world||(world&&g_native_ghost_world_index!=world->Index)){
            for(auto& slot:g_native_ghost_slots)slot={};
            g_native_visual_cleanup_pending=false;
            g_native_ghost_world=world;g_native_ghost_world_index=world?world->Index:-1;
            g_native_ghost_assets_checked=false;g_native_ghost_scan_index=0;g_native_ghost_material=nullptr;g_native_ghost_asset=nullptr;g_mantle_tracks.fill({});
        }
        if(!world)return;
        const bool requested=section_on(section_id::ghosts)&&g_ghost_native_mesh.load();
        const bool wants_visual=g_snap.ghost_status.visible>0||(g_ghost_auto_play_enabled.load()&&g_ghost_pending.load()!=0);
        if(!requested||!wants_visual){
            cleanup_native_visuals_if_needed();
            g_ghost_mesh_status.store(0);return;
        }
        // SoloPlay may use a local authority world without setting either
        // Steam host metadata or SpawnWithoutLobby. This is purely visual;
        // never change the independent Race/teleport authority gates.
        const bool local=pawn&&pawn->IsLocallyControlled();
        const bool permitted=wouff::ghost_visual_session_allowed(local,local&&pawn->HasAuthority(),
            g_snap.standalone_verified,g_snap.spawn_without_lobby,g_snap.session_gi_valid&&g_snap.hosting_online_session);
        // A 3D display preference is not a request to render or scan assets
        // during ordinary play. Prewarm only when playback is requested.
        const bool available=permitted&&pawn&&pawn->SkeletalMesh;
        if(available)prepare_visual_assets(pawn->SkeletalMesh);
        const bool show=available&&g_snap.ghost_status.visible>0;
        if(!show){
            cleanup_native_visuals_if_needed();
            g_ghost_mesh_status.store(!permitted?3:0);return;
        }
        auto* source=pawn->SkeletalMesh;
        if((!g_native_ghost_material&&g_ghost_mesh_opacity.load()<.999f)||!g_native_ghost_idle||!g_native_ghost_asset){
            cleanup_native_visuals_if_needed();
            g_ghost_mesh_status.store(g_native_ghost_assets_checked?2:5);return;
        }
        const auto source_pos=source->K2_GetComponentLocation();
        const auto source_rot=source->K2_GetComponentRotation();
        const auto source_scale=source->K2_GetComponentScale();
        const auto pawn_pos=g_snap.pawn_location;
        const auto dx=source_pos.X-pawn_pos.X,dy=source_pos.Y-pawn_pos.Y,dz=source_pos.Z-pawn_pos.Z;
        if(!std::isfinite(dx)||!std::isfinite(dy)||!std::isfinite(dz)||std::hypot(dx,dy,dz)>400.)return;
        SDK::FVector eye{};double fov=0.;int viewport_width=0,viewport_height=0;
        if(g_player_controller&&g_player_controller->PlayerCameraManager){
            auto* camera=g_player_controller->PlayerCameraManager;
            eye=camera->GetCameraLocation();fov=camera->GetFOVAngle();
            g_player_controller->GetViewportSize(&viewport_width,&viewport_height);
        }
        const double half_height=pawn->Capsule?std::clamp(static_cast<double>(pawn->Capsule->GetScaledCapsuleHalfHeight()),20.,200.):92.5;
        g_native_visual_cleanup_pending=true;
        bool seen[wouff::ghost_max_active]{};
        int displayed=0;std::size_t spawned=0;const auto now=::GetTickCount64();
        for(size_t i=0;i<g_snap.ghost_status.visible&&i<wouff::ghost_max_active;++i){
            const auto& marker=g_snap.ghost_status.ghosts[i];
            if(marker.slot<0||marker.slot>=static_cast<int>(wouff::ghost_max_active))continue;
            const auto& pose=marker.pose;auto& slot=g_native_ghost_slots[marker.slot];seen[marker.slot]=true;
            const bool captured_swim_offset=pose.motion==wouff::ghost_anim_kind::swim&&pose.swim.offset_valid;
            // Do not sample the current player's spring-arm offset for a
            // different player's swim. Reproduce the recorded body origin.
            const auto body_location=[&](double ground_offset) {
                if(captured_swim_offset)return SDK::FVector{pose.x+pose.swim.x,pose.y+pose.swim.y,pose.z+pose.swim.z};
                return SDK::FVector{pose.x,pose.y,pose.z+ground_offset};
            };
            if(slot.blocked)continue;
            auto* actor=valid_visual_actor(slot);
            if(!actor){
                // Avoid a single-frame spike when many skeletal actors and
                // their mesh parts are first spawned. Unspawned slots still
                // have their normal marker and are retried next frame.
                if(g_snap.ghost_status.visible>wouff::ghost_default_active&&spawned>=8)continue;
                ++spawned;slot={};
                slot.heading=marker.body_yaw?pose.yaw:source_rot.Yaw;slot.pitch=marker.body_pitch?pose.pitch:0.;
                slot.zoffset=std::clamp(dz,-200.,200.);
                slot.mesh_yaw_offset=std::remainder(source->RelativeRotation.Yaw,360.);
                slot.previous_x=pose.x;slot.previous_y=pose.y;slot.previous_z=pose.z;slot.previous_ms=pose.elapsed_ms;
                const auto location=body_location(slot.zoffset);
                const SDK::FRotator rotation{slot.pitch,slot.heading,0.};
                actor=spawn_visual(world,slot,location,rotation,source_scale,marker.slot,source);
            }
            if(!actor){slot.blocked=true;continue;}
            if(actor->bReplicates||actor->GetActorEnableCollision()){remove_visual(slot);slot.blocked=true;continue;}
            if(now-slot.renewed>=1000){actor->SetLifeSpan(3.f);slot.renewed=now;}
            const float opacity=g_ghost_mesh_opacity.load();
            if(actor->SkeletalMeshComponent&&opacity!=slot.opacity&&!set_ghost_materials(actor->SkeletalMeshComponent,source,slot,marker.slot,opacity)){remove_visual(slot);slot.blocked=true;continue;}
            for(std::size_t part_index=0;part_index<slot.part_count;++part_index){
                auto& part=slot.parts[part_index];if(!part.component||part.opacity==opacity)continue;
                auto& objects=*(SDK::UObject::GObjects);
                if(objects.GetByIndex(part.index)!=part.component){part.component=nullptr;continue;}
                if(objects.GetByIndex(part.source_index)!=part.source||!set_ghost_materials(part.component,part.source,part,marker.slot,opacity)){
                    part.component->K2_DestroyComponent(part.component);part.component=nullptr;
                }
            }
            if(pose.elapsed_ms>slot.previous_ms){
                const auto dt=(pose.elapsed_ms-slot.previous_ms)/1000.;
                const auto delta_x=pose.x-slot.previous_x,delta_y=pose.y-slot.previous_y;
                const bool cut=pose.cut||std::hypot(delta_x,delta_y,pose.z-slot.previous_z)>std::max(500.,15000.*dt);
                slot.motion.observe(delta_x,delta_y,pose.z-slot.previous_z,dt,cut,pose.motion==wouff::ghost_anim_kind::unknown&&wouff::legacy_near_ladder(g_snap.ghost_map,pose.x,pose.y,pose.z));
                if(cut){
                    if(marker.body_yaw)slot.heading=pose.yaw;
                    if(marker.body_pitch)slot.pitch=pose.pitch;
                }else{
                    slot.heading=marker.body_yaw?wouff::smooth_ghost_yaw(slot.heading,pose.yaw,dt):
                        wouff::legacy_ghost_heading(slot.heading,delta_x,delta_y,dt,slot.mesh_yaw_offset);
                    if(marker.body_pitch)slot.pitch=wouff::smooth_ghost_yaw(slot.pitch,pose.pitch,dt);
                }
            }
            slot.previous_x=pose.x;slot.previous_y=pose.y;slot.previous_z=pose.z;slot.previous_ms=pose.elapsed_ms;
            const auto location=body_location(slot.zoffset);
            const SDK::FRotator rotation{slot.pitch,slot.heading,0.};
            actor->K2_SetActorLocationAndRotation(location,rotation,false,nullptr,true);
            auto* anim=g_native_ghost_idle;
            const auto raw_motion=pose.motion==wouff::ghost_anim_kind::unknown?slot.motion.kind:pose.motion;
            auto native_motion=slot.continuity.resolve(raw_motion,slot.motion.horizontal,slot.motion.vertical,pose.elapsed_ms,pose.cut);
            // Physics IsSliding can remain set while normal ground locomotion
            // is visible. Do not select an arbitrary partial-body slide clip.
            if(native_motion==wouff::ghost_anim_kind::slide&&slot.motion.horizontal>=150.&&std::abs(slot.motion.vertical)<260.)
                native_motion=wouff::ghost_anim_kind::run;
            // Keep a conventional locomotion fallback if the matching clip has
            // not loaded. Never recreate the gameplay pawn or bone poses.
            switch(slot.motion.kind){
                case wouff::ghost_anim_kind::run: if(g_native_ghost_run)anim=g_native_ghost_run;break;
                case wouff::ghost_anim_kind::rise: if(g_native_ghost_air)anim=g_native_ghost_air;else if(g_native_ghost_fall)anim=g_native_ghost_fall;break;
                case wouff::ghost_anim_kind::fall: if(g_native_ghost_fall)anim=g_native_ghost_fall;else if(g_native_ghost_air)anim=g_native_ghost_air;break;
                default:break;
            }
            switch(native_motion){
                case wouff::ghost_anim_kind::idle:anim=g_native_ghost_idle;break;
                case wouff::ghost_anim_kind::run:if(g_native_ghost_run)anim=g_native_ghost_run;break;
                case wouff::ghost_anim_kind::rise:if(g_native_ghost_air)anim=g_native_ghost_air;break;
                case wouff::ghost_anim_kind::fall:if(g_native_ghost_fall)anim=g_native_ghost_fall;break;
                default:{
                    const auto kind=static_cast<unsigned>(native_motion);
                    if(kind<wouff::ghost_anim_count&&g_native_ghost_extra[kind])anim=g_native_ghost_extra[kind];
                    else if((native_motion==wouff::ghost_anim_kind::walk||native_motion==wouff::ghost_anim_kind::sprint)&&g_native_ghost_run)anim=g_native_ghost_run;
                    else if(kind>=4&&kind<wouff::ghost_anim_count&&g_native_ghost_assets_checked&&
                        g_native_ghost_scan_passes<8&&now-g_native_ghost_scan_finished>=5000){
                        g_native_ghost_assets_checked=false;g_native_ghost_scan_index=0;
                    }
                    break;
                }
            }
            if(native_motion==wouff::ghost_anim_kind::swim){
                const auto clip=wouff::select_ghost_swim_clip(pose.swim.state,slot.motion.horizontal,slot.motion.vertical,pose.pitch);
                if(auto* exact=g_native_ghost_swim[static_cast<std::size_t>(clip)])anim=exact;
                else if(pose.swim.state==2&&g_native_ghost_swim[static_cast<std::size_t>(wouff::ghost_swim_clip::underwater_forward)])
                    anim=g_native_ghost_swim[static_cast<std::size_t>(wouff::ghost_swim_clip::underwater_forward)];
            }
            float mantle_position=-1.f;
            auto* phased_mantle=ghost_mantle_animation(pose,native_motion,&mantle_position);
            if(phased_mantle)anim=phased_mantle;
            if(anim&&actor->SkeletalMeshComponent){
                // Play the selected asset through Unreal's single-node animator.
                // Repeated snapshots must not reinitialize or freeze the clip.
                const bool mantle=wouff::ghost_is_mantle(native_motion);
                const bool mantle_clip=mantle&&(phased_mantle||g_native_ghost_extra[static_cast<std::size_t>(native_motion)]==anim);
                auto* component=actor->SkeletalMeshComponent;
                if(anim!=slot.animation||(mantle_clip&&slot.displayed_motion!=native_motion)){
                    component->PlayAnimation(anim,!mantle_clip);
                    // Extract but never apply root motion to the local visual actor:
                    // its world position already comes directly from the recording.
                    if(auto* instance=component->GetAnimInstance()){
                        if(mantle_clip){
                            if(!slot.mantle_root_mode_saved){slot.mantle_previous_root_mode=instance->RootMotionMode;slot.mantle_root_mode_saved=true;}
                            instance->SetRootMotionMode(SDK::ERootMotionMode::IgnoreRootMotion);
                        }else if(slot.mantle_root_mode_saved){
                            instance->SetRootMotionMode(slot.mantle_previous_root_mode);slot.mantle_root_mode_saved=false;
                        }
                    }
                    component->SetPlayRate(1.f);slot.animation=anim;slot.anim_rate=1.f;
                }
                slot.displayed_motion=native_motion;
                if(phased_mantle&&mantle_position>=0.f){
                    if(slot.anim_rate!=0.f){component->SetPlayRate(0.f);slot.anim_rate=0.f;}
                    component->SetPosition(mantle_position,false);
                }else{
                    const float speed_rate=wouff::ghost_is_locomotion(native_motion)?static_cast<float>(std::clamp(slot.motion.horizontal/550.,.6,1.8)):1.f;
                    if(std::abs(speed_rate-slot.anim_rate)>.05f){component->SetPlayRate(speed_rate);slot.anim_rate=speed_rate;}
                }
            }
            const bool force_screen_label=wouff::ghost_needs_screen_label(native_motion,pawn->Swim);
            const bool native_label=guarded_update_native_ghost_label(actor,slot,marker,source_scale,half_height,eye,fov,viewport_width,pawn,force_screen_label);
            for(int j=0;j<g_snap.ghost_projection_count;++j)if(g_snap.ghost_projections[j].slot==marker.slot){
                auto& projection=g_snap.ghost_projections[j];
                projection.native_mesh=true;projection.native_label=native_label;
                if(!native_label&&g_player_controller){
                    const SDK::FVector anchor{pose.x,pose.y,pose.z+half_height+24.};
                    projection.label_anchor_valid=g_player_controller->ProjectWorldLocationToScreen(anchor,&projection.label_anchor,true)&&
                        std::isfinite(projection.label_anchor.X)&&std::isfinite(projection.label_anchor.Y);
                }
                break;
            }
            ++displayed;
        }
        for(size_t i=0;i<wouff::ghost_max_active;++i)if(!seen[i])remove_visual(g_native_ghost_slots[i]);
        g_ghost_mesh_status.store(displayed>0?1:2);
    }
    static void reset_native_ghost_visual_error() noexcept{
        g_ghost_native_mesh.store(false);g_ghost_mesh_status.store(4);g_native_visual_cleanup_pending=false;
        // Do not touch stale native pointers; mesh actors expire automatically.
        for(auto& slot:g_native_ghost_slots)slot={};
        for(int i=0;i<g_snap.ghost_projection_count;++i){g_snap.ghost_projections[i].native_mesh=false;g_snap.ghost_projections[i].native_label=false;}
    }
    static void safe_update_native_ghost_visuals(SDK::UWorld* world,SDK::ABP_Character_C* pawn) noexcept{
        try{update_native_ghost_visuals(world,pawn);}catch(...){reset_native_ghost_visual_error();}
    }
    static void guarded_native_ghost_visuals(SDK::UWorld* world,SDK::ABP_Character_C* pawn) noexcept {
        __try {safe_update_native_ghost_visuals(world,pawn);}
        __except(EXCEPTION_EXECUTE_HANDLER){reset_native_ghost_visual_error();}
    }

    // Practice ghosts are recorded poses only: never create an Unreal pawn,
    // modify collision, replay inputs, add a network participant or alter scores.
    // The game-thread snapshot owns all UObject reads and projection calls.
    static wouff::native_attempt_identity g_native_attempt_identity;
    static void snapshot_practice_ghosts(SDK::UWorld* world,SDK::AGS_Game_C* game,SDK::ABP_Character_C* pawn,
                                         SDK::APlayerController* controller,bool manual_teleport,int attempt_identity,bool preserve_run=false,bool native_rescue_pending=false) {
        try {
            const int queued=g_ghost_command.exchange(0);
            const int command=(master_runtime_suspended()||!section_on(section_id::ghosts))&&(queued==1||queued==2)?0:queued;
            g_snap.ghost_eligible=false;
            g_snap.ghost_map[0]='\0';
            g_snap.ghost_floor_valid=false;g_snap.ghost_race=game&&static_cast<int>(game->Selected_Game_Mode)==5;
            g_snap.ghost_projection_count=0;
            using G=wouff::ghost_state;
            const auto prior=g_snap.ghost_status.state;
            const bool active=prior==G::armed_record||prior==G::armed_play||prior==G::running_record||prior==G::running_play;
            const bool finished=game&&static_cast<int>(game->Selected_Game_Mode)==5&&game->IsRaceScoreFinalised;
            const bool live=world&&game&&(preserve_run||wouff::practice_native_running(static_cast<int>(game->Selected_Game_Mode),game->GameBegun,game->CharactersAreAttached,game->Timer,finished,game->IsResetting));
            g_ghost_native_live.store(live);
            static bool automatic_pending=false;
            const bool profile_ready=!g_ghost_profile_restage.load();
            const bool automatic_record=section_on(section_id::ghosts)&&profile_ready&&g_ghost_auto_record_enabled.load(),automatic_play=section_on(section_id::ghosts)&&profile_ready&&g_ghost_auto_play_enabled.load();
            const int automatic_command=wouff::automatic_ghost_command(automatic_record,automatic_play);
            const bool automatic_enabled=automatic_command!=0;
            if(automatic_pending&&!live&&automatic_enabled&&g_ghost_prearm.pending()!=automatic_command)
                g_ghost_prearm.request(automatic_command,false);
            if(!automatic_enabled&&automatic_pending){g_ghost_prearm.cancel();automatic_pending=false;}
            if(command==1||command==2){g_ghost_prearm.request(command,live);automatic_pending=false;g_ghost_auto.suppress();}
            if(command==4){
                if(g_ghost_session.cancel_recording(g_ghost_discard_attempt.load())){
                    g_ghost_prearm.cancel();automatic_pending=false;g_ghost_auto.suppress();g_ghost_discard_result.store(2);
                }else g_ghost_discard_result.store(-1);
            }
            if(command==3||command==5){g_ghost_prearm.cancel();automatic_pending=false;g_ghost_auto.suppress();if(command==5)g_ghost_session.stop_partial();else g_ghost_session.stop();}
            if(g_ghost_auto.offer(automatic_enabled,live,active,g_ghost_prearm.pending()!=0)&&command==0){
                g_ghost_prearm.request(automatic_command,false);automatic_pending=true;
            }
            g_ghost_pending.store(g_ghost_prearm.pending());g_ghost_missed_start.store(g_ghost_prearm.missed());
            if(!command&&!active&&!g_ghost_prearm.pending()&&!(g_gui&&g_gui->is_open()))return;
            const bool waiting_for_rescue=(preserve_run||native_rescue_pending)&&active;
            if(waiting_for_rescue){
                g_snap.ghost_status=g_ghost_session.hold_native_gap(attempt_identity,game?static_cast<int>(game->Selected_Game_Mode):-1,
                    ::GetTickCount64(),manual_teleport,g_ghost_cancel_on_assist.load());
                if(g_snap.ghost_status.state==G::cancelled){g_ghost_prearm.cancel();automatic_pending=false;g_ghost_auto.suppress();g_ghost_pending.store(0);return;}
                if(!pawn||!controller)return;
            }
            const auto now=::GetTickCount64();
            static SDK::ABP_Character_C* pose_pawn=nullptr;
            static SDK::UWorld* pose_world=nullptr;
            static int pose_attempt=-1;
            static bool pose_yaw=false,pose_pitch=false;
            static wouff::ghost_pose cached_pose;
            wouff::ghost_context ctx;
            wouff::ghost_pose pose;
            if(world&&game&&pawn&&controller&&pawn->IsLocallyControlled()){
                static SDK::UWorld* cached_world=nullptr;
                static int cached_index=-1;
                static std::string map;
                if(world!=cached_world||attempt_identity!=cached_index){
                    cached_world=world;cached_index=attempt_identity;map=world->GetName();
                }
                ctx.world=attempt_identity;ctx.pawn=pawn->Index;ctx.mode=static_cast<int>(game->Selected_Game_Mode);ctx.native_teleport=pawn->IsRecentlyTeleported;
                auto bounded_id=[](const SDK::FString& value)->std::string{
                    if(value.Num()<0||value.Num()>21)return "Invalid";
                    return value.ToString();
                };
                const auto* gi=world->OwningGameInstance&&world->OwningGameInstance->IsA(SDK::UCustomGI_C::StaticClass())?
                    static_cast<SDK::UCustomGI_C*>(world->OwningGameInstance):nullptr;
                ctx.map=wouff::ghost_map_identity(map,game->InMod,bounded_id(game->SteamUGC_ID),
                    gi&&gi->InMod,gi?bounded_id(gi->UGC_ID):std::string{});
                ctx.build="SDK_27499314";ctx.assisted_fly=pawn->FlyMode;ctx.assisted_teleport=manual_teleport;ctx.cancel_on_assist=g_ghost_cancel_on_assist.load();ctx.has_gameplay_wings=pawn->HasWings;
                const auto where=g_snap.pawn_location;
                const bool capture=prior!=G::running_record||command||waiting_for_rescue||
                    ctx.native_teleport||manual_teleport||pose_pawn!=pawn||pose_world!=world||pose_attempt!=attempt_identity||
                    !pawn->SkeletalMesh||g_ghost_session.pose_capture_due(now);
                if(capture){
                double yaw=0,pitch=0;
                if(command||active||g_ghost_prearm.pending()){
                    if(pawn->SkeletalMesh){const auto body=pawn->SkeletalMesh->K2_GetComponentRotation();yaw=body.Yaw;pitch=body.Pitch;ctx.body_yaw=std::isfinite(yaw);ctx.body_pitch=ctx.body_yaw&&std::isfinite(pitch);}
                    if(!ctx.body_yaw)yaw=pawn->K2_GetActorRotation().Yaw;
                }
                pose={0,where.X,where.Y,where.Z,std::remainder(yaw,360.),false,ctx.body_pitch?std::remainder(pitch,360.):0.};
                if(ctx.body_pitch&&(active||g_ghost_prearm.pending())){
                    wouff::ghost_native_motion movement{};
                    if(pawn->MantleTimeline&&pawn->MantleTimeline->IsPlaying()){
                        if(auto* montage=pawn->Mantle_Params.AnimMontage_24_3C1AEF894F90C77357FC01B1216DD889){
                            movement.mantle=wouff::ghost_mantle_kind(montage->GetName());
                            if(wouff::ghost_is_mantle(movement.mantle)&&pawn->SkeletalMesh){
                                auto* instance=pawn->SkeletalMesh->GetAnimInstance();
                                if(instance&&instance->Montage_IsPlaying(montage)){
                                    const float position=instance->Montage_GetPosition(montage);
                                    if(std::isfinite(position)&&position>=0.f&&position<=60.f)pose.mantle_position_ms=static_cast<int>(std::lround(position*1000.f));
                                }
                            }
                        }
                    }
                    movement.climbing=pawn->Climbing;movement.swimming=pawn->Swim;movement.pulling=pawn->bPull;
                    movement.swinging=pawn->Balancier;movement.bouncing=pawn->Bouncing;movement.sliding=pawn->IsSliding;
                    movement.looking=pawn->Look_Around;movement.zipline=pawn->CurrentTyrolienne!=nullptr;
                    movement.grounded=pawn->Grounded;movement.moving=pawn->IsMoving;movement.jumping=pawn->IsJumping;
                    movement.sprinting=pawn->Sprinting;movement.speed=pawn->Speed;
                    pose.motion=wouff::classify_native_motion(movement,pawn->CharacterVelocity.Z);
                    if(pose.motion==wouff::ghost_anim_kind::swim&&pawn->SkeletalMesh){
                        const auto mesh_origin=pawn->SkeletalMesh->K2_GetComponentLocation();
                        pose.swim=wouff::capture_ghost_swim_visual(pawn->OnWaterSurface,mesh_origin.X-where.X,mesh_origin.Y-where.Y,mesh_origin.Z-where.Z);
                    }
                }
                cached_pose=pose;pose_yaw=ctx.body_yaw;pose_pitch=ctx.body_pitch;
                pose_pawn=pawn;pose_world=world;pose_attempt=attempt_identity;
                }else{
                    pose=cached_pose;pose.x=where.X;pose.y=where.Y;pose.z=where.Z;
                    ctx.body_yaw=pose_yaw;ctx.body_pitch=pose_pitch;
                }
                ctx.allowed=ctx.mode>=0&&ctx.mode<=5&&wouff::valid_ghost_token(ctx.map)&&wouff::valid_ghost_pose(pose);
                g_snap.ghost_eligible=ctx.allowed;
                if(ctx.allowed){
                    std::snprintf(g_snap.ghost_map,sizeof(g_snap.ghost_map),"%s",ctx.map.c_str());
                    double floor=0;
                    if(try_map_floor(game,&floor)){ctx.floor_cm=floor;g_snap.ghost_floor_valid=true;g_snap.ghost_floor_cm=floor;}
                }
            }
            if(ctx.cancel_on_assist&&(ctx.assisted_fly||ctx.assisted_teleport)&&
               (prior==G::running_record||prior==G::armed_record)){
                g_ghost_prearm.cancel();automatic_pending=false;g_ghost_session.cancel();
                g_ghost_pending.store(0);g_snap.ghost_status=g_ghost_session.status();return;
            }
            // A normal run boundary must save the valid prefix before a new context
            // is sampled. Explicit Cancel/teleport/Fly and invalid pose gaps remain cancellations.
            if(active&&!waiting_for_rescue&&(finished||!live||!ctx.allowed||g_ghost_session.context_changed(ctx))){
                g_ghost_session.stop();g_snap.ghost_status=g_ghost_session.status();
                // Finalize before offering the next attempt. A fast same-map
                // reload can expose only one waiting snapshot before GO.
                if(!live&&command==0&&g_ghost_auto.offer(automatic_enabled,false,false,g_ghost_prearm.pending()!=0)){
                    g_ghost_prearm.request(automatic_command,false);automatic_pending=true;
                }
                g_ghost_pending.store(g_ghost_prearm.pending());g_ghost_missed_start.store(g_ghost_prearm.missed());
                return;
            }
            const int begin=waiting_for_rescue?0:g_ghost_prearm.observe(live,ctx.allowed,now);
            g_ghost_pending.store(g_ghost_prearm.pending());g_ghost_missed_start.store(g_ghost_prearm.missed());
            if(begin){
                const bool from_automatic=automatic_pending;automatic_pending=false;
                char nickname[97]{};
                if(try_ghost_player_name(pawn,nickname,sizeof(nickname))&&wouff::valid_ghost_player(nickname))ctx.player=nickname;
                const auto wall=std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::system_clock::now().time_since_epoch()).count();
                static unsigned serial=0;
                const std::string label=std::string(ctx.mode==5?"RACE_Run_":"Run_")+std::to_string(wall)+"_"+std::to_string(++serial);
                // Recording and playback are independent. If auto-record is on,
                // an explicit Play request records too; selecting ghosts never
                // disables the opt-in recording.
                const auto intent=from_automatic?wouff::automatic_ghost_intent(automatic_record,automatic_play):wouff::resolve_ghost_intent(begin,automatic_record,automatic_play);
                g_ghost_session.arm(ctx,intent.record,label,intent.play);
            }
            if(!ctx.allowed||!live){g_snap.ghost_status=g_ghost_session.status();return;}
            if(!waiting_for_rescue)g_snap.ghost_status=g_ghost_session.step(ctx,pose,now,begin!=0,false,wouff::ghost_playback_limit(g_ghost_playback_limit.load()));
            if(!g_snap.ghost_status.visible)return;
            const double map_floor=g_snap.ghost_floor_cm;
            const bool height_valid=g_snap.ghost_floor_valid;
            const double half_height=pawn->Capsule?std::clamp(static_cast<double>(pawn->Capsule->GetScaledCapsuleHalfHeight()),20.,200.):92.5;
            for(size_t i=0;i<g_snap.ghost_status.visible&&i<wouff::ghost_max_active;++i){
                const auto& m=g_snap.ghost_status.ghosts[i];
                auto& p=g_snap.ghost_projections[g_snap.ghost_projection_count++];
                p={};p.slot=m.slot;p.scripted=m.scripted;
                const auto lead=wouff::ghost_player_lead_m(pose.z,m.pose.z);p.lead_valid=lead.has_value();p.lead_m=lead.value_or(0.);
                if(height_valid){const auto height=wouff::ghost_height_m(m.pose.z,map_floor);p.height_valid=height.has_value();p.height_m=height.value_or(0.);}
                const SDK::FVector point{m.pose.x,m.pose.y,m.pose.z};
                p.visible=controller->ProjectWorldLocationToScreen(point,&p.centre,true)&&
                    std::isfinite(p.centre.X)&&std::isfinite(p.centre.Y)&&std::abs(p.centre.X)<1e6&&std::abs(p.centre.Y)<1e6;
                if(p.visible){
                    p.body=controller->ProjectWorldLocationToScreen(SDK::FVector{point.X,point.Y,point.Z+half_height},&p.top,true)&&
                           controller->ProjectWorldLocationToScreen(SDK::FVector{point.X,point.Y,point.Z-half_height},&p.bottom,true)&&
                           std::isfinite(p.top.X)&&std::isfinite(p.top.Y)&&std::isfinite(p.bottom.X)&&std::isfinite(p.bottom.Y)&&
                           std::abs(p.top.Y)<1e6&&std::abs(p.bottom.Y)<1e6;
                }
            }
        } catch(...) {
            g_ghost_session.interrupt();g_snap.ghost_status=g_ghost_session.status();
            g_snap.ghost_projection_count=0;g_snap.ghost_eligible=false;
        }
    }


    static std::filesystem::path split_directory(){return g_file_manager.get_project_file("./practice_splits_timing").get_path();}
    // Source archives remain untouched. Only the new dual-domain directory is written.
    static std::optional<wouff::split_plan> split_saved_plan(const std::string& map){
        if(!wouff::valid_split_map(map))return {};
        try{
            const auto read=[&](const std::filesystem::path& path)->std::optional<wouff::split_plan>{
                if(!hud_regular_file(path)||std::filesystem::file_size(path)>128*1024)return {};
                std::ifstream in(path,std::ios::binary);auto plan=wouff::read_split_plan(in);
                return plan&&plan->map==map?std::move(plan):std::optional<wouff::split_plan>{};
            };
            const auto current=split_directory()/(map+".txt");
            if(::GetFileAttributesW(current.c_str())!=INVALID_FILE_ATTRIBUTES)return read(current);
            auto error=::GetLastError();
            if(error!=ERROR_FILE_NOT_FOUND&&error!=ERROR_PATH_NOT_FOUND)return {};
            const auto old_igt=g_file_manager.get_project_file("./practice_splits_igt").get_path()/(map+".txt");
            const auto old_rta=g_file_manager.get_project_file("./practice_splits").get_path()/(map+".txt");
            if(::GetFileAttributesW(old_igt.c_str())!=INVALID_FILE_ATTRIBUTES){
                auto igt=read(old_igt);
                if(!igt||igt->local_comparisons_only)return igt;
                if(auto legacy=read(old_rta)){
                    auto combined=wouff::migrate_rta_route_to_igt(std::move(*legacy));
                    if(wouff::merge_linked_split_comparisons(combined,*igt))return combined;
                }
                return igt;
            }
            error=::GetLastError();
            if(error!=ERROR_FILE_NOT_FOUND&&error!=ERROR_PATH_NOT_FOUND)return {};
            if(auto legacy=read(old_rta))return wouff::migrate_rta_route_to_igt(std::move(*legacy));
        }catch(...){}
        return {};
    }
    static std::optional<wouff::split_plan> split_map_fallback(const std::string& map){
        if(!wouff::valid_split_map(map))return {};
        try{
        if(auto saved=split_saved_plan(map))return saved;
        // Never silently replace an unreadable saved plan with reference gates.
        for(const auto* folder:{"./practice_splits_timing","./practice_splits_igt","./practice_splits"}){
            const auto path=g_file_manager.get_project_file(folder).get_path()/(map+".txt");
            if(::GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES)return {};
            const auto error=::GetLastError();
            if(error!=ERROR_FILE_NOT_FOUND&&error!=ERROR_PATH_NOT_FOUND)return {};
        }
        if(map=="L_Game02")return wouff::classic_reference_plan();
        if(map=="L_ReturnToHell_P")return wouff::corporate_reference_plan();
        }catch(...){}
        return {};
    }
    static void apply_prepared_split_plan(const std::string& map){
        if(!g_prepared_split_ready.load())return;
        std::lock_guard lock(g_prepared_split_mutex);
        if(!g_prepared_split_plan||g_prepared_split_plan->map!=map)return;
        auto candidate=*g_prepared_split_plan;const auto existing=g_practice_timer.view();
        if(existing.plan.map!=map)return;
        wouff::merge_linked_split_comparisons(candidate,existing.plan);
        if(g_practice_timer.replace_plan_if_unchanged(std::move(candidate),existing.revision,existing.completion_revision)){
            g_prepared_split_plan.reset();g_prepared_split_ready.store(false);
        }
    }
    // Only the native game thread may interrupt an attempt when its world
    // changes. The lobby editor selects the same cache with a revision guard.
    static void ensure_automatic_split_plan(const std::string& map){
        if(!g_practice_timer.matches_map(map)&&!g_practice_timer.select_map(map,split_map_fallback(map),true))return;
        apply_prepared_split_plan(map);
    }

    // Speedrun observes the native game timer and world time; it never
    // writes the GameState clock, Race score, player data or input.
    static void snapshot_practice_timer(SDK::UWorld* world,SDK::AGS_Game_C* game,
            SDK::ABP_Character_C* pawn,SDK::APlayerController* controller,bool discontinuity,int attempt_identity,unsigned manual_tp_count=0,bool preserve_run=false,bool native_rescue_pending=false,bool clock_reset=false){
        try{
            const int action=g_speedrun_action.exchange(0);
            g_snap.split_eligible=false;g_snap.split_map[0]='\0';g_snap.split_native_running=false;g_snap.timer_hud_run_active=false;g_snap.timer_hud_run_finished=false;
            g_master_run_gate.observe(attempt_identity,clock_reset);
            const bool retaining=master_runtime_suspended()&&g_master_run_gate.retain(attempt_identity);
            const bool enabled=section_on(section_id::speedrun)&&(g_speedrun_enabled.load()||(retaining&&g_master_saved.timer));
            const bool splits=section_on(section_id::speedrun)&&g_master_run_gate.allow_splits(attempt_identity)&&(g_speedrun_splits_enabled.load()||(retaining&&g_master_saved.splits));
            const bool autosplit=g_speedrun_autosplit_enabled.load();
            const bool requested_rta=g_speedrun_timing_rta.load(),requested_both=g_save_both_timing_methods.load();
            g_practice_timer.set_timing_preferences(requested_rta,requested_both);
            const bool menu_open=g_gui&&g_gui->is_open();
            // GameState exists before a pawn is possessed; observe the waiting
            // phase there so a fast local race start cannot be missed.
            const bool has_game=world&&game;
            const int mode=has_game?static_cast<int>(game->Selected_Game_Mode):-1;
            const bool race=mode==5;
            const int native_s=has_game&&!race?game->Timer:-1;
            const int countdown_s=has_game&&race?game->Timer:-1;
            const bool resetting=has_game&&game->IsResetting&&!preserve_run;
            const auto prior_timer=g_basic_timer.view();
            const bool finished=has_game&&!resetting&&(race?
                (game->IsRaceScoreFinalised||(countdown_s==0&&game->CharactersAreAttached&&
                    (prior_timer.phase==wouff::basic_timer_phase::running||prior_timer.completed))):
                (game->bHasPassedEndCinematic||game->EndCinematicAlreadyLaunched));
            const bool raw_running=has_game&&wouff::practice_native_running(mode,game->GameBegun,game->CharactersAreAttached,game->Timer,finished,resetting);
            const bool native_running=has_game&&(raw_running||preserve_run);
            g_snap.split_native_running=native_running&&!finished;
            g_snap.timer_hud_run_active=native_running&&!finished;
            g_master_retaining_timer.store(retaining&&g_snap.timer_hud_run_active);
            if(clock_reset)g_run_assist_counter={};
            g_snap.run_assists=g_run_assist_counter.observe(attempt_identity,g_snap.timer_hud_run_active,
                pawn&&pawn->IsLocallyControlled()?std::optional<bool>{pawn->FlyMode}:std::nullopt,manual_tp_count,finished);
            const auto now=::GetTickCount64();
            // The normal native start is begun + attached, even while Timer is
            // still zero. Race starts when its positive countdown is live.
            const bool real_begun=has_game&&(preserve_run||(!resetting&&game->CharactersAreAttached&&
                (race?countdown_s>0:game->GameBegun)));
            const auto real_elapsed=g_real_timer.observe(has_game?attempt_identity:-1,real_begun,finished,resetting||clock_reset,now);
            // 1 is the existing Page Up start/split (or stopwatch toggle),
            // 4 explicit Stop, 5 explicit Start, 6 explicit Split.
            const bool split_action=splits&&(action==6||(action==1&&g_basic_timer.view().phase==wouff::basic_timer_phase::running));
            const double world_seconds=enabled&&has_game?SDK::UGameplayStatics::GetTimeSeconds(world):0.;
            const int race_initial=has_game&&race?game->InitialCountdown:-1;
            const bool started=g_basic_timer.observe(enabled,has_game?attempt_identity:-1,native_running,
                finished,native_s,world_seconds,split_action?0:action,countdown_s,resetting||clock_reset,race_initial);
            g_basic_timer.observe_timing_preferences(requested_rta,requested_both,real_elapsed,started,prior_timer.phase==wouff::basic_timer_phase::running);
            const auto attempt_rta=g_basic_timer.view().rta_elapsed_ms;
            if(finished&&prior_timer.phase==wouff::basic_timer_phase::running&&
                g_basic_timer.view().phase==wouff::basic_timer_phase::stopped&&action!=2&&action!=3&&action!=4)
                g_basic_timer.finish_at(g_basic_timer.view().elapsed_ms,attempt_rta);
            g_snap.basic_timer=g_basic_timer.view();g_snap.basic_timer_sample_ms=now;
            g_snap.timer_hud_run_finished=finished&&g_snap.basic_timer.completed;
            const auto split_clock=g_snap.basic_timer.elapsed_ms+1; // logical origin is 1, elapsed is always native IGT
            if(!enabled&&!menu_open){g_practice_timer.cancel();return;}
            wouff::split_context ctx;
            if(world&&game&&pawn&&controller&&pawn->IsLocallyControlled()){
                static SDK::UWorld* world_cache=nullptr;
                static int world_index=-1;
                static std::string map;
                if(world!=world_cache||attempt_identity!=world_index){
                    world_cache=world;world_index=attempt_identity;map=world->GetName();
                }
                ctx.world=attempt_identity;ctx.pawn=pawn->Index;ctx.mode=static_cast<int>(game->Selected_Game_Mode);ctx.map=map;
                if(ctx.mode>=0&&ctx.mode<5)ctx.observed_igt_s=game->Timer;
                const auto where=g_snap.pawn_location;
                ctx.position={where.X,where.Y,where.Z};
                ctx.end_passed=game->bHasPassedEndCinematic;ctx.end_launched=game->EndCinematicAlreadyLaunched;
                ctx.allowed=!pawn->FlyMode&&ctx.mode>=0&&ctx.mode<=5&&wouff::valid_split_map(map)&&wouff::valid_split_point(ctx.position);
                if(wouff::valid_split_map(map))std::snprintf(g_snap.split_map,sizeof(g_snap.split_map),"%s",map.c_str());
                g_snap.split_eligible=ctx.allowed;
            }
            static bool pending_start=false;
            if(!enabled||!splits){pending_start=false;g_practice_timer.cancel();return;}
            if(ctx.allowed&&native_running)ensure_automatic_split_plan(ctx.map);
            if(action==3||action==2){pending_start=false;g_practice_timer.reset();return;}
            if(action==4){pending_start=false;g_practice_timer.cancel();return;}
            if(g_snap.run_assists.assisted()||clock_reset){pending_start=false;g_practice_timer.cancel();return;}
            // Do not advance gates across a temporary rescue detachment or
            // unconfirmed explicit request. Failed/no-op requests are not assists.
            if(preserve_run||native_rescue_pending)return;
            // Never award a clean PB when a retained attempt loses its verified sample.
            if(retaining&&((!has_game||attempt_identity<0)||(native_running&&(!ctx.allowed||discontinuity)))){
                g_master_run_gate.skip_splits_attempt=g_master_run_gate.retained_attempt;
                pending_start=false;g_practice_timer.cancel();return;
            }
            if(started&&!discontinuity){g_practice_timer.reset();pending_start=true;}
            if(discontinuity||!native_running||finished)pending_start=false;
            if(pending_start&&ctx.allowed){
                if(g_practice_timer.start_from_native(ctx,split_clock,g_snap.basic_timer.elapsed_ms,now,attempt_rta,g_snap.basic_timer.timing_rta,g_snap.basic_timer.save_both_timing_methods))pending_start=false;
            }
            if(!native_running||finished){
                if(ctx.allowed&&game&&!resetting){
                    // Preserve a positional final gate when its crossing and
                    // the native finish arrive together on the classic map.
                    if(finished&&native_running&&ctx.map=="L_Game02"&&g_practice_timer.state()==wouff::split_state::running)
                        g_practice_timer.observe(ctx,split_clock,false,split_action&&!started,discontinuity,autosplit,now,attempt_rta);
                    else
                        g_practice_timer.observe_native_finish(ctx,split_clock,discontinuity,autosplit,now,attempt_rta);
                    if(const auto elapsed=g_practice_timer.completed_elapsed()){
                        g_basic_timer.finish_at(*elapsed,attempt_rta);g_snap.basic_timer=g_basic_timer.view();
                        g_snap.timer_hud_run_finished=finished&&g_snap.basic_timer.completed;
                    }else g_practice_timer.cancel();
                }else g_practice_timer.cancel();
                return;
            }
            if(split_action&&!started)pending_start=false;
            if(g_basic_timer.view().phase!=wouff::basic_timer_phase::running){g_practice_timer.cancel();return;}
            // A manual restart also uses the current native elapsed time,
            // not a second stopwatch with an arbitrary zero point.
            if(split_action&&!started&&ctx.allowed&&!discontinuity&&g_practice_timer.state()!=wouff::split_state::running){
                g_practice_timer.start_from_native(ctx,split_clock,g_snap.basic_timer.elapsed_ms,now,attempt_rta,g_snap.basic_timer.timing_rta,g_snap.basic_timer.save_both_timing_methods);
            }else g_practice_timer.observe(ctx,split_clock,false,split_action&&!started,discontinuity,autosplit,now,attempt_rta);
            if(const auto elapsed=g_practice_timer.completed_elapsed()){
                g_basic_timer.finish_at(*elapsed,attempt_rta);g_snap.basic_timer=g_basic_timer.view();
                g_snap.timer_hud_run_finished=finished&&g_snap.basic_timer.completed;
            }
        }catch(...){
            if(master_runtime_suspended()&&g_master_run_gate.retained_attempt>=0)
                g_master_run_gate.skip_splits_attempt=g_master_run_gate.retained_attempt;
            g_practice_timer.cancel();g_snap.split_eligible=false;g_snap.split_map[0]='\0';g_snap.split_native_running=false;g_snap.timer_hud_run_active=false;g_snap.timer_hud_run_finished=false;
        }
    }

    static wouff::session_master_flags capture_master_flags(){
        wouff::session_master_flags s{};
        for(const auto& f:wouff::features)if(wouff::feature_registry::configured(f.id))s.features|=1u<<static_cast<unsigned>(f.id);
        s.input=g_input_overlay_requested.load();s.minimap=g_race_height_enabled.load();
        s.timer=g_speedrun_enabled.load();s.splits=g_speedrun_splits_enabled.load();
        s.record=g_ghost_auto_record_enabled.load();s.play=g_ghost_auto_play_enabled.load();
        s.ghost_mesh=g_ghost_native_mesh.load();s.ghost_height=g_ghost_height_hud.load();s.ghost_cards=g_ghost_race_cards.load();
        s.calibration=g_character_calibration_enabled.load();s.race_seconds=g_requested_race_seconds.load();
        s.reset=native_full_reset::behavior();s.discord=g_discord_choice.load();return s;
    }
    static void apply_master_flags(const wouff::session_master_flags& s){
        // Only runtime gates; never touch hotkeys, named profiles, startup preference or saved options.
        g_wouff_fly_mode_state.store(false);
        for(const auto& f:wouff::features)wouff::feature_registry::set(f.id,(s.features&(1u<<static_cast<unsigned>(f.id)))!=0);
        g_input_overlay_requested.store(s.input);g_race_height_enabled.store(s.minimap);
        g_speedrun_enabled.store(s.timer);g_speedrun_splits_enabled.store(s.splits);
        g_ghost_auto_record_enabled.store(s.record);g_ghost_auto_play_enabled.store(s.play);
        g_ghost_native_mesh.store(s.ghost_mesh);g_ghost_height_hud.store(s.ghost_height);g_ghost_race_cards.store(s.ghost_cards);
        g_character_calibration_enabled.store(s.calibration);g_requested_race_seconds.store(s.race_seconds);
        native_full_reset::set_behavior(s.reset);g_discord_choice.store(s.discord);
        g_input_wheel_up_until.store(0);g_input_wheel_down_until.store(0);g_mouse_raw_x.store(0);g_mouse_raw_y.store(0);g_mouse_raw_last.store(0);
    }
    static bool g_mod_camera_owned=false;
    static SDK::UWorld* g_mod_camera_world=nullptr;
    static int g_mod_camera_exit_retry=0;
    static bool master_camera_active(SDK::APlayerController* pc) noexcept{
        __try{
            if(!pc)return false;
            if(pc->IsA(SDK::ADebugCameraController::StaticClass()))return true;
            auto* manager=pc->CheatManager;
            // A cached debug controller can remain after exit. Only its active Player blocks.
            return manager&&manager->DebugCameraControllerRef&&manager->DebugCameraControllerRef->Player!=nullptr;
        }__except(EXCEPTION_EXECUTE_HANDLER){return true;} // uncertain: refuse, never disturb the run snapshot
    }
    static bool exit_master_camera(SDK::APlayerController* pc) noexcept{
        __try{
            if(!pc)return false;
            if(pc->IsA(SDK::ADebugCameraController::StaticClass())){
                auto* debug=static_cast<SDK::ADebugCameraController*>(pc);
                pc=debug->OriginalControllerRef;
                if(!pc||!pc->CheatManager||pc->CheatManager->DebugCameraControllerRef!=debug)return false;
            }
            auto* manager=pc->CheatManager;
            if(!manager||!manager->DebugCameraControllerRef||!manager->DebugCameraControllerRef->Player)return false;
            manager->DisableDebugCamera();return true;
        }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
    static void resolve_master_request(SDK::UWorld* world,SDK::AGS_Game_C* game,
            SDK::APlayerController* pc,SDK::ABP_Character_C* pawn,int attempt_identity) {
        using B=wouff::session_master_block;using G=wouff::ghost_state;
        const int request=g_master_mode.load(std::memory_order_acquire);
        const int section_request=g_section_request.load(std::memory_order_acquire);
        if(request!=1&&request!=3&&!section_request&&!(g_gui&&g_gui->is_open()))return;
        wouff::session_master_context context;
        context.verified_lobby=world&&pc&&pc->IsLocalPlayerController()&&
            ((world->AuthorityGameMode&&world->AuthorityGameMode->IsA(SDK::AGM_MainMenu_C::StaticClass())&&pc->IsA(SDK::APC_MainMenu_C::StaticClass()))||
             (game&&!game->GameBegun&&!game->CharactersAreAttached&&!game->IsResetting));
        context.active_run=g_ghost_native_live.load()||g_snap.split_native_running||
            (game&&(game->GameBegun||game->CharactersAreAttached))||
            g_snap.basic_timer.phase==wouff::basic_timer_phase::running;
        if(request==1||request==3||(g_speedrun_splits_enabled.load()&&g_gui&&g_gui->is_open()))
            context.active_run=context.active_run||g_practice_timer.state()==wouff::split_state::running;
        context.fly=g_wouff_fly_mode_state.load()||(pawn&&pawn->FlyMode)||g_fly_runtime_status.load()==1||g_fly_runtime_status.load()==5;
        context.camera=master_camera_active(pc);
        if(world!=g_mod_camera_world||!context.camera){g_mod_camera_owned=false;g_mod_camera_exit_retry=0;}
        if(request==1&&context.camera&&g_mod_camera_owned&&world==g_mod_camera_world){
            if(g_mod_camera_exit_retry<=0){(void)exit_master_camera(pc);g_mod_camera_exit_retry=15;}else --g_mod_camera_exit_retry;
        }
        const auto ghost=g_snap.ghost_status.state;
        context.recording=ghost==G::running_record||ghost==G::running_play||
            g_character_telemetry.running()||g_character_capture_state.load()!=0;
        context.resetting=native_full_reset::busy()||(game&&game->IsResetting);
        context.pending=g_freecam_request.load()||g_speedrun_action.load()!=0||g_ghost_command.load()!=0||
            g_rescue_preview_request.load()!=0||g_repeat_checkpoint_request.load()||g_ghost_profile_restage.load()||native_full_reset::native_rescue_pending()||g_teleports.has_pending();
        // A custom countdown already written into this lobby cannot be called
        // fully disabled before the original value is verified; return to main menu.
        context.race_countdown=game&&static_cast<int>(game->Selected_Game_Mode)==5&&g_current_race_seconds.load()!=1800;
        const bool owned_fly=g_wouff_fly_mode_state.load()||g_fly_runtime_status.load()==1||g_fly_runtime_status.load()==5;
        if(request==1)g_wouff_fly_mode_state.store(false);
        const auto master_reason=wouff::session_master_transition_permission(world&&pc&&pc->IsLocalPlayerController(),request==3,context.resetting,context.pending,owned_fly,context.camera);
        g_master_block.store(static_cast<int>(master_reason),std::memory_order_release);
        const wouff::session_section_context section_context{context,
            context.active_run&&world&&game&&pc&&pawn&&pc->IsLocalPlayerController()&&pawn->IsLocallyControlled(),
            g_character_telemetry.running()||g_character_capture_state.load()!=0,
            g_teleports.has_pending(),ghost==G::running_record,
            g_snap.basic_timer.phase==wouff::basic_timer_phase::running||g_practice_timer.state()==wouff::split_state::running,
            g_snap.race_countdown_editable};
        for(unsigned n=0;n<g_section_blocks.size();++n){const auto section=static_cast<section_id>(n);
            g_section_blocks[n].store(static_cast<int>(wouff::session_section_permission(section,!section_on(section),section_context)),std::memory_order_release);}
        if(section_request){
            const auto section=static_cast<section_id>(std::abs(section_request)-1);
            const bool enabling=section_request>0;
            const auto section_reason=wouff::session_section_permission(section,enabling,section_context);
            if((section==section_id::race&&!g_race_dev_channel.load())||request!=0||section_reason!=B::none){g_section_rejected.store(static_cast<int>(section_reason!=B::none?section_reason:B::pending_action));}
            else{
                const bool on=section_request>0;
                wouff::session_sections::set_enabled(section,on);
                if(wouff::section_stops_ghost(section,on,ghost==G::armed_record||ghost==G::armed_play||ghost==G::running_play||ghost==G::running_record||g_ghost_pending.load()!=0))g_ghost_command.store(5);
                if(!on&&section==section_id::training){g_wouff_fly_mode_state.store(false);g_freecam_request.store(false);g_repeat_checkpoint_request.store(false);g_rescue_preview_request.store(0);(void)g_teleports.consume();}
                if(!on&&section==section_id::speedrun)g_speedrun_action.store(0);
                g_section_rejected.store(0);
            }
            g_section_request.store(0,std::memory_order_release);
        }
        if(request!=1&&request!=3)return;
        if(master_reason!=B::none)return; // accepted request waits for the genuine blocker
        if(request==1){
            g_master_saved=capture_master_flags();
            g_master_run_gate.suspend(attempt_identity,g_master_saved.timer&&section_on(section_id::speedrun)&&g_snap.basic_timer.phase==wouff::basic_timer_phase::running);
            g_master_retaining_timer.store(g_master_run_gate.retain(attempt_identity));
            g_ghost_prearm.cancel();g_ghost_pending.store(0);g_ghost_auto.suppress();
            g_ghost_session.stop_partial();g_snap.ghost_status=g_ghost_session.status();g_snap.ghost_projection_count=0;
            g_character_telemetry.stop();g_character_capture_state.store(0);
            apply_master_flags({});
            g_freecam_request.store(false);g_repeat_checkpoint_request.store(false);
            g_rescue_preview_request.store(0);g_speedrun_action.store(0);
            // A request arriving between the last check and the switch must not
            // execute after suspension. No positions or archive data are deleted.
            (void)g_teleports.consume();
            // An armed attempt contains no running samples; disarm through the
            // usual stop path, never discard an active or completed recording.
            g_ghost_command.store(0);
            g_master_mode.store(2,std::memory_order_release);
        }else{
            g_master_run_gate.resume(attempt_identity,context.active_run,g_master_saved.splits&&section_on(section_id::speedrun));
            g_master_retaining_timer.store(false);
            apply_master_flags(g_master_saved);
            g_master_mode.store(0,std::memory_order_release);
        }
    }

static void snapshot_body()
	{
		g_pawn              = nullptr;
		g_player_controller = nullptr;
        bool capture_native_live=false;
        int capture_world=-1;
        wouff::audit_scope session_audit(wouff::audit_stage::session);

        if ((g_tick_calls.load(std::memory_order_relaxed) % 180) == 1) probe_reference_objects();
        SDK::UWorld* World = resolve_reference_world();
        SDK::ULevel* Level = World ? World->PersistentLevel : nullptr;
        SDK::APlayerController* playerController = nullptr;

        g_snap.race_hud_world=-1;
        g_snap.race_height_mode=false;
        g_snap.race_height_visible=false;
        g_snap.input_overlay_valid=false;
        g_snap.ghost_eligible=false;
        g_snap.ghost_projection_count=0;
        g_snap.split_eligible=false;g_snap.split_map[0]='\0';g_snap.split_native_running=false;g_snap.timer_hud_run_active=false;g_snap.timer_hud_run_finished=false;
        if(!World)g_snap.race_height_count=0;
        g_snap.world_valid = World != nullptr;
        g_snap.level_valid = Level != nullptr;
        g_snap.controller_source = 0;
        g_snap.pawn_source = 0;
        g_snap.player_controller_valid = false;
        g_snap.pawn_valid = false;
        g_snap.player_height_valid=false;
        g_snap.chain={};
        if(!master_runtime_suspended()&&section_on(section_id::race))update_native_main_menu(World);
        snapshot_session_state(World);
        if(!master_runtime_suspended()&&section_on(section_id::training))scan_checkpoint_previews(World);

        // Race lobby capacity is independent of the local B-Hop profile selection.
        g_snap.race_lobby_widget_found = false;
        g_snap.race_mode_active = (g_snap.selected_game_mode == 5);
        if (section_on(section_id::race) && wouff::feature_registry::enabled(wouff::feature_id::native_race_unlock) &&
            g_snap.race_mode_active && (g_snap.standalone_verified || (g_snap.session_gi_valid && g_snap.hosting_online_session)))
        {
            static SDK::UObject* race_lobby_cached = nullptr;
            static int race_rescan_in=0;
            static SDK::UWorld* cached_world=nullptr;
            if(cached_world!=World){cached_world=World;race_lobby_cached=nullptr;race_rescan_in=0;}
            if (!race_lobby_cached || --race_rescan_in<=0) {
                SDK::UObject* found=nullptr;find_w_lobby_c(&found);race_lobby_cached=found;race_rescan_in=found?30:15;
            }
            if(race_lobby_cached){apply_race_unlock(race_lobby_cached);g_snap.race_lobby_widget_found=true;}
        }
        if (!Level){apply_race_duration(World,nullptr,nullptr);session_audit.finish();}

        if (Level)
        {
            SDK::TArray<SDK::AActor*>& Actors = Level->Actors;
            playerController = resolve_local_controller(World, Level, &g_snap.controller_source);
            g_player_controller = playerController;
            g_pawn = resolve_local_pawn(World, Level, playerController, &g_snap.pawn_source);
            session_audit.finish();
            {wouff::audit_scope section(wouff::audit_stage::input);snapshot_input_overlay(g_pawn,playerController);}
            wouff::audit_scope reset_audit(wouff::audit_stage::reset);
            apply_race_duration(World,playerController,g_pawn);

			// ---- 写请求：传送（渲染/消息线程发起，这里执行；角色不在就丢弃）----
            // The replicated GameState mode is authoritative during gameplay, not the lobby's GI selection.
            auto* active_gs = World->GameState;
            auto* active_game = active_gs && active_gs->IsA(SDK::AGS_Game_C::StaticClass()) ? static_cast<SDK::AGS_Game_C*>(active_gs) : nullptr;
            const int active_mode = active_game ? static_cast<int>(active_game->Selected_Game_Mode) : -1;
            const int attempt_identity=g_native_attempt_identity.observe(
                reinterpret_cast<std::uintptr_t>(World),World->Index,
                reinterpret_cast<std::uintptr_t>(active_game),active_game?active_game->Index:-1);
            native_full_reset::tick(World,active_game,playerController,attempt_identity);
            update_race_debug_markers(World,active_game);
            const auto prior_timer=g_basic_timer.view();
            const bool native_finished=active_game&&(active_mode==5?
                (active_game->IsRaceScoreFinalised||(active_game->Timer==0&&active_game->CharactersAreAttached&&
                    (prior_timer.phase==wouff::basic_timer_phase::running||prior_timer.completed))):
                (active_game->bHasPassedEndCinematic||active_game->EndCinematicAlreadyLaunched));
            const bool native_live=active_game&&wouff::practice_native_running(active_mode,active_game->GameBegun,
                active_game->CharactersAreAttached,active_game->Timer,native_finished,active_game->IsResetting);
            const auto continuity=g_native_run_continuity.observe(attempt_identity,active_mode,
                active_game?active_game->Timer:-1,native_live,native_finished);
            if(continuity.clock_reset||!active_game||active_game->Timer<=0)native_full_reset::clear_native_rescue_observation();
            const unsigned native_rescues=native_full_reset::consume_native_rescue_teleports();
            const bool rescue_pending=native_full_reset::native_rescue_pending();
            reset_audit.finish();

            if(g_character_telemetry.running()&&g_character_capture_state.load()!=0&&active_game){
                capture_world=attempt_identity;
                capture_native_live=wouff::practice_native_running(active_mode,active_game->GameBegun,
                    active_game->CharactersAreAttached,active_game->Timer,active_mode==5&&active_game->IsRaceScoreFinalised,active_game->IsResetting);
            }
            bool ghost_discontinuity=native_rescues>0,ghost_manual_teleport=native_rescues>0;
            unsigned successful_manual_tp=native_rescues;
            {wouff::audit_scope section(wouff::audit_stage::chain_race);
                if(g_gui&&g_gui->is_open())snapshot_chain_probe(active_game,g_pawn);
                snapshot_race_height(World,active_game,g_pawn);}
            wouff::audit_scope training_audit(wouff::audit_stage::training);
            const bool host_authority=active_game && active_game->HasAuthority();
            g_fly_observed_mode.store(active_mode);
            g_fly_host_authority.store(host_authority);
            // Local authoritative host only; do not infer authority from the Race mode value.
            // Explicit checkpoint clicks are private practice, not official run evidence.
            const bool authorized_practice = playerController &&
                playerController->IsLocalPlayerController() && playerController->HasAuthority() &&
                g_pawn && g_pawn->HasAuthority();
            if(const auto rescue_request=g_rescue_preview_request.exchange(0);rescue_request&&!master_runtime_suspended()&&section_on(section_id::training)){
                const int result=try_rescue_preview(World,g_pawn,rescue_request,authorized_practice);g_rescue_preview_status.store(result);
                if(result==2&&g_tp_last_moved){++successful_manual_tp;ghost_discontinuity=ghost_manual_teleport=true;}
            }
            if (const auto pending = g_teleports.consume(); pending)
            {
                if (!authorized_practice || !wouff::feature_registry::enabled(wouff::feature_id::teleport))
                    g_tp_runtime_status.store(2);
                else if (!g_pawn || !g_pawn->HasAuthority() || !g_pawn->Capsule || !g_pawn->Sphere)
                    g_tp_runtime_status.store(3);
                else {
                    SDK::FVector target{pending->x,pending->y,pending->z};
                    SetPlayerPosition(g_pawn,target);
                    if(g_tp_runtime_status.load()==1&&g_tp_last_moved){++successful_manual_tp;ghost_discontinuity=ghost_manual_teleport=true;}
                }
            }

			// ---- 写请求：自由视角 ----
			if (g_freecam_request.exchange(false))
            {
                g_freecam_request_status.store(-1);
                if (g_player_controller&&wouff::feature_registry::enabled(wouff::feature_id::free_camera)){
                    if(master_camera_active(g_player_controller)){
                        if(exit_master_camera(g_player_controller)){g_freecam_request_status.store(2);g_mod_camera_owned=false;}
                    }else if(g_master_mode.load()==0){
                        if(!g_player_controller->CheatManager)
                            g_player_controller->CheatManager=(SDK::UCheatManager*)(SDK::UGameplayStatics::SpawnObject(SDK::UCheatManager::StaticClass(),g_player_controller));
                        if(g_player_controller->CheatManager){
                            g_player_controller->CheatManager->ToggleDebugCamera();
                            g_mod_camera_owned=true;g_mod_camera_world=World;g_mod_camera_exit_retry=0;
                            g_freecam_request_status.store(2);
                        }
                    }
                }
            }

            // BP_Character::SetFlyMode is authority-only and replicates the FlyMode flag.
            // Only the host-owned local pawn is changed for individual practice.
            static SDK::UWorld* fly_world=nullptr;
            static SDK::ABP_Character_C* fly_pawn=nullptr;
            static bool fly_applied=false;
            static int stop_retry=0;
            if(fly_world!=World){fly_world=World;fly_pawn=nullptr;fly_applied=false;stop_retry=0;}
            const bool requested=wouff::feature_registry::enabled(wouff::feature_id::fly_mode) &&
                g_wouff_fly_mode_state.load(std::memory_order_acquire);
            auto* fly_pc=playerController && playerController->IsA(SDK::APC_Game_C::StaticClass()) &&
                playerController->IsLocalPlayerController() && playerController->HasAuthority()
                ? static_cast<SDK::APC_Game_C*>(playerController) : nullptr;
            // Only the local authoritative host pawn is affected; no game-mode dependency or controller-wide broadcast.
            const bool effective_fly=requested && fly_pc && g_pawn && g_pawn->HasAuthority();
            if(effective_fly && (!fly_applied || fly_pawn!=g_pawn)){
                g_pawn->SetFlyMode(true);
                fly_applied=true;fly_pawn=g_pawn;stop_retry=0;
            } else if(!effective_fly && fly_applied && fly_pc){
                if(g_pawn!=fly_pawn){fly_applied=false;fly_pawn=nullptr;stop_retry=0;}
                else {
                // Stop must be confirmed by the native flag, not just the UI checkbox.
                if(stop_retry<=0 && g_pawn && g_pawn==fly_pawn && g_pawn->HasAuthority()){g_pawn->SetFlyMode(false);stop_retry=15;}
                else --stop_retry;
                if(g_pawn && !g_pawn->FlyMode){fly_applied=false;fly_pawn=nullptr;stop_retry=0;}
                }
            }
            if(!requested)g_fly_runtime_status.store(fly_applied?5:0);
            else if(!fly_pc || !g_pawn || !g_pawn->HasAuthority())g_fly_runtime_status.store(2);
            else if(!fly_pc||!g_pawn||!g_pawn->Capsule||!g_pawn->Sphere)g_fly_runtime_status.store(3);
            else if(!g_pawn->FlyMode)g_fly_runtime_status.store(4);
            else g_fly_runtime_status.store(1);

            if(effective_fly && g_pawn->FlyMode && g_pawn->Capsule && g_pawn->Sphere){
                // Native movement-axis functions honor the game's bindings. Compute
                // the camera-relative basis from yaw and optional pitch. World Z
                // remains separately controllable by Space / Ctrl.
                const bool menu_open=g_gui && g_gui->is_open();
                double f=menu_open?0.0:static_cast<double>(g_pawn->SelectMoveForwardAxis());
                // The native horizontal axis has the opposite sign to our camera-right basis.
                double r=menu_open?0.0:-static_cast<double>(g_pawn->SelectMoveRightAxis());
                if(!std::isfinite(f)||!std::isfinite(r)){f=0;r=0;}
                f=std::clamp(f,-1.0,1.0);r=std::clamp(r,-1.0,1.0);
                const double norm=std::sqrt(f*f+r*r);
                if(norm>1.0){f/=norm;r/=norm;}
                constexpr double radians=3.14159265358979323846/180.0;
                const auto rotation=fly_pc->GetControlRotation();
                const double yaw=rotation.Yaw*radians;
                const double pitch=g_fly_camera_pitch.load()?rotation.Pitch*radians:0.0;
                const double base_speed=static_cast<double>(g_fly_speed.load(std::memory_order_relaxed));
                const bool boost=!menu_open && (::GetAsyncKeyState(VK_SHIFT)&0x8000)!=0;
                const double speed=base_speed*(boost?1.5:1.0);
                if(std::isfinite(yaw)&&std::isfinite(pitch)){
                    SDK::FVector v{speed*(f*std::cos(pitch)*std::cos(yaw)-r*std::sin(yaw)),
                                   speed*(f*std::cos(pitch)*std::sin(yaw)+r*std::cos(yaw)),
                                   speed*f*std::sin(pitch)};
                    const bool up=!menu_open && (::GetAsyncKeyState(VK_SPACE)&0x8000)!=0;
                    const bool down=!menu_open && (::GetAsyncKeyState(VK_CONTROL)&0x8000)!=0;
                    if(up!=down)v.Z=up?speed:-speed;
                    g_pawn->SetCharacterVelocity(v,true,true);
                }
            }

			// ---- 快照：pawn 状态 ----
			g_snap.pawn_valid              = g_pawn != nullptr;
			g_snap.player_controller_valid = g_player_controller != nullptr;
			if (g_pawn)
			{
				g_snap.pawn_translation = g_pawn->Capsule ? g_pawn->Capsule->K2_GetComponentLocation() : g_pawn->GetTransform().Translation;
				g_snap.pawn_location    = g_pawn->K2_GetActorLocation();
                // Same local-pawn / native map-floor baseline as CalculateTeamHeight.
                // This is independent of whether ghost playback is enabled.
                if(wouff::feature_registry::enabled(wouff::feature_id::coordinates_hud)){
                    double floor=0.;
                    if(try_map_floor(active_game,&floor)){
                        const auto height=wouff::ghost_height_m(g_snap.pawn_location.Z,floor);
                        g_snap.player_height_valid=height.has_value();
                        g_snap.player_height_m=height.value_or(0.);
                    }
                }
			}

            training_audit.finish();
            {wouff::audit_scope section(wouff::audit_stage::discord);
                if(master_runtime_suspended())g_snap.discord={};
                else snapshot_discord_presence(World,active_game,g_pawn,attempt_identity,ghost_manual_teleport,continuity.hold);}
            {wouff::audit_scope section(wouff::audit_stage::ghost_capture);snapshot_practice_ghosts(World,active_game,g_pawn,playerController,ghost_manual_teleport,attempt_identity,continuity.hold,rescue_pending);}
            {wouff::audit_scope section(wouff::audit_stage::ghost_visuals);guarded_native_ghost_visuals(World,g_pawn);}
            {wouff::audit_scope section(wouff::audit_stage::timer);
                snapshot_practice_timer(World,active_game,g_pawn,playerController,ghost_discontinuity,attempt_identity,successful_manual_tp,continuity.hold,rescue_pending,continuity.clock_reset);
                resolve_master_request(World,active_game,playerController,g_pawn,attempt_identity);}
            wouff::audit_scope actor_audit(wouff::audit_stage::actor_debug);

			// ---- 快照：脚底投影 ----
			g_snap.foot_on_screen = false;
			if (g_pawn && playerController && wouff::feature_registry::enabled(wouff::feature_id::hitbox_debug) && g_draw_g_pawn_foot_pos)
			{
				SDK::FVector2D screen;
				if (playerController->ProjectWorldLocationToScreen(g_snap.pawn_translation, &screen, true))
				{
					g_snap.foot_on_screen = true;
					g_snap.foot_screen    = screen;
				}
			}

			// ---- 快照：debug 球（球心 + 半径边缘点投影，渲染线程画 2D 圆）----
			g_snap.sphere_center_on_screen = false;
			g_snap.inside_sphere           = false;
			if (g_pawn && playerController && wouff::feature_registry::enabled(wouff::feature_id::hitbox_debug) && g_draw_g_pawn_hitbox)
			{
				const SDK::FVector center = g_draw_pawn_sphere_position ? *g_draw_pawn_sphere_position : g_snap.pawn_translation;
				g_snap.inside_sphere      = is_player_inside_sphere(center, g_snap.pawn_translation, g_draw_g_pawn_sphere_radius_hitbox);

				SDK::FVector2D center_screen;
				if (playerController->ProjectWorldLocationToScreen(center, &center_screen, true))
				{
					// 投一个半径边缘点估算像素半径
					const SDK::FVector edge{center.X + g_draw_g_pawn_sphere_radius_hitbox, center.Y, center.Z};
					SDK::FVector2D edge_screen;
					if (playerController->ProjectWorldLocationToScreen(edge, &edge_screen, true))
					{
						const double dx = edge_screen.X - center_screen.X;
						const double dy = edge_screen.Y - center_screen.Y;
						g_snap.sphere_center_on_screen = true;
						g_snap.sphere_center_screen    = center_screen;
						g_snap.sphere_pixel_radius     = (float)std::sqrt(dx * dx + dy * dy);
					}
				}
			}

            // The old once-per-60-frame UObject::GObjects walk triggered an
            // access violation approximately every 60 ticks in v1.11.2.
            // It is optional telemetry, not needed for Fly or checkpoints.
            // Keep it disabled until a versioned, validated SDK is available.
            g_customgi = nullptr;
            g_ahud = nullptr;
            g_snap.customgi_valid = false;
            g_snap.ahud_valid = false;
            g_snap.gs_game_valid = false;
            g_snap.gs_game_timer = 0;

			// ---- 快照：500m 内 actor 列表（GUI 列表 / hitbox 框线）----
			g_snap.actor_count = 0;
			if (g_pawn && playerController && wouff::feature_registry::enabled(wouff::feature_id::hitbox_debug) && (g_draw_hitbox_proximity_based || (g_gui && g_gui->is_open())))
			{
				for (SDK::AActor* Actor : Actors)
				{
					if (g_snap.actor_count >= 64)
					{
						break;
					}
					if (!Actor)
					{
						continue;
					}

					const auto pos = Actor->K2_GetActorLocation();
					if (g_snap.pawn_location.GetDistanceTo(pos) > 500)
					{
						continue;
					}

					auto& entry     = g_snap.actors[g_snap.actor_count];
					const auto name = Actor->Name.ToString();
					strncpy_s(entry.name, name.c_str(), 63);
					entry.pos        = pos;
					entry.line_count = 0;
					if (wouff::feature_registry::enabled(wouff::feature_id::hitbox_debug) && g_draw_hitbox_proximity_based)
					{
						collect_box_lines(playerController, Actor, &entry);
					}
					g_snap.actor_count++;
				}
			}
		}
		else
		{
			// 主菜单/换关卡：清空快照有效位
            g_native_attempt_identity.observe(0,-1,0,-1);
            g_native_run_continuity.observe(-1,-1,-1,false,false);
            native_full_reset::clear_native_rescue_observation();
            native_full_reset::tick(nullptr,nullptr,nullptr,-1);
            update_race_debug_markers(World,nullptr);
            if(master_runtime_suspended())g_snap.discord={};
            else snapshot_discord_presence(World,nullptr,nullptr,-1,false);
            snapshot_practice_ghosts(nullptr,nullptr,nullptr,nullptr,false,-1);
            guarded_native_ghost_visuals(nullptr,nullptr);
            snapshot_practice_timer(nullptr,nullptr,nullptr,nullptr,false,-1);
            resolve_master_request(nullptr,nullptr,nullptr,nullptr,-1);
			g_snap.pawn_valid              = false;
			g_snap.player_controller_valid = false;
            g_snap.controller_source = 0;
            g_snap.pawn_source = 0;
			g_snap.foot_on_screen          = false;
			g_snap.sphere_center_on_screen = false;
			g_snap.actor_count             = 0;
		}

        if(g_character_telemetry.running()){
            static int recording_world=-1;
            int mode=g_character_capture_state.load();
            if(mode==1&&!capture_native_live){g_character_capture_state.store(2);mode=2;}
            if(mode==2&&capture_native_live){g_character_capture_state.store(3);mode=3;recording_world=capture_world;}
            if(mode==3&&(!capture_native_live||capture_world!=recording_world)){
                g_character_telemetry.stop();g_character_capture_state.store(0);
            }else if(mode==0||mode==3){
                wouff::character_sample row{};collect_character_sample(World,&row);g_character_telemetry.push(row);
            }
        }

	}

	// 游戏主线程每帧入口：SEH 保护快照主体。
	// 异常时清空所有游戏对象指针、丢弃本帧快照，并保证 seqlock 正常收尾（偶数次）。
	static void publish_snapshot_audited(){wouff::audit_scope section(wouff::audit_stage::publish_snapshot);g_published_snapshot.publish(g_snap);}
    static void snapshot_on_game_thread()
	{
		
		__try
		{
			snapshot_body();
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
            g_snapshot_faults.fetch_add(1, std::memory_order_relaxed);
            g_master_block.store(static_cast<int>(wouff::session_master_block::unavailable));
            for(auto& gate:g_section_blocks)gate.store(static_cast<int>(wouff::session_master_block::unavailable));
            // Preserve accepted pending master request across transient snapshot faults.
            if(g_section_request.exchange(0))g_section_rejected.store(static_cast<int>(wouff::session_master_block::unavailable));
            g_snap.discord={};
            g_snap.race_height_mode=false;g_snap.race_height_visible=false;g_snap.input_overlay_valid=false;
            g_snap.ghost_eligible=false;g_snap.ghost_projection_count=0;
            if(g_ghost_command.load()==4){
                g_ghost_command.store(0);g_ghost_prearm.cancel();g_ghost_pending.store(0);g_ghost_session.cancel();
            }else{
                g_ghost_session.interrupt();
            }
            g_snap.ghost_status=g_ghost_session.status();
            g_speedrun_action.store(0);g_practice_timer.cancel();g_snap.split_eligible=false;g_snap.split_map[0]='\0';g_snap.split_native_running=false;g_snap.timer_hud_run_active=false;g_snap.timer_hud_run_finished=false;
            g_snap.basic_timer={};g_snap.basic_timer_sample_ms=0;g_snap.run_assists={};
			g_pawn              = nullptr;
			g_player_controller = nullptr;
			g_snap.pawn_valid              = false;
			g_snap.player_controller_valid = false;
            g_snap.controller_source = 0;
            g_snap.pawn_source = 0;
			g_snap.customgi_valid          = false;
			g_snap.ahud_valid              = false;
			g_snap.foot_on_screen          = false;
			g_snap.sphere_center_on_screen = false;
			g_snap.actor_count             = 0;
		}
        if(!g_snap.input_overlay_valid)publish_input_sample({});
		publish_snapshot_audited();
	}



    // The restart handoff is an explicit user action. No Steam settings or game
    // executables are replaced; the verified launcher waits for a normal exit.
    static bool profile_script_matches(const std::filesystem::path& path,const char* expected) {
        try {
            const DWORD attrs=::GetFileAttributesW(path.c_str());
            if(attrs==INVALID_FILE_ATTRIBUTES || (attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return false;
            std::ifstream input(path,std::ios::binary|std::ios::ate);
            if(!input)return false;
            const auto length=static_cast<std::streamoff>(input.tellg());
            if(length<=0 || length>65536)return false;
            std::vector<unsigned char> data(static_cast<size_t>(length));
            input.seekg(0);
            if(!input.read(reinterpret_cast<char*>(data.data()),static_cast<std::streamsize>(data.size())))return false;
            BCRYPT_ALG_HANDLE algorithm=nullptr;
            if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return false;
            unsigned char hash[32]{};
            const auto result=BCryptHash(algorithm,nullptr,0,data.data(),static_cast<ULONG>(data.size()),hash,sizeof(hash));
            BCryptCloseAlgorithmProvider(algorithm,0);
            if(result<0)return false;
            static constexpr char hex[]="0123456789abcdef";
            std::string digest;digest.reserve(64);
            for(unsigned char byte:hash){digest.push_back(hex[byte>>4]);digest.push_back(hex[byte&15]);}
            return digest==expected;
        }catch(...){return false;}
    }


    // Explicit, local support evidence. Resolve the module by address rather
    // than basename: the system D3D12 DLL can be loaded at the same time.
    static std::string loaded_dll_hash(const std::filesystem::path& path) {
        try {
            const DWORD attrs=::GetFileAttributesW(path.c_str());
            if(attrs==INVALID_FILE_ATTRIBUTES||(attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return {};
            std::ifstream input(path,std::ios::binary|std::ios::ate);
            if(!input)return {};
            const auto length=static_cast<std::streamoff>(input.tellg());
            if(length<=0||length>64ll*1024*1024)return {};
            std::vector<unsigned char> data(static_cast<size_t>(length));
            input.seekg(0);
            if(!input.read(reinterpret_cast<char*>(data.data()),static_cast<std::streamsize>(data.size()))||
                input.peek()!=std::char_traits<char>::eof())return {};
            BCRYPT_ALG_HANDLE algorithm=nullptr;
            if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return {};
            unsigned char hash[32]{};
            const auto result=BCryptHash(algorithm,nullptr,0,data.data(),static_cast<ULONG>(data.size()),hash,sizeof(hash));
            BCryptCloseAlgorithmProvider(algorithm,0);
            if(result<0)return {};
            static constexpr char hex[]="0123456789abcdef";
            std::string digest;digest.reserve(64);
            for(unsigned char byte:hash){digest.push_back(hex[byte>>4]);digest.push_back(hex[byte&15]);}
            return digest;
        }catch(...){return {};}
    }

    static std::string pak_sha256_bytes(const std::vector<std::uint8_t>& data){
        if(data.size()>std::numeric_limits<ULONG>::max())return {};
        BCRYPT_ALG_HANDLE alg=nullptr;
        if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return {};
        unsigned char digest[32]{};
        const auto status=BCryptHash(alg,nullptr,0,const_cast<PUCHAR>(data.data()),static_cast<ULONG>(data.size()),digest,sizeof(digest));
        BCryptCloseAlgorithmProvider(alg,0);
        if(status<0)return {};
        static constexpr char hex[]="0123456789abcdef";
        std::string result;result.reserve(64);
        for(unsigned char b:digest){result.push_back(hex[b>>4]);result.push_back(hex[b&15]);}
        return result;
    }
    struct installed_bhop_t { int known=-1; std::string label="Not checked"; bool race_pak=false; std::string movement="unavailable"; std::string base_fingerprint; };
    static installed_bhop_t inspect_installed_bhop() {
        try {
            wchar_t executable[4096]{};
            const auto count=::GetModuleFileNameW(nullptr,executable,4096);
            if(!count||count>=4096)return {-1,"Game path unavailable"};
            const auto paks=std::filesystem::path(executable).parent_path().parent_path().parent_path()/L"Content"/L"Paks";
            std::error_code ec;
            if(!std::filesystem::is_directory(paks,ec)||ec)return {-1,"PAK folder unavailable"};
            int gpt=0,claude=0;bool unknown=false,race_pak=false,unreadable=false,mismatch=false,unapproved=false,base_seen=false;
            std::string base_fingerprint;
            for(const auto& entry:std::filesystem::recursive_directory_iterator(paks)){
                const auto path=entry.path();const auto name=path.filename().wstring();
                if(_wcsicmp(path.extension().c_str(),L".pak")!=0)continue;
                const auto attrs=::GetFileAttributesW(path.c_str());
                if(attrs==INVALID_FILE_ATTRIBUTES||(attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))){unreadable=true;continue;}
                const auto size=entry.file_size(ec);if(ec){ec.clear();unreadable=true;continue;}
                const bool named=_wcsicmp(name.c_str(),L"Wouff_gpt_P.pak")==0||
                    _wcsicmp(name.c_str(),L"Wouff_jnkprod_P.pak")==0||
                    _wcsicmp(name.c_str(),L"ChainedTogether-BHop-Strict-Revert-GPT-v03_P.pak")==0||
                    _wcsicmp(name.c_str(),L"JnkProd-BHop_P.pak")==0;
                std::string ascii;for(wchar_t v:name)ascii.push_back(v<=0x7f?static_cast<char>(v):'?');
                const bool top_level=path.parent_path()==paks;
                const auto probe=wouff::probe_pak_assets(path);
                const bool base=wouff::likely_base_container(ascii,size,probe?probe->entries:1000,top_level);
                const bool candidate=named||size==665377||size==666126||size==88866;
                const auto hash=candidate?loaded_dll_hash(path):std::string{};
                if(hash=="db6d7a2294ecd401c8eae050cb82ef7773ff2db93d7b014a6397e93aa2776aee")race_pak=true;
                if(!probe){if(base)base_seen=true;else unreadable=true;continue;}
                if(!probe->contains_movement()){
                    if(named){unknown=true;unapproved=true;}
                    continue;
                }
                if(base&&!named){
                    base_seen=true;
                    std::array<std::string,2> digest{};
                    for(std::size_t i=0;i<digest.size();++i){
                        if(auto bytes=wouff::read_stored_pak_asset(path,probe->movement[i]))digest[i]=pak_sha256_bytes(*bytes);
                    }
                    if(!digest[0].empty()&&!digest[1].empty()){
                        const auto fingerprint=digest[0]+":"+digest[1];
                        if(base_fingerprint.empty())base_fingerprint=fingerprint;
                        else if(base_fingerprint!=fingerprint){unapproved=true;unknown=true;}
                    }
                    continue;
                }
                std::array<std::string,3> fingerprints{};bool missing=false;
                for(std::size_t i=0;i<probe->movement.size();++i){
                    const auto& asset=probe->movement[i];if(!asset.present)continue;
                    auto bytes=wouff::read_pak_asset(path,asset);
                    if(!bytes){missing=true;continue;}
                    fingerprints[i]=pak_sha256_bytes(*bytes);if(fingerprints[i].empty())missing=true;
                }
                const auto variant=wouff::identify_movement_assets(true,fingerprints);
                if(!missing&&variant==wouff::movement_asset_variant::gpt&&hash=="519db5c0eae456cf19394952fdce19d7b55a28163bcb8dfa8c9073a283428cd8")++gpt;
                else if(!missing&&variant==wouff::movement_asset_variant::claude&&hash=="159ab82369962dbcb379bc5e7e2d83b407d473d1efbf32102ecc9bd4bc04767a")++claude;
                else{
                    unknown=true;
                    if(missing||variant==wouff::movement_asset_variant::unavailable)unreadable=true;
                    else if(variant==wouff::movement_asset_variant::mismatch)mismatch=true;
                    else unapproved=true;
                }
            }
            if(mismatch)return {-1,"Unrecognized movement asset",race_pak,"mismatch",base_fingerprint};
            if(gpt+claude>1)return {-1,"Conflicting B-Hop PAKs",race_pak,"conflict",base_fingerprint};
            if(unapproved)return {-1,"Unrecognized B-Hop PAKs",race_pak,"unapproved",base_fingerprint};
            if(unreadable||unknown)return {-1,"Could not verify additional PAKs",race_pak,"unavailable",base_fingerprint};
            if(gpt)return {1,"GPT - Strict Revert (verified installed PAK)",race_pak,"known_override",base_fingerprint};
            if(claude)return {2,"JnkProd (Claude) (verified installed PAK)",race_pak,"known_override",base_fingerprint};
            return {0,"No known B-Hop PAK installed (Vanilla / other)",race_pak,base_seen?"unverified_base":"unavailable",base_fingerprint};
        }catch(...){return {-1,"Could not inspect installed PAKs"};}
    }
    static const installed_bhop_t& installed_profile_info(){static const auto profile=inspect_installed_bhop();return profile;}
    static int installed_bhop_profile_key(){return installed_profile_info().known;}
    static std::string installed_movement_check(){return installed_profile_info().movement;}
    static std::string installed_base_fingerprint(){return installed_profile_info().base_fingerprint;}
    static void draw_installed_bhop() {
        const auto& profile=installed_profile_info();
        static bool initialized=false;
        if(!initialized){
            initialized=true;
            if(profile.known>=0){g_requested_normal_bhop.store(profile.known);g_requested_race_bhop.store(profile.known);}
        }
        ImGui::TextWrapped("Currently installed: %s",profile.label.c_str());
        ImGui::TextDisabled("Changes require a game restart.");
    }

    static std::string build_support_report(const game_snapshot_t& snapshot,bool available){
        std::string text=std::string("Wouff Together ")+wouff_build_id+"\n";
        try{
            static const int module_anchor=0;
            HMODULE module=nullptr;
            constexpr DWORD capacity=32768;
            wchar_t filename[capacity]{};
            if(::GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                  reinterpret_cast<LPCWSTR>(&module_anchor),&module)){
                const auto n=::GetModuleFileNameW(module,filename,capacity);
                if(n>0&&n<capacity){
                    const std::filesystem::path path(filename);
                    const auto utf8=path.u8string();
                    text+="Loaded module path: "+std::string(utf8.begin(),utf8.end())+"\n";
                    const auto hash=loaded_dll_hash(path);
                    text+="On-disk module SHA-256: "+(hash.empty()?std::string("unavailable"):hash)+"\n";
                }else text+="Loaded module path: unavailable\n";
            }else text+="Loaded module: unavailable\n";
        }catch(...){text+="Loaded module diagnostics: unavailable\n";}
        text+="Game-thread callbacks: "+std::to_string(g_tick_calls.load(std::memory_order_relaxed))+"\n";
        text+="Snapshot failures: "+std::to_string(g_snapshot_faults.load(std::memory_order_relaxed))+"\n";
        if(available){
            text+="World / local controller / pawn: "+std::to_string(snapshot.world_valid)+" / "+
                std::to_string(snapshot.player_controller_valid)+" / "+std::to_string(snapshot.pawn_valid)+"\n";
            text+="Player counts (session / states / active): "+std::to_string(snapshot.gi_players_in_session)+" / "+
                std::to_string(snapshot.gamestate_player_states)+" / "+std::to_string(snapshot.active_player_states)+"\n";
            text+="Selected game mode: "+std::to_string(snapshot.selected_game_mode)+"\n";
            const auto& chain=snapshot.chain;
            if(chain.available){
                text+="Chain observation: local/game authority "+std::to_string(chain.local_authority)+
                    "/"+std::to_string(chain.game_authority)+", game begun "+std::to_string(chain.game_begun)+"\n";
                text+="Chain flags (game attached / pawn Chained / recent TP): "+
                    std::to_string(chain.game_attached_flag)+" / "+std::to_string(chain.pawn_chained_flag)+
                    " / "+std::to_string(chain.recently_teleported)+"\n";
                auto add_chain_counts=[&](const char* label,const wouff::chain_reference_counts& counts){
                    text+=std::string(label)+": ";
                    if(counts.valid)text+=std::to_string(counts.count)+" refs, "+std::to_string(counts.nulls)+
                        " null, "+std::to_string(counts.duplicates)+" repeated, "+std::to_string(counts.self_refs)+" self\n";
                    else text+="unavailable / out of bounds\n";
                };
                add_chain_counts("Initial attached",chain.initial);
                add_chain_counts("Replicated attached",chain.replicated);
                add_chain_counts("Connected chain",chain.connected);
                text+="Chain locations count: "+std::to_string(chain.replicated_locations)+
                    "; primary/pulling reference present: "+std::to_string(chain.primary_chain_reference_present)+
                    "/"+std::to_string(chain.pulling_reference_present)+"\n";
                text+="Counts and flags only; physical constraint state is not verified.\n";
            }else text+="Chain observation: unavailable\n";

        }else text+="Current snapshot unavailable\n";
        return text;
    }

    struct profile_restart_pending_t {
        HANDLE process=nullptr;
        DWORD pid=0;
        HWND game_window=nullptr;
        ULONGLONG started=0;
        std::filesystem::path ticket;
    };
    static profile_restart_pending_t g_profile_restart{};
    static std::string g_profile_restart_status;
    static bool g_profile_restart_closing=false;

    static void finish_profile_restart_wait(bool remove_ticket) {
        if(g_profile_restart.process)::CloseHandle(g_profile_restart.process);
        if(remove_ticket && !g_profile_restart.ticket.empty())::DeleteFileW(g_profile_restart.ticket.c_str());
        g_profile_restart={};
    }

    static void poll_profile_restart() {
        if(!g_profile_restart.process)return;
        try{
            if(::WaitForSingleObject(g_profile_restart.process,0)==WAIT_OBJECT_0){
                finish_profile_restart_wait(true);
                g_profile_restart_status="Launcher stopped before it was ready. Game remains open.";
                return;
            }
            if(::GetTickCount64()-g_profile_restart.started>10000){
                finish_profile_restart_wait(true);
                g_profile_restart_status="Launcher did not acknowledge. Game remains open.";
                return;
            }
            std::string response;
            {
                std::ifstream in(g_profile_restart.ticket,std::ios::binary);
                if(!in)return;
                char raw[64]{};
                in.read(raw,sizeof(raw));
                response.assign(raw,static_cast<size_t>(in.gcount()));
            }
            const auto pid_text=std::to_string(g_profile_restart.pid);
            if(response!="READY:"+pid_text)return;
            DWORD window_pid=0;
            if(!::IsWindow(g_profile_restart.game_window) ||
               !::GetWindowThreadProcessId(g_profile_restart.game_window,&window_pid) ||
               window_pid!=::GetCurrentProcessId()){
                finish_profile_restart_wait(true);
                g_profile_restart_status="Game window changed. Restart cancelled.";
                return;
            }
            {
                std::ofstream out(g_profile_restart.ticket,std::ios::binary|std::ios::trunc);
                if(!out)return;
                out<<"GO:"<<pid_text;
                out.flush();
                if(!out)return;
            }
            const HWND target=g_profile_restart.game_window;
            finish_profile_restart_wait(false); // The acknowledged launcher removes its ticket.
            g_profile_restart_closing=true;
            g_profile_restart_status=::PostMessageW(target,WM_CLOSE,0,0)?
                "Closing game normally; the selected profile will be applied and the game restarted.":
                "Profile application is waiting for game exit. Close the game normally to continue.";
        }catch(...){
            finish_profile_restart_wait(true);
            g_profile_restart_status="Launcher handoff failed; game remains open.";
        }
    }

    static std::string restart_with_verified_profile_launcher(HWND game_window, const std::string& selection) {
        try {
            DWORD pid=0;
            if(!game_window || !::IsWindow(game_window) || !::GetWindowThreadProcessId(game_window,&pid) || pid!=::GetCurrentProcessId())
                return "Game window unavailable; nothing closed.";
            wchar_t executable[4096]{};
            const auto count=::GetModuleFileNameW(nullptr,executable,4096);
            if(!count || count>=4096)return "Game path unavailable; nothing closed.";
            const auto win64=std::filesystem::path(executable).parent_path();
            const auto root=win64.parent_path().parent_path().parent_path();
            const auto launcher=win64/L"WouffProfileLauncher"/L"v3";
            const auto start=launcher/L"Start-Wouff-Profile.ps1";
            const auto apply=launcher/L"Apply-Wouff-Profile.ps1";
            const bool legacy_pair=profile_script_matches(start,"68e73d3cec750af26ca7d74fa4619c3021a9081050d94e07129b423054362cf4") &&
                profile_script_matches(apply,"90542f424dbad23d58ab880ed718f2270a2ac0a9303eeec248e2713941f1a157");
            const bool current_pair=(profile_script_matches(start,"3ff6ea3416e7e7d852130a34d619c037d6bbea0d35b200c654722728f8a03099") || profile_script_matches(start,"41bf4005943c30c1786ef5d03a2058a8e0d439dd05d367c4c7b1a4bf3a0611e7") || profile_script_matches(start,"d9e4e178ad09e3b3a5dba9e6e3ede52f073547cb816697d082180dd66db0628d") || profile_script_matches(start,"100069bf4f3edf1edda7bff8f2f57d0b59e59a351ff38dc1cf603cc8c14cb638") || profile_script_matches(start,"19cd04ca0bc462d7b1057a2a71dee3c02f542a3f1a4cdfc032eefc6f2205499c") || profile_script_matches(start,"8ed6e38f746f44cb22e7aa624387e51b46ed25344ac9c818cc4fadd8288a1400") || profile_script_matches(start,"75172786a211827fed3bb81363e2c1a4fd6669ff32e5ffd09dc333eaf2828a51") || profile_script_matches(start,"2486257fbf3802c75541345a926596050067bba73dc1dbc736f7fab890f92fa6") || profile_script_matches(start,"b6ce7ba04679fc2e9807a921086d7b75aacefa46e325bee07726094bd44556a4") || profile_script_matches(start,"7a2fd4b7587d3dcb7ac2cf7ebe74dfd92a88cd07240aa075ff4e484451b25de4") || profile_script_matches(start,"8b38c4f371b978c9d4d88e607707914507fec51f5305748577a24be33446cb51") || profile_script_matches(start,"11a91e415bf6c883728169c73fae1e0a033d05087f1f2fea50262bc32c1b8dc7") || profile_script_matches(start,"0f7b7c9e6203edb5b5bac525eed0c9a2f300088769b949b1d00786913c3a2256") || profile_script_matches(start,"df0e78ef01e2d201d4906c650103ddac060f314868a5d86c0153cbe742661529")) &&
                (profile_script_matches(apply,"ed3f13933fd7bf0461f82a5509f05e332b98e538d1c47627136f09f895bce8f3") || profile_script_matches(apply,"9aedb58ed937bb99a5bce9a65c5f5a291d40bdb266b156d1e7e0d4a34db80e7e"));
            if(!legacy_pair&&!current_pair)
                return "Profile support is not installed or has changed. Install the private profile support pack once; the game remains open.";
            wchar_t system[4096]{};
            const auto system_len=::GetSystemDirectoryW(system,4096);
            if(!system_len || system_len>=4096)return "Windows PowerShell path unavailable; nothing closed.";
            const auto power=std::filesystem::path(system)/L"WindowsPowerShell"/L"v1.0"/L"powershell.exe";
            if(!std::filesystem::is_regular_file(power))return "Windows PowerShell unavailable; nothing closed.";
            if(g_profile_restart.process || g_profile_restart_closing)return "A restart is already pending.";
            wchar_t temp[MAX_PATH+1]{},ticket_name[MAX_PATH+1]{};
            const DWORD temp_len=::GetTempPathW(MAX_PATH+1,temp);
            if(!temp_len || temp_len>MAX_PATH || !::GetTempFileNameW(temp,L"WPF",0,ticket_name))
                return "Could not create restart ticket; game remains open.";
            const std::filesystem::path ticket(ticket_name);
            std::wstring command=L"\""+power.wstring()+L"\" -NoLogo -NoProfile -File \""+start.wstring()+
                L"\" -GameRoot \""+root.wstring()+L"\" -ForceChooser -WaitForGameExit -ReadyFile \""+ticket.wstring()+L"\"";
            // Fixed numeric arguments only, never raw user-entered command text.
            if(selection.size()!=5 || selection[0]<'0' || selection[0]>'1' || selection[1]!=' ' ||
               selection[2]<'0' || selection[2]>'2' || selection[3]!=' ' || selection[4]<'0' || selection[4]>'1'){
                ::DeleteFileW(ticket.c_str());return "Invalid profile selection; game remains open.";
            }
            command+=L" -Selection \""+std::wstring(selection.begin(),selection.end())+L"\"";
            STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
            if(!::CreateProcessW(power.c_str(),command.data(),nullptr,nullptr,FALSE,CREATE_NEW_CONSOLE,nullptr,launcher.c_str(),&si,&pi)){
                ::DeleteFileW(ticket.c_str());
                return "Could not start the launcher; game remains open.";
            }
            ::CloseHandle(pi.hThread);
            g_profile_restart.process=pi.hProcess;
            g_profile_restart.pid=pi.dwProcessId;
            g_profile_restart.started=::GetTickCount64();
            g_profile_restart.game_window=game_window;
            g_profile_restart.ticket=ticket;
            return "Waiting for verified launcher to acknowledge; game is still open.";
        }catch(...){return "Restart unavailable; game remains open.";}
    }

    static void draw_profile_restart(HWND window, bool race, int profile, bool unchained) {
        std::string selection=std::to_string(race&&g_race_dev_channel.load()?1:0)+" "+std::to_string(std::clamp(profile,0,2))+" "+std::to_string(unchained?1:0);
        if(!g_profile_restart.process && !g_profile_restart_closing && ImGui::Button("Apply & Restart"))ImGui::OpenPopup("Apply & Restart?");
        if(ImGui::BeginPopupModal("Apply & Restart?",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){
            ImGui::TextWrapped("Apply the selected profile and restart Chained Together automatically? Unsaved practice progress may be lost.");
            if(ImGui::Button("Restart")){
                g_profile_restart_status=restart_with_verified_profile_launcher(window,selection);
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if(ImGui::Button("Cancel"))ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
        if(!g_profile_restart_status.empty())ImGui::TextWrapped("%s",g_profile_restart_status.c_str());
    }

    static void draw_bhop_settings(){
        draw_installed_bhop();
        const auto& active=installed_profile_info();
        int profile=std::clamp(g_requested_normal_bhop.load(),0,2);
        const char* profiles[]={"Vanilla (off)","GPT - Strict Revert","JnkProd (Claude)"};
        ImGui::TextUnformatted("Next launch");
        ImGui::SetNextItemWidth(-1.f);
        if(ImGui::Combo("##bhop_next_launch",&profile,profiles,3))g_requested_normal_bhop.store(profile);
        if(active.known!=profile)
            ImGui::TextWrapped("Restart required to apply the selected B-Hop profile.");
        else ImGui::TextDisabled("No B-Hop profile change selected.");
        draw_profile_restart(g_renderer->m_window_handle,active.race_pak,profile,false);
    }

    static void draw_show_launcher_setting(){
        ImGui::TextDisabled("Startup launcher opens before every Steam launch when installed.");
    }



    static std::filesystem::path ghost_directory(){
        return g_file_manager.get_project_file("./ghost_archive").get_path();
    }
    static bool ghost_file_plain(const std::filesystem::path& path) {
        const auto attributes=::GetFileAttributesW(path.c_str());
        return attributes!=INVALID_FILE_ATTRIBUTES&&!(attributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT));
    }
    static std::string g_ghost_archive_status;
    static uint64_t g_ghost_attempted=0;
    static bool g_ghost_loaded=false;
    static bool g_ghost_save_failed=false;
    static bool g_ghost_save_skipped=false;
    static std::string g_ghost_skipped_detail;
    struct ghost_candidate_t {
        std::filesystem::path path;wouff::ghost_preview preview;bool selected=false;
        std::filesystem::file_time_type modified{};bool legacy_invalid=false;
    };
    static std::vector<ghost_candidate_t> g_ghost_candidates;
    static constexpr size_t ghost_preview_limit=128;

    static wouff::ghost_library_policy g_ghost_library_policy;
    static bool g_ghost_policy_loaded=false,g_ghost_policy_valid=false;
    static bool g_ghost_favorites_only=false;
    static std::string g_ghost_cleanup_status;
    static bool g_ghost_cleanup_pending=true;
    static auto ghost_policy_path(){return ghost_directory()/L"library.json";}
    static void ensure_ghost_policy_loaded(){
        if(g_ghost_policy_loaded)return;
        g_ghost_policy_loaded=true;
        const auto p=wouff::load_ghost_library_policy(ghost_policy_path());
        g_ghost_policy_valid=p.has_value();
        if(p)g_ghost_library_policy=*p;
        else g_ghost_cleanup_status="Library settings unreadable. Automatic deletion disabled.";
    }
    static bool save_ghost_policy(const wouff::ghost_library_policy& next){
        if(!g_ghost_policy_valid||!wouff::save_ghost_library_policy(ghost_policy_path(),g_ghost_library_policy,next)){
            g_ghost_policy_valid=false;g_ghost_cleanup_status="Could not save library settings. Automatic deletion disabled until restart.";return false;
        }
        g_ghost_library_policy=next;return true;
    }

    // File operations run only on the UI side; all paths are local app-owned
    // names, and existing archives or unrelated files are never overwritten.
    static bool scan_ghost_candidates(bool announce=true){
        g_ghost_loaded=true;
        ensure_ghost_policy_loaded();
        try{
            const auto directory=ghost_directory();
            std::error_code ec;
            if(!std::filesystem::exists(directory,ec)){
                if(ec){g_ghost_archive_status="Could not inspect local archive folder.";return false;}
                g_ghost_candidates.clear();if(announce)g_ghost_archive_status="No saved ghosts yet.";return true;
            }
            const auto attr=::GetFileAttributesW(directory.c_str());
            if(attr==INVALID_FILE_ATTRIBUTES||!(attr&FILE_ATTRIBUTE_DIRECTORY)||(attr&FILE_ATTRIBUTE_REPARSE_POINT)){
                g_ghost_archive_status="Archive folder is not a regular directory.";return false;
            }
            struct candidate {std::filesystem::path path;std::filesystem::file_time_type time;};
            std::vector<candidate> files;
            size_t examined=0;
            for(const auto& item:std::filesystem::directory_iterator(directory)){
                if(++examined>4096)break;
                if(item.path().extension()!=L".wghost"||!ghost_file_plain(item.path()))continue;
                std::error_code read_ec;const auto bytes=item.file_size(read_ec);
                if(read_ec||!bytes||bytes>32ull*1024*1024)continue;
                const auto time=item.last_write_time(read_ec);if(read_ec)continue;
                files.push_back({item.path(),time});
            }
            std::sort(files.begin(),files.end(),[](const auto& a,const auto& b){if(a.time!=b.time)return a.time>b.time;return a.path>b.path;});
            std::vector<ghost_candidate_t> previews;
            for(const auto& file:files){
                if(previews.size()>=ghost_preview_limit&&g_ghost_library_policy.favorites.empty())break;
                std::ifstream in(file.path,std::ios::binary);
                if(!in)continue;
                auto preview=wouff::read_ghost_preview(in);
                if(!preview)continue;
                if(previews.size()>=ghost_preview_limit&&!g_ghost_library_policy.is_favorite(wouff::ghost_identity(*preview)))continue;
                const auto old=std::find_if(g_ghost_candidates.begin(),g_ghost_candidates.end(),
                    [&](const auto& item){return item.path==file.path&&item.modified==file.time;});
                const bool selected=old!=g_ghost_candidates.end()&&old->selected;
                const bool invalid=old!=g_ghost_candidates.end()&&old->legacy_invalid;
                if(old!=g_ghost_candidates.end()&&!preview->summary)preview->summary=old->preview.summary;
                previews.push_back({file.path,std::move(*preview),selected,file.time,invalid});
            }
            g_ghost_candidates.swap(previews);
            if(announce)g_ghost_archive_status="Indexed "+std::to_string(g_ghost_candidates.size())+" archive headers (128 recent plus favorites).";
            return true;
        }catch(...){g_ghost_archive_status="Could not inspect local ghost archives; previous selection retained.";return false;}
    }
    // V1 archives have no summary header. Validate one local file at a
    // time off the render thread, then cache the result by path and mtime.
    struct ghost_legacy_result {std::filesystem::path path;std::filesystem::file_time_type modified;std::optional<wouff::ghost_summary> summary;};
    static std::future<ghost_legacy_result> g_ghost_legacy_future;
    static void update_legacy_ghost_previews(){
        try{
            if(g_ghost_legacy_future.valid()){
                if(g_ghost_legacy_future.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready)return;
                auto result=g_ghost_legacy_future.get();
                for(auto& c:g_ghost_candidates)if(c.path==result.path&&c.modified==result.modified){
                    c.preview.summary=std::move(result.summary);
                    c.legacy_invalid=!c.preview.summary;break;
                }
            }
            const auto next=std::find_if(g_ghost_candidates.begin(),g_ghost_candidates.end(),[](const auto& c){return !c.preview.summary&&!c.legacy_invalid;});
            if(next==g_ghost_candidates.end())return;
            const auto path=next->path;const auto modified=next->modified;const auto preview=next->preview;
            g_ghost_legacy_future=std::async(std::launch::async,[path,modified,preview]{
                ghost_legacy_result result{path,modified,{}};
                try{
                    std::error_code ec;
                    if(!ghost_file_plain(path)||std::filesystem::last_write_time(path,ec)!=modified||ec)return result;
                    const auto bytes=std::filesystem::file_size(path,ec);
                    if(ec||bytes==0||bytes>wouff::ghost_transfer_max_bytes)return result;
                    std::ifstream in(path,std::ios::binary);if(!in)return result;
                    auto run=wouff::read_ghost_archive(in);
                    if(run&&run->label==preview.label&&run->map_key==preview.map_key&&run->build_key==preview.build_key&&run->poses.size()==preview.pose_count&&
                       std::filesystem::last_write_time(path,ec)==modified&&!ec)result.summary=wouff::summarize_ghost(*run);
                }catch(...){}
                return result;
            });
        }catch(...){}
    }
    static wouff::ghost_pose ghost_start_pose(const game_snapshot_t& snapshot){
        const auto p=snapshot.pawn_location;return {0,p.X,p.Y,p.Z,0.};
    }
    static bool preview_matches_start(const ghost_candidate_t& candidate,const game_snapshot_t& snapshot){
        return snapshot.ghost_eligible&&wouff::ghost_preview_compatible(candidate.preview,snapshot.ghost_map,
            "SDK_27499314",ghost_start_pose(snapshot));
    }
    static bool prepare_ghost_bank(const game_snapshot_t&,bool recording,bool rescan=true){
        const size_t previously_selected=static_cast<size_t>(std::count_if(g_ghost_candidates.begin(),g_ghost_candidates.end(),
            [](const auto& candidate){return candidate.selected;}));
        if(rescan&&!scan_ghost_candidates(false))return false;
        if(previously_selected!=static_cast<size_t>(std::count_if(g_ghost_candidates.begin(),g_ghost_candidates.end(),
            [](const auto& candidate){return candidate.selected;}))){
            g_ghost_session.replace_bank({},true);g_ghost_archive_status="A selected file disappeared from the recent list. Refresh and choose again.";return false;
        }
        const auto policy=wouff::choose_ghost_selection(previously_selected,g_ghost_auto_best);
        const bool manual=policy==wouff::ghost_selection_policy::selected_only;
        if(policy==wouff::ghost_selection_policy::none){
            if(!g_ghost_session.replace_bank({},true))return false;
            g_ghost_archive_status="No ghosts selected. Check one or more files, or opt into automatic best ghosts.";
            return true;
        }
        try{
            std::vector<wouff::ghost_run> selected;
            const size_t per_map=wouff::ghost_playback_limit(g_ghost_playback_limit.load());
            const size_t limit=manual?wouff::ghost_playback_limit(g_ghost_playback_limit.load()):wouff::ghost_max_staged;
            std::unordered_map<std::string,size_t> map_counts;std::size_t selected_memory=0;bool memory_limited=false;
            for(const auto& candidate:g_ghost_candidates){
                if(!wouff::include_ghost_candidate(policy,candidate.selected))continue;
                if(candidate.preview.build_key!="SDK_27499314"){
                    continue; // can still export archives built for other versions

                }
                if(manual&&selected.size()>=limit)break;
                const auto estimated=1024+candidate.preview.pose_count*sizeof(wouff::ghost_pose);
                if(manual&&!wouff::ghost_staging_fits(selected_memory,estimated)){memory_limited=true;break;}
                std::optional<wouff::ghost_run> run;
                if(ghost_file_plain(candidate.path)){
                    std::error_code ec;const auto bytes=std::filesystem::file_size(candidate.path,ec);
                    if(!ec&&bytes>0&&bytes<=32ull*1024*1024){
                        std::ifstream input(candidate.path,std::ios::binary);
                        if(input)run=wouff::read_ghost_archive(input);
                    }
                }
                if(!run||run->map_key!=candidate.preview.map_key||run->build_key!=candidate.preview.build_key||
                   run->label!=candidate.preview.label||run->poses.size()!=candidate.preview.pose_count||
                   run->scripted_tas!=candidate.preview.scripted_tas){
                    if(manual){g_ghost_archive_status="A selected archive could not be fully validated. Refresh and choose again.";return false;}
                    continue;
                }
                run->rig.reset(); // legacy V4 archives remain readable; animated playback only.
                const auto bytes=wouff::ghost_run_memory_bytes(*run);
                const bool duplicate=std::any_of(selected.begin(),selected.end(),[&](const auto& item){
                    return item.map_key==run->map_key&&item.build_key==run->build_key&&item.label==run->label;});
                if(duplicate){if(manual){g_ghost_archive_status="Selected archive identifiers are duplicated.";return false;}continue;}
                if(!manual){
                    if(run->scripted_tas||wouff::imported_ghost_label(run->label)||wouff::assisted_ghost_label(run->label)||wouff::partial_ghost_label(run->label))continue; // automatic personal ghosts are your own attempts
                    const auto score=wouff::rank_ghost(*run);
                    if(map_counts[run->map_key]>=per_map){
                        auto worst=selected.end();
                        for(auto it=selected.begin();it!=selected.end();++it){
                            if(it->map_key!=run->map_key)continue;
                            if(worst==selected.end()||wouff::better_ghost(wouff::rank_ghost(*worst),wouff::rank_ghost(*it)))worst=it;
                        }
                        if(worst!=selected.end()&&wouff::better_ghost(score,wouff::rank_ghost(*worst))){
                            const auto remaining=selected_memory-wouff::ghost_run_memory_bytes(*worst);
                            if(wouff::ghost_staging_fits(remaining,bytes)){selected_memory=remaining+bytes;*worst=std::move(*run);}
                            else memory_limited=true;
                        }
                        continue;
                    }
                    if(selected.size()>=limit)continue;
                }
                if(!wouff::ghost_staging_fits(selected_memory,bytes)){memory_limited=true;if(manual)break;continue;}
                selected_memory+=bytes;++map_counts[run->map_key];selected.push_back(std::move(*run));
            }
            if(selected.empty()&&!recording){g_ghost_session.replace_bank({},true);g_ghost_archive_status="No compatible validated ghosts in the requested selection.";return false;}
            const auto count=selected.size();
            if(manual)std::reverse(selected.begin(),selected.end());
            else std::stable_sort(selected.begin(),selected.end(),[](const auto& a,const auto& b){return wouff::better_ghost(wouff::rank_ghost(b),wouff::rank_ghost(a));}); // best played first in reverse iteration
            if(!g_ghost_session.replace_bank(std::move(selected),manual)){
                g_ghost_archive_status="Could not stage ghost selection; previous bank retained.";return false;
            }
            g_ghost_archive_status="Staged "+std::to_string(count)+" validated archives. Map and start position will be checked at GO.";
            if(memory_limited)g_ghost_archive_status+=" Replay memory budget reached; some selected archives will not play.";
            return true;
        }catch(...){g_ghost_archive_status="Could not validate selected ghost files; previous bank retained.";return false;}
    }

    static std::vector<wouff::ghost_profile_choice> capture_ghost_profile_choices(){
        if(g_ghost_profile_restage.load())return g_ghost_profile_choices;
        std::vector<wouff::ghost_profile_choice> saved;
        for(const auto& c:g_ghost_candidates)if(c.selected&&saved.size()<wouff::ghost_playback_limit(g_ghost_playback_limit.load()))
            saved.push_back({c.preview.map_key,c.preview.build_key,c.preview.label});
        return saved;
    }
    static void restore_ghost_profile_choices(const game_snapshot_t& snapshot){
        if(!g_ghost_profile_restage.load()||g_ghost_native_live.load())return;
        using S=wouff::ghost_state;const auto state=snapshot.ghost_status.state;
        if(state==S::armed_record||state==S::armed_play||state==S::running_record||state==S::running_play)return;
        // Never start from a previous profile's staged bank.
        if(!g_ghost_session.replace_bank({},true))return;
        if(!scan_ghost_candidates(false)){
            g_ghost_archive_status="Could not restore saved ghost selection; no previous ghosts will play.";
            g_ghost_profile_restage.store(false);return;
        }
        size_t restored=0;
        for(auto& c:g_ghost_candidates){
            const wouff::ghost_profile_choice id{c.preview.map_key,c.preview.build_key,c.preview.label};
            c.selected=restored<wouff::ghost_max_active&&std::find(g_ghost_profile_choices.begin(),g_ghost_profile_choices.end(),id)!=g_ghost_profile_choices.end();
            if(c.selected)++restored;
        }
        const bool missing=restored!=g_ghost_profile_choices.size();
        if(g_ghost_auto_play_enabled.load()&&!missing){
            if(!prepare_ghost_bank(snapshot,g_ghost_auto_record_enabled.load())){
                g_ghost_session.replace_bank({},true);
                g_ghost_archive_status="Saved ghost settings restored; select available archives before GO.";
            }
        }else if(missing){
            g_ghost_archive_status="Some saved ghosts are missing; review the restored selection before playback.";
        }
        g_ghost_profile_choices.clear();
        g_ghost_profile_restage.store(false);
    }
    static void save_completed_ghost(uint64_t completion,bool retry=false){
        if(!completion||(!retry&&completion==g_ghost_attempted))return;
        g_ghost_attempted=completion;
        g_ghost_save_failed=true;g_ghost_save_skipped=false;g_ghost_skipped_detail.clear();
        auto run=g_ghost_session.completed();
        if(!run||run->poses.empty()||!wouff::valid_ghost_token(run->label))return;
        if(!retry){
            const auto filter=wouff::unpack_ghost_save_filter(g_ghost_save_minimum.load());
            const auto summary=wouff::summarize_ghost(*run);
            const auto height=wouff::ghost_height_m(summary.peak_z_cm,summary.floor_cm.value_or(run->poses.front().z));
            if(!wouff::ghost_save_threshold_met(filter,height,summary.duration_ms)){
                g_ghost_save_failed=false;g_ghost_save_skipped=true;
                char details[192]{};
                std::snprintf(details,sizeof(details),"Ghost not saved: minimum run requirement not met (%.1f m %s, %.1f min).",
                    height.value_or(0.),summary.floor_cm?"peak height":"height gain",summary.duration_ms/60000.);
                g_ghost_skipped_detail=details;g_ghost_archive_status=details;return;
            }
        }
        try{
            const auto directory=ghost_directory();
            std::filesystem::create_directories(directory);
            const auto attr=::GetFileAttributesW(directory.c_str());
            if(attr==INVALID_FILE_ATTRIBUTES||!(attr&FILE_ATTRIBUTE_DIRECTORY)||(attr&FILE_ATTRIBUTE_REPARSE_POINT)){
                g_ghost_archive_status="Invalid local archive folder; run retained in memory.";return;
            }
            const auto basename=wouff::ghost_file_basename(*run);
            const auto final=directory/(basename+".wghost");
            const auto temporary=directory/(basename+".tmp");
            if(std::filesystem::exists(final)||std::filesystem::exists(temporary)){
                g_ghost_archive_status="Archive name already exists; no file overwritten.";return;
            }
            bool ok=false;
            {
                std::ofstream out(temporary,std::ios::binary|std::ios::trunc);
                if(out&&wouff::write_ghost_archive(out,*run)){out.flush();ok=out.good();out.close();ok=ok&&out.good();}
            }
            if(!ok){std::error_code ec;std::filesystem::remove(temporary,ec);g_ghost_archive_status="Could not write complete archive; run retained in memory.";return;}
            std::error_code ec;std::filesystem::rename(temporary,final,ec);
            if(ec){std::filesystem::remove(temporary,ec);g_ghost_archive_status="Could not publish archive; run retained in memory.";return;}
            g_ghost_save_failed=false;
            g_ghost_loaded=false;
            g_ghost_archive_status="Saved "+final.filename().string()+" ("+std::to_string(run->poses.size())+" samples).";
        }catch(...){g_ghost_archive_status="Could not save local ghost; run retained in memory.";}
    }
    // The Windows picker and all import file reads, parsing, serialization
    // and publication run on a single STA worker. Only the render owner
    // touches the archive list, filters, selected ghosts or playback bank.
    static wouff::ghost_import_job<wouff::ghost_import_result,wouff::ghost_import_context> g_ghost_import_job;
    static std::string g_ghost_import_status;
    static bool ghost_import_busy(){return g_ghost_import_job.busy();}
    static const char* ghost_import_pending_text(){
        const auto* context=g_ghost_import_job.context();
        const int phase=context?context->phase.load():0;
        return phase==1?"Validating ghost file...":phase==2?"Saving imported ghost...":"Choose a .wghost file in the Windows picker...";
    }
    static bool ghost_export_busy();
    static bool ghost_edit_idle();
    static void stop_ghost_import()noexcept{g_ghost_import_job.shutdown();}

    static void import_shared_ghost(HWND owner){
        if(ghost_import_busy()||ghost_export_busy())return;
        try{
            const auto directory=ghost_directory();
            const auto profile=g_mod_profile_applied;
            static uint64_t serial=0;
            const auto when=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            const auto token=std::to_string(when)+"_"+std::to_string(++serial);
            auto context=std::make_shared<wouff::ghost_import_context>();
            if(!g_ghost_import_job.start(std::move(context),[owner,directory,profile,token](wouff::ghost_import_context& control){
                return wouff::run_ghost_import(owner,directory,profile,token,control);
            }))return;
            g_ghost_import_status="Ghost import in progress.";
        }catch(...){g_ghost_import_status="Could not start the Ghost importer.";}
    }

    static void poll_ghost_import(){
        try{
            auto result=g_ghost_import_job.poll();if(!result)return;
            g_ghost_import_status=result->status;
            if(result->destination.empty())return;
            if(!result->candidate){
                g_ghost_loaded=false;return; // verified save, refresh headers next visit
            }
            auto& preview=*result->candidate;
            ghost_candidate_t imported{preview.path,std::move(preview.preview),false,preview.modified,false};
            std::error_code ec;
            if(!ghost_file_plain(imported.path)||std::filesystem::last_write_time(imported.path,ec)!=imported.modified||ec){
                g_ghost_import_status="Imported archive changed after saving. Refresh the library.";return;
            }
            // Insert this one verified preview, not a rescan of the entire
            // archive. Existing checked rows and list filters remain intact.
            const auto older=[](const ghost_candidate_t& a,const ghost_candidate_t& b){
                if(a.modified!=b.modified)return a.modified>b.modified;
                return a.path>b.path;
            };
            auto existing=std::find_if(g_ghost_candidates.begin(),g_ghost_candidates.end(),
                [&](const auto& c){return c.path==imported.path&&c.modified==imported.modified;});
            if(existing==g_ghost_candidates.end()){
                const auto position=std::lower_bound(g_ghost_candidates.begin(),g_ghost_candidates.end(),imported,older);
                existing=g_ghost_candidates.insert(position,std::move(imported));
            }
            const auto count=std::count_if(g_ghost_candidates.begin(),g_ghost_candidates.end(),[](const auto& c){return c.selected;});
            // Never change a live playback bank or silently check a result
            // hidden by the favorites filter. A changed profile wins.
            if(!existing->selected&&ghost_edit_idle()&&!g_ghost_profile_restage.load()&&
               result->profile==g_mod_profile_applied&&!g_ghost_favorites_only&&
               count<static_cast<std::ptrdiff_t>(wouff::ghost_playback_limit(g_ghost_playback_limit.load()))){
                existing->selected=true;
                g_ghost_import_status="Imported "+result->label+". Selected for next run; map and start checked at GO.";
                if(g_ghost_auto_play_enabled.load())g_ghost_limit_restage.edited();
            }else if(g_ghost_favorites_only){
                g_ghost_import_status+=" Clear the favorites filter to see the imported ghost.";
            }
        }catch(...){
            g_ghost_loaded=false;
            g_ghost_import_status="Could not update the ghost library. Refresh to see saved files.";
        }
    }
    // Export presents the original files in Explorer, with no archive copies.
    // COM shell work runs on a worker rather than the render callback.
    static std::future<std::string> g_ghost_export_future;
    static bool ghost_export_busy(){return g_ghost_export_future.valid();}
    static bool ghost_open_folder(const std::filesystem::path& directory){
        const auto result=reinterpret_cast<INT_PTR>(::ShellExecuteW(nullptr,L"open",directory.c_str(),nullptr,nullptr,SW_SHOWNORMAL));
        return result>32;
    }
    static bool ghost_export_regular_directory(const std::filesystem::path& directory){
        const auto attributes=::GetFileAttributesW(directory.c_str());
        return attributes!=INVALID_FILE_ATTRIBUTES&&(attributes&FILE_ATTRIBUTE_DIRECTORY)&&!(attributes&FILE_ATTRIBUTE_REPARSE_POINT);
    }
    static void poll_ghost_export(){
        if(!g_ghost_export_future.valid()||g_ghost_export_future.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready)return;
        try{g_ghost_archive_status=g_ghost_export_future.get();}
        catch(...){g_ghost_archive_status="Ghost export failed. Original archives unchanged.";}
    }
    static void open_ghost_archive_folder(){
        if(ghost_export_busy()||ghost_import_busy())return;
        try{
            auto directory=ghost_directory();
            g_ghost_export_future=std::async(std::launch::async,[directory]{
                try{
                    std::filesystem::create_directories(directory);
                    if(!ghost_export_regular_directory(directory))return std::string("Archive folder unavailable.");
                    return ghost_open_folder(directory)?std::string("Ghost archive folder opened."):std::string("Could not open Explorer. Your archives are unchanged.");
                }catch(...){return std::string("Could not open ghost archive folder.");}
            });
        }catch(...){g_ghost_archive_status="Could not open ghost archive folder.";}
    }
    static void export_selected_ghosts(){
        if(ghost_export_busy()||ghost_import_busy())return;
        std::vector<std::filesystem::path> selected;
        for(const auto& item:g_ghost_candidates)if(item.selected)selected.push_back(item.path);
        if(selected.empty())return;
        try{
            const auto directory=ghost_directory();
            g_ghost_archive_status="Opening selected original ghosts...";
            g_ghost_export_future=std::async(std::launch::async,[directory,selected=std::move(selected)]{
                const HRESULT init=::CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
                if(FAILED(init))return std::string("Could not initialise Explorer. Original archives unchanged.");
                struct com_scope{~com_scope(){::CoUninitialize();}} scope;
                struct shell_ids{
                    PIDLIST_ABSOLUTE folder=nullptr;
                    std::vector<PIDLIST_ABSOLUTE> files;
                    ~shell_ids(){for(auto id:files)::CoTaskMemFree(id);::CoTaskMemFree(folder);}
                } ids;
                try{
                    if(!ghost_export_regular_directory(directory)||
                       FAILED(::SHParseDisplayName(directory.c_str(),nullptr,&ids.folder,0,nullptr)))
                        return std::string("Archive folder unavailable.");
                    std::vector<PCUITEMID_CHILD> children;
                    ids.files.reserve(selected.size());children.reserve(selected.size());
                    for(const auto& path:selected){
                        if(path.parent_path()!=directory||path.extension()!=L".wghost"||!ghost_file_plain(path))continue;
                        PIDLIST_ABSOLUTE item=nullptr;
                        if(FAILED(::SHParseDisplayName(path.c_str(),nullptr,&item,0,nullptr)))continue;
                        ids.files.push_back(item);
                        children.push_back(reinterpret_cast<PCUITEMID_CHILD>(::ILFindLastID(item)));
                    }
                    if(children.empty())return std::string("No selected archive files found.");
                    const HRESULT result=::SHOpenFolderAndSelectItems(ids.folder,static_cast<UINT>(children.size()),children.data(),0);
                    if(FAILED(result))return std::string("Could not select files in Explorer. Original archives unchanged.");
                    return std::to_string(children.size())+" original ghost(s) selected in Explorer. Drag or copy them to share; no duplicates created.";
                }catch(...){return std::string("Could not show original archives.");}
            });
        }catch(...){g_ghost_archive_status="Could not open selected ghost files.";}
    }
    // Reversible removal: move selected regular files into a local Trash folder;
    // never follow junctions, overwrite archives or remove files outside the library.
    struct ghost_trash_item {std::filesystem::path original,trashed;};
    static std::vector<ghost_trash_item> g_ghost_last_removed;
    // Confirmation owns an immutable snapshot, not references into the list.
    // Execute file mutations outside ImGui's popup/child scopes next UI tick.
    static std::vector<ghost_candidate_t> g_ghost_remove_confirm,g_ghost_remove_request;
    static bool g_ghost_undo_requested=false;
    static bool g_ghost_empty_trash_requested=false;
    static std::string g_ghost_trash_status;
    static bool ghost_edit_idle(){
        return !ghost_import_busy()&&wouff::ghost_library_edit_allowed(g_ghost_session.status().state,g_ghost_native_live.load());
    }
    static bool ghost_directory_plain(const std::filesystem::path& path){
        const auto attr=::GetFileAttributesW(path.c_str());
        return attr!=INVALID_FILE_ATTRIBUTES&&(attr&FILE_ATTRIBUTE_DIRECTORY)&&!(attr&FILE_ATTRIBUTE_REPARSE_POINT);
    }
    static uint64_t ghost_trash_now_seconds(){
        const auto now=std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        return now>0?static_cast<uint64_t>(now):0;
    }
    static std::optional<std::filesystem::path> ghost_trash_destination(
            const std::filesystem::path& trash,const std::filesystem::path& original,uint64_t now){
        if(!now)return {};
        static uint64_t serial=0;
        for(int attempt=0;attempt<32;++attempt){
            const auto dest=trash/wouff::ghost_trash_name(original.filename().wstring(),now,
                (::GetTickCount64()<<10)+(++serial));
            if(::GetFileAttributesW(dest.c_str())==INVALID_FILE_ATTRIBUTES)return dest;
        }
        return {};
    }
    static bool delete_selected_ghosts(const std::vector<ghost_candidate_t>& targets){
        std::vector<ghost_trash_item> moved;
        try{
            const auto directory=ghost_directory(),trash=directory/L"Trash";
            if(!ghost_directory_plain(directory)){g_ghost_archive_status="Ghost folder unavailable.";return false;}
            std::filesystem::create_directory(trash);
            if(!ghost_directory_plain(trash)){g_ghost_archive_status="Trash folder is not a regular directory.";return false;}
            moved.reserve(targets.size());
            size_t skipped=0;const auto removed_at=ghost_trash_now_seconds();
            for(const auto& item:targets){
                std::error_code ec;
                if(item.path.parent_path()!=directory||item.path.extension()!=L".wghost"||!ghost_file_plain(item.path)||
                   std::filesystem::last_write_time(item.path,ec)!=item.modified||ec){++skipped;continue;}
                const auto destination=ghost_trash_destination(trash,item.path,removed_at);
                if(!destination){++skipped;continue;}
                moved.push_back({item.path,*destination});
                if(!::MoveFileExW(item.path.c_str(),destination->c_str(),MOVEFILE_WRITE_THROUGH)){moved.pop_back();++skipped;continue;}
            }
            const auto count=moved.size();
            if(count)g_ghost_last_removed=std::move(moved);
            g_ghost_archive_status="Moved "+std::to_string(count)+" ghost(s) to Trash; "+std::to_string(skipped)+" skipped. Trash keeps deleted ghosts for 24 hours.";
            return count!=0;
        }catch(...){if(!moved.empty())g_ghost_last_removed=std::move(moved);g_ghost_archive_status="Could not move all selected ghosts to Trash; check Undo or Trash.";return false;}
    }
    static bool undo_ghost_removal(){
        try{
            const auto directory=ghost_directory(),trash=directory/L"Trash";
            if(!ghost_directory_plain(directory)||!ghost_directory_plain(trash))return false;
            size_t count=0;
            for(auto it=g_ghost_last_removed.begin();it!=g_ghost_last_removed.end();){
                if(it->original.parent_path()!=directory||it->trashed.parent_path()!=trash||!ghost_file_plain(it->trashed)||
                   !::MoveFileExW(it->trashed.c_str(),it->original.c_str(),MOVEFILE_WRITE_THROUGH)){++it;continue;}
                it=g_ghost_last_removed.erase(it);++count;
            }
            g_ghost_archive_status="Restored "+std::to_string(count)+" ghost(s); "+std::to_string(g_ghost_last_removed.size())+" still in Trash.";
            return count!=0;
        }catch(...){g_ghost_archive_status="Could not restore files; Trash retained.";return false;}
    }
    static void process_ghost_library_edits(const game_snapshot_t& snapshot){
        if(g_ghost_remove_request.empty()&&!g_ghost_undo_requested)return;
        // The previous rendered snapshot is not sufficient; the native run
        // may have started while confirmation was open. Never edit a live bank.
        auto targets=std::move(g_ghost_remove_request);g_ghost_remove_request.clear();
        const bool undo=std::exchange(g_ghost_undo_requested,false);
        if(!ghost_edit_idle()||!g_ghost_session.replace_bank({},true)){
            g_ghost_archive_status="Archive edit cancelled: return to the lobby and try again.";return;
        }
        if(undo)undo_ghost_removal();else delete_selected_ghosts(targets);
        const auto result=g_ghost_archive_status;
        if(!scan_ghost_candidates(false))return;
        // One rescan, and only stage when playback is actually enabled.
        if(g_ghost_auto_play_enabled.load()&&ghost_edit_idle())
            if(!prepare_ghost_bank(snapshot,g_ghost_auto_record_enabled.load(),false))g_ghost_session.replace_bank({},true);
        g_ghost_archive_status=result;
    }
    // Only direct-child archives already in Trash are eligible. Never use
    // run age as deletion age, and never recurse into other directories.
    static void process_ghost_trash(const game_snapshot_t& snapshot){
        static std::optional<std::filesystem::directory_iterator> cursor;
        static uint64_t next_scan=0;
        static bool empty=false;
        static size_t removed=0,adopted=0,failed=0;
        if(!snapshot.world_valid||!ghost_edit_idle()||ghost_export_busy()||
            !g_ghost_remove_request.empty()||g_ghost_undo_requested)return;
        if(std::exchange(g_ghost_empty_trash_requested,false)){
            empty=true;cursor.reset();next_scan=0;
        }
        const auto tick=::GetTickCount64();
        const auto now=ghost_trash_now_seconds();
        if(!now)return;
        try{
            const auto directory=ghost_directory(),trash=directory/L"Trash";
            const auto plain=[&]{return ghost_edit_idle()&&ghost_directory_plain(directory)&&ghost_directory_plain(trash);};
            if(!cursor){
                if(!empty&&tick<next_scan)return;
                next_scan=tick+300000;removed=adopted=failed=0;
                if(!plain()){
                    if(empty){g_ghost_trash_status="Trash is empty or unavailable.";empty=false;}
                    return;
                }
                cursor.emplace(trash);
                if(empty)g_ghost_trash_status="Emptying Trash...";
            }
            for(int n=0;n<4&&*cursor!=std::filesystem::directory_iterator{};++n){
                if(!plain())return;
                const auto path=(**cursor).path();++*cursor;
                if(!wouff::ghost_trash_direct_archive(trash,path)||!ghost_file_plain(path))continue;
                const auto name=path.filename().wstring();
                const auto stamp=wouff::ghost_trash_removed_at(name);
                if(empty||wouff::ghost_trash_expired(name,now)){
                    if(!plain()||!ghost_file_plain(path)||!::DeleteFileW(path.c_str())){++failed;continue;}
                    ++removed;
                    std::erase_if(g_ghost_last_removed,[&](const auto& item){return item.trashed==path;});
                }else if(!stamp){
                    // Old versions did not record deletion time. Give existing
                    // Trash files a fresh 24-hour grace period, preserving bytes.
                    const auto destination=ghost_trash_destination(trash,path,now);
                    if(destination&&plain()&&ghost_file_plain(path)&&
                        ::MoveFileExW(path.c_str(),destination->c_str(),MOVEFILE_WRITE_THROUGH)){
                        ++adopted;
                        for(auto& item:g_ghost_last_removed)if(item.trashed==path)item.trashed=*destination;
                    }
                }
            }
            if(*cursor==std::filesystem::directory_iterator{}){
                cursor.reset();
                if(empty||removed||adopted||failed){
                    g_ghost_trash_status=std::to_string(removed)+" ghost(s) removed from Trash.";
                    if(adopted)g_ghost_trash_status+=" "+std::to_string(adopted)+" older entries now have a 24-hour grace period.";
                    if(failed)g_ghost_trash_status+=" "+std::to_string(failed)+" could not be removed.";
                }
                empty=false;
            }
        }catch(...){
            cursor.reset();empty=false;g_ghost_trash_status="Trash cleanup interrupted. Remaining files retained.";
        }
    }
    // Age-based permanent cleanup is opt-in and runs once per session, in
    // menus/lobby only, a few directory entries per frame. Never touches
    // Exports, Trash, other folders, invalid files, favorites or saved picks.
    static void process_ghost_auto_cleanup(const game_snapshot_t& snapshot){
        ensure_ghost_policy_loaded();
        static std::optional<std::filesystem::directory_iterator> cursor;
        static uint64_t freed=0;static size_t removed=0;
        static std::vector<wouff::ghost_profile_choice> saved_picks;
        if(!g_ghost_policy_valid||!g_ghost_library_policy.auto_cleanup){
            cursor.reset();return;
        }
        if(!g_mod_profiles_loaded||!g_mod_profiles_writable||g_ghost_profile_restage.load()||
           !snapshot.world_valid||snapshot.gs_game_valid||snapshot.ghost_eligible||!ghost_edit_idle()||
           ghost_export_busy()||!g_ghost_remove_request.empty()||g_ghost_undo_requested)return;
        try{
            const auto directory=ghost_directory();
            if(g_ghost_cleanup_pending){
                cursor.reset();freed=0;removed=0;
                // Re-read persisted settings; if externally changed, fail closed.
                const auto policy=wouff::load_ghost_library_policy(ghost_policy_path());
                const auto profiles=mod_profile_store().load();
                if(!policy||*policy!=g_ghost_library_policy||!profiles){
                    g_ghost_policy_valid=false;g_ghost_cleanup_status="Cleanup skipped: settings changed or unreadable. Restart to reload.";return;
                }
                saved_picks.clear();
                for(const auto& p:profiles->entries)
                    for(const auto& id:p.settings.ghost_selection)saved_picks.push_back(id);
                if(!ghost_directory_plain(directory)){g_ghost_cleanup_pending=false;return;}
                cursor.emplace(directory);g_ghost_cleanup_pending=false;
                g_ghost_cleanup_status="Checking old archives...";
            }
            if(!cursor)return;
            const auto persisted=wouff::load_ghost_library_policy(ghost_policy_path());
            if(!persisted||*persisted!=g_ghost_library_policy){
                cursor.reset();g_ghost_policy_valid=false;g_ghost_cleanup_status="Cleanup skipped: library settings changed. Restart to reload.";return;
            }
            for(int n=0;n<4&&*cursor!=std::filesystem::directory_iterator{};++n){
                if(!ghost_edit_idle()||!ghost_directory_plain(directory))return;
                const auto item=**cursor;++*cursor;
                auto protected_ids=saved_picks;
                for(const auto& c:g_ghost_candidates)if(c.selected)protected_ids.push_back(wouff::ghost_identity(c.preview));
                for(const auto& p:g_mod_profiles.entries)
                    for(const auto& pick:p.settings.ghost_selection)protected_ids.push_back(pick);
                // Recheck the policy before any destructive operation; cross-session
                // edits or an unreadable policy must stop automatic cleanup.
                const auto guard=[&]{
                    return ghost_edit_idle()&&g_ghost_policy_valid&&
                        g_ghost_library_policy.auto_cleanup;
                };
                if(const auto bytes=wouff::expire_ghost_file(directory,item.path(),g_ghost_library_policy,protected_ids,
                      std::filesystem::file_time_type::clock::now(),guard)){++removed;freed+=*bytes;}

            }
            if(*cursor==std::filesystem::directory_iterator{}){
                cursor.reset();
                if(removed)scan_ghost_candidates(false);
                g_ghost_cleanup_status="Automatic cleanup: "+std::to_string(removed)+" old ghost(s) removed, "+
                    std::to_string(freed/1024/1024)+" MiB freed. Favorites and saved selections protected.";
            }
        }catch(...){cursor.reset();g_ghost_cleanup_pending=false;g_ghost_cleanup_status="Cleanup interrupted. Remaining archives unchanged.";}
    }
    static void draw_ghost_library_policy(){
        ensure_ghost_policy_loaded();
        if(!g_ghost_policy_valid){ImGui::TextWrapped("%s",g_ghost_cleanup_status.c_str());return;}
        bool enabled=g_ghost_library_policy.auto_cleanup;
        if(ImGui::Checkbox("Automatically clean old ghosts",&enabled)){
            if(enabled)ImGui::OpenPopup("Enable automatic ghost cleanup?");
            else {auto next=g_ghost_library_policy;next.auto_cleanup=false;save_ghost_policy(next);}
        }
        static int days=g_ghost_library_policy.retention_days;
        ImGui::SliderInt("Keep ghosts (days)",&days,1,365);
        if(ImGui::IsItemDeactivatedAfterEdit()&&days!=g_ghost_library_policy.retention_days){
            auto next=g_ghost_library_policy;next.retention_days=days;
            if(save_ghost_policy(next))g_ghost_cleanup_pending=true;
        }
        if(ImGui::BeginPopupModal("Enable automatic ghost cleanup?",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){
            ImGui::TextWrapped("Permanently delete archives older than %d days in the lobby. Favorites and saved selections are protected. Mark important ghosts as favorites first.",g_ghost_library_policy.retention_days);
            if(ImGui::Button("Enable cleanup")){
                auto next=g_ghost_library_policy;next.auto_cleanup=true;
                if(save_ghost_policy(next))g_ghost_cleanup_pending=true;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();if(ImGui::Button("Cancel"))ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
        ImGui::TextWrapped("Favorites and saved selections are always protected. Cleanup only runs outside a game.");
        if(!g_ghost_cleanup_status.empty())ImGui::TextWrapped("%s",g_ghost_cleanup_status.c_str());
    }
    // Draw the icon rather than relying on a star glyph in the custom UI font.
    // The button keeps the same keyboard/navigation and per-row ImGui ID.
    static bool draw_ghost_favorite_star(bool favorite){
        const float side=ImGui::GetFrameHeight();
        ImGui::PushStyleColor(ImGuiCol_Button,ImVec4(0.f,0.f,0.f,0.f));
        const bool pressed=ImGui::Button("##favorite",ImVec2(side,side));
        ImGui::PopStyleColor();
        const auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();
        const ImVec2 center{(a.x+b.x)*.5f,(a.y+b.y)*.5f};
        const float radius=side*.34f;
        constexpr float pi=3.14159265358979323846f;
        ImVec2 points[10];
        for(int i=0;i<10;++i){
            const float theta=-pi*.5f+float(i)*pi*.2f;
            const float r=(i%2)?radius*.46f:radius;
            points[i]={center.x+std::cos(theta)*r,center.y+std::sin(theta)*r};
        }
        const auto color=favorite?ImGui::GetColorU32(ImVec4(.99f,.76f,.27f,1.f)):
            ImGui::GetColorU32(ImGui::IsItemHovered()?ImGuiCol_Text:ImGuiCol_TextDisabled);
        auto* draw=ImGui::GetWindowDrawList();
        if(favorite)for(int i=0;i<10;++i)draw->AddTriangleFilled(center,points[i],points[(i+1)%10],color);
        for(int i=0;i<10;++i)draw->AddLine(points[i],points[(i+1)%10],color,1.3f);
        if(ImGui::IsItemHovered())ImGui::SetTooltip("%s",favorite?"Remove from favorites":"Add to favorites (protected from automatic cleanup)");
        return pressed;
    }
    static std::unordered_map<std::string,double> g_ghost_floor_cache;
    static std::string ghost_display_label(const ghost_candidate_t& c,const game_snapshot_t& snapshot){
        std::string name=c.preview.summary&&!c.preview.summary->player.empty()?c.preview.summary->player:
            (wouff::imported_ghost_label(c.preview.label)?"Imported ghost":"Personal ghost");
        if(wouff::assisted_ghost_label(c.preview.label))name+=" [Assisted]";
        if(wouff::partial_ghost_label(c.preview.label))name+=" [Partial]";
        if(!c.preview.summary)return name+" | "+wouff::ghost_map_display(c.preview.map_key)+(wouff::race_ghost_label(c.preview.label)?" | RACE":"")+(wouff::wings_ghost_label(c.preview.label)?" | WINGS":"")+(c.legacy_invalid?" | Invalid archive":" | Reading run details...");
        const auto& details=*c.preview.summary;
        auto floor=details.floor_cm;
        if(!floor&&snapshot.ghost_floor_valid&&c.preview.map_key==snapshot.ghost_map)floor=snapshot.ghost_floor_cm;
        if(!floor){const auto known=g_ghost_floor_cache.find(c.preview.map_key);if(known!=g_ghost_floor_cache.end())floor=known->second;}
        const auto height=wouff::ghost_height_m(details.peak_z_cm,floor.value_or(c.preview.start.z));
        char stats[128]{};
        const auto secs=details.duration_ms/1000;
        if(height)std::snprintf(stats,sizeof(stats)," | %.1f m%s | %02llu:%02llu.%01llu",*height,floor?" max":" gain",
            static_cast<unsigned long long>(secs/60),static_cast<unsigned long long>(secs%60),static_cast<unsigned long long>((details.duration_ms%1000)/100));
        else std::snprintf(stats,sizeof(stats)," | Height N/A | %02llu:%02llu",static_cast<unsigned long long>(secs/60),static_cast<unsigned long long>(secs%60));
        const auto map=wouff::ghost_map_display(c.preview.map_key);
        return name+stats+" | "+map+(wouff::race_ghost_label(c.preview.label)?" | RACE":"")+(wouff::wings_ghost_label(c.preview.label)?" | WINGS":"");
    }
    static const char* ghost_state_name(wouff::ghost_state state){
        using S=wouff::ghost_state;
        switch(state){
            case S::armed_record:return "Armed: waiting for native start";
            case S::armed_play:return "Armed: waiting for native start";
            case S::running_record:return "Recording local practice run";
            case S::running_play:return "Playing compatible practice ghosts";
            case S::saved:return "Attempt ended (full or partial)";
            case S::saved_prefix:return "Attempt interrupted: valid recorded part retained";
            case S::stopped:return "Stopped";
            case S::cancelled:return "Cancelled: explicit cancel or strict recording option";
            case S::incompatible:return "No compatible archive within 2 m of this start";
            case S::invalid:return "Invalid context";
            default:return "Idle";
        }
    }
    // One non-scrolling table cell provides its own content-sized card and a
    // real work rect for wrapped text/controls. No cached height or hidden
    // child scrollbar: the page owns vertical scrolling, including when a
    // status message, longer label or extra control increases card height.
    using wouff::studio_card_visual;
    using wouff::studio_card;
    static void studio_balance_bottoms(const studio_card_visual& a,const studio_card_visual& b){
        if(!a.valid||!b.valid)return;
        const auto& shorter=a.max.y<b.max.y?a:b;
        const auto& taller=a.max.y<b.max.y?b:a;
        const float extension=wouff::studio_stack_extension(shorter.max.y,taller.max.y);
        if(extension<=0.f)return;
        const float y=shorter.max.y+extension;
        auto* draw=ImGui::GetWindowDrawList();
        const auto background=ImGui::GetColorU32(ImVec4(.098f,.110f,.155f,1.f));
        const auto border=ImGui::GetColorU32(ImVec4(.24f,.26f,.34f,1.f));
        // Extend just the panel surface within the already allocated row.
        // Same-frame bounds; no change to any widget position or scroll size.
        draw->AddRectFilled({shorter.min.x+1.f,shorter.max.y-1.f},{shorter.max.x-1.f,y},background);
        draw->AddLine({shorter.min.x,shorter.max.y-1.f},{shorter.min.x,y},border);
        draw->AddLine({shorter.max.x-1.f,shorter.max.y-1.f},{shorter.max.x-1.f,y},border);
        draw->AddLine({shorter.min.x,y},{shorter.max.x,y},border);
        draw->AddRectFilled({shorter.min.x+1.f,shorter.max.y-4.f},{shorter.min.x+5.f,y-3.f},shorter.accent,2.f);
    }
    // A configured switch uses green or purple; decorative category
    // accents remain independent. Snapshot each state once per ImGui frame,
    // so the title, stripe and native toggle always agree.
    static ImVec4 studio_feature_accent(bool enabled){
        return enabled?ImVec4(.43f,.88f,.67f,1.f):ImVec4(.72f,.55f,1.f,1.f);
    }
    template<class A,class B>
    static void studio_pair(const char* a,const char* b,ImVec4 accent_a,ImVec4 accent_b,A first,B second){
        constexpr float gap=14.f;
        const auto layout=wouff::make_studio_pair(ImGui::GetContentRegionAvail().x,gap);
        const auto first_card=studio_card(a,a,accent_a,layout.card_width,first);
        if(layout.columns==2)ImGui::SameLine(0,gap);
        const auto second_card=studio_card(b,b,accent_b,layout.card_width,second);
        if(layout.columns==2)studio_balance_bottoms(first_card,second_card);
        ImGui::Spacing();
    }
    template<class A,class B>
    static void studio_pair(const char* a,const char* b,ImVec4 accent,A first,B second){
        studio_pair(a,b,accent,accent,first,second);
    }
    // Independent column stacks in one table row. A long card in the
    // left column no longer forces an empty matching-height right card.
    template<class A,class B>
    static void studio_stacked_pair(A first,B second){
        const float width=ImGui::GetContentRegionAvail().x;
        const auto layout=wouff::make_studio_pair(width);
        if(layout.columns==1){
            first();ImGui::Spacing();second();return;
        }
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,{7.f,0.f});
        constexpr ImGuiTableFlags flags=ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_NoSavedSettings|ImGuiTableFlags_NoPadOuterX;
        if(ImGui::BeginTable("##independent_stacks",2,flags,{width,0.f})){
            ImGui::TableSetupColumn("##left",ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("##right",ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableNextRow();
            studio_card_visual a{},b{};
            if(ImGui::TableSetColumnIndex(0)){
                if constexpr(std::is_same_v<decltype(first()),studio_card_visual>)a=first();else first();
            }
            if(ImGui::TableSetColumnIndex(1)){
                if constexpr(std::is_same_v<decltype(second()),studio_card_visual>)b=second();else second();
            }
            ImGui::EndTable();studio_balance_bottoms(a,b);
        }
        ImGui::PopStyleVar();
    }
    static void studio_heading(const char* title){
        auto* font=ImGui::GetFont();
        const float width=std::max(1.f,ImGui::GetContentRegionAvail().x);
        const auto measured=font->CalcTextSizeA(25.f,std::numeric_limits<float>::max(),width,title,nullptr);
        ImGui::GetWindowDrawList()->AddText(font,25.f,ImGui::GetCursorScreenPos(),IM_COL32(232,236,248,255),title,nullptr,width);
        ImGui::Dummy({std::min(width,measured.x),std::max(30.f,measured.y+5.f)});
    }
    // Compact status control. The stable ID does not change with the ON/OFF label.
    // Reserve only the tallest measured message at the current wrap width.
    // Status changes alter text/color, never the positions of later controls.
    static void studio_status_row(const char* current,std::initializer_list<const char*> states,
                                  ImVec4 color=ImVec4(.68f,.70f,.75f,1.f)){
        const float width=std::max(1.f,ImGui::GetContentRegionAvail().x);
        auto* font=ImGui::GetFont();const float size=ImGui::GetFontSize();
        const auto measure=[&](const char* text){return font->CalcTextSizeA(size,std::numeric_limits<float>::max(),width,text).y;};
        float height=size;
        for(const auto* alternative:states)height=wouff::studio_status_height(height,measure(alternative));
        height=wouff::studio_status_height(height,measure(current));
        ImGui::GetWindowDrawList()->AddText(font,size,ImGui::GetCursorScreenPos(),ImGui::GetColorU32(color),current,nullptr,width);
        ImGui::Dummy({width,height});
    }
    static bool studio_toggle(const char* label,bool value,float max_width=0.f){
        return wouff::studio_toggle(label,value,max_width);
    }
    // Global preference read before UE starts by the Steam wrapper. Do not
    // embed it in named practice profiles; loading one cannot reset a player's
    // startup choice, and Mod OFF does not delete the preference.
    static std::filesystem::path startup_intro_path(){
        wchar_t executable[4096]{};
        const auto count=::GetModuleFileNameW(nullptr,executable,4096);
        if(!count||count>=4096)return {};
        const auto image=std::filesystem::path(executable);
        if(::CompareStringOrdinal(image.filename().c_str(),-1,L"ChainedTogether-Win64-Shipping.exe",-1,TRUE)!=CSTR_EQUAL)return {};
        return image.parent_path()/L"WouffSkipIntro.txt";
    }
    static std::optional<bool> read_startup_intro(){
        try{
            const auto path=startup_intro_path();
            if(path.empty())return {};
            const auto handle=::CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
            if(handle==INVALID_HANDLE_VALUE){
                if(::GetLastError()==ERROR_FILE_NOT_FOUND)return wouff::default_skip_game_intro;
                return {};
            }
            BY_HANDLE_FILE_INFORMATION info{};char bytes[2]{};DWORD count=0;
            const bool valid=::GetFileInformationByHandle(handle,&info)&&
                !(info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))&&
                info.nFileSizeHigh==0&&info.nFileSizeLow==1&&::ReadFile(handle,bytes,2,&count,nullptr)&&count==1;
            ::CloseHandle(handle);
            return valid?wouff::decode_startup_intro(std::string_view(bytes,count)):std::nullopt;
        }catch(...){return {};}
    }
    static void resolve_race_channel(){
        // Explicit Dev opt-in; manual DLL installs default to Public.
        try{
            const auto intro=startup_intro_path();
            if(intro.empty())return;
            const auto marker=intro.parent_path()/L"WouffProfileLauncher"/L"v3"/L"UpdateChannel.txt";
            const auto kind=wouff::profile_path_type(marker);
            if(kind==wouff::profile_path_kind::regular){
                if(std::filesystem::file_size(marker)>16)return;
                std::ifstream in(marker);std::string value,extra;
                g_race_dev_channel.store((in>>value)&&value=="Dev"&&!(in>>extra));
            }else if(kind==wouff::profile_path_kind::missing){
                const auto meta=wouff::read_json_profile_file(mod_profile_store().startup_path());
                if(meta&&meta->is_object()&&meta->contains("next_launch")&&meta->at("next_launch").is_object())
                    g_race_dev_channel.store(meta->at("next_launch").value("update_channel",std::string{})=="Dev");
            }
        }catch(...){g_race_dev_channel.store(false);}
    }
    static void ensure_launch_json_initialized(){
        try{
            const auto path=mod_profile_store().startup_path();
            auto meta=wouff::read_json_profile_file(path);
            if(!meta||!meta->is_object())return;
            if(meta->contains("next_launch")){
                if(!g_race_dev_channel.load()&&meta->at("next_launch").is_object()){
                    auto result=*meta;result["next_launch"]["race_enabled"]=false;
                    if(result!=*meta&&wouff::read_json_profile_file(path)==meta)wouff::atomic_profile_json_write(path,result);
                }
                return;
            }
            const auto intro=read_startup_intro();if(!intro)return;
            const auto win64=startup_intro_path().parent_path();if(win64.empty())return;
            const auto channelPath=win64/L"WouffProfileLauncher"/L"v3"/L"UpdateChannel.txt";
            std::string channel="Public";
            if(wouff::profile_path_type(channelPath)==wouff::profile_path_kind::regular){
                std::ifstream in(channelPath);std::string value;in>>value;
                if(value=="Dev"||value=="Public")channel=value;else return;
            }
            const auto& installed=installed_profile_info();
            auto result=*meta;
            result["next_launch"]={{"mod_enabled",true},{"race_enabled",g_race_dev_channel.load()&&installed.race_pak},
                {"bhop_patch",wouff::settings_profile_store::installed_bhop_patch_name(installed.known)},
                {"skip_game_intro",*intro},{"update_channel",channel}};
            if(wouff::read_json_profile_file(path)==meta)wouff::atomic_profile_json_write(path,result);
        }catch(...){}
    }
    static bool sync_json_intro_choice(bool enabled){
        ensure_launch_json_initialized();
        try{
            const auto path=mod_profile_store().startup_path();const auto meta=wouff::read_json_profile_file(path);
            if(!meta||!meta->is_object()||!meta->contains("next_launch")||!meta->at("next_launch").is_object())return false;
            auto result=*meta;result["next_launch"]["skip_game_intro"]=enabled;
            if(result==*meta)return true;
            return wouff::read_json_profile_file(path)==meta&&wouff::atomic_profile_json_write(path,result);
        }catch(...){return false;}
    }
    static bool save_startup_intro(bool enabled){
        try{
            const auto target=startup_intro_path();
            if(target.empty())return false;
            const DWORD attrs=::GetFileAttributesW(target.c_str());
            const bool exists=attrs!=INVALID_FILE_ATTRIBUTES;
            if(exists&&(attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return false;
            if(!exists&&::GetLastError()!=ERROR_FILE_NOT_FOUND)return false;
            const auto tmp=std::filesystem::path(target.wstring()+L".tmp."+std::to_wstring(::GetCurrentProcessId())+L"."+std::to_wstring(::GetTickCount64()));
            const auto handle=::CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(handle==INVALID_HANDLE_VALUE)return false;
            const char byte=wouff::encode_startup_intro(enabled);DWORD count=0;
            const bool written=::WriteFile(handle,&byte,1,&count,nullptr)&&count==1&&::FlushFileBuffers(handle);
            ::CloseHandle(handle);
            if(!written||!::MoveFileExW(tmp.c_str(),target.c_str(),MOVEFILE_WRITE_THROUGH|(exists?MOVEFILE_REPLACE_EXISTING:0))){
                ::DeleteFileW(tmp.c_str());return false;
            }
            return read_startup_intro()==enabled&&sync_json_intro_choice(enabled);
        }catch(...){return false;}
    }
    struct startup_intro_ui_state{
        std::optional<bool> enabled=read_startup_intro();
        bool save_failed=false;
    };
    static startup_intro_ui_state& startup_intro_state(){
        static startup_intro_ui_state state;
        return state;
    }
    static void draw_startup_intro_settings(){
        auto& state=startup_intro_state();
        if(studio_toggle("Skip game intro",state.enabled.value_or(false))){
            const bool next=!state.enabled.value_or(false);
            state.save_failed=!save_startup_intro(next);
            state.enabled=read_startup_intro();
        }
        ImGui::TextWrapped("Startup videos only. Applies next launch through the Wouff launcher.");
        if(state.save_failed||!state.enabled){
            ImGui::TextColored(ImVec4(1.f,.55f,.42f,1.f),"Could not save or read startup preference.");
        }
    }
    // Global link routing is independent of named practice profiles.
    // Atomic single-byte preference with verified read-back, like Startup.
    static std::filesystem::path external_link_preference_path(){
        return g_file_manager.get_project_folder("config").get_path()/L"LinkOpening.txt";
    }
    static std::optional<wouff::external_link_preference> read_external_link_preference(){
        try{
            const auto path=external_link_preference_path();
            if(path.empty())return {};
            const auto handle=::CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
            if(handle==INVALID_HANDLE_VALUE){
                if(::GetLastError()==ERROR_FILE_NOT_FOUND)return wouff::default_external_link_preference;
                return {};
            }
            BY_HANDLE_FILE_INFORMATION info{};char bytes[2]{};DWORD count=0;
            const bool valid=::GetFileInformationByHandle(handle,&info)&&
                !(info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))&&
                info.nFileSizeHigh==0&&info.nFileSizeLow==1&&::ReadFile(handle,bytes,2,&count,nullptr)&&count==1;
            ::CloseHandle(handle);
            return valid?wouff::decode_link_preference(std::string_view(bytes,count)):std::nullopt;
        }catch(...){return {};}
    }
    static bool save_external_link_preference(wouff::external_link_preference preference){
        try{
            const auto target=external_link_preference_path();
            if(target.empty())return false;
            const DWORD attrs=::GetFileAttributesW(target.c_str());
            const bool exists=attrs!=INVALID_FILE_ATTRIBUTES;
            if(exists&&(attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return false;
            if(!exists&&::GetLastError()!=ERROR_FILE_NOT_FOUND)return false;
            const auto tmp=std::filesystem::path(target.wstring()+L".tmp."+std::to_wstring(::GetCurrentProcessId())+L"."+std::to_wstring(::GetTickCount64()));
            const auto handle=::CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(handle==INVALID_HANDLE_VALUE)return false;
            const char byte=wouff::encode_link_preference(preference);DWORD count=0;
            const bool written=::WriteFile(handle,&byte,1,&count,nullptr)&&count==1&&::FlushFileBuffers(handle);
            ::CloseHandle(handle);
            if(!written||!::MoveFileExW(tmp.c_str(),target.c_str(),MOVEFILE_WRITE_THROUGH|(exists?MOVEFILE_REPLACE_EXISTING:0))){
                ::DeleteFileW(tmp.c_str());return false;
            }
            return read_external_link_preference()==preference;
        }catch(...){return false;}
    }
    struct external_link_ui_state{
        std::optional<wouff::external_link_preference> preference=read_external_link_preference();
        bool save_failed=false;
    };
    static external_link_ui_state& external_link_settings(){
        static external_link_ui_state state;
        return state;
    }
    static wouff::external_link_preference selected_link_preference(){
        return external_link_settings().preference.value_or(wouff::default_external_link_preference);
    }
    static const char* link_route_hint(wouff::external_link_preference preference){
        return preference==wouff::external_link_preference::browser?"Opens in your default browser.":"Steam Overlay if available, otherwise your browser.";
    }
    static void draw_external_link_settings(){
        using P=wouff::external_link_preference;
        auto& state=external_link_settings();
        const auto preference=selected_link_preference();
        const char* labels[]={"Steam Overlay","Browser"};
        ImGui::TextUnformatted("Open links in");
        studio_next_item(176.f);
        ImGui::SetNextItemWidth(std::min(176.f,std::max(1.f,ImGui::GetContentRegionAvail().x)));
        if(ImGui::BeginCombo("##external_link_route",labels[static_cast<unsigned>(preference)])){
            for(unsigned n=0;n<2;++n){
                const auto next=static_cast<P>(n);
                if(ImGui::Selectable(labels[n],next==preference)){
                    state.save_failed=!save_external_link_preference(next);
                    if(!state.save_failed)state.preference=next;
                }
                if(next==preference)ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        studio_status_row(link_route_hint(selected_link_preference()),{"Steam Overlay if available, otherwise your browser.","Opens in your default browser."});
        studio_status_row(state.save_failed?"Could not save. Previous choice kept.":!state.preference?"Could not read preference; using Steam Overlay.":"Global choice, independent of profiles.",
            {"Could not save. Previous choice kept.","Could not read preference; using Steam Overlay.","Global choice, independent of profiles."},
            state.save_failed||!state.preference?ImVec4(1.f,.55f,.42f,1.f):ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    }
    static bool g_global_json_loaded=false,g_global_json_writable=true;
    static std::array<std::array<int,4>,2> g_json_window_rects{};
    static HWND owned_diagnostic_console(){DWORD pids[2]{};auto h=::GetConsoleWindow();return h&&::GetConsoleProcessList(pids,2)==1&&pids[0]==::GetCurrentProcessId()?h:nullptr;}
    static std::optional<wouff::profile_json> g_global_json_saved;
    static wouff::global_preferences_json capture_global_json(bool open){
        wouff::global_preferences_json g;g.menu_primary=g_gui_toggle.get_vk_value();g.menu_secondary=g_gui_toggle_secondary.get_vk_value();
        g.menu_open_at_startup=open;g.discord_enabled=g_discord_choice.load()==1;
        g.external_links=selected_link_preference()==wouff::external_link_preference::browser?"browser":"steam_overlay";
        ensure_ghost_policy_loaded();g.ghost_favorites_only=g_ghost_favorites_only;
        if(g_ghost_policy_valid){g.ghost_auto_cleanup=g_ghost_library_policy.auto_cleanup;g.ghost_retention_days=g_ghost_library_policy.retention_days;}
        if(const auto console=owned_diagnostic_console())g.diagnostic_console_visible=::IsWindowVisible(console)!=FALSE;
        g.hud_windows=g_json_window_rects;
        static constexpr const char* routes[]={"in_game","obs_only","both"};
        static constexpr const char* backgrounds[]={"dark","green_screen","transparent"};
        for(unsigned n=0;n<2;++n){g.hud_destination[n]=routes[static_cast<unsigned>(g_stream_routes[n])];g.hud_background[n]=backgrounds[static_cast<unsigned>(g_stream_backgrounds[n])];}
        return g;
    }
    static std::optional<bool> load_global_json(){
        if(g_global_json_loaded||!g_mod_profiles_loaded||!g_mod_profiles_writable||!menu_shortcuts_ready())return {};
        g_global_json_loaded=true;
        try{
            auto meta=wouff::read_json_profile_file(mod_profile_store().startup_path());
            if(!meta||!meta->is_object()){g_global_json_writable=false;return {};}
            if(!meta->contains("global_preferences"))return {};
            const auto g=wouff::deserialize_global_preferences(meta->at("global_preferences"));
            if(!g||wouff::menu_action_conflict(g->menu_primary,menu_action_keys())||wouff::menu_action_conflict(g->menu_secondary,menu_action_keys())){
                g_global_json_writable=false;LOG(WARNING)<<"Invalid global preferences JSON; legacy preferences retained.";return {};
            }
            g_global_json_saved=meta->at("global_preferences");
            g_gui_toggle.set_vk_value(static_cast<uint8_t>(g->menu_primary));g_gui_toggle_secondary.set_vk_value(static_cast<uint8_t>(g->menu_secondary));hotkey::save_hotkeys_if_needed();
            g_discord_choice.store(g->discord_enabled?1:0);
            g_ghost_favorites_only=g->ghost_favorites_only;
            ensure_ghost_policy_loaded();
            if(g_ghost_policy_valid&&(g->ghost_auto_cleanup||g->ghost_retention_days)){
                auto policy=g_ghost_library_policy;
                if(g->ghost_auto_cleanup)policy.auto_cleanup=*g->ghost_auto_cleanup;
                if(g->ghost_retention_days)policy.retention_days=*g->ghost_retention_days;
                if(policy!=g_ghost_library_policy&&save_ghost_policy(policy))g_ghost_cleanup_pending=true;
            }
            if(g->diagnostic_console_visible)if(const auto console=owned_diagnostic_console())::ShowWindow(console,*g->diagnostic_console_visible?SW_SHOW:SW_HIDE);
            g_json_window_rects=g->hud_windows;
            for(unsigned n=0;n<2;++n){const auto& a=g_json_window_rects[n];g_stream_windows.restore_rect(static_cast<wouff::stream_widget>(n),{a[0],a[1],a[2],a[3]});}
            auto& links=external_link_settings();links.preference=g->external_links=="browser"?wouff::external_link_preference::browser:wouff::external_link_preference::steam_overlay;
            for(unsigned n=0;n<2;++n){
                g_stream_routes[n]=g->hud_destination[n]=="obs_only"?wouff::stream_route::external:g->hud_destination[n]=="both"?wouff::stream_route::both:wouff::stream_route::game;
                g_stream_backgrounds[n]=g->hud_background[n]=="green_screen"?wouff::stream_background::chroma_green:g->hud_background[n]=="transparent"?wouff::stream_background::transparent:wouff::stream_background::dark;
            }
            g_stream_prefs_dirty=true;return g->menu_open_at_startup;
        }catch(...){g_global_json_writable=false;return {};}
    }
    static void flush_global_json(bool open){
        if(!g_global_json_loaded||!g_global_json_writable||!g_mod_profiles_writable)return;
        // Outside the menu, poll machine-local preferences at 4 Hz rather
        // than repeatedly querying the console and serializing JSON at FPS.
        static uint64_t next_poll=0;const auto now=::GetTickCount64();
        if(!(g_gui&&g_gui->is_open())&&now<next_poll)return;next_poll=now+250;
        try{
            static std::optional<wouff::global_preferences_json> verified_settings;
            const auto settings=capture_global_json(open);
            if(verified_settings&&*verified_settings==settings)return;
            const auto current=wouff::serialize_global_preferences(settings);
            if(g_global_json_saved&&*g_global_json_saved==current){verified_settings=settings;return;}
            const auto path=mod_profile_store().startup_path();const auto meta=wouff::read_json_profile_file(path);
            if(!meta||!meta->is_object())return;
            if(g_global_json_saved?(!meta->contains("global_preferences")||meta->at("global_preferences")!=*g_global_json_saved):meta->contains("global_preferences")){
                g_global_json_writable=false;LOG(WARNING)<<"Global preferences JSON edited externally. Apply on next launch.";return;
            }
            auto result=*meta;result["global_preferences"]=current;
            if(wouff::read_json_profile_file(path)==meta&&wouff::atomic_profile_json_write(path,result)){g_global_json_saved=current;verified_settings=settings;}
        }catch(...){}
    }
    static void draw_fly_activation_controls(bool pawn_ready){
        bool enabled=wouff::feature_registry::enabled(wouff::feature_id::fly_mode);
        if(studio_toggle("Enable Fly hotkey",enabled)){
            enabled=!enabled;
            wouff::feature_registry::set(wouff::feature_id::fly_mode,enabled);
            if(!enabled)g_wouff_fly_mode_state.store(false);
        }
        const int status=g_fly_runtime_status.load();
        using A=wouff::studio_fly_action;
        const auto control=wouff::make_studio_fly_ui(enabled,g_wouff_fly_mode_state.load(),status,
            g_fly_hold_mode.load(),pawn_ready,g_fly_host_authority.load());
        const char* action=control.action==A::stop?"Stop Fly###flight_action":
            control.action==A::stopping?"Stopping...###flight_action":
            control.action==A::enable_and_start?"Enable & Start Fly###flight_action":"Start Fly###flight_action";
        const bool green=control.action==A::stop&&status==1;
        if(green){
            ImGui::PushStyleColor(ImGuiCol_Button,ImVec4(.18f,.39f,.31f,1.f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered,ImVec4(.24f,.49f,.39f,1.f));
        }
        if(!control.clickable)ImGui::BeginDisabled();
        const float action_width=std::min(std::max(190.f,ImGui::CalcTextSize("Enable & Start Fly").x+2.f*ImGui::GetStyle().FramePadding.x),ImGui::GetContentRegionAvail().x);
        if(ImGui::Button(action,{action_width,32.f})){
            if(control.action==A::stop)g_wouff_fly_mode_state.store(false);
            else if(control.action==A::start||control.action==A::enable_and_start){
                wouff::feature_registry::set(wouff::feature_id::fly_mode,true);
                g_wouff_fly_mode_state.store(true);
            }
        }
        if(!control.clickable)ImGui::EndDisabled();
        if(green)ImGui::PopStyleColor(2);
        studio_status_row(control.status,{"Flight: waiting for player","Flight: host only","Flight: active","Flight: not confirmed","Flight: starting","Flight: stopping","Enter a game to fly.","Only the host can start Fly.","Hold your Fly hotkey.","Enable the Fly hotkey to use Hold mode.","Flight: off"});
    }
    static void draw_fly_speed_controls(){
        float speed=g_fly_speed.load(std::memory_order_relaxed);
        ImGui::SeparatorText("Speed (cm/s)");
        const float available=ImGui::GetContentRegionAvail().x;
        const auto row=wouff::make_studio_speed_row(available,ImGui::GetStyle().ItemSpacing.x);
        ImGui::SetNextItemWidth(row.slider_width);
        if(ImGui::SliderFloat("##fly_speed_slider",&speed,kFlyMinSpeed,kFlyMaxSpeed,"%.0f",
                ImGuiSliderFlags_Logarithmic|ImGuiSliderFlags_AlwaysClamp))
            g_fly_speed.store(speed,std::memory_order_relaxed);
        if(row.inline_value)ImGui::SameLine();
        else ImGui::TextUnformatted("Custom speed");
        ImGui::SetNextItemWidth(row.value_width);
        if(ImGui::InputFloat("##custom_fly_speed",&speed,100.f,1000.f,"%.0f")&&std::isfinite(speed))
            g_fly_speed.store(std::clamp(speed,kFlyMinSpeed,kFlyMaxSpeed),std::memory_order_relaxed);
        if(ImGui::IsItemHovered())ImGui::SetTooltip("Enter a custom speed in cm/s.");
        const float preset_region=ImGui::GetContentRegionAvail().x;
        const float spacing=ImGui::GetStyle().ItemSpacing.x;
        const float min_preset=ImGui::CalcTextSize("Normal").x+2.f*ImGui::GetStyle().FramePadding.x+2.f;
        const bool inline_presets=preset_region>=3.f*min_preset+2.f*spacing;
        const float w=inline_presets?std::min(104.f,(preset_region-2.f*spacing)/3.f):std::min(104.f,preset_region);
        studio_center_group(w,inline_presets?3:1);
        if(ImGui::Button("Slow",{w,30}))g_fly_speed.store(300.f);
        if(inline_presets)ImGui::SameLine();else studio_center_group(w);
        if(ImGui::Button("Normal",{w,30}))g_fly_speed.store(600.f);
        if(inline_presets)ImGui::SameLine();else studio_center_group(w);
        if(ImGui::Button("Fast",{w,30}))g_fly_speed.store(1800.f);
        ImGui::Spacing();
        const bool scroll=g_fly_scroll_adjust.load(std::memory_order_relaxed);
        if(studio_toggle("Mouse wheel adjusts speed",scroll))g_fly_scroll_adjust.store(!scroll,std::memory_order_relaxed);
        ImGui::TextWrapped("Scroll up to fly faster, down to slow down (menu closed).");
    }
    static void draw_ghost_controls(const game_snapshot_t& snapshot,wouff::studio_navigation& navigation,bool library_only=false){
        if(!g_ghost_loaded)scan_ghost_candidates(g_ghost_archive_status.empty());
        update_legacy_ghost_previews();
        if(snapshot.ghost_floor_valid&&snapshot.ghost_map[0])g_ghost_floor_cache[snapshot.ghost_map]=snapshot.ghost_floor_cm;
        const auto state=snapshot.ghost_status.state;
        using S=wouff::ghost_state;
        const bool active=state==S::armed_record||state==S::armed_play||state==S::running_record||state==S::running_play;
        const bool pending=g_ghost_pending.load()!=0||g_ghost_command.load()==1||g_ghost_command.load()==2;
        size_t compatible=0;
        bool selection_changed=false;
        bool auto_record=g_ghost_auto_record_enabled.load();
        bool auto_play=g_ghost_auto_play_enabled.load();
        auto filter=wouff::unpack_ghost_save_filter(g_ghost_save_minimum.load());
        // Count exactly the rows that the shared filters show (selected SDK
        // mismatches remain visible). Never switch pages due to a count change.
        const auto visible_candidate=[](const auto& candidate){
            return wouff::ghost_archive_row_visible(g_ghost_favorites_only,g_ghost_library_policy.is_favorite(wouff::ghost_identity(candidate.preview)),
                g_ghost_compatible_only,candidate.preview.build_key=="SDK_27499314",candidate.selected);
        };
        const auto visible_count=[&]{return static_cast<size_t>(std::count_if(g_ghost_candidates.begin(),g_ghost_candidates.end(),visible_candidate));};
        const auto hidden_selected=[&]{return static_cast<size_t>(std::count_if(g_ghost_candidates.begin(),g_ghost_candidates.end(),[&](const auto& candidate){return candidate.selected&&!visible_candidate(candidate);}));};
        const auto layout=wouff::make_ghost_page_layout(ImGui::GetContentRegionAvail().x,ImGui::GetWindowHeight(),ImGui::GetTextLineHeightWithSpacing());
        const auto open_library=[&](size_t visible){
            const auto label="View all ghosts ("+std::to_string(visible)+")###open_ghost_library";
            if(ImGui::Button(label.c_str()))navigation.open(wouff::studio_page::ghost_library);
        };
        if(!library_only){
            if(snapshot.ghost_eligible&&snapshot.ghost_map[0])ImGui::Text("Current map: %s",wouff::ghost_map_display(snapshot.ghost_map).c_str());
            else ImGui::TextDisabled("Map checked at GO");
            if(ImGui::IsItemHovered())ImGui::SetTooltip("Playback requires matching map, game version and start position. Unknown Workshop maps cannot play ghosts. PAK physics may differ.");
            const int request=g_ghost_command.load()?g_ghost_command.load():g_ghost_pending.load();
            const bool armed_record=request==1||g_ghost_auto_record_enabled.load();
            const bool armed_play=request==2||g_ghost_auto_play_enabled.load();
            const char* armed_text=armed_record?(armed_play?"Armed: record + play chosen ghosts":"Armed: record only"):"Armed: play ghosts only";
            const char* ghost_status=g_ghost_missed_start.load()?"Recording missed GO. Retry on the next run.":pending?armed_text:!active&&(auto_record||auto_play)?"Waiting for the next run.":ghost_state_name(state);
            studio_status_row(ghost_status,{"Recording missed GO. Retry on the next run.","Armed: record + play chosen ghosts","Armed: record only","Armed: play ghosts only","Waiting for the next run.","Cancelled: explicit cancel or strict recording option","Attempt interrupted: valid recorded part retained","No compatible archive within 2 m of this start","Idle"},g_ghost_missed_start.load()?ImVec4(1.f,.62f,.36f,1.f):ImGui::GetStyleColorVec4(ImGuiCol_Text));
        }
        static uint64_t discard_confirm_attempt=0;
        static size_t remove_hidden_count=0;
        bool request_discard_popup=false,request_remove_popup=false,request_trash_popup=false;
        const auto record_controls=[&]{
            if(studio_toggle("Record each run",auto_record)){auto_record=!auto_record;g_ghost_auto_record_enabled.store(auto_record);selection_changed=true;}
            if(ImGui::IsItemHovered())ImGui::SetTooltip("Records the next run. Saves on leave/restart according to your save filter.");
            bool cancel_on_assist=g_ghost_cancel_on_assist.load();
            if(studio_toggle("Cancel on Fly / manual teleport",cancel_on_assist))
                g_ghost_cancel_on_assist.store(!cancel_on_assist);
            if(ImGui::IsItemHovered())ImGui::SetTooltip("OFF: keep assisted runs. They are labelled Assisted and excluded from auto-pick.");
            if(state==S::running_record){
                const bool command_pending=g_ghost_command.load()!=0;
                if(command_pending)ImGui::BeginDisabled();
                if(ImGui::Button(filter.mode==wouff::ghost_save_mode::all?"Stop & save run":"Stop recording"))g_ghost_command.store(3);
                studio_next_button("Discard this recording");
                if(ImGui::Button("Discard this recording")){
                    discard_confirm_attempt=snapshot.ghost_status.attempt;
                    request_discard_popup=true;
                }
                if(command_pending)ImGui::EndDisabled();
            }
            const auto discard_result=g_ghost_discard_result.load();
            if(discard_result!=0&&(discard_result==-1||snapshot.ghost_status.attempt==g_ghost_discard_attempt.load()))ImGui::TextWrapped("%s",discard_result==1?"Discard queued.":discard_result==2?"Recording discarded.":"Discard request expired. No recording discarded.");
            ImGui::Spacing();ImGui::Separator();
            int save_mode=static_cast<int>(filter.mode);
            ImGui::AlignTextToFramePadding();ImGui::TextWrapped("Save recordings only if");
            studio_next_item(270.f);
            ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
            bool filter_changed=ImGui::Combo("##ghost_save_filter",&save_mode,
                "Save every run (default)\0Minimum height reached\0Minimum duration played\0Either height or duration reached\0Both height and duration reached\0");
            if(ImGui::IsItemHovered())ImGui::SetTooltip("Only matching attempts save when the run ends. Existing ghosts are not affected.");
            filter.mode=static_cast<wouff::ghost_save_mode>(save_mode);
            const bool height_filter=filter.mode==wouff::ghost_save_mode::height||filter.mode==wouff::ghost_save_mode::either||filter.mode==wouff::ghost_save_mode::both;
            const bool duration_filter=filter.mode==wouff::ghost_save_mode::duration||filter.mode==wouff::ghost_save_mode::either||filter.mode==wouff::ghost_save_mode::both;
            // Keep both fields in the same fixed row slots regardless of
            // filter mode. Disabled thresholds never affect a save.
            const bool paired_thresholds=ImGui::GetContentRegionAvail().x>=360.f;
            const auto height_input=[&]{
                if(paired_thresholds)studio_status_row("Minimum peak height (m)",{"Minimum run duration (min)"});
                else{ImGui::AlignTextToFramePadding();ImGui::TextWrapped("Minimum peak height (m)");studio_next_item(130.f);}
                if(!height_filter)ImGui::BeginDisabled();
                ImGui::SetNextItemWidth(std::min(160.f,ImGui::GetContentRegionAvail().x));
                if(ImGui::InputInt("##minimum_peak_height",&filter.height_m,10,100)){filter.height_m=std::clamp(filter.height_m,1,100000);filter_changed=true;}
                if(!height_filter)ImGui::EndDisabled();
                if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))ImGui::SetTooltip("Active for height filters. Height above map floor, or height gained from start.");
            };
            const auto duration_input=[&]{
                if(paired_thresholds)studio_status_row("Minimum run duration (min)",{"Minimum peak height (m)"});
                else{ImGui::AlignTextToFramePadding();ImGui::TextWrapped("Minimum run duration (min)");studio_next_item(130.f);}
                if(!duration_filter)ImGui::BeginDisabled();
                ImGui::SetNextItemWidth(std::min(160.f,ImGui::GetContentRegionAvail().x));
                if(ImGui::InputInt("##minimum_run_duration",&filter.minutes,1,5)){filter.minutes=std::clamp(filter.minutes,1,120);filter_changed=true;}
                if(!duration_filter)ImGui::EndDisabled();
                if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))ImGui::SetTooltip("Active for duration filters.");
            };
            if(paired_thresholds&&ImGui::BeginTable("##ghost_filter_values",2,ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_NoSavedSettings)){
                ImGui::TableNextRow();ImGui::TableSetColumnIndex(0);height_input();
                ImGui::TableSetColumnIndex(1);duration_input();ImGui::EndTable();
            }else{height_input();duration_input();}
            if(filter_changed)g_ghost_save_minimum.store(wouff::pack_ghost_save_filter(filter));
        };
        const auto play_controls=[&]{
            if(studio_toggle("Play selected ghosts",auto_play)){auto_play=!auto_play;g_ghost_auto_play_enabled.store(auto_play);selection_changed=true;}
            if(ImGui::IsItemHovered())ImGui::SetTooltip("Playback starts on the next run, matching the map, game version and starting position.");
            if(state==S::running_play&&ImGui::Button("Stop playback"))g_ghost_command.store(3);
            if(active)ImGui::BeginDisabled();
            if(studio_toggle("Auto-pick best ghosts",g_ghost_auto_best)){g_ghost_auto_best=!g_ghost_auto_best;selection_changed=true;}
            if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))ImGui::SetTooltip("Only used when none are selected. Your selections take priority.");
            int playback_limit=g_ghost_playback_limit.load();
            ImGui::AlignTextToFramePadding();ImGui::TextWrapped("Max simultaneous ghosts");
            studio_next_item(145.f);
            ImGui::SetNextItemWidth(std::min(330.f,ImGui::GetContentRegionAvail().x));
            const bool updating=g_ghost_limit_restage.pending()&&auto_play;
            if(ImGui::SliderInt("##ghost_playback_limit",&playback_limit,1,static_cast<int>(wouff::ghost_max_active),updating?"%d (updating)":"%d")){
                g_ghost_playback_limit.store(playback_limit);g_ghost_limit_restage.edited();
            }
            if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))ImGui::SetTooltip("Default: 16. Higher limits may affect performance. Changes apply to the next attempt.");
            if(active)ImGui::EndDisabled();
        };
        const auto library_controls=[&]{
            if(ghost_import_busy())ImGui::TextWrapped("%s",ghost_import_pending_text());
            else if(!g_ghost_import_status.empty())ImGui::TextWrapped("%s",g_ghost_import_status.c_str());
            if(!g_ghost_archive_status.empty()&&g_ghost_archive_status!="No saved ghosts yet."){
                const bool indexed=g_ghost_archive_status.starts_with("Indexed ");
                ImGui::TextWrapped("%s",indexed?"Ghost list refreshed.":g_ghost_archive_status.c_str());
                if(indexed&&ImGui::IsItemHovered())ImGui::SetTooltip("%s",g_ghost_archive_status.c_str());
            }
            if(active)ImGui::BeginDisabled();
            const bool import_pending=ghost_import_busy(),import_disabled=import_pending||ghost_export_busy();
            if(import_disabled)ImGui::BeginDisabled();
            if(ImGui::Button(import_pending?"Importing...###ghost_import":"Import Ghost###ghost_import"))import_shared_ghost(g_renderer->m_window_handle);
            if(import_disabled)ImGui::EndDisabled();
            studio_next_button("Refresh archive list");
            if(ImGui::Button("Refresh archive list")){scan_ghost_candidates();selection_changed=true;}
            studio_next_button("Open archive folder");
            if(import_disabled)ImGui::BeginDisabled();
            if(ImGui::Button("Open archive folder"))open_ghost_archive_folder();
            if(import_disabled)ImGui::EndDisabled();
            ImGui::Checkbox("Show favorites only",&g_ghost_favorites_only);
            if(ImGui::IsItemHovered())ImGui::SetTooltip("Only filter the displayed list; favorites are always protected from cleanup.");
            studio_next_checkbox("Current game version only");
            ImGui::Checkbox("Current game version only",&g_ghost_compatible_only);
            if(ImGui::IsItemHovered())ImGui::SetTooltip("Show current-build ghosts. Selected incompatible files remain visible for sharing.");
            size_t count=0;for(const auto& candidate:g_ghost_candidates)if(candidate.selected)++count;
            const bool list_actions=visible_count()!=0||count!=0;
            if(list_actions){
                const bool can_select=visible_count()!=0;
                if(!can_select)ImGui::BeginDisabled();
                if(ImGui::Button("Select all shown")){
                    for(auto& candidate:g_ghost_candidates){
                        if(!candidate.selected&&wouff::ghost_archive_row_visible(g_ghost_favorites_only,g_ghost_library_policy.is_favorite(wouff::ghost_identity(candidate.preview)),g_ghost_compatible_only,candidate.preview.build_key=="SDK_27499314",false)){candidate.selected=true;++count;selection_changed=true;}
                    }
                }
                if(!can_select)ImGui::EndDisabled();
                if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))ImGui::SetTooltip("Select all indexed ghosts matching the current filters, not only the preview.");
                studio_next_button("Clear all selections");
                const bool clear_disabled=count==0;
                if(clear_disabled)ImGui::BeginDisabled();
                if(ImGui::Button("Clear all selections")){for(auto& candidate:g_ghost_candidates)candidate.selected=false;count=0;selection_changed=true;}
                if(clear_disabled)ImGui::EndDisabled();
                if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))ImGui::SetTooltip("Clears every selection, including those hidden by filters.");
                studio_next_button("Clear hidden selections");
                const bool hidden_disabled=hidden_selected()==0;
                if(hidden_disabled)ImGui::BeginDisabled();
                if(ImGui::Button("Clear hidden selections")){
                    for(auto& candidate:g_ghost_candidates)if(candidate.selected&&!visible_candidate(candidate)){candidate.selected=false;--count;selection_changed=true;}
                }
                if(hidden_disabled)ImGui::EndDisabled();
            }
            const auto shown=visible_count();
            if(list_actions){
                ImGui::TextWrapped("%zu matching | %zu selected (%zu hidden)",shown,count,hidden_selected());
                if(ImGui::IsItemHovered())ImGui::SetTooltip("%zu indexed. Index: 128 recent archives plus favorites; new imports are added immediately. Max %zu playback.",g_ghost_candidates.size(),wouff::ghost_playback_limit(g_ghost_playback_limit.load()));
            }
            if(!library_only&&shown>layout.preview_rows){
                if(active)ImGui::EndDisabled();
                open_library(shown);
                if(active)ImGui::BeginDisabled();
            }
            const auto draw_list=[&]{
                ImGui::Separator();
                if(!shown){ImGui::PushStyleColor(ImGuiCol_Text,ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));ImGui::TextWrapped("%s",g_ghost_candidates.empty()?"No saved ghosts yet. Record a run or import a ghost.":"No ghosts match the current filters.");ImGui::PopStyleColor();}
                size_t previewed=0;
                for(size_t i=0;i<g_ghost_candidates.size();++i){
                    auto& candidate=g_ghost_candidates[i];
                    const auto id=wouff::ghost_identity(candidate.preview);
                    const bool favorite=g_ghost_library_policy.is_favorite(id);
                    const bool matches=candidate.preview.build_key=="SDK_27499314";
                    const bool other_map=snapshot.ghost_eligible&&candidate.preview.map_key!=snapshot.ghost_map;
                    if(!wouff::ghost_archive_row_visible(g_ghost_favorites_only,favorite,g_ghost_compatible_only,matches,candidate.selected))continue;
                    if(!library_only&&previewed>=layout.preview_rows)break;
                    ++previewed;
                    ImGui::PushID(static_cast<int>(i));
                    if(ImGui::Checkbox("##select",&candidate.selected)){
                        if(candidate.selected)++count;else if(count)--count;
                        selection_changed=true;
                    }
                    ImGui::SameLine();
                    const bool favorite_disabled=!g_ghost_policy_valid;
                    if(favorite_disabled)ImGui::BeginDisabled();
                    if(draw_ghost_favorite_star(favorite)){
                        auto next=g_ghost_library_policy;
                        if(favorite)next.favorites.erase(std::remove(next.favorites.begin(),next.favorites.end(),id),next.favorites.end());
                        else next.favorites.push_back(id);
                        save_ghost_policy(next);
                    }
                    if(favorite_disabled)ImGui::EndDisabled();
                    ImGui::SameLine();
                    const auto display=ghost_display_label(candidate,snapshot);
                    ImGui::TextWrapped("%s",display.c_str());
                    if(ImGui::IsItemHovered())ImGui::SetTooltip("%s (%zu samples)%s%s",candidate.preview.label.c_str(),candidate.preview.pose_count,matches?"":" / different SDK; export only",other_map?" / different map; no playback here":"");
                    ImGui::PopID();
                }
            };
            if(!library_only)draw_list();
            const bool edit_allowed=ghost_edit_idle();
            if(list_actions){
                ImGui::Separator();
                const bool no_selection=count==0;
                if(no_selection)ImGui::BeginDisabled();
                const bool export_busy=ghost_export_busy()||ghost_import_busy();
                if(export_busy)ImGui::BeginDisabled();
                if(ImGui::Button("Open selected files in Explorer"))export_selected_ghosts();
                if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))ImGui::SetTooltip("Open the original selected files for sharing, including hidden selections. No duplicate files are created.");
                if(export_busy)ImGui::EndDisabled();
                studio_next_button("Delete selected ghosts");
                if(!edit_allowed)ImGui::BeginDisabled();
                if(ImGui::Button("Delete selected ghosts")&&edit_allowed){
                    g_ghost_remove_confirm.clear();
                    remove_hidden_count=hidden_selected();
                    for(const auto& item:g_ghost_candidates)if(item.selected)g_ghost_remove_confirm.push_back(item);
                    if(!g_ghost_remove_confirm.empty())request_remove_popup=true;
                }
                if(!edit_allowed)ImGui::EndDisabled();
                if(no_selection)ImGui::EndDisabled();
            }
            if(!edit_allowed)ImGui::BeginDisabled();
            if(ImGui::Button("Empty Trash")&&edit_allowed)request_trash_popup=true;
            if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))ImGui::SetTooltip("Trash keeps deleted ghosts for 24 hours. Permanently delete them now.");
            if(!g_ghost_last_removed.empty()){
                studio_next_button("Undo last deletion");
                if(ImGui::Button("Undo last deletion")&&edit_allowed)g_ghost_undo_requested=true;
            }
            if(!edit_allowed)ImGui::EndDisabled();
            if(!g_ghost_trash_status.empty())ImGui::TextWrapped("%s",g_ghost_trash_status.c_str());
            if(!edit_allowed&&!active){ImGui::PushStyleColor(ImGuiCol_Text,ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));ImGui::TextWrapped("%s",ghost_import_busy()?"Wait for the import to finish.":"Return to the lobby to delete or restore ghosts.");ImGui::PopStyleColor();}
            if(library_only)draw_list();
            if(active)ImGui::EndDisabled();
        };
        if(library_only)library_controls();
        else{
            const auto left=[&]{
                studio_card("Record Ghost","Record Ghost",studio_feature_accent(auto_record),ImGui::GetContentRegionAvail().x,record_controls);
                ImGui::Spacing();
                studio_card("Play Ghost","Play Ghost",studio_feature_accent(auto_play),ImGui::GetContentRegionAvail().x,play_controls);

            };
            const auto right=[&]{
                studio_card("Ghost Library","Ghost Library",ImVec4(.43f,.88f,.67f,1.f),ImGui::GetContentRegionAvail().x,library_controls);
            };
            if(layout.columns==2){
                ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,{7.f,0.f});
                constexpr ImGuiTableFlags flags=ImGuiTableFlags_SizingFixedFit|ImGuiTableFlags_NoSavedSettings|ImGuiTableFlags_NoPadOuterX;
                if(ImGui::BeginTable("##ghost_layout",2,flags,{ImGui::GetContentRegionAvail().x,0.f})){
                    ImGui::TableSetupColumn("##record_play",ImGuiTableColumnFlags_WidthFixed,layout.left_width);
                    ImGui::TableSetupColumn("##library",ImGuiTableColumnFlags_WidthStretch);
                    ImGui::TableNextRow();
                    if(ImGui::TableSetColumnIndex(0))left();
                    if(ImGui::TableSetColumnIndex(1))right();
                    ImGui::EndTable();
                }
                ImGui::PopStyleVar();
            }else{left();ImGui::Spacing();right();}
        }

        // Use the page's stable ID scope even when a resize changes columns.
        if(request_discard_popup)ImGui::OpenPopup("Discard this recording?");
        if(request_remove_popup)ImGui::OpenPopup("Remove selected ghosts?");
        if(request_trash_popup)ImGui::OpenPopup("Empty Trash?");
        if(ImGui::BeginPopupModal("Discard this recording?",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){
            const bool same_recording=state==S::running_record&&discard_confirm_attempt!=0&&discard_confirm_attempt==snapshot.ghost_status.attempt;
            ImGui::TextWrapped(same_recording?"Discard the current recording without saving? This cannot be undone.":"This recording has ended. Nothing will be discarded.");
            if(!same_recording)ImGui::BeginDisabled();
            if(ImGui::Button("Discard recording")&&same_recording){
                g_ghost_discard_attempt.store(discard_confirm_attempt);
                g_ghost_discard_result.store(1);
                g_ghost_command.store(4);
                discard_confirm_attempt=0;ImGui::CloseCurrentPopup();
            }
            if(!same_recording)ImGui::EndDisabled();
            studio_next_button("Cancel");if(ImGui::Button("Cancel")){discard_confirm_attempt=0;ImGui::CloseCurrentPopup();}
            ImGui::EndPopup();
        }
        // Render both existing confirmations even if the visible count changes
        // while one is open; they must never disappear with a list threshold.
        if(ImGui::BeginPopupModal("Empty Trash?",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){
            ImGui::TextWrapped("Permanently delete all ghost files in Trash? This cannot be undone.");
            const bool can_empty=ghost_edit_idle();
            if(!can_empty)ImGui::BeginDisabled();
            if(ImGui::Button("Empty Trash")&&can_empty){g_ghost_empty_trash_requested=true;ImGui::CloseCurrentPopup();}
            if(!can_empty)ImGui::EndDisabled();
            ImGui::SameLine();if(ImGui::Button("Cancel"))ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
        if(ImGui::BeginPopupModal("Remove selected ghosts?",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){
            ImGui::Text("Move %zu selected ghost(s) to Trash?",g_ghost_remove_confirm.size());
            if(remove_hidden_count)ImGui::TextColored(ImVec4(1.f,.72f,.33f,1.f),"Includes %zu selected ghost(s) hidden by filters.",remove_hidden_count);
            const auto favorites=std::count_if(g_ghost_remove_confirm.begin(),g_ghost_remove_confirm.end(),[](const auto& item){return g_ghost_library_policy.is_favorite(wouff::ghost_identity(item.preview));});
            if(favorites>0)ImGui::TextColored(ImVec4(1.f,.72f,.33f,1.f),"Includes %zu favorite ghost(s).",static_cast<size_t>(favorites));
            ImGui::TextWrapped("You can undo the last removal for 24 hours. Trash is then deleted automatically.");
            const bool can_remove=ghost_edit_idle()&&!g_ghost_remove_confirm.empty();
            if(!can_remove)ImGui::BeginDisabled();
            if(ImGui::Button("Move to Trash")&&can_remove){
                g_ghost_remove_request=std::move(g_ghost_remove_confirm);
                g_ghost_remove_confirm.clear();ImGui::CloseCurrentPopup();
            }
            if(!can_remove)ImGui::EndDisabled();
            ImGui::SameLine();if(ImGui::Button("Cancel")){g_ghost_remove_confirm.clear();ImGui::CloseCurrentPopup();}
            ImGui::EndPopup();
        }


        if(!active&&selection_changed&&g_ghost_remove_request.empty()&&!g_ghost_undo_requested&&auto_play){
            g_ghost_limit_restage.clear(); // this refresh already uses the latest cap
            if(!prepare_ghost_bank(snapshot,auto_record)&&auto_play){
                // Keep the user's preference and recording; never reuse stale playback.
                g_ghost_session.replace_bank({},true);
            }
        }
        if(library_only)return;
        for(const auto& candidate:g_ghost_candidates)if(preview_matches_start(candidate,snapshot))++compatible;
        if(!active&&snapshot.ghost_status.completion>0){
            if(g_ghost_save_failed&&ImGui::Button("Retry save last run"))save_completed_ghost(snapshot.ghost_status.completion,true);
            if(g_ghost_save_skipped){
                if(g_ghost_archive_status!=g_ghost_skipped_detail)ImGui::TextWrapped("%s",g_ghost_skipped_detail.c_str());
                if(ImGui::Button("Save last short run anyway"))save_completed_ghost(snapshot.ghost_status.completion,true);
            }
        }
        if(ImGui::CollapsingHeader("Advanced settings")){
            ImGui::TextWrapped("Compatible ghosts: %zu | Playing: %zu",compatible,snapshot.ghost_status.selected);
        if(ImGui::TreeNode("Ghost appearance")){
        bool model=g_ghost_native_mesh.load();
        int display_mode=model?0:1;
        if(ImGui::Combo("Ghost display",&display_mode,"3D character\0Simplified marker\0")){
            model=display_mode==0;g_ghost_native_mesh.store(model);
        }
        ImGui::TextDisabled("3D is the default. Falls back to markers if unavailable.");
        const char* model_states[]={"Off / waiting for playback","Native visual mesh active","No compatible translucent material / animation; using markers","Native mesh unavailable in this session","Native visual error; using markers","Discovering loaded visual assets; using markers"};
        ImGui::TextDisabled("%s",model_states[std::clamp(g_ghost_mesh_status.load(),0,5)]);
        if(model){const int bits=g_ghost_anim_bits.load();ImGui::TextDisabled("Animations: Idle %s | Run %s | Jump %s | Fall %s",bits&1?"OK":"...",bits&2?"OK":"...",bits&4?"OK":"...",bits&8?"OK":"...");
            ImGui::TextDisabled("Ladder %s | Swim %s | Pull %s | Swing %s",bits&16?"OK":"...",bits&32?"OK":"...",bits&64?"OK":"...",bits&128?"OK":"...");
            ImGui::TextDisabled("Mantle 1m %s | Mantle 2m %s",bits&(1<<14)?"OK":"...",bits&(1<<15)?"OK":"...");
            ImGui::TextDisabled("Animation state is recorded on new runs; old runs use estimated movement.");}
        int opacity_mode=g_ghost_mesh_opacity.load()>=.999f?1:0;
        if(ImGui::Combo("Ghost appearance",&opacity_mode,"Translucent\0Solid\0"))
            g_ghost_mesh_opacity.store(opacity_mode==1?1.f:.82f);
        ImGui::TextDisabled("Native material currently has fixed translucency.");
        bool cards=g_ghost_race_cards.load();
        if(ImGui::Checkbox("Show ghost height cards",&cards))g_ghost_race_cards.store(cards);
        ImGui::TextDisabled("Your delta: positive = above the ghost, negative = below.");
        if(cards)draw_hud_placement_controls("Customize ghost card placement",ghost_cards_placement);
        bool height_hud=g_ghost_height_hud.load();
        if(ImGui::Checkbox("Show ghost session status",&height_hud))g_ghost_height_hud.store(height_hud);
        if(height_hud)draw_hud_placement_controls("Customize ghost session status placement",ghost_hud_placement);
        ImGui::TreePop();
        }
        if(active)ImGui::BeginDisabled();
        if(ImGui::TreeNode("Ghost library cleanup")){draw_ghost_library_policy();ImGui::TreePop();}
        if(active)ImGui::EndDisabled();
        }
    }

    // Native Race teams remain untouched. Local visual cards use the same
    // black-panel/colour-strip language but are clearly labelled ghosts.
    static void draw_race_ghost_cards(const game_snapshot_t& snapshot){
        if(!g_ghost_race_cards.load())return;
        const int count=std::clamp(snapshot.ghost_projection_count,0,static_cast<int>(wouff::ghost_max_active));
        const bool preview=g_gui&&g_gui->is_open()&&count==0&&(g_ghost_pending.load()!=0||g_ghost_auto_record_enabled.load()||g_ghost_auto_play_enabled.load());
        if(!preview&&count==0)return;
        const auto display=ImGui::GetIO().DisplaySize;if(display.x<480||display.y<370)return;
        const int total=preview?1:std::min(count,static_cast<int>(wouff::ghost_max_cards));
        const int extra=std::max(0,count-total);const float extra_h=extra?25.f:0.f;
        const float row=72.f,gap=5.f;
        const int max_rows=std::max(1,static_cast<int>((display.y-20.f+gap-extra_h)/(row+gap)));
        const int cols=(total+max_rows-1)/max_rows,rows=(total+cols-1)/cols;
        const float width=std::min(282.f,(display.x-20.f-(cols-1)*gap)/cols);
        const float height=rows*(row+gap)-gap,block_width=cols*width+(cols-1)*gap;
        ImDrawList* draw=nullptr;
        const auto origin=draggable_hud("##race_ghost_cards",display,block_width,height+extra_h,{45.f,display.y*.41f},ghost_cards_placement,&draw);
        if(!draw)return;
        for(int i=0;i<total;++i){
            const auto& g=snapshot.ghost_projections[i];
            const int slot=preview?0:g.slot;if(slot<0||slot>=static_cast<int>(wouff::ghost_max_active))continue;
            const auto colour=ghost_slot_colour(slot);const float y=origin.y+(i%rows)*(row+gap),x=origin.x+(i/rows)*(width+gap);
            draw->AddRectFilled({x,y},{x+width,y+row},IM_COL32(0,0,0,218),5.f);
            draw->AddRectFilled({x,y},{x+5.f,y+row},colour,3.f);
            char name[48]{};std::snprintf(name,sizeof(name),"GHOST %d%s",slot+1,preview?" / PREVIEW":"");
            draw->AddText({x+15.f,y+7.f},colour,name);
            draw->AddText({x+15.f,y+28.f},IM_COL32(225,227,233,255),width<200.f?"ALT":"CURRENT");
            draw->AddText({x+15.f,y+48.f},IM_COL32(225,227,233,255),width<200.f?"GAP":"YOUR DELTA");
            char cur[32]{},delta[32]{};
            if(preview||g.height_valid)std::snprintf(cur,sizeof(cur),"%.1f m",preview?0.:g.height_m);
            else std::snprintf(cur,sizeof(cur),"N/A");
            const double lead=preview?0.:g.lead_m;
            if(preview||g.lead_valid)std::snprintf(delta,sizeof(delta),lead==0.?"%.1f m":"%+.1f m",lead);
            else std::snprintf(delta,sizeof(delta),"N/A");
            const ImU32 delta_colour=(preview||!g.lead_valid||lead==0.)?IM_COL32(225,227,233,255):
                lead>0.?IM_COL32(114,221,151,255):IM_COL32(244,111,111,255);
            draw->AddText({x+width-12.f-ImGui::CalcTextSize(cur).x,y+28.f},colour,cur);
            draw->AddText({x+width-12.f-ImGui::CalcTextSize(delta).x,y+48.f},delta_colour,delta);
        }
        if(extra){
            const ImVec2 min{origin.x,origin.y+height+3.f},max{origin.x+block_width,origin.y+height+extra_h};
            draw->AddRectFilled(min,max,IM_COL32(0,0,0,218),5.f);
            char more[64]{};std::snprintf(more,sizeof(more),"+%d more ghosts active",extra);
            draw->AddText({min.x+8.f,min.y+3.f},IM_COL32(225,227,233,255),more);
        }
    }

    static void draw_practice_ghosts(const game_snapshot_t& snapshot){
        if(snapshot.ghost_projection_count<1&&snapshot.ghost_status.state!=wouff::ghost_state::running_record&&!(g_gui&&g_gui->is_open()&&g_ghost_pending.load()!=0))return;
        const auto display=ImGui::GetIO().DisplaySize;
        if(display.x<400||display.y<370)return;
        auto* draw=ImGui::GetBackgroundDrawList();
        const auto count=std::clamp(snapshot.ghost_projection_count,0,static_cast<int>(wouff::ghost_max_active));
        for(int i=0;i<count;++i){
            const auto& ghost=snapshot.ghost_projections[i];
            if(ghost.native_label||(!ghost.visible&&!ghost.label_anchor_valid)||ghost.slot<0||ghost.slot>=static_cast<int>(wouff::ghost_max_active))continue;
            const auto colour=ghost_slot_colour(ghost.slot);
            const auto& origin=ghost.native_mesh&&ghost.label_anchor_valid?ghost.label_anchor:ghost.centre;
            const ImVec2 centre{static_cast<float>(origin.X),static_cast<float>(origin.Y)};
            if(centre.x<0||centre.x>display.x||centre.y<0||centre.y>display.y)continue;
            if(ghost.body&&!ghost.native_mesh){
                const float y1=std::min(static_cast<float>(ghost.top.Y),static_cast<float>(ghost.bottom.Y));
                const float y2=std::max(static_cast<float>(ghost.top.Y),static_cast<float>(ghost.bottom.Y));
                const float half=std::clamp((y2-y1)*.22f,3.f,40.f);
                if(y2-y1>4.f&&y2-y1<display.y){
                    draw->AddRectFilled(ImVec2{centre.x-half,y1},ImVec2{centre.x+half,y2},(colour&0x00ffffffu)|0x30000000u,half);
                    draw->AddRect(ImVec2{centre.x-half,y1},ImVec2{centre.x+half,y2},colour,half,0,1.5f);
                }
            }
            if(!ghost.native_mesh)draw->AddCircleFilled(centre,4.f,colour,12);
            char label[32]{};
            std::snprintf(label,sizeof(label),"%s %d",ghost.scripted?"TAS ghost":"Ghost",ghost.slot+1);
            const auto anchor=ghost.native_mesh?ImVec2{centre.x-ImGui::CalcTextSize(label).x*.5f,centre.y-10.f}:ImVec2{centre.x+7.f,centre.y-10.f};
            draw->AddText(ImVec2{anchor.x+1.f,anchor.y+1.f},IM_COL32(0,0,0,235),label);
            draw->AddText(anchor,colour,label);
        }
        // Separate comparison HUD, not the native player roster. The world
        // markers stay visible when the comparison panel is switched off.
        if(!section_on(section_id::hud)||!g_ghost_height_hud.load()||(snapshot.ghost_status.state!=wouff::ghost_state::running_record&&!(g_gui&&g_gui->is_open()&&g_ghost_pending.load()!=0)))return;
        const float h=49.f;
        const ImVec2 origin=draggable_hud("##ghost_hud_drag",display,298.f,h,{display.x-318.f,display.y-h-30.f},ghost_hud_placement,&draw);
        if(!draw)return;
        draw->AddRectFilled(origin,ImVec2{origin.x+298.f,origin.y+h},IM_COL32(13,20,30,215),7.f);
        draw->AddText(ImVec2{origin.x+10,origin.y+7},IM_COL32(226,235,247,255),"GHOST PRACTICE / LOCAL");
        char label[80]{};
        std::snprintf(label,sizeof(label),"%.2f s  |  %s",snapshot.ghost_status.elapsed_ms/1000.,
            snapshot.ghost_status.state==wouff::ghost_state::running_record?"REC":(g_ghost_pending.load()!=0?"ARMED":"PLAY"));
        draw->AddText(ImVec2{origin.x+10,origin.y+25},IM_COL32(170,187,209,255),label);

    }


    static std::string g_split_file_status;
    static uint64_t g_split_saved_revision=0;
    static bool prepare_split_directory(const std::filesystem::path& directory){
        std::filesystem::create_directories(directory);
        const auto attr=::GetFileAttributesW(directory.c_str());
        return attr!=INVALID_FILE_ATTRIBUTES&&(attr&FILE_ATTRIBUTE_DIRECTORY)&&!(attr&FILE_ATTRIBUTE_REPARSE_POINT);
    }
    static std::string split_unique_suffix(){
        static unsigned sequence=0;
        const auto now=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        return std::to_string(now)+"_"+std::to_string(++sequence);
    }
    static bool save_split_plan(const wouff::split_view& view,bool automatic=false){
        if(!wouff::valid_split_plan(view.plan)){g_split_file_status="No valid split plan to save.";return false;}
        try{
            const auto directory=split_directory();
            if(!prepare_split_directory(directory)){g_split_file_status="Invalid split archive directory.";return false;}
            const auto target=directory/(view.plan.map+".txt");
            const auto suffix=split_unique_suffix();
            const auto temporary=directory/(view.plan.map+"_"+suffix+".tmp");
            auto backup=directory/(view.plan.map+"_backup_"+suffix+".txt");
            if(std::filesystem::exists(temporary)||std::filesystem::exists(backup)){
                g_split_file_status="File name collision; nothing overwritten.";return false;
            }
            const bool existing=std::filesystem::exists(target);
            if(existing&&!ghost_file_plain(target)){g_split_file_status="Existing plan is not a regular file.";return false;}
            if(existing&&automatic){
                // Keep one rolling previous copy for timing-only changes,
                // but retain unique backups when the route changes.
                std::ifstream prior(target,std::ios::binary);
                const auto old=std::filesystem::file_size(target)<=128*1024?wouff::read_split_plan(prior):std::optional<wouff::split_plan>{};
                prior.close();
                if(!old||old->map!=view.plan.map){g_split_file_status="Invalid saved plan preserved.";return false;}
                bool same=old->segments.size()==view.plan.segments.size();
                if(same)for(size_t i=0;i<old->segments.size();++i){
                    const auto& a=old->segments[i];const auto& b=view.plan.segments[i];
                    if(a.name!=b.name||a.gate!=b.gate||a.target.x!=b.target.x||a.target.y!=b.target.y||a.target.z!=b.target.z||a.radius!=b.radius){same=false;break;}
                }
                if(same){
                    const auto rolling=directory/(view.plan.map+"_autosave_previous.txt");
                    if(!std::filesystem::exists(rolling))backup=rolling;
                    else if(ghost_file_plain(rolling)&&std::filesystem::file_size(rolling)<=128*1024){
                        std::ifstream previous(rolling,std::ios::binary);const auto plan=wouff::read_split_plan(previous);
                        if(plan&&plan->map==view.plan.map)backup=rolling;
                    }
                }
            }
            bool ok=false;
            {
                std::ofstream out(temporary,std::ios::binary|std::ios::trunc);
                if(out&&wouff::write_split_plan(out,view.plan)){out.flush();ok=out.good();out.close();ok=ok&&out.good();}
            }
            if(ok)ok=existing?::ReplaceFileW(target.c_str(),temporary.c_str(),backup.c_str(),0,nullptr,nullptr)!=FALSE:
                ::MoveFileExW(temporary.c_str(),target.c_str(),MOVEFILE_WRITE_THROUGH)!=FALSE;
            if(!ok){std::error_code ec;std::filesystem::remove(temporary,ec);g_split_file_status="Could not save plan; current draft retained.";return false;}
            const auto current=g_practice_timer.view();
            if(current.revision==view.revision&&current.plan.map==view.plan.map)g_split_saved_revision=view.revision;
            g_split_file_status=automatic?"Auto-saved attempts, best segments and PB.":"Saved split plan (previous version backed up if present).";return true;
        }catch(...){g_split_file_status="Could not save split plan.";return false;}
    }
    static void process_split_autosave(){
        for(auto& update:g_practice_timer.take_timing_updates()){
            if(!g_split_auto_save)continue;
            wouff::split_view exact;exact.plan=std::move(update.plan);exact.revision=update.revision;
            if(!save_split_plan(exact,true))g_split_file_status+=" Auto-save failed; use Save local plan to retry.";
        }
    }
    static bool load_split_plan(std::string map){
        if(!wouff::valid_split_map(map))return false;
        try{
            const auto path=split_directory()/(map+".txt");
            const bool legacy=!ghost_file_plain(path);
            auto plan=split_saved_plan(map);
            if(!plan||plan->map!=map||!g_practice_timer.replace_plan(std::move(*plan))){g_split_file_status="Invalid or incompatible split plan; draft unchanged.";return false;}
            g_split_saved_revision=legacy?0:g_practice_timer.view().revision;
            g_split_file_status=legacy?"Loaded previous timing history. Original files preserved.":"Loaded saved Game Time and Real Time comparisons.";return true;
        }catch(...){g_split_file_status="Could not load saved split plan.";return false;}
    }
    static bool split_plan_matches_disk(const wouff::split_view& view){
        if(!wouff::valid_split_plan(view.plan))return false;
        try{
            const auto path=split_directory()/(view.plan.map+".txt");
            if(!ghost_file_plain(path)||std::filesystem::file_size(path)>128*1024)return false;
            std::ifstream in(path,std::ios::binary);const auto saved=wouff::read_split_plan(in);
            if(!saved||saved->map!=view.plan.map)return false;
            std::ostringstream a,b;
            return wouff::write_split_plan(a,view.plan)&&wouff::write_split_plan(b,*saved)&&a.str()==b.str();
        }catch(...){return false;}
    }
    static std::future<std::string> g_split_export_future;
    static bool split_export_busy(){return g_split_export_future.valid();}
    static void poll_split_export(){
        if(!split_export_busy()||g_split_export_future.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready)return;
        try{g_split_file_status=g_split_export_future.get();}
        catch(...){g_split_file_status="LiveSplit export failed. Current plan unchanged.";}
    }
    static void export_split_lss(HWND owner,const wouff::split_view& view){
        if(split_export_busy())return;
        if(!wouff::valid_split_plan(view.plan)){g_split_file_status="No split plan to export.";return;}
        try{
            // Same STA worker pattern as Import: no dialog or disk writes
            // on the game's render thread, and an immutable plan snapshot.
            g_split_export_future=std::async(std::launch::async,[owner,plan=view.plan]{
                const HRESULT init=::CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
                if(FAILED(init))return std::string("Could not initialise the split exporter.");
                struct com_scope{~com_scope(){::CoUninitialize();}} scope;
                try{
                    const std::wstring proposed=plan.map=="L_Game02"?L"Chained Together - Original.lss":
                        plan.map=="L_ReturnToHell_P"?L"Chained Together - The Corporate Ladder.lss":
                        std::filesystem::path(plan.map+".lss").wstring();
                    std::vector<wchar_t> filename(32768,L'\0');std::copy(proposed.begin(),proposed.end(),filename.begin());
                    OPENFILENAMEW dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=::IsWindow(owner)?owner:nullptr;
                    dialog.lpstrFilter=L"LiveSplit splits (*.lss)\0*.lss\0\0";
                    dialog.lpstrFile=filename.data();dialog.nMaxFile=static_cast<DWORD>(filename.size());
                    dialog.lpstrTitle=L"Save LiveSplit splits as";dialog.lpstrDefExt=L"lss";
                    dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_OVERWRITEPROMPT|OFN_NOREADONLYRETURN|OFN_DONTADDTORECENT;
                    if(!::GetSaveFileNameW(&dialog))return ::CommDlgExtendedError()!=0?
                        std::string("Could not open the Save As dialog."):std::string("Export cancelled. Current plan unchanged.");
                    const std::filesystem::path destination(filename.data());
                    const bool existing=::GetFileAttributesW(destination.c_str())!=INVALID_FILE_ATTRIBUTES;
                    if(!wouff::export_split_lss_atomic(destination,plan,existing,true))
                        return std::string("Could not save the selected .lss file. Current plan unchanged.");
                    const auto path=destination.u8string();
                    return std::string("Exported to ")+std::string(reinterpret_cast<const char*>(path.data()),path.size());
                }catch(...){return std::string("LiveSplit export failed. Current plan unchanged.");}
            });
            g_split_file_status="Choose a destination in the Windows Save As dialog...";
        }catch(...){g_split_file_status="Could not start the split exporter.";}
    }
    static bool split_running(wouff::split_state state){
        return state==wouff::split_state::armed||state==wouff::split_state::running;
    }
    static const char* split_state_label(wouff::split_state state){
        switch(state){
            case wouff::split_state::armed:return "Armed: moves after menu closes";
            case wouff::split_state::running:return "Running";
            case wouff::split_state::complete:return "Complete";
            case wouff::split_state::cancelled:return "Cancelled (context / Fly / teleport / timing gap)";
            default:return "Idle";
        }
    }
    struct split_import_result {
        std::optional<wouff::split_plan> plan;
        wouff::split_source source;
        std::string status;
        uint64_t revision=0,completion=0,generation=0;
        bool automatic=false,from_lobby=false;
    };
    static std::future<split_import_result> g_split_import_future;
    static bool split_import_busy(){return g_split_import_future.valid();}
    static void remember_split_source(const wouff::split_source& source){
        // A manual import (or Forget path) changes only the source metadata
        // in the currently loaded named profile, not unrelated settings.
        set_split_profile_source(source);g_split_source_pending=false;
        if(g_mod_profiles.builtin(g_mod_profile_applied))return;
        const auto* previous=g_mod_profiles.find(g_mod_profile_applied);if(!previous)return;
        auto settings=*previous;settings.splits_source=source;auto next=g_mod_profiles;
        if(!next.upsert(g_mod_profile_applied,settings,true)||!persist_mod_profiles(next))
            g_split_file_status+=" Source path could not be saved to the named profile.";
    }
    static void start_split_import(HWND owner,wouff::split_source source,bool automatic,bool from_lobby=false){
        if(split_import_busy()||split_export_busy()||!wouff::valid_split_map(source.map))return;
        const auto view=g_practice_timer.view();const auto generation=g_split_source_generation;
        try{
            const auto saved_path=automatic?split_directory()/(source.map+".txt"):std::filesystem::path{};
            g_split_import_future=std::async(std::launch::async,[owner,source=std::move(source),automatic,from_lobby,generation,saved_path,revision=view.revision,completion=view.completion_revision]() mutable {
                split_import_result result{{},std::move(source),{},revision,completion,generation,automatic,from_lobby};
                const HRESULT init=::CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
                if(FAILED(init)){result.status="Could not initialise the split importer.";return result;}
                struct com_scope{~com_scope(){::CoUninitialize();}} scope;
                try{
                    std::filesystem::path path;
                    if(!automatic){
                        // The native picker and XML parser run off DX/ImGui's
                        // render thread: no blocking modal work in Present.
                        std::vector<wchar_t> filename(32768,L'\0');OPENFILENAMEW dialog{};
                        dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=::IsWindow(owner)?owner:nullptr;
                        dialog.lpstrFilter=L"LiveSplit splits (*.lss)\0*.lss\0\0";
                        dialog.lpstrFile=filename.data();dialog.nMaxFile=static_cast<DWORD>(filename.size());
                        dialog.lpstrTitle=L"Import a LiveSplit practice plan";dialog.lpstrDefExt=L"lss";
                        dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_HIDEREADONLY|OFN_DONTADDTORECENT;
                        if(!::GetOpenFileNameW(&dialog)){
                            result.status=::CommDlgExtendedError()!=0?"Could not open the file picker.":"Import cancelled.";return result;
                        }
                        path=std::filesystem::path(filename.data());const auto text=path.u8string();
                        result.source.path.assign(reinterpret_cast<const char*>(text.data()),text.size());
                    }else{
                        if(!wouff::valid_split_source(result.source)||result.source.path.empty()){result.status="Invalid profile splits_path.";return result;}
                        path=std::filesystem::u8path(result.source.path);
                    }
                    if(!wouff::valid_split_source_path(result.source.path)||!ghost_file_plain(path)){
                        result.status="Choose a regular local .lss file; source not found or unsupported.";return result;
                    }
                    std::ifstream in(path,std::ios::binary|std::ios::ate);
                    if(!in){result.status="Could not read the selected .lss file.";return result;}
                    const std::streamoff n=in.tellg();
                    if(n<=0||n>static_cast<std::streamoff>(wouff::lss_max_bytes)){result.status="LSS file must be between 1 byte and 4 MiB.";return result;}
                    std::string bytes(static_cast<size_t>(n),'\0');in.seekg(0);
                    if(!in.read(bytes.data(),static_cast<std::streamsize>(n))||in.peek()!=std::char_traits<char>::eof()){
                        result.status="LSS read failed or file changed; draft unchanged.";return result;
                    }
                    auto plan=wouff::import_lss(bytes,result.source.map,true);
                    if(!plan){result.status="Unsupported or invalid LSS file; draft unchanged.";return result;}
                    const auto mapped=result.source.map=="L_Game02"&&result.source.match_legacy?wouff::attach_classic_reference_gates(*plan):
                        result.source.map=="L_ReturnToHell_P"&&result.source.match_corporate?wouff::attach_corporate_reference_gates(*plan):0;
                    const bool has_igt=wouff::has_igt_comparisons(*plan),has_rta=wouff::has_rta_comparisons(*plan);
                    result.status="Imported "+std::to_string(plan->segments.size())+" splits ("+std::to_string(mapped)+" automatic gates). "+
                        (has_igt&&has_rta?"Game Time and Real Time comparisons imported separately.":has_igt?"Game Time comparisons imported.":has_rta?"Real Time comparisons imported.":"No timing history in this file.");
                    if(automatic&&ghost_file_plain(saved_path)&&std::filesystem::file_size(saved_path)<=128*1024){
                        std::ifstream saved(saved_path,std::ios::binary);
                        const auto local=wouff::read_split_plan(saved);
                        if(local&&wouff::merge_linked_split_comparisons(*plan,*local))result.status+=" Saved comparisons retained.";
                    }
                    result.plan=std::move(*plan);return result;
                }catch(...){result.status="LSS import failed; draft unchanged.";return result;}
            });
            g_split_file_status=automatic?"Reading the profile's split source...":"Choose a LiveSplit file in the Windows picker...";
        }catch(...){g_split_file_status="Could not start the split importer.";}
    }
    static void import_split_lss(HWND owner,const std::string& map,bool matching,bool from_lobby){
        start_split_import(owner,{{},map,map=="L_Game02"&&matching,map!="L_ReturnToHell_P"||matching},false,from_lobby);
    }
    static void poll_split_import(const game_snapshot_t* snapshot){
        if(split_import_busy()&&g_split_import_future.wait_for(std::chrono::milliseconds(0))==std::future_status::ready){
            try{
                auto r=g_split_import_future.get();
                if(r.generation==g_split_source_generation){
                    g_split_file_status=r.status;
                    if(r.plan){
                        if(!r.automatic){
                            auto previous=g_practice_timer.view().plan;
                            // An explicit manual import may restore times after a clear.
                            // Preserve same-route timing domains and never reinterpret them.
                            previous.local_comparisons_only=false;
                            if(wouff::merge_linked_split_comparisons(*r.plan,previous))
                                g_split_file_status+=" Matching local comparisons retained.";
                        }
                        if(r.automatic){
                            std::lock_guard lock(g_prepared_split_mutex);g_prepared_split_plan=std::move(*r.plan);g_prepared_split_ready.store(true);
                            g_split_file_status+=" Ready for the configured map; applied before the next compatible run starts.";
                        }else if(!wouff::manual_split_import_context(r.from_lobby,snapshot&&snapshot->split_native_running,
                            snapshot&&snapshot->split_eligible?std::string_view(snapshot->split_map):std::string_view{},
                            r.source.map,g_practice_timer.view().plan.map,
                            snapshot&&snapshot->basic_timer.phase==wouff::basic_timer_phase::running)||
                            !g_practice_timer.replace_plan_if_unchanged(std::move(*r.plan),r.revision,r.completion)){
                            g_split_file_status="Map, timer or draft changed while the picker was open; import cancelled.";
                        }else{
                            // Persist the selected map's imported route before any
                            // run so switching maps or restarting does not lose it.
                            const auto imported_status=g_split_file_status;
                            if(g_split_auto_save){
                                const auto imported=g_practice_timer.view();
                                if(imported.plan.map==r.source.map&&save_split_plan(imported,true))
                                    g_split_file_status=imported_status+" Saved this map's plan.";
                                else g_split_file_status=imported_status+" Could not auto-save the plan; use Save local plan.";
                            }else g_split_file_status+=" Save local plan to keep this draft.";
                            if(wouff::valid_split_source(r.source))remember_split_source(r.source);
                        }
                    }
                }
            }catch(...){g_split_file_status="Split import failed; draft unchanged.";}
        }
        if(!split_import_busy()&&!split_export_busy()&&g_split_source_pending){
            g_split_source_pending=false;start_split_import(nullptr,g_split_source,true);
        }
    }
    static void draw_split_editor(const game_snapshot_t& snapshot,const wouff::split_view& view){
        static size_t selected=0;
        static uint64_t revision=~uint64_t{0};
        static wouff::practice_segment draft;
        if(view.plan.segments.empty()){revision=~uint64_t{0};return;}
        if(revision!=view.revision||selected>=view.plan.segments.size()){
            selected=std::min(selected,view.plan.segments.size()-1);
            draft=view.plan.segments[selected];revision=view.revision;
        }
        ImGui::SeparatorText("Edit splits");
        const auto label=std::to_string(selected+1)+". "+view.plan.segments[selected].name;
        if(ImGui::BeginCombo("Selected split",label.c_str())){
            for(size_t i=0;i<view.plan.segments.size();++i){
                ImGui::PushID(static_cast<int>(i));
                const auto row=std::to_string(i+1)+". "+view.plan.segments[i].name;
                if(ImGui::Selectable(row.c_str(),i==selected)){selected=i;draft=view.plan.segments[i];}
                if(i==selected)ImGui::SetItemDefaultFocus();
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }
        ImGui::InputText("Name##edit_split",&draft.name);
        int gate=static_cast<int>(draft.gate);
        const char* kinds[]={"Manual","Height threshold","Position radius","Position radius and above","Corporate checkpoint","Native Finish"};
        if(ImGui::Combo("Trigger##edit_split",&gate,kinds,view.plan.map=="L_ReturnToHell_P"?6:4))draft.gate=static_cast<wouff::split_gate>(gate);
        if(gate>=2&&gate<=4){
            ImGui::InputDouble("X (cm)",&draft.target.x,0,0,"%.2f");
            ImGui::InputDouble("Y (cm)",&draft.target.y,0,0,"%.2f");
            ImGui::InputDouble("Radius (cm)##edit",&draft.radius,0,0,"%.2f");
        }
        if(gate>=1&&gate<=4){
            ImGui::InputDouble("Z (cm)",&draft.target.z,0,0,"%.2f");
            if(snapshot.split_eligible&&view.plan.map==snapshot.split_map&&ImGui::Button("Use current position")){
                const auto p=snapshot.pawn_location;draft.target={p.X,p.Y,p.Z};
            }
        }
        draft.pb_ms=-1;draft.best_ms=-1;
        ImGui::TextWrapped("Changing, moving or removing a split resets all comparisons. Saved plan stays unchanged until saved.");
        const auto& original=view.plan.segments[selected];
        const bool changed=draft.name!=original.name||draft.gate!=original.gate||
            draft.target.x!=original.target.x||draft.target.y!=original.target.y||
            draft.target.z!=original.target.z||draft.radius!=original.radius;
        const bool valid=changed&&wouff::valid_segment(draft);
        if(!valid)ImGui::BeginDisabled();
        if(ImGui::Button("Apply edit (reset PB)")){
            if(g_practice_timer.edit_segment(selected,draft))g_split_file_status="Split updated; comparisons reset.";
            else g_split_file_status="Split edit rejected.";
        }
        if(!valid)ImGui::EndDisabled();
        ImGui::SameLine();if(ImGui::Button("Revert edit"))draft=view.plan.segments[selected];
        const bool first=selected==0;
        if(first)ImGui::BeginDisabled();
        if(ImGui::Button("Move up")){
            if(g_practice_timer.move_segment(selected,-1)){--selected;g_split_file_status="Split moved; comparisons reset.";}
        }
        if(first)ImGui::EndDisabled();
        ImGui::SameLine();
        const bool last=selected+1>=view.plan.segments.size();
        if(last)ImGui::BeginDisabled();
        if(ImGui::Button("Move down")){
            if(g_practice_timer.move_segment(selected,1)){++selected;g_split_file_status="Split moved; comparisons reset.";}
        }
        if(last)ImGui::EndDisabled();
        ImGui::SameLine();if(ImGui::Button("Remove split"))ImGui::OpenPopup("Remove this split?");
        if(ImGui::BeginPopupModal("Remove this split?",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){
            ImGui::TextWrapped("Remove selected split and reset comparisons?");
            if(ImGui::Button("Remove")){if(g_practice_timer.remove_segment(selected))g_split_file_status="Split removed; comparisons reset.";ImGui::CloseCurrentPopup();}
            ImGui::SameLine();if(ImGui::Button("Cancel"))ImGui::CloseCurrentPopup();ImGui::EndPopup();
        }
    }
    static ImU32 split_pace_color(wouff::split_pace_tone tone){
        using T=wouff::split_pace_tone;
        switch(tone){
            case T::ahead_gaining:return IM_COL32(88,230,145,255);
            case T::ahead_losing:return IM_COL32(141,191,119,255);
            case T::behind_gaining:return IM_COL32(235,162,150,255);
            case T::behind_losing:return IM_COL32(255,99,110,255);
            case T::gold:return IM_COL32(255,201,87,255);
            case T::new_pb:return IM_COL32(83,190,255,255);
            default:return IM_COL32(205,219,235,255);
        }
    }
    static std::string split_comparison_label(const wouff::split_live_comparison& pace){
        if(pace.first_pb)return "FIRST PB";
        if(pace.personal_best)return "NEW PB "+(pace.delta_ms?wouff::split_delta_text(*pace.delta_ms):std::string{});
        if(pace.delta_ms)return std::string(pace.live?"LIVE vs PB ":"Last split vs PB ")+wouff::split_delta_text(*pace.delta_ms);
        if(pace.target_gap_ms)return "Next PB target";
        return "No PB comparison yet";
    }
    static ImU32 speedrun_timer_colour(wouff::split_timer_hud_tone tone){
        using T=wouff::split_timer_hud_tone;
        if(tone==T::ahead)return IM_COL32(88,230,145,255);
        if(tone==T::behind)return IM_COL32(255,99,110,255);
        return IM_COL32(230,235,245,255);
    }
    static void draw_main_speedrun_clock(ImDrawList* draw,ImFont* font,float base_size,ImVec2 origin,float available,ImU32 color,const std::string& text,bool align_right){
        available=std::max(1.f,available);
        const auto measure=[&](char c){
            const char glyph[]={c,'\0'};
            return font->CalcTextSizeA(base_size,std::numeric_limits<float>::max(),0.f,glyph).x;
        };
        float digit=0.f;for(char c='0';c<='9';++c)digit=std::max(digit,measure(c));
        const auto cells=wouff::split_main_clock_cells(available,digit,measure(':'),measure('.'),wouff::split_main_clock_hours_digits(text));
        const bool has_hours=text.size()>9;
        float x=wouff::split_main_clock_start(cells,origin.x,available,align_right,has_hours);
        for(char c:text){
            const char glyph[]={c,'\0'};
            const float advance=cells.advance(c);
            const float glyph_width=measure(c)*cells.scale;
            // Each glyph is centered on its stable cell, not on the current
            // string extent. Milliseconds changing every frame cannot move
            // the hour/minute/second cells or change the clock font size.
            const float gx=std::floor(x+(advance-glyph_width)*.5f+.5f);
            draw->AddText(font,base_size*cells.scale,{gx,std::floor(origin.y+.5f)},color,glyph);
            x+=advance;
        }
    }
    static void draw_speedrun_controls(const game_snapshot_t& snapshot,unsigned menu_key,HWND owner){
        bool enabled=g_speedrun_enabled.load();
        bool advanced=g_speedrun_splits_enabled.load();
        bool autosplit=g_speedrun_autosplit_enabled.load();
        auto view=g_practice_timer.view();
        auto basic=snapshot.basic_timer;
        const bool running=basic.phase==wouff::basic_timer_phase::running;
        const bool hold_basis=running||(basic.phase==wouff::basic_timer_phase::stopped&&(snapshot.split_native_running||snapshot.timer_hud_run_finished));
        bool requested_rta=g_speedrun_timing_rta.load(),requested_both=g_save_both_timing_methods.load();
        wouff::selected_timer_display_view clock;
        wouff::split_view comparison;
        int64_t comparison_elapsed=-1;
        wouff::split_live_comparison live_pace;
        const auto refresh_timing_view=[&]{
            basic.timing_rta=hold_basis?snapshot.basic_timer.timing_rta:requested_rta;
            clock=wouff::selected_timer_display(basic,snapshot.basic_timer_sample_ms,::GetTickCount64());
            auto selected=view;selected.compare_rta=basic.timing_rta;
            comparison=wouff::split_comparison_view(std::move(selected));
            comparison_elapsed=clock.elapsed_ms?static_cast<int64_t>(*clock.elapsed_ms):-1;
            live_pace=advanced?wouff::live_split_comparison(comparison,comparison_elapsed,running&&!clock.stale&&clock.elapsed_ms.has_value()):wouff::split_live_comparison{};
        };
        const auto persist_timing_preferences=[&]{
            g_speedrun_timing_rta.store(requested_rta);g_save_both_timing_methods.store(requested_both);
            g_practice_timer.set_timing_preferences(requested_rta,requested_both);
            if(wouff::profile_key(g_mod_profile_applied)=="default"){
                g_default_timing_rta=requested_rta;g_default_save_both_timing_methods=requested_both;
            }else if(!g_mod_profiles.builtin(g_mod_profile_applied)){
                if(const auto* previous=g_mod_profiles.find(g_mod_profile_applied)){
                    auto settings=*previous;settings.timing_rta=requested_rta;settings.save_both_timing_methods=requested_both;
                    auto next=g_mod_profiles;
                    if(!next.upsert(g_mod_profile_applied,settings,true)||!persist_mod_profiles(next))
                        g_split_file_status="Timing preference changed for this session; could not save profile.";
                }
            }
            refresh_timing_view();
        };
        refresh_timing_view();
        const auto run_controls=[&]{
        if(studio_toggle("Enable timer",enabled)){enabled=!enabled;g_speedrun_enabled.store(enabled);}
        if(studio_toggle("Enable splits",advanced)){advanced=!advanced;g_speedrun_splits_enabled.store(advanced);}
        const bool autosplit_available=wouff::studio_autosplit_available(enabled,advanced);
        if(!autosplit_available)ImGui::BeginDisabled();
        if(studio_toggle("Enable AutoSplit",autosplit_available&&autosplit)){
            autosplit=!autosplit;
            g_speedrun_autosplit_enabled.store(autosplit);
            if(!g_mod_profiles.builtin(g_mod_profile_applied)){
                if(const auto* previous=g_mod_profiles.find(g_mod_profile_applied)){
                    auto settings=*previous;settings.splits_auto=autosplit;auto next=g_mod_profiles;
                    if(next.upsert(g_mod_profile_applied,settings,true))persist_mod_profiles(next);
                }
            }
        }
        if(!autosplit_available)ImGui::EndDisabled();
        if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))ImGui::SetTooltip("%s",autosplit_available?"Automatically advance splits at configured gates.":autosplit?"Inactive until Timer and Splits are enabled. Saved preference: ON.":"Inactive until Timer and Splits are enabled. Saved preference: OFF.");
        ImGui::TextWrapped("AutoSplit requires Timer and Splits.");
        ImGui::Spacing();
        int timing_choice=requested_rta?0:1;
        ImGui::TextUnformatted("Timing method");studio_next_item(180.f);
        ImGui::SetNextItemWidth(std::min(250.f,ImGui::GetContentRegionAvail().x));
        if(ImGui::Combo("##timing_method",&timing_choice,"Real Time (RTA)\0Game Time (IGT)\0")){requested_rta=timing_choice==0;persist_timing_preferences();}
        if(ImGui::IsItemHovered())ImGui::SetTooltip("RTA uses the local monotonic clock from observed GO. IGT follows the native game timer. Changes during a run apply to the next attempt.");
        if(hold_basis&&(requested_rta!=basic.timing_rta||requested_both!=basic.save_both_timing_methods))
            ImGui::TextWrapped("New timing preferences apply to the next attempt.");
        ImGui::Spacing();ImGui::SeparatorText("Current run");
        const auto time=clock.elapsed_ms?wouff::split_main_timer_text(static_cast<int64_t>(*clock.elapsed_ms)):"N/A";
        ImGui::TextDisabled("%s",basic.timing_rta?"Real Time (RTA)":"Game Time (IGT)");
        live_pace=advanced?wouff::live_split_comparison(comparison,comparison_elapsed,running&&!clock.stale&&clock.elapsed_ms.has_value()):wouff::split_live_comparison{};
        const auto main_tone=snapshot.run_assists.assisted()||!clock.elapsed_ms?wouff::split_timer_hud_tone::neutral:advanced?wouff::timer_hud_tone(comparison,live_pace,running,clock.stale):running&&!clock.stale?wouff::split_timer_hud_tone::ahead:wouff::split_timer_hud_tone::neutral;
        draw_main_speedrun_clock(ImGui::GetWindowDrawList(),ImGui::GetFont(),32.f,ImGui::GetCursorScreenPos(),ImGui::GetContentRegionAvail().x,speedrun_timer_colour(main_tone),time,false);
        ImGui::Dummy({1.f,37.f});
        ImGui::TextDisabled("%s",g_speedrun_action.load()!=0?"Timer action queued":!enabled?"Disabled":basic.completed?"Finished":running?"Running":basic.phase==wouff::basic_timer_phase::stopped?"Stopped":snapshot.split_native_running?"Auto-start next run":"Ready");
        auto other_clock=basic;other_clock.timing_rta=!basic.timing_rta;
        const auto other=wouff::selected_timer_display(other_clock,snapshot.basic_timer_sample_ms,::GetTickCount64());
        const std::string other_line=std::string(other_clock.timing_rta?"Real Time (RTA): ":"Game Time (IGT): ")+
            (other.elapsed_ms?wouff::split_time_text(static_cast<int64_t>(*other.elapsed_ms)):"N/A");
        studio_status_row(other_line.c_str(),{"Real Time (RTA): 999:59:59.999","Game Time (IGT): 999:59:59.999"},ImGui::GetStyleColorVec4(ImGuiCol_Text));
        if(basic.timing_rta&&!clock.elapsed_ms)ImGui::TextWrapped("RTA unavailable: native GO was not observed.");
        const char* domain=comparison.compare_rta?"RTA":"IGT";
        const bool comparison_available=enabled&&advanced&&!snapshot.run_assists.assisted()&&(live_pace.delta_ms||live_pace.personal_best);
        const std::string comparison_line=std::string(domain)+(comparison_available?" comparison: "+split_comparison_label(live_pace):" PB comparison: -");
        studio_status_row(comparison_line.c_str(),{"RTA comparison: +999:59:59.999","IGT PB comparison: -"},
            comparison_available?ImGui::ColorConvertU32ToFloat4(split_pace_color(live_pace.tone)):ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextWrapped("Fly used: %u | Teleport used: %u",snapshot.run_assists.fly,snapshot.run_assists.teleport);
        if(basic.observed_countdown_s>=0)ImGui::Text("Race remaining: %d:%02d",basic.observed_countdown_s/60,basic.observed_countdown_s%60);
        else if(basic.observed_igt_s>=0)ImGui::Text("Native game time: %d s",basic.observed_igt_s);
        else ImGui::TextDisabled("Native game time: -");
        ImGui::Spacing();
        const bool can_start=enabled&&!running&&snapshot.split_native_running;
        if(!can_start)ImGui::BeginDisabled();
        if(ImGui::Button("Start"))g_speedrun_action.store(5);
        if(!can_start)ImGui::EndDisabled();
        studio_next_button("Split");
        const bool can_split=enabled&&advanced&&running&&!snapshot.run_assists.assisted()&&view.state==wouff::split_state::running;
        if(!can_split)ImGui::BeginDisabled();
        if(ImGui::Button("Split"))g_speedrun_action.store(6);
        if(!can_split)ImGui::EndDisabled();
        studio_next_button("Stop");
        if(!enabled||!running)ImGui::BeginDisabled();
        if(ImGui::Button("Stop"))g_speedrun_action.store(4);
        if(!enabled||!running)ImGui::EndDisabled();
        studio_next_button("Reset");
        if(!enabled)ImGui::BeginDisabled();
        if(ImGui::Button("Reset"))g_speedrun_action.store(3);
        if(!enabled)ImGui::EndDisabled();
        ImGui::TextWrapped("Reset waits for the next start.");
        };
        const auto records=[&]{
            const auto summary=wouff::summarize_split_hud(comparison,comparison_elapsed,running&&!clock.stale&&clock.elapsed_ms.has_value());
            const auto record=[&](const char* label,const std::string& value){
                ImGui::PushStyleColor(ImGuiCol_Text,ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                ImGui::TextWrapped("%s",label);ImGui::PopStyleColor();
                ImGui::TextWrapped("%s",value.c_str());
            };
            const std::string values[]={std::to_string(comparison.plan.attempts),
                wouff::split_time_text(comparison.plan.segments.empty()?-1:comparison.plan.segments.back().pb_ms),
                wouff::split_time_text(summary.sum_best_ms.value_or(-1)),
                wouff::split_time_text(summary.best_possible_ms.value_or(-1))};
            const char* labels[]={"Attempts","Personal best","Sum of best segments","Best possible time"};
            const int columns=ImGui::GetContentRegionAvail().x>=290.f?2:1;
            if(ImGui::BeginTable("##run_record_metrics",columns,ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_NoSavedSettings)){
                for(int i=0;i<4;++i){
                    if(i%columns==0)ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(i%columns);
                    record(labels[i],values[i]);ImGui::Spacing();
                }
                ImGui::EndTable();
            }
        };
        const bool active=split_running(view.state)||running||(snapshot.split_native_running&&!snapshot.split_eligible);
        const bool import_busy=split_import_busy(),export_busy=split_export_busy();
        const bool file_busy=import_busy||export_busy;
        const bool map_detected=snapshot.split_native_running&&snapshot.split_eligible&&wouff::valid_split_map(snapshot.split_map);
        static std::string lobby_map="L_Game02";
        static bool initial_map=true;
        if(initial_map){if(wouff::valid_split_source_map(g_split_source.map)&&!g_split_source.path.empty())lobby_map=g_split_source.map;initial_map=false;}
        if(map_detected&&wouff::valid_split_source_map(snapshot.split_map))lobby_map=snapshot.split_map;
        const auto friendly=[](std::string_view map)->const char*{
            if(map=="L_Game02")return "Hell To Heaven";
            if(map=="L_ReturnToHell_P")return "The Corporate Ladder";
            return "Current map";
        };
        std::string map=map_detected?std::string(snapshot.split_map):lobby_map;
        bool plan_matches=view.plan.map==map;
        bool has_plan=plan_matches&&!view.plan.segments.empty();
        bool locked=active||file_busy||!plan_matches;
        const auto map_selection=[&]{
        if(active||file_busy||map_detected)ImGui::BeginDisabled();
        ImGui::TextUnformatted("Map");
        ImGui::SetNextItemWidth(std::min(ImGui::GetContentRegionAvail().x,370.f));
        if(ImGui::BeginCombo("##split_map",friendly(map))){
            for(const auto* option:{"L_Game02","L_ReturnToHell_P"}){
                if(ImGui::Selectable(friendly(option),map==option)){lobby_map=option;map=option;}
                if(map==option)ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        if(active||file_busy||map_detected)ImGui::EndDisabled();
        ImGui::TextWrapped("%s",map_detected?"Map follows the current game.":"Choose a map before starting. Each map has its own plan.");
        if(!active&&!file_busy){
            if(view.plan.map!=map)g_practice_timer.select_map(map,split_map_fallback(map),false,view.revision);
            apply_prepared_split_plan(map);view=g_practice_timer.view();
        }
        plan_matches=view.plan.map==map;
        has_plan=plan_matches&&!view.plan.segments.empty();
        locked=active||file_busy||!plan_matches;
        };
        const auto autosave_settings=[&]{
        const float compact_width=ImGui::CalcTextSize("Auto-save split times").x+78.f;
        if(studio_toggle("Auto-save split times",g_split_auto_save,compact_width)){
            g_split_auto_save=!g_split_auto_save;
            g_practice_timer.set_auto_save(g_split_auto_save);
            if(!g_mod_profiles.builtin(g_mod_profile_applied)){
                if(const auto* previous=g_mod_profiles.find(g_mod_profile_applied)){
                    auto settings=*previous;settings.splits_auto_save=g_split_auto_save;auto next=g_mod_profiles;
                    if(next.upsert(g_mod_profile_applied,settings,true))persist_mod_profiles(next);
                }
            }
        }
        if(ImGui::IsItemHovered())ImGui::SetTooltip("Automatically save imported plans, attempts, best segments and PBs. Disable to save manually.");
        if(studio_toggle("Save both timing methods",requested_both)){requested_both=!requested_both;persist_timing_preferences();}
        if(ImGui::IsItemHovered())ImGui::SetTooltip("ON: save separate IGT and RTA records from the same run. OFF: save only the selected method. Existing records stay unchanged.");

        };
        const auto map_settings=[&]{
            if(ImGui::GetContentRegionAvail().x>=580.f&&ImGui::BeginTable("##map_autosave",2,ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_NoSavedSettings)){
                ImGui::TableNextRow();ImGui::TableSetColumnIndex(0);map_selection();
                ImGui::TableSetColumnIndex(1);autosave_settings();ImGui::EndTable();
            }else{map_selection();ImGui::Spacing();autosave_settings();}
        };
        const auto file_controls=[&]{
        // Common file operations are always visible, independent of HUD
        // settings or whether the player has entered a map.
        if(locked)ImGui::BeginDisabled();
        static bool use_legacy=true,use_corporate=true;
        static std::string import_confirm_map;static bool import_confirm_live=false;
        const bool matching=map=="L_Game02"?use_legacy:map=="L_ReturnToHell_P"?use_corporate:false;
        if(!has_plan&&wouff::valid_split_source_map(map)){
            if(ImGui::Button("Load map reference gates"))g_split_file_status=g_practice_timer.replace_plan(map=="L_Game02"?wouff::classic_reference_plan():wouff::corporate_reference_plan())?"Map reference gates loaded.":"Could not load reference gates; draft unchanged.";
            if(map=="L_ReturnToHell_P")ImGui::TextWrapped("Lightbringer uses the game's native finish signal.");
        }
        ImGui::SeparatorText("Load");
        if(ImGui::Button("Import LiveSplit (.lss)")){
            if(!has_plan)import_split_lss(owner,map,matching,!map_detected);
            else {import_confirm_map=map;import_confirm_live=map_detected;ImGui::OpenPopup("Import and replace split draft?");}
        }
        if(active&&ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))ImGui::SetTooltip("Stop or reset the current attempt before editing.");
        if(ImGui::BeginPopupModal("Import and replace split draft?",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){
            ImGui::TextWrapped("Import replaces only this map's draft. With auto-save enabled, it saves the imported plan and keeps a backup of the previous plan.");
            if(ImGui::Button("Choose file")){ImGui::CloseCurrentPopup();if(import_confirm_map==map&&import_confirm_live==map_detected&&!locked)import_split_lss(owner,map,matching,!map_detected);else g_split_file_status="Map or timer changed; import cancelled."; }
            ImGui::SameLine();if(ImGui::Button("Cancel"))ImGui::CloseCurrentPopup();ImGui::EndPopup();
        }
        studio_next_button("Load saved plan");
        if(ImGui::Button("Load saved plan")){
            if(!has_plan||view.revision==g_split_saved_revision||split_plan_matches_disk(view))load_split_plan(map);
            else ImGui::OpenPopup("Discard unsaved split changes?");
        }
        if(ImGui::BeginPopupModal("Discard unsaved split changes?",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){
            ImGui::TextWrapped("Load this map's saved plan and replace unsaved changes?");
            if(ImGui::Button("Load saved plan")){load_split_plan(map);ImGui::CloseCurrentPopup();}
            ImGui::SameLine();if(ImGui::Button("Cancel"))ImGui::CloseCurrentPopup();ImGui::EndPopup();
        }
        ImGui::Spacing();ImGui::SeparatorText("Save");
        if(!has_plan)ImGui::BeginDisabled();
        if(ImGui::Button("Save local plan"))save_split_plan(g_practice_timer.view());
        studio_next_button("Export LiveSplit (.lss)");if(ImGui::Button("Export LiveSplit (.lss)"))export_split_lss(owner,g_practice_timer.view());
        if(!has_plan)ImGui::EndDisabled();
        static std::string clear_history_map;static uint64_t clear_history_revision=0;
        static int clear_history_scope=0;
        ImGui::Spacing();ImGui::SeparatorText("Timing history");
        ImGui::TextWrapped("Game Time and Real Time history are kept separate.");
        if(!has_plan)ImGui::BeginDisabled();
        if(ImGui::Button("Clear timing history (both methods)")){
            clear_history_map=view.plan.map;clear_history_revision=view.revision;clear_history_scope=0;
            ImGui::OpenPopup("Clear timing history?");
        }
        if(ImGui::BeginPopupModal("Clear timing history?",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){
            if(clear_history_scope==0){
                ImGui::TextUnformatted("Which map's timing history do you want to clear?");
                const float button_width=std::max(240.f,ImGui::GetContentRegionAvail().x);
                if(ImGui::Button("Hell To Heaven",ImVec2(button_width,0)))clear_history_scope=1;
                if(ImGui::Button("The Corporate Ladder",ImVec2(button_width,0)))clear_history_scope=2;
                if(ImGui::Button("Both maps",ImVec2(button_width,0)))clear_history_scope=3;
                if(!wouff::valid_split_source_map(clear_history_map)&&ImGui::Button("Current map",ImVec2(button_width,0)))clear_history_scope=4;
                if(ImGui::Button("Cancel"))ImGui::CloseCurrentPopup();
            }else{
                const char* scope=clear_history_scope==1?"Hell To Heaven":clear_history_scope==2?"The Corporate Ladder":clear_history_scope==3?"Both maps":"Current map";
                ImGui::Text("Clear timing history for: %s?",scope);
                ImGui::TextWrapped("Game Time and Real Time attempts, personal bests and best segment times will be cleared. Split names and triggers stay intact. Saved plans are backed up; linked LiveSplit files and older archives are not changed.");
                if(ImGui::Button("Clear times")){
                    if(!locked&&clear_history_map==map){
                        std::vector<wouff::practice_timer::history_target> targets;
                        if(clear_history_scope&1)targets.emplace_back("L_Game02",split_map_fallback("L_Game02"));
                        if(clear_history_scope&2)targets.emplace_back("L_ReturnToHell_P",split_map_fallback("L_ReturnToHell_P"));
                        if(clear_history_scope==4)targets.emplace_back(clear_history_map,split_map_fallback(clear_history_map));
                        const auto reset=g_practice_timer.clear_timing_history_for_maps(clear_history_revision,clear_history_map,targets);
                        if(reset){
                            std::string failed;
                            for(const auto& item:*reset)if(!save_split_plan(item)){
                                if(!failed.empty())failed+=", ";
                                failed+=friendly(item.plan.map);
                            }
                            if(failed.empty())g_split_file_status=std::string("Timing history cleared: ")+scope+". Split routes retained; previous saved plans backed up.";
                            else g_split_file_status="Timing history cleared in memory. Could not save: "+failed+". Select the affected map and use Save local plan to retry.";
                        }else g_split_file_status="Map, timer or draft changed, or a requested plan is unavailable. Nothing was cleared.";
                    }else g_split_file_status="Map, timer or draft changed; history reset cancelled.";
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();if(ImGui::Button("Back"))clear_history_scope=0;
                ImGui::SameLine();if(ImGui::Button("Cancel"))ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
        if(!has_plan)ImGui::EndDisabled();
        if(wouff::valid_split_source_map(map)){
            ImGui::Spacing();
            bool& match=map=="L_Game02"?use_legacy:use_corporate;
            if(studio_toggle("Match automatic gates on import",match))match=!match;
            if(ImGui::IsItemHovered())ImGui::SetTooltip(map=="L_Game02"?
                "When importing, match recognizable Hell To Heaven split names to automatic gates. Unmatched splits stay manual.":
                "When importing, match Corporate Ladder checkpoint names to automatic gates, including Native Finish. Unmatched splits stay manual.");
        }
        if(locked)ImGui::EndDisabled();
        if(import_busy)ImGui::TextDisabled("Split import in progress — the game remains responsive.");
        if(export_busy)ImGui::TextDisabled("Split export in progress — choose a location in Save As.");
        if(!g_split_source.path.empty()){
            ImGui::TextWrapped("Linked LiveSplit source (%s)",friendly(g_split_source.map));
            if(ImGui::IsItemHovered())ImGui::SetTooltip("%s",g_split_source.path.c_str());
            studio_next_button("Forget source path");
            if(active||file_busy)ImGui::BeginDisabled();
            if(ImGui::Button("Forget source path")){g_split_file_status="Split source link cleared; current draft unchanged.";remember_split_source({});}
            if(active||file_busy)ImGui::EndDisabled();
        }
        if(!g_split_file_status.empty())ImGui::TextWrapped("%s",g_split_file_status.c_str());

        };
        // Map selection belongs before file/record controls and occupies a
        // compact independent full-width row. The remaining unequal stacks
        // no longer acquire the extra height of a second left-hand card.
        studio_card("Split map","Split map & auto-save",ImVec4(.47f,.79f,.95f,1.f),ImGui::GetContentRegionAvail().x,map_settings);
        refresh_timing_view();
        ImGui::Spacing();
        studio_stacked_pair([&]{
            return studio_card("Timer","Timer",studio_feature_accent(enabled),ImGui::GetContentRegionAvail().x,run_controls);
        },[&]{
            studio_card("Run records",comparison.compare_rta?"Run records (RTA)":"Run records (IGT)",ImVec4(.47f,.79f,.95f,1.f),ImGui::GetContentRegionAvail().x,records);
            ImGui::Spacing();
            return studio_card("Split files","Split plans",ImVec4(.72f,.55f,1.f,1.f),ImGui::GetContentRegionAvail().x,file_controls);
        });
        ImGui::Spacing();
        if(ImGui::CollapsingHeader("Advanced settings")){
        if(ImGui::TreeNode("Edit split route")){
            if(locked)ImGui::BeginDisabled();
            if(wouff::valid_split_source_map(map)&&ImGui::Button("Load map reference gates")){
                if(!has_plan)g_split_file_status=g_practice_timer.replace_plan(map=="L_Game02"?wouff::classic_reference_plan():wouff::corporate_reference_plan())?"Map reference gates loaded.":"Could not load reference gates; draft unchanged.";
                else ImGui::OpenPopup("Replace draft with reference gates?");
            }
            if(ImGui::BeginPopupModal("Replace draft with reference gates?",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){
                ImGui::TextWrapped("Replace current draft and its comparisons with the selected map reference plan? The saved file remains unchanged until saved.");
                if(ImGui::Button("Replace draft")){g_split_file_status=g_practice_timer.replace_plan(map=="L_Game02"?wouff::classic_reference_plan():wouff::corporate_reference_plan())?"Map reference gates loaded.":"Could not load reference gates; draft unchanged.";ImGui::CloseCurrentPopup();}
                ImGui::SameLine();if(ImGui::Button("Cancel"))ImGui::CloseCurrentPopup();ImGui::EndPopup();
            }
            if(map=="L_Game02")ImGui::TextDisabled("Legacy reference gates are not validated on this build.");
            if(map=="L_ReturnToHell_P")ImGui::TextDisabled("Corporate Ladder reference: Lightbringer uses the game's native finish signal.");
            static std::string name;
            static int gate=2;
            static float radius=500.f;
            const char* kinds[]={"Manual","Height threshold","Position radius","Position radius and above","Corporate checkpoint","Native Finish"};
            ImGui::InputText("New split name",&name);
            if(map!="L_ReturnToHell_P"&&gate>=4)gate=2;
            if(map_detected)ImGui::Combo("Trigger",&gate,kinds,map=="L_ReturnToHell_P"?6:4);
            const int effective_gate=map_detected?gate:0;
            if(effective_gate>=2&&effective_gate<=4)ImGui::SliderFloat("Radius (cm)",&radius,25.f,10000.f,"%.0f");
            if(!map_detected)ImGui::TextDisabled("New lobby splits use Manual; edit their trigger coordinates below.");
            if(ImGui::Button(map_detected?"Add split at current position":"Add manual split")){
                const auto p=snapshot.pawn_location;
                const wouff::split_point position=map_detected?wouff::split_point{p.X,p.Y,p.Z}:wouff::split_point{};
                if(g_practice_timer.add_segment(map,{name,static_cast<wouff::split_gate>(effective_gate),position,radius})){
                    name.clear();g_split_file_status="Added split. Comparisons reset for the changed plan.";
                }else g_split_file_status="Cannot add: use a name, matching map, and fewer than 64 splits.";
            }
            if(plan_matches)draw_split_editor(snapshot,g_practice_timer.view());
            if(ImGui::Button("New blank draft"))ImGui::OpenPopup("Clear split draft?");
            if(ImGui::BeginPopupModal("Clear split draft?",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){
                ImGui::TextWrapped("Clear this map's draft and comparisons? The last saved file is kept.");
                if(ImGui::Button("Clear draft")){g_split_file_status=g_practice_timer.clear_plan()?"Blank draft created. Previous saved file kept.":"Could not clear draft; current plan retained.";ImGui::CloseCurrentPopup();}
                ImGui::SameLine();if(ImGui::Button("Cancel"))ImGui::CloseCurrentPopup();ImGui::EndPopup();
            }
            if(locked)ImGui::EndDisabled();
            if(!g_split_file_status.empty())ImGui::TextWrapped("%s",g_split_file_status.c_str());
            ImGui::TreePop();
        }
        if(ImGui::TreeNode("Keyboard shortcuts")){
            ImGui::Hotkey(advanced?"Start / next split":"Start / stop timer",g_split_action_hotkey);
            ImGui::Hotkey("Reset attempt",g_split_reset_hotkey);
            if(normalize_timer_modifier_keys())hotkey::save_hotkeys();
            ImGui::TextDisabled("Defaults: Page Up / Page Down. Modifier-only keys are not timer shortcuts.");
            if(split_key_conflicts(g_split_action_hotkey.get_vk_value(),menu_key)||split_key_conflicts(g_split_reset_hotkey.get_vk_value(),menu_key))
                ImGui::TextColored(ImVec4(1.f,.62f,.36f,1.f),"Hotkey conflict. Choose unused timer keys.");
            ImGui::TreePop();
        }
        if(g_speedrun_enabled.load()&&ImGui::TreeNode("Timer HUD and placement")){
            draw_hud_placement_controls("Customize timer HUD placement",timer_hud_placement);
            ImGui::TextWrapped("RTA uses the observed native GO and a local monotonic clock. IGT follows the game clock; subseconds are estimated.");
            ImGui::TreePop();
        }
        }

        // Advanced settings remain reachable before a potentially long plan;
        // every plan row belongs to the page's scroll region, not a child.
        ImGui::Spacing();ImGui::SeparatorText("Split plan");
        view=g_practice_timer.view();refresh_timing_view();
        live_pace=advanced&&!snapshot.run_assists.assisted()?wouff::live_split_comparison(comparison,comparison_elapsed,running&&!clock.stale&&clock.elapsed_ms.has_value()):wouff::split_live_comparison{};
        if(view.plan.map==map&&!view.plan.segments.empty()){
            int64_t sum_best=0;bool all_best=true;
            for(const auto& segment:comparison.plan.segments){if(segment.best_ms<0)all_best=false;else sum_best+=segment.best_ms;}
            ImGui::TextWrapped("%s comparison | Attempts: %u | PB: %s | Sum of best: %s",comparison.compare_rta?"Real Time (RTA)":"Game Time (IGT)",comparison.plan.attempts,
                wouff::split_time_text(comparison.plan.segments.back().pb_ms).c_str(),wouff::split_time_text(all_best?sum_best:-1).c_str());
            if(comparison.compare_rta&&wouff::has_igt_comparisons(view.plan))
                ImGui::TextDisabled("Game Time (IGT) PB: %s",wouff::split_time_text(view.plan.segments.back().pb_ms).c_str());
            else if(!comparison.compare_rta&&wouff::has_rta_comparisons(view.plan))
                ImGui::TextDisabled("Real Time (RTA) PB: %s",wouff::split_time_text(view.plan.segments.back().rta_pb_ms).c_str());
            const float metric=std::max(105.f,ImGui::CalcTextSize("+0:00:00.000 live").x);
            const float name_width=std::max(130.f,ImGui::CalcTextSize("Split").x);
            const bool wide=wouff::studio_wide_split_table(ImGui::GetContentRegionAvail().x,metric,name_width,ImGui::GetStyle().CellPadding.x);
            constexpr ImGuiTableFlags table_flags=ImGuiTableFlags_BordersInnerH|ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_NoSavedSettings;
            // Width choice changes the presentation, never the segment IDs or data.
            ImGui::PushID(wide?"wide":"compact");
            if(ImGui::BeginTable("practice_split_table",wide?5:3,table_flags)){
                ImGui::TableSetupColumn("Split",ImGuiTableColumnFlags_WidthStretch,1.3f);
                if(wide){
                    ImGui::TableSetupColumn("Current",ImGuiTableColumnFlags_WidthFixed,metric);
                    ImGui::TableSetupColumn("Ref. PB",ImGuiTableColumnFlags_WidthFixed,metric);
                    ImGui::TableSetupColumn("Delta",ImGuiTableColumnFlags_WidthFixed,metric);
                    ImGui::TableSetupColumn("Best seg.",ImGuiTableColumnFlags_WidthFixed,metric);
                }else{
                    ImGui::TableSetupColumn("Times",ImGuiTableColumnFlags_WidthStretch,1.f);
                    ImGui::TableSetupColumn("Comparison",ImGuiTableColumnFlags_WidthStretch,1.f);
                }
                ImGui::TableHeadersRow();
                for(size_t i=0;i<view.plan.segments.size();++i){
                    const auto& segment=comparison.plan.segments[i];ImGui::TableNextRow();ImGui::TableSetColumnIndex(0);
                    const bool next=running&&i==view.current.size();
                    if(next)ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(1.f,.84f,.53f,1.f));
                    ImGui::TextWrapped("%s",segment.name.c_str());if(next)ImGui::PopStyleColor();
                    const bool done=i<comparison.current.size();
                    const auto current=wouff::split_time_text(done?comparison.current[i]:-1);
                    const auto pb=wouff::split_time_text(wouff::split_reference_pb(comparison,i));
                    const auto best=wouff::split_time_text(segment.best_ms);
                    const auto row=snapshot.run_assists.assisted()?wouff::split_row_comparison{}:wouff::completed_split_comparison(comparison,i);
                    const auto colored=[&](const std::string& value,wouff::split_pace_tone tone){
                        ImGui::PushStyleColor(ImGuiCol_Text,ImGui::ColorConvertU32ToFloat4(split_pace_color(tone)));
                        ImGui::TextWrapped("%s",value.c_str());
                        ImGui::PopStyleColor();
                    };
                    ImGui::TableSetColumnIndex(1);
                    if(wide){
                        ImGui::TextWrapped("%s",current.c_str());ImGui::TableSetColumnIndex(2);ImGui::TextWrapped("%s",pb.c_str());
                        ImGui::TableSetColumnIndex(3);
                    }else{
                        ImGui::TextWrapped("Current: %s",current.c_str());ImGui::TextWrapped("PB: %s",pb.c_str());
                        ImGui::TableSetColumnIndex(2);
                    }
                    const std::string delta_label=wide?"":"Delta: ";
                    if(done&&row.delta_ms)colored(delta_label+wouff::split_delta_text(*row.delta_ms),row.tone);
                    else if(next&&live_pace.live&&live_pace.delta_ms)colored(delta_label+wouff::split_delta_text(*live_pace.delta_ms)+" live",live_pace.tone);
                    else ImGui::TextDisabled("%s-",delta_label.c_str());
                    if(wide)ImGui::TableSetColumnIndex(4);
                    const std::string best_label=wide?"":"Best: ";
                    if(row.best_segment)colored(best_label+best,row.tone);
                    else ImGui::TextWrapped("%s%s",best_label.c_str(),best.c_str());
                }
                ImGui::EndTable();
            }
            ImGui::PopID();
        }else ImGui::TextWrapped("No split plan. Import a LiveSplit file or load map reference gates.");
    }

    static void draw_speedrun_hud(const game_snapshot_t& snapshot,bool snapshot_valid,bool menu_open){
        if(!wouff::timer_hud_visible(section_on(section_id::speedrun)&&g_speedrun_enabled.load(),menu_open,snapshot_valid,(snapshot.timer_hud_run_active||snapshot.timer_hud_run_finished),snapshot.pawn_valid))return;
        const bool splits_enabled=g_speedrun_splits_enabled.load();
        auto view=splits_enabled?g_practice_timer.view():wouff::split_view{};
        auto basic=snapshot.basic_timer;
        const bool running=basic.phase==wouff::basic_timer_phase::running;
        const bool hold_basis=running||(basic.phase==wouff::basic_timer_phase::stopped&&(snapshot.split_native_running||snapshot.timer_hud_run_finished));
        if(!hold_basis)basic.timing_rta=g_speedrun_timing_rta.load();
        const auto native_segment_count=view.current.size();
        const auto native_state=view.state;
        view.compare_rta=basic.timing_rta;
        // Transfer this private HUD copy into the comparison. Segment names,
        // map and revision are unchanged by selection of the clock method.
        const auto comparison=wouff::split_comparison_view(std::move(view));
        auto display=ImGui::GetIO().DisplaySize;
        if(stream_to_desktop(wouff::stream_widget::timer)){
            // Keep external raster cost bounded even on very large displays.
            display.x=std::max(display.x,460.f);display.y=std::clamp(display.y,600.f,1200.f);
        }else if(display.x<390||display.y<400)return;
        const bool show_splits=splits_enabled&&!comparison.plan.segments.empty()&&
            ((snapshot.split_map[0]&&comparison.plan.map==snapshot.split_map)||(menu_open&&!snapshot.timer_hud_run_active));
        constexpr float title_height=29.f,column_height=30.f,stats_height=72.f,assist_height=27.f,status_height=29.f;
        const float timer_height=58.f;
        const bool final_result=snapshot.basic_timer.completed;
        const float result_height=final_result?52.f:0.f;
        const float fixed_height=title_height+column_height+timer_height+stats_height+assist_height+status_height+result_height;
        const auto rows=show_splits?wouff::make_split_hud_rows(comparison.plan.segments.size(),native_segment_count,display.y-40.f-fixed_height):wouff::split_hud_rows{};
        const auto window=rows.window;
        static uint64_t measured_revision=~uint64_t{0};
        static float measured_font=0.f,longest_name=0.f;
        if(show_splits&&(measured_revision!=comparison.revision||measured_font!=ImGui::GetFontSize())){
            longest_name=0.f;
            for(const auto& segment:comparison.plan.segments)longest_name=std::max(longest_name,ImGui::CalcTextSize(segment.name.c_str()).x);
            measured_revision=comparison.revision;measured_font=ImGui::GetFontSize();
        }
        const auto columns=wouff::make_split_hud_columns(longest_name,display.x);
        const float width=show_splits?columns.width:310.f;
        const float rows_y=title_height+column_height;
        const float timer_y=show_splits?rows_y+rows.height():title_height;
        const float h=timer_y+timer_height+assist_height+status_height+result_height+(show_splits?stats_height:0.f);
        stream_draw_target target(wouff::stream_widget::timer,"##timer_hud_drag",ImGui::GetIO().DisplaySize,width,h,{20.f,155.f},timer_hud_placement);
        auto* draw=target.draw;
        const ImVec2 origin=target.origin,bottom{origin.x+width,origin.y+h};
        if(!draw)return;
        constexpr ImU32 white=IM_COL32(230,235,245,255),muted=IM_COL32(157,175,196,255),line=IM_COL32(88,108,140,110);
        draw->AddRectFilled(origin,bottom,IM_COL32(13,20,30,225),8.f);
        draw->AddRect(origin,bottom,IM_COL32(88,108,140,200),8.f);
        draw->PushClipRect(origin,bottom,true);
        const auto right_text=[&](float x,float y,ImU32 colour,const std::string& value,float left){
            const auto text_width=ImGui::CalcTextSize(value.c_str()).x;
            draw->PushClipRect({origin.x+left,y},{origin.x+x,y+22},true);
            draw->AddText({origin.x+x-text_width,y},colour,value.c_str());draw->PopClipRect();
        };
        const auto left_text=[&](float x,float y,float right,ImU32 colour,const std::string& value){
            if(right<=x)return;
            draw->PushClipRect({origin.x+x,y},{origin.x+right,y+22},true);
            draw->AddText({origin.x+x,y},colour,value.c_str());draw->PopClipRect();
        };
        const auto divider=[&](float y){draw->AddLine({origin.x+7,origin.y+y},{bottom.x-7,origin.y+y},line);};
        const auto clock=wouff::selected_timer_display(basic,snapshot.basic_timer_sample_ms,::GetTickCount64());
        const auto elapsed=clock.elapsed_ms?static_cast<int64_t>(*clock.elapsed_ms):-1;
        const auto comparison_elapsed=elapsed;
        const bool pace_live=running&&!clock.stale&&clock.elapsed_ms.has_value();
        const auto pace=show_splits&&!snapshot.run_assists.assisted()?wouff::live_split_comparison(comparison,comparison_elapsed,pace_live):wouff::split_live_comparison{};
        const auto summary=show_splits?wouff::summarize_split_hud(comparison,comparison_elapsed,pace_live):wouff::split_hud_summary{};
        const auto tone=snapshot.run_assists.assisted()||!clock.elapsed_ms?wouff::split_timer_hud_tone::neutral:show_splits?wouff::timer_hud_tone(comparison,pace,running,clock.stale):
            pace_live?wouff::split_timer_hud_tone::ahead:wouff::split_timer_hud_tone::neutral;
        if(show_splits){
            const std::string map_name=comparison.plan.map=="L_Game02"?"Hell To Heaven":
                comparison.plan.map=="L_ReturnToHell_P"?"The Corporate Ladder":comparison.plan.map;
            const std::string attempts="Attempt "+std::to_string(comparison.plan.attempts);
            const float header_right=width-12-ImGui::CalcTextSize(attempts.c_str()).x-8.f;
            left_text(12,origin.y+7,header_right,white,map_name);
            right_text(width-12,origin.y+7,muted,attempts,header_right);
            divider(title_height);
            left_text(12,origin.y+title_height+2,columns.name_end,muted,comparison.compare_rta?"Split (RTA)":"Split (IGT)");
            right_text(columns.delta_end,origin.y+title_height+2,muted,"Delta",columns.name_end+3);
            right_text(columns.time_end,origin.y+title_height+2,muted,"Time",columns.delta_end+3);
            for(size_t i=window.first;i<window.last;++i){
                const auto& segment=comparison.plan.segments[i];const float y=origin.y+rows_y+rows.offset(i);
                if(rows.separate_finish&&i+1==window.last)divider(y-origin.y-7.f);
                const bool done=i<comparison.current.size(),next=i==native_segment_count&&split_running(native_state);
                const auto row=snapshot.run_assists.assisted()?wouff::split_row_comparison{}:wouff::completed_split_comparison(comparison,i);
                if(next)draw->AddRectFilled({origin.x+5,y-2},{bottom.x-5,y+20},IM_COL32(56,73,96,235),3.f);
                else if(i%2==0)draw->AddRectFilled({origin.x+5,y-2},{bottom.x-5,y+20},IM_COL32(26,35,48,100),2.f);
                const ImU32 colour=next?white:done?IM_COL32(205,219,235,255):muted;
                left_text(12,y,columns.name_end,colour,segment.name);
                const auto time=wouff::split_hud_time_text(done?comparison.current[i]:wouff::split_reference_pb(comparison,i));
                right_text(columns.time_end,y,done&&row.best_segment&&!row.delta_ms?split_pace_color(row.tone):colour,time,columns.delta_end+3.f);
                if(done&&row.delta_ms)right_text(columns.delta_end,y,split_pace_color(row.tone),wouff::split_hud_delta_text(*row.delta_ms),columns.name_end+3.f);
                else if(next&&pace.live&&pace.delta_ms)right_text(columns.delta_end,y,split_pace_color(pace.tone),wouff::split_hud_delta_text(*pace.delta_ms),columns.name_end+3.f);
            }
        }else left_text(12,origin.y+7,width-12,white,basic.timing_rta?"PRACTICE TIMER / RTA":"PRACTICE TIMER / IGT");
        divider(timer_y);
        const auto current=clock.elapsed_ms?wouff::split_main_timer_text(elapsed):"N/A";
        draw_main_speedrun_clock(draw,ImGui::GetFont(),38.f,{origin.x+12.f,origin.y+timer_y+8},width-24.f,speedrun_timer_colour(tone),current,true);
        float footer_y=timer_y+timer_height;
        if(final_result){
            divider(footer_y);
            const auto final_line=[&](float y,const char* label,const std::string& value){
                const float left=width-12-ImGui::CalcTextSize(value.c_str()).x-8.f;
                left_text(12,origin.y+y,left,muted,label);
                right_text(width-12,origin.y+y,white,value,left);
            };
            final_line(footer_y+4,"Game Time (IGT)",wouff::split_time_text(static_cast<int64_t>(snapshot.basic_timer.elapsed_ms)));
            final_line(footer_y+28,"Real Time (RTA)",snapshot.basic_timer.final_rta_ms?
                wouff::split_time_text(static_cast<int64_t>(*snapshot.basic_timer.final_rta_ms)):"N/A");
            footer_y+=result_height;
        }
        if(show_splits){
            divider(footer_y);
            const auto stat=[&](float y,const char* label,const std::string& value,ImU32 color){
                const float left=width-12-ImGui::CalcTextSize(value.c_str()).x-8;
                left_text(12,origin.y+y,left,muted,label);right_text(width-12,origin.y+y,color,value,left);
            };
            const auto previous=summary.previous_segment_delta_ms;
            stat(footer_y+3,"Previous Segment",previous?wouff::split_hud_delta_text(*previous):std::string{"-"},
                previous&&summary.previous_segment_gold?split_pace_color(wouff::split_pace_tone::gold):
                previous?split_pace_color(wouff::split_delta_tone(*previous)):white);
            stat(footer_y+25,"Sum of Best Segments",wouff::split_hud_time_text(summary.sum_best_ms.value_or(-1)),white);
            stat(footer_y+47,"Best Possible Time",wouff::split_hud_time_text(summary.best_possible_ms.value_or(-1)),white);
            footer_y+=stats_height;
        }
        divider(footer_y);
        const auto assists="Fly used: "+std::to_string(snapshot.run_assists.fly)+" | Teleport used: "+std::to_string(snapshot.run_assists.teleport);
        left_text(12,origin.y+footer_y+4,width-12,snapshot.run_assists.assisted()?IM_COL32(244,181,82,255):muted,assists);
        footer_y+=assist_height;
        divider(footer_y);
        char igt[96]{};
        if(clock.stale)std::snprintf(igt,sizeof(igt),"Game data delayed");
        else if(basic.timing_rta&&!clock.elapsed_ms)std::snprintf(igt,sizeof(igt),"RTA unavailable: GO not observed");
        else if(final_result)std::snprintf(igt,sizeof(igt),"Finished");
        else if(snapshot.basic_timer.observed_countdown_s>=0&&snapshot.basic_timer.phase!=wouff::basic_timer_phase::waiting)
            std::snprintf(igt,sizeof(igt),"Race remaining %d:%02d",snapshot.basic_timer.observed_countdown_s/60,snapshot.basic_timer.observed_countdown_s%60);
        else if(snapshot.basic_timer.observed_igt_s>=0&&snapshot.basic_timer.matched_native_start)
            std::snprintf(igt,sizeof(igt),"Native IGT: %d s",snapshot.basic_timer.observed_igt_s);
        else if(snapshot.basic_timer.phase==wouff::basic_timer_phase::waiting)std::snprintf(igt,sizeof(igt),"Ready - auto start with game");
        else if(snapshot.basic_timer.observed_igt_s>=0)std::snprintf(igt,sizeof(igt),"Native IGT: %d s | manual start",snapshot.basic_timer.observed_igt_s);
        else std::snprintf(igt,sizeof(igt),"Game time (IGT)");
        std::string range;
        if(show_splits&&(window.first||window.last<comparison.plan.segments.size()))range=std::to_string(window.first+1)+"-"+std::to_string(window.last)+"/"+std::to_string(comparison.plan.segments.size());
        const float status_right=range.empty()?width-12:width-12-ImGui::CalcTextSize(range.c_str()).x-8;
        left_text(12,origin.y+footer_y+4,status_right,muted,igt);
        if(!range.empty())right_text(width-12,origin.y+footer_y+4,muted,range,status_right);
        draw->PopClipRect();
    }

    static void draw_race_height_hud(const game_snapshot_t& snapshot) {
        if(!g_race_dev_channel.load()||!g_race_height_enabled.load()||!snapshot.race_height_mode)return;
        if(!snapshot.race_height_visible||snapshot.race_hud_world<0||snapshot.race_height_count<1||snapshot.race_height_count>4){
            if(g_gui&&g_gui->is_open()){
                const auto display=ImGui::GetIO().DisplaySize;
                ImDrawList* draw=nullptr;
                const auto origin=draggable_hud("##race_hud_drag",display,300.f,229.f,{display.x-320.f,100.f},race_hud_placement,&draw);
                if(!draw)return;
                draw->AddRectFilled(origin,{origin.x+300.f,origin.y+229.f},IM_COL32(14,17,25,178),12.f);
                draw->AddText({origin.x+14.f,origin.y+10.f},IM_COL32(230,235,245,255),"HEIGHT MAP / PREVIEW");
                draw->AddText({origin.x+14.f,origin.y+40.f},IM_COL32(160,175,195,255),"Waiting for active players");
            }
            return;
        }
        std::vector<wouff::race_height_sample> samples;
        for(int i=0;i<snapshot.race_height_count;++i){
            const auto& p=snapshot.race_height_players[i];
            samples.push_back({p.key,p.z,p.local});
        }
        const auto view=wouff::make_race_height_view(std::move(samples));
        if(!view.valid)return;
        const auto display=ImGui::GetIO().DisplaySize;
        if(display.x<400||display.y<370)return;
        // Ghost heights are exclusively shown on the independent ghost cards.
        const double low=view.low_cm,high=view.high_cm;
        const float width=300.f, map_height=150.f, row_height=23.f;
        const float widget_height=206.f+row_height*static_cast<float>(view.points.size());
        ImDrawList* draw=nullptr;
        const ImVec2 origin=draggable_hud("##race_hud_drag",display,width,widget_height,{display.x-width-20.f,100.f},race_hud_placement,&draw);
        if(!draw)return;
        const ImVec2 bottom{origin.x+width,origin.y+widget_height};
        constexpr ImU32 colours[]={IM_COL32(91,212,237,255),IM_COL32(255,176,77,255),IM_COL32(189,146,255,255),IM_COL32(111,224,162,255)};
        draw->AddRectFilled({origin.x+2,origin.y+3},{bottom.x+2,bottom.y+3},IM_COL32(0,0,0,70),12.f);
        draw->AddRectFilled(origin,bottom,IM_COL32(14,17,25,178),12.f);
        draw->AddRect(origin,bottom,IM_COL32(148,170,210,95),12.f);
        draw->PushClipRect(origin,bottom,true);
        draw->AddText(ImVec2(origin.x+14,origin.y+10),IM_COL32(230,235,245,255),"HEIGHT MAP / RELATIVE TO YOU");
        draw->AddText(ImVec2(origin.x+14,origin.y+29),IM_COL32(160,175,195,255),"Above (+) / below (-), in metres");
        const float top=origin.y+50, base=top+map_height;
        const float left=origin.x+20,right=origin.x+180;
        draw->AddRectFilled(ImVec2(left,top),ImVec2(right,base),IM_COL32(24,33,49,245),5.f);
        const float zero_y=base-static_cast<float>((0-low)/(high-low))*map_height;
        draw->AddLine(ImVec2(left,zero_y),ImVec2(right,zero_y),IM_COL32(95,130,165,200),1.f);
        char range[48]{};
        std::snprintf(range,sizeof(range),"Above %+.0f m",high/100.);
        draw->AddText(ImVec2(right+8,top),IM_COL32(180,190,205,255),range);
        draw->AddText(ImVec2(right+8,zero_y-7.f),IM_COL32(180,190,205,255),"YOU");
        std::snprintf(range,sizeof(range),"Below %+.0f m",low/100.);
        draw->AddText(ImVec2(right+8,base-14.f),IM_COL32(180,190,205,255),range);
        for(size_t i=0;i<view.points.size();++i){
            const auto& point=view.points[i];
            const float x=left+15.f+25.f*static_cast<float>(i);
            const float y=base-static_cast<float>((point.gap_cm-low)/(high-low))*map_height;
            draw->AddLine(ImVec2(x,zero_y),ImVec2(x,y),colours[i],1.3f);
            draw->AddCircleFilled(ImVec2(x,y),5.5f,colours[i],16);
            const char* name="Racer";
            for(int j=0;j<snapshot.race_height_count;++j)if(snapshot.race_height_players[j].key==point.key){name=snapshot.race_height_players[j].name;break;}
            char label[144]{};
            if(std::abs(point.gap_cm)<.01&&std::strcmp(name,"You")==0)std::snprintf(label,sizeof(label),"You  /  reference");
            else std::snprintf(label,sizeof(label),"%s  %+.1f m",name,point.gap_cm/100.);
            const float yrow=base+7.f+row_height*static_cast<float>(i);
            draw->AddCircleFilled(ImVec2(origin.x+19,yrow+7.f),4.f,colours[i],12);
            draw->AddText(ImVec2(origin.x+32,yrow),colours[i],label);
        }
        draw->PopClipRect();
    }


    static void draw_local_input_overlay() {
        static wouff::input_overlay_sample sampled{};
        static const wouff::input_overlay_sample empty{};
        if(!g_input_overlay_requested.load()){sampled={};return;}
        // This is a foreground visual indicator, never a keyboard logger.
        // On focus loss do not use or collect cached physical button states.
        // An external OBS HWND is in this process too, but is not the game.
        // Never sample keyboard/mouse merely because our detached window is visible.
        if(!local_game_focused()){sampled={};return;}
        if(!g_input_sample.try_read(sampled))g_input_mailbox_misses.fetch_add(1,std::memory_order_relaxed);
        const auto now=::GetTickCount64();
        const bool fresh=wouff::input_sample_fresh(sampled,now);
        if(sampled.input_overlay_valid&&now>=sampled.captured_ms){
            g_input_sample_age.store(now-sampled.captured_ms,std::memory_order_relaxed);
            if(!fresh)g_input_stale_frames.fetch_add(1,std::memory_order_relaxed);
        }else g_input_sample_age.store(0,std::memory_order_relaxed);
        if(!sampled.input_overlay_valid&&(!g_gui||!g_gui->is_open()))return;
        const auto& snapshot=fresh?sampled:empty;
        // Keep the original keyboard-shaped layout. Native action bindings
        // supply the key labels; shared physical keys are shown only once.
        auto display=ImGui::GetIO().DisplaySize;
        if(stream_to_desktop(wouff::stream_widget::input)){
            display.x=std::max(display.x,400.f);display.y=std::max(display.y,300.f);
        }else if(display.x<400||display.y<300)return;
        constexpr float width=wouff::input_hud_width,height=wouff::input_hud_height;
        const ImVec2 preferred=placed_hud(display,width,height,{0,0},{true,97,86});
        stream_draw_target target(wouff::stream_widget::input,"##input_hud_drag",ImGui::GetIO().DisplaySize,width,height,preferred,input_hud_placement);
        auto* draw=target.draw;
        const ImVec2 origin=target.origin,end{origin.x+width,origin.y+height};
        if(!draw)return;
        constexpr ImU32 accent=IM_COL32(147,204,255,255), muted=IM_COL32(177,190,211,255);
        draw->AddRectFilled({origin.x+2,origin.y+3},{end.x+2,end.y+3},IM_COL32(0,0,0,70),12.f);
        draw->AddRectFilled(origin,end,IM_COL32(14,17,25,154),12.f);
        draw->AddRect(origin,end,IM_COL32(148,170,210,65),12.f);
        const auto& bindings=fresh?snapshot.bindings:sampled.bindings;
        const auto layout=wouff::make_input_hud_layout(bindings,fresh,{
            fresh&&(::GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0,
            fresh&&(::GetAsyncKeyState(VK_RBUTTON)&0x8000)!=0,
            fresh&&now<g_input_wheel_up_until.load(),fresh&&now<g_input_wheel_down_until.load()});
        const char* heading=!fresh||!bindings.resolved?"INPUT | Unknown":bindings.controller?"INPUT | Controller":"INPUT";
        draw->AddText(ImVec2(origin.x+14,origin.y+10),IM_COL32(234,241,255,255),heading);
        char text[128]{};
        if(fresh)std::snprintf(text,sizeof(text),"%.2f m/s",snapshot.input_speed/100.);
        else std::snprintf(text,sizeof(text),"-- m/s");
        const auto speed_size=ImGui::CalcTextSize(text);
        draw->AddText(ImVec2(end.x-14-speed_size.x,origin.y+10),accent,text);
        // Fades belong to a visual slot and its current label. Rebinding
        // immediately clears the previous key's highlight.
        struct input_visual_level{uint64_t identity=0;float level=0;};
        static input_visual_level levels[static_cast<unsigned>(wouff::input_hud_slot::count)][4]{};
        const auto key=[&](std::string_view label,std::string_view identity,bool down,wouff::input_hud_rect rect,unsigned slot,unsigned index){
            uint64_t hash=1469598103934665603ull;
            for(const auto ch:identity){hash^=static_cast<unsigned char>(ch);hash*=1099511628211ull;}
            auto& current=levels[slot][index];
            if(current.identity!=hash){current={hash,0.f};}
            const float dt=std::clamp(ImGui::GetIO().DeltaTime,0.f,.1f);
            current.level=down?1.f:current.level*std::max(0.f,1.f-dt*32.f);
            const float a=std::clamp(current.level,0.f,1.f);
            const auto v=[](int from,int to,float f){return static_cast<int>(from+(to-from)*f);};
            const ImVec2 p{origin.x+rect.x,origin.y+rect.y},q{p.x+rect.w,p.y+rect.h};
            draw->AddRectFilled({p.x,p.y+2},{q.x,q.y+2},IM_COL32(4,7,12,175),6.f);
            draw->AddRectFilled(p,q,IM_COL32(v(22,120,a),v(27,185,a),v(41,255,a),v(222,255,a)),6.f);
            draw->AddRect(p,q,IM_COL32(v(105,185,a),v(120,225,a),v(147,255,a),v(160,255,a)),6.f,0,1.2f);
            auto* font=ImGui::GetFont();
            const auto measure=[&](std::string_view value,float size){return font->CalcTextSizeA(size,10000.f,0.f,value.data(),value.data()+value.size());};
            float size=std::min(ImGui::GetFontSize(),std::max(9.f,rect.h-3.f));
            const auto natural=measure(label,size);
            if(natural.x>rect.w-6.f)size=std::max(9.f,size*(rect.w-6.f)/std::max(1.f,natural.x));
            // Rounded glyph metrics can exceed the first proportional fit.
            // Reduce the font before ellipsizing a standard key label.
            while(size>9.f&&measure(label,size).x>rect.w-6.f)size=std::max(9.f,size-.5f);
            std::string shortened;
            std::string_view shown=label;
            if(measure(shown,size).x>rect.w-6.f){
                std::size_t n=label.size();
                do{
                    if(n){--n;while(n&&((static_cast<unsigned char>(label[n])&0xC0)==0x80))--n;}
                    shortened=std::string(label.substr(0,n))+"...";
                }while(n&&measure(shortened,size).x>rect.w-6.f);
                shown=shortened;
            }
            const auto fitted=measure(shown,size);
            draw->AddText(font,size,{p.x+(rect.w-fitted.x)/2.f,p.y+(rect.h-fitted.y)/2.f},
                IM_COL32(v(231,13,a),v(237,23,a),v(246,46,a),255),shown.data(),shown.data()+shown.size());
        };
        constexpr const char* action_names[]={"Forward","Left","Back","Right","Jump","Sprint","Use","Pull"};
        for(unsigned slot=0;slot<wouff::input_hud_rects.size();++slot){
            const auto rect=wouff::input_hud_rects[slot];
            const auto& group=layout.groups[slot];
            if(group.count==0){
                for(auto& level:levels[slot])level={};
                if(group.unknown||group.partial)key("?","unknown",false,rect,slot,0);
                else if(!group.claimed)key("--","unbound",false,rect,slot,0);
            }else{
                const auto chips=wouff::make_input_hud_chips(rect,group.count);
                for(unsigned n=0;n<chips.count;++n){
                    const wouff::input_hud_rect chip{rect.x+(chips.width+chips.gap)*static_cast<float>(n%chips.columns),
                        rect.y+(chips.height+chips.gap)*static_cast<float>(n/chips.columns),chips.width,chips.height};
                    if(chips.overflow&&n+1==chips.count){
                        bool down=false;for(unsigned i=n;i<group.count;++i)down|=group.keys[i].down;
                        const auto more="+"+std::to_string(group.count-n);
                        key(more,more,down,chip,slot,n);
                    }else{
                        const auto& item=group.keys[n];
                        key(wouff::input_hud_key_label(item.name,chip.w>=90.f),item.name,item.down,chip,slot,n);
                    }
                }
                for(unsigned n=chips.count;n<4;++n)levels[slot][n]={};
                if(group.partial)draw->AddText({origin.x+rect.x+rect.w-9.f,origin.y+rect.y+1.f},accent,"?");
            }
            if(target.in_game&&g_gui&&g_gui->is_open()&&ImGui::IsMouseHoveringRect({origin.x+rect.x,origin.y+rect.y},{origin.x+rect.x+rect.w,origin.y+rect.y+rect.h})){
                std::string info;
                for(unsigned n=0;n<group.count;++n){
                    if(!info.empty())info+='\n';
                    const auto& item=group.keys[n];info.append(item.name);
                    bool first=true;
                    for(unsigned action=0;action<wouff::input_binding_actions;++action)if(item.actions&(1u<<action)){
                        info+=first?" - ":" / ";info+=action_names[action];first=false;
                    }
                }
                if(group.unknown||group.partial){if(!info.empty())info+='\n';info+="Some native bindings are unavailable.";}
                if(info.empty()&&!group.claimed)info="Not mapped.";
                if(!info.empty())ImGui::SetTooltip("%s",info.c_str());
            }
        }
        draw->AddText(ImVec2(origin.x+144,origin.y+146),snapshot.input_native_jump?accent:muted,!fresh?"Jump --":snapshot.input_native_jump?"Jump held":"Jump released");
        draw->AddText(ImVec2(origin.x+144,origin.y+163),snapshot.input_grounded?muted:accent,!fresh?"Ground --":snapshot.input_grounded?"Grounded":"Airborne");
        draw->AddLine(ImVec2(origin.x+14,origin.y+179),ImVec2(end.x-14,origin.y+179),IM_COL32(148,170,210,65),1.f);
        // Raw mouse deltas already delivered to the game; camera-angle
        // change is explicitly labelled as fallback if raw input was absent.
        static double last_yaw=0,last_pitch=0;
        static bool have_camera=false;
        static float mx=0,my=0;
        const double yaw_delta=have_camera&&fresh?std::remainder(snapshot.input_yaw-last_yaw,360.):0.;
        const double pitch_delta=have_camera&&fresh?snapshot.input_pitch-last_pitch:0.;
        last_yaw=snapshot.input_yaw;last_pitch=snapshot.input_pitch;have_camera=fresh;
        const auto raw_last=g_mouse_raw_last.load();
        const int dx=g_mouse_raw_x.exchange(0),dy=g_mouse_raw_y.exchange(0);
        const bool raw=raw_last&&now-raw_last<5000;
        const float tx=raw?static_cast<float>(std::clamp(dx,-128,128))/32.f:static_cast<float>(yaw_delta)/4.f;
        const float ty=raw?static_cast<float>(std::clamp(dy,-128,128))/32.f:static_cast<float>(-pitch_delta)/4.f;
        const float decay=std::exp(-std::clamp(ImGui::GetIO().DeltaTime,0.f,.1f)*26.f);
        if(std::hypot(tx,ty)>.001f){mx=std::clamp(tx,-1.f,1.f);my=std::clamp(ty,-1.f,1.f);}
        else{mx*=decay;my*=decay;}
        const float length=std::sqrt(mx*mx+my*my);
        const float divisor=std::max(1.f,length);
        const ImVec2 centre{origin.x+239.f,origin.y+214.f};
        const ImVec2 pointer{centre.x+23.f*mx/divisor,centre.y+23.f*my/divisor};
        draw->AddCircleFilled(centre,27.f,IM_COL32(19,24,39,212),32);
        draw->AddCircle(centre,27.f,IM_COL32(148,170,210,190),32,1.3f);
        draw->AddCircleFilled(centre,3.2f,muted,12);
        draw->AddLine(centre,pointer,accent,2.f);
        draw->AddCircleFilled(pointer,4.2f,accent,16);
        draw->AddText(ImVec2(origin.x+14,origin.y+185),accent,raw?"MOUSE MOTION":"CAMERA MOTION");
        if(fresh)std::snprintf(text,sizeof(text),"F %+.2f / R %+.2f",snapshot.input_forward,snapshot.input_right);
        else std::snprintf(text,sizeof(text),"Awaiting game sample");
        draw->AddText(ImVec2(origin.x+14,origin.y+203),muted,text);
        if(fresh)std::snprintf(text,sizeof(text),"Yaw %.0f  Pitch %.0f",snapshot.input_yaw,snapshot.input_pitch);
        else std::snprintf(text,sizeof(text),"Yaw --  Pitch --");
        draw->AddText(ImVec2(origin.x+14,origin.y+221),muted,text);
    }

    static const char* studio_page_name(wouff::studio_page page){
        using P=wouff::studio_page;
        switch(page){
            case P::training:return "Training";
            case P::race:return "Race";
            case P::ghosts:return "Ghosts";
            case P::ghost_library:return "Ghost Library";
            case P::speedrun:return "Speedrun";
            case P::hud:return "HUD";
            case P::profiles:return "Settings";
            case P::leaderboards:return "Leaderboards";
            default:return "Dashboard";
        }
    }
    using wiki_page=wouff::wiki_page;
    // The existing game runtime owns Steam initialization and callbacks.
    // Resolve only the exact versioned flat API observed in Valve's SDK.
    static bool try_steam_url_unchecked(HMODULE module,const char* url){
        wouff::steam_wiki_api api;
        api.user=reinterpret_cast<decltype(api.user)>(::GetProcAddress(module,"SteamAPI_GetHSteamUser"));
        api.pipe=reinterpret_cast<decltype(api.pipe)>(::GetProcAddress(module,"SteamAPI_GetHSteamPipe"));
        api.utils=reinterpret_cast<decltype(api.utils)>(::GetProcAddress(module,"SteamAPI_SteamUtils_v010"));
        api.friends=reinterpret_cast<decltype(api.friends)>(::GetProcAddress(module,"SteamAPI_SteamFriends_v017"));
        api.app_id=reinterpret_cast<decltype(api.app_id)>(::GetProcAddress(module,"SteamAPI_ISteamUtils_GetAppID"));
        api.overlay_enabled=reinterpret_cast<decltype(api.overlay_enabled)>(::GetProcAddress(module,"SteamAPI_ISteamUtils_IsOverlayEnabled"));
        api.activate=reinterpret_cast<decltype(api.activate)>(::GetProcAddress(module,"SteamAPI_ISteamFriends_ActivateGameOverlayToWebPage"));
        api.release_thread_memory=reinterpret_cast<decltype(api.release_thread_memory)>(::GetProcAddress(module,"SteamAPI_ReleaseCurrentThreadMemory"));
        return wouff::request_steam_url(api,url);
    }
    static bool try_steam_url(HMODULE module,const char* url){
        __try{return try_steam_url_unchecked(module,url);}
        __except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
    static bool open_steam_url(const char* url){
        HMODULE module=nullptr;
        // Only use the Steam module already loaded by Chained Together.
        if(!::GetModuleHandleExW(0,L"steam_api64.dll",&module))return false;
        const bool requested=try_steam_url(module,url);
        ::FreeLibrary(module);
        return requested;
    }
    static bool open_browser_url(const wchar_t* url){
        // Only fixed or canonicalized HTTPS destinations reach this adapter.
        const HRESULT init=::CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
        if(FAILED(init))return false;
        struct com_scope{~com_scope(){::CoUninitialize();}} scope;
        const auto opened=reinterpret_cast<INT_PTR>(::ShellExecuteW(nullptr,L"open",url,nullptr,nullptr,SW_SHOWNORMAL));
        return opened>32;
    }
    static wouff::wiki_open_result open_wiki_page(wiki_page page,wouff::external_link_preference preference){
        return wouff::request_wiki_link(page,[](wiki_page target){return open_steam_url(wouff::wiki_url(target));},open_browser_url,preference);
    }
    // One fixed line, with measured fallbacks instead of state-dependent
    // wrapping. The full value remains available in the tooltip/details popup.
    static std::string dashboard_fit_line(float width,std::initializer_list<std::string_view> candidates){
        std::array<float,4> measured{};std::size_t count=0;
        auto* font=ImGui::GetFont();const float size=ImGui::GetFontSize();
        for(const auto candidate:candidates){
            if(count==measured.size())break;
            measured[count++]=font->CalcTextSizeA(size,std::numeric_limits<float>::max(),0.f,candidate.data(),candidate.data()+candidate.size()).x;
        }
        if(count==0)return {};
        const auto choice=wouff::dashboard_fit_text(std::span<const float>(measured.data(),count),width);
        return std::string(*(candidates.begin()+choice));
    }
    static void dashboard_draw_line(ImVec2 p,float width,float height,std::string_view text,ImVec4 color){
        if(text.empty())return;
        auto* draw=ImGui::GetWindowDrawList();
        draw->PushClipRect(p,{p.x+std::max(1.f,width),p.y+height},true);
        draw->AddText(ImGui::GetFont(),ImGui::GetFontSize(),p,ImGui::GetColorU32(color),text.data(),text.data()+text.size());
        draw->PopClipRect();
    }
    static void dashboard_profile_line(std::initializer_list<std::string_view> candidates,ImVec4 color,std::string_view tooltip={}){
        const float width=std::max(1.f,ImGui::GetContentRegionAvail().x);
        const float height=wouff::dashboard_profile_status_height(ImGui::GetTextLineHeight());
        const auto text=dashboard_fit_line(width,candidates);
        dashboard_draw_line(ImGui::GetCursorScreenPos(),width,height,text,color);
        ImGui::Dummy({width,height});
        if(!tooltip.empty()&&ImGui::IsItemHovered())ImGui::SetTooltip("%.*s",static_cast<int>(tooltip.size()),tooltip.data());
    }
    static void draw_studio_header(wouff::studio_navigation& navigation,bool player_ready){
        static std::future<wouff::wiki_open_result> guide_request;
        static std::string guide_status;
        static bool guide_failed=false;
        static const char* selected_link="Player Guide";
        if(guide_request.valid()&&guide_request.wait_for(std::chrono::milliseconds(0))==std::future_status::ready){
            auto outcome=wouff::wiki_open_result::failed;
            try{outcome=guide_request.get();}catch(...){}
            guide_failed=outcome==wouff::wiki_open_result::failed;
            guide_status=std::string(selected_link)+(guide_failed?": open failed":
                outcome==wouff::wiki_open_result::steam_requested?": Steam Overlay requested":": Browser requested");
        }

        const auto& style=ImGui::GetStyle();
        const float width=ImGui::GetContentRegionAvail().x;
        const float links_width=ImGui::CalcTextSize("Player Guide").x+ImGui::CalcTextSize("Troubleshooting").x+ImGui::CalcTextSize("Speedrun.com").x+
            6.f*style.FramePadding.x+2.f*style.ItemSpacing.x;
        const float guide_width=std::max({links_width,ImGui::CalcTextSize("Troubleshooting: opening...").x,
            ImGui::CalcTextSize("Troubleshooting: open failed").x,ImGui::CalcTextSize("Troubleshooting: Browser requested").x,ImGui::CalcTextSize("Troubleshooting: Steam Overlay requested").x});
        const float title_width=ImGui::CalcTextSize("w0uFF TOGETHER").x*25.f/ImGui::GetFontSize();
        const float info_width=ImGui::CalcTextSize(wouff_display_build).x+style.ItemSpacing.x+
            ImGui::CalcTextSize("LOBBY / WAITING").x;
        ensure_mod_profiles_loaded();
        static std::string quick_status,quick_detail,new_name,load_target;
        static bool quick_failed=false;
        bool request_save=false,request_load=false;
        const auto title_group=[&]{
            studio_heading("w0uFF TOGETHER");
            ImGui::TextDisabled("%s",wouff_display_build);
            studio_next_item(ImGui::CalcTextSize("LOBBY / WAITING").x);
            ImGui::TextColored(player_ready?ImVec4(.43f,.88f,.67f,1.f):ImVec4(.62f,.70f,.82f,1.f),"%s",player_ready?"IN GAME":"LOBBY / WAITING");
            // Same compact slot in every category and on the Dashboard.
            const float available=std::max(1.f,ImGui::GetContentRegionAvail().x);
            const auto back=wouff::dashboard_back_slot(available,ImGui::CalcTextSize("< Back").x+2.f*style.FramePadding.x,ImGui::GetFrameHeight());
            if(navigation.page==wouff::studio_page::dashboard)ImGui::Dummy({back.width,back.height});
            else{
                const bool to_ghosts=navigation.page==wouff::studio_page::ghost_library;
                const char* label=available>=ImGui::CalcTextSize("< Back").x+2.f*style.FramePadding.x?"< Back###header_back":"<###header_back";
                if(ImGui::Button(label,{back.width,back.height}))navigation.back();
                if(ImGui::IsItemHovered())ImGui::SetTooltip("%s",to_ghosts?"Back to Ghosts":"Back to Dashboard");
            }
        };
        const auto profile_group=[&]{
            const bool master_locked=g_master_mode.load(std::memory_order_acquire)!=0||g_section_request.load(std::memory_order_acquire)!=0;
            const std::string active_profile="Active profile: "+g_mod_profile_applied;
            dashboard_profile_line({active_profile,"Active profile: ...","Profile"},ImGui::GetStyleColorVec4(ImGuiCol_Text),active_profile);
            if(master_locked||!g_mod_profiles_loaded||!g_mod_profiles_writable)ImGui::BeginDisabled();
            if(ImGui::Button("Save settings"))request_save=true;
            if(master_locked||!g_mod_profiles_loaded||!g_mod_profiles_writable)ImGui::EndDisabled();
            studio_next_button("Load profile");
            if(master_locked||!g_mod_profiles_loaded)ImGui::BeginDisabled();
            if(ImGui::Button("Load profile"))request_load=true;
            if(master_locked||!g_mod_profiles_loaded)ImGui::EndDisabled();
            const auto muted=ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
            if(master_locked&&g_section_request.load()!=0)dashboard_profile_line({"Switching section...","Switching..."},muted,"Wait for the section change to finish.");
            else if(master_locked)dashboard_profile_line({"Session paused","Paused"},muted,"Resume session mods to save or load.");
            else if(!g_mod_profiles_loaded)dashboard_profile_line({"Profiles loading...","Loading..."},muted);
            else if(!g_mod_profiles_writable)dashboard_profile_line({"Saving unavailable","Save unavailable"},muted,"Saving unavailable. Files preserved.");
            else if(!quick_status.empty()){
                const auto color=quick_failed?ImVec4(1.f,.55f,.45f,1.f):ImVec4(.43f,.88f,.67f,1.f);
                dashboard_profile_line({quick_status,quick_failed?"Failed":"Complete"},color,quick_detail);
            }else dashboard_profile_line({""},muted); // same slot in every state
        };
        const auto help_group=[&]{
        ImGui::BeginDisabled(guide_request.valid());
        const auto link=[&](const char* label,wiki_page target){
            if(ImGui::Button(label)&&!guide_request.valid()){
                selected_link=label;
                try{
                    guide_request=std::async(std::launch::async,open_wiki_page,target,selected_link_preference());
                    guide_failed=false;
                    guide_status=std::string(label)+": opening...";
                }catch(...){
                    guide_failed=true;
                    guide_status=std::string(label)+": open failed";
                }
            }
            if(ImGui::IsItemHovered()){
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                ImGui::SetTooltip("Open %s. %s",label,link_route_hint(selected_link_preference()));
            }
        };
        link("Player Guide",wiki_page::player_guide);
        studio_next_button("Troubleshooting");
        link("Troubleshooting",wiki_page::troubleshooting);
        studio_next_button("Speedrun.com");
        link("Speedrun.com",wiki_page::speedrun);
        ImGui::EndDisabled();
        const auto color=guide_failed?ImVec4(1.f,.55f,.45f,1.f):ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
        const char* compact=guide_failed?"Open failed":guide_request.valid()?"Opening...":"Guide";
        const std::string current_status=guide_status.empty()?link_route_hint(selected_link_preference()):guide_status;
        dashboard_profile_line({current_status,compact},color,current_status); // no extra row on pending/result
        };
        const float profile_width=ImGui::CalcTextSize("Save settings").x+ImGui::CalcTextSize("Load profile").x+4.f*style.FramePadding.x+style.ItemSpacing.x;
        const float title_region=std::max(title_width,info_width);
        const auto layout=wouff::make_studio_header_layout(width,title_region,profile_width,guide_width,style.ItemSpacing.x,style.CellPadding.x);
        constexpr auto table_flags=ImGuiTableFlags_SizingFixedFit|ImGuiTableFlags_NoPadOuterX|ImGuiTableFlags_NoSavedSettings;
        if(layout.columns==3){
            if(ImGui::BeginTable("##studio_header",3,table_flags,{width,0})){
                ImGui::TableSetupColumn("##identity",ImGuiTableColumnFlags_WidthFixed,title_region);
                ImGui::TableSetupColumn("##profiles",ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableSetupColumn("##guides",ImGuiTableColumnFlags_WidthFixed,guide_width);
                ImGui::TableNextRow();ImGui::TableSetColumnIndex(0);title_group();
                ImGui::TableSetColumnIndex(1);profile_group();
                ImGui::TableSetColumnIndex(2);help_group();ImGui::EndTable();
            }
        }else{
            title_group();
            if(layout.columns==2){
                if(ImGui::BeginTable("##studio_header_compact",2,table_flags,{width,0})){
                    ImGui::TableSetupColumn("##profiles",ImGuiTableColumnFlags_WidthStretch);
                    ImGui::TableSetupColumn("##guides",ImGuiTableColumnFlags_WidthFixed,guide_width);
                    ImGui::TableNextRow();ImGui::TableSetColumnIndex(0);profile_group();
                    ImGui::TableSetColumnIndex(1);help_group();ImGui::EndTable();
                }
            }else{profile_group();help_group();}
        }
        const auto report=[&](bool success,const char* operation){
            quick_failed=!success;quick_status=std::string(operation)+(success?" complete":" failed");
            quick_detail=g_mod_profile_status;
        };
        if(request_save){
            // Deliberately use the loaded profile, never a stale Settings selection.
            if(g_mod_profiles.find(g_mod_profile_applied))report(save_mod_profile(g_mod_profile_applied),"Save");
            else{new_name.clear();quick_failed=false;quick_status.clear();quick_detail.clear();ImGui::OpenPopup("Save settings to new profile?");}
        }
        if(request_load){
            quick_failed=false;quick_status.clear();quick_detail.clear();
            load_target=g_mod_profiles.contains(g_mod_profile_applied)?g_mod_profile_applied:"Default";
            ImGui::OpenPopup("Load profile##header_load");
        }
        if(begin_profile_modal("Save settings to new profile?")){
            ImGui::TextWrapped("Save your current settings as a new profile. Built-in profiles stay unchanged.");
            ImGui::TextUnformatted("Profile name");
            if(ImGui::IsWindowAppearing())ImGui::SetKeyboardFocusHere();
            ImGui::SetNextItemWidth(-1.f);
            ImGui::InputTextWithHint("##header_new_profile","Profile name",&new_name);
            const auto response=profile_modal_buttons("Save new profile");
            if(response==profile_dialog_action::confirm){
                const bool saved=create_mod_profile(new_name);report(saved,"Save");
                if(saved){new_name.clear();ImGui::CloseCurrentPopup();}
            }
            if(response==profile_dialog_action::cancel)ImGui::CloseCurrentPopup();
            if(quick_failed)ImGui::TextWrapped("%s",quick_detail.c_str());
            ImGui::EndPopup();
        }
        if(begin_profile_modal("Load profile##header_load")){
            ImGui::TextWrapped("Loading replaces your current settings. Save changes first if needed.");
            ImGui::TextUnformatted("Profile");
            if(ImGui::IsWindowAppearing())ImGui::SetKeyboardFocusHere();
            ImGui::SetNextItemWidth(-1.f);
            if(ImGui::BeginCombo("##header_profile",load_target.c_str())){
                const auto add=[&](const char* name){if(ImGui::Selectable(name,load_target==name))load_target=name;};
                add("Default");add("Speedrun Training");
                for(size_t n=0;n<g_mod_profiles.entries.size();++n){ImGui::PushID(static_cast<int>(n));add(g_mod_profiles.entries[n].name.c_str());ImGui::PopID();}
                ImGui::EndCombo();
            }
            const auto response=profile_modal_buttons("Load");
            if(response==profile_dialog_action::confirm){
                const bool loaded=load_mod_profile(load_target);report(loaded,"Load");
                if(loaded)ImGui::CloseCurrentPopup();
            }
            if(response==profile_dialog_action::cancel)ImGui::CloseCurrentPopup();
            if(quick_failed)ImGui::TextWrapped("%s",quick_detail.c_str());
            ImGui::EndPopup();
        }
        ImGui::Separator();
    }
    static void draw_studio_icon(ImDrawList* draw,wouff::studio_page page,ImVec2 p,ImU32 colour,ImU32 background){
        using P=wouff::studio_page;
        const auto point=[&](float x,float y){return ImVec2(p.x+x,p.y+y);};
        const auto line=[&](float x,float y,float a,float b){draw->AddLine(point(x,y),point(a,b),colour,2.4f);};
        switch(page){
            case P::training:
                draw->AddCircle(point(17,17),14.f,colour,32,2.4f);
                draw->AddCircle(point(17,17),8.f,colour,24,2.4f);
                draw->AddCircleFilled(point(17,17),2.8f,colour,16);break;
            case P::race:
                line(3,2,3,33);draw->AddRect(point(3,3),point(32,23),colour,1.f,0,2.f);
                for(int y=0;y<2;++y)for(int x=0;x<3;++x)if((x+y)%2==0)
                    draw->AddRectFilled(point(5+x*8,5+y*8),point(12+x*8,12+y*8),colour);
                break;
            case P::ghosts:
                draw->AddCircle(point(17,14),13.f,colour,24,2.3f);
                draw->AddRectFilled(point(3,14),point(31,28),background);
                line(4,14,4,30);line(30,14,30,30);line(4,30,10,24);line(10,24,17,30);line(17,30,24,24);line(24,24,30,30);
                draw->AddCircleFilled(point(12,13),2.f,colour);draw->AddCircleFilled(point(22,13),2.f,colour);break;
            case P::speedrun:
                draw->AddCircle(point(17,18),13.f,colour,32,2.4f);line(17,5,17,1);line(12,1,22,1);line(17,18,17,10);line(17,18,24,18);break;
            case P::hud:
                draw->AddRect(point(2,5),point(32,25),colour,2.f,0,2.4f);line(17,25,17,32);line(9,32,25,32);line(6,9,13,9);break;
            case P::profiles:
                for(int i=0;i<3;++i)draw->AddRect(point(3+i*2,3+i*8),point(28+i*2,13+i*8),colour,2.f,0,2.f);break;
            default:break;
        }
    }
    struct dashboard_section_switch{bool present=false,on=false,available=false,pending=false,clicked=false;const char* reason="";};
    struct dashboard_tile_line{std::string text;bool enabled=false,profile_accent=false;};
    using dashboard_tile_summary=std::array<dashboard_tile_line,3>;
    static std::string dashboard_key_name(unsigned vk){
        const auto known=wouff::dashboard_key_name(vk);
        if(!known.empty())return known;
        const UINT scan=::MapVirtualKeyW(vk,MAPVK_VK_TO_VSC_EX);
        wchar_t name[64]{};
        const LONG data=static_cast<LONG>((scan&0xffu)<<16u)|((scan&0xff00u)?1L<<24:0);
        const int chars=::GetKeyNameTextW(data,name,64);
        if(chars>0){
            char ascii[64]{};bool latin=true;
            for(int i=0;i<chars;++i){if(name[i]<32||name[i]>126){latin=false;break;}ascii[i]=static_cast<char>(name[i]);}
            if(latin)return ascii;
        }
        return "Key "+std::to_string(vk);
    }
    static bool draw_studio_tile(wouff::studio_page page,const char* status,const dashboard_tile_summary& summary,
        const char* action,float width,ImVec4 accent,bool primary=false,dashboard_section_switch* toggle=nullptr){
        width=std::max(1.f,width);
        auto horizontal=wouff::studio_tile_horizontal(width);
        const bool has_switch=toggle&&toggle->present;
        constexpr float switch_height=26.f;
        const auto header_layout=wouff::section_tile_header(width,horizontal.padding,horizontal.content_width,horizontal.badge_x,horizontal.badge_y,horizontal.badge_available);
        if(has_switch){
            horizontal.badge_x=header_layout.badge_x;horizontal.badge_y=header_layout.badge_y;horizontal.badge_available=header_layout.badge_available;
            horizontal.badge_padding=std::min(6.f,horizontal.badge_available*.20f);
            horizontal.badge_wrap=std::max(1.f,horizontal.badge_available-2.f*horizontal.badge_padding);
        }
        auto* font=ImGui::GetFont();
        const float font_size=ImGui::GetFontSize();
        const auto measure=[&](const char* text,float size,float wrap){
            return font->CalcTextSizeA(size,std::numeric_limits<float>::max(),wrap,text,nullptr);
        };
        std::string title=studio_page_name(page);
        for(char& c:title)if(c>='a'&&c<='z')c=static_cast<char>(c-'a'+'A');
        const auto badge_size=measure(status,font_size,horizontal.badge_wrap);
        const auto title_size=measure(title.c_str(),21.f,horizontal.content_width);
        auto* summary_font=studio_summary_font();
        if(!summary_font)summary_font=font;
        const float summary_size=std::max(11.f,font_size*.90f);
        const float summary_pitch=summary_size+4.f;
        const auto summary_height=wouff::dashboard_tile_summary_height(summary_size,4.f);
        const auto action_size=measure(action,font_size,horizontal.footer_wrap);
        // Reserve the largest label/value used by each section so switching
        // does not move the body, footer, or neighboring row at any given width.
        float badge_height=badge_size.y;
        const auto reserve_badge=[&](const char* text){badge_height=std::max(badge_height,measure(text,font_size,horizontal.badge_wrap).y);};
        using P=wouff::studio_page;
        switch(page){
            case P::training:reserve_badge("0/3 enabled");reserve_badge("1/3 enabled");reserve_badge("2/3 enabled");reserve_badge("3/3 enabled");reserve_badge("Paused");break;
            case P::race:reserve_badge("Restart required");reserve_badge("Host controls");reserve_badge("Host only");reserve_badge("Paused");break;
            case P::ghosts:reserve_badge("Record & Play");reserve_badge("Record");reserve_badge("Play");reserve_badge("Paused");reserve_badge("Off");break;
            case P::speedrun:reserve_badge("Enabled");reserve_badge("Paused");reserve_badge("Off");break;
            case P::hud:for(int n=0;n<=6;++n){const auto label=std::to_string(n)+" configured";reserve_badge(label.c_str());}reserve_badge("Hidden");break;
            default:break;
        }
        const auto vertical=wouff::studio_tile_vertical(horizontal,badge_height,title_size.y,summary_height,0.f,action_size.y);
        const bool dimmed=has_switch&&!toggle->on;
        const ImVec4 normal=dimmed?ImVec4(.075f,.080f,.102f,1.f):ImVec4(.098f,.110f,.155f,1.f);
        const ImVec4 hover=dimmed?ImVec4(.12f,.13f,.16f,1.f):ImVec4(.15f,.16f,.23f,1.f);
        const ImVec4 held=dimmed?ImVec4(.16f,.17f,.20f,1.f):ImVec4(.19f,.17f,.29f,1.f);
        ImGui::PushID(static_cast<int>(page));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,7.f);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,1.f);
        ImGui::PushStyleColor(ImGuiCol_Button,normal);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered,hover);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,held);
        ImGui::PushStyleColor(ImGuiCol_Border,ImVec4(.23f,.25f,.31f,1.f));
        // The entire card navigates except its independent toggle rectangle.
        // Header strips are pointer-only; body remains the keyboard navigation button.
        ImGui::BeginGroup();
        const auto p=ImGui::GetCursorScreenPos();
        const ImVec2 q{p.x+width,p.y+vertical.height};
        auto* card_draw=ImGui::GetWindowDrawList();
        const float header=has_switch?vertical.title_y-5.f:0.f;
        bool header_clicked=false,header_hovered=false,header_active=false;
        std::array<wouff::dashboard_hit_rect,4> nav_rects{};
        if(has_switch){
            card_draw->AddRectFilled(p,q,ImGui::ColorConvertFloat4ToU32(normal),7.f);
            ImGui::Dummy({width,header}); // layout only, no hit target
            ImGui::SetCursorScreenPos({p.x+header_layout.switch_x,p.y+header_layout.switch_y});
            const ImVec4 switch_color=toggle->on?ImVec4(.20f,.47f,.31f,1.f):ImVec4(.25f,.28f,.33f,1.f);
            ImGui::PushStyleColor(ImGuiCol_Button,switch_color);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered,toggle->on?ImVec4(.27f,.57f,.38f,1.f):ImVec4(.34f,.38f,.44f,1.f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive,switch_color);
            const bool disabled=!toggle->available||toggle->pending;
            ImGui::BeginDisabled(disabled);
            // Keep a genuine independent ImGui button for input, focus and
            // hit-testing. Paint the status glyph from its actual rectangle.
            toggle->clicked=ImGui::Button("###section_toggle",{header_layout.switch_width,switch_height});
            const auto switch_min=ImGui::GetItemRectMin(),switch_max=ImGui::GetItemRectMax();
            const auto glyph=wouff::section_switch_glyph(switch_min.x,switch_min.y,switch_max.x-switch_min.x,switch_max.y-switch_min.y);
            const auto at=[&](float x,float y){return ImVec2(glyph.center_x+x*glyph.radius,glyph.center_y+y*glyph.radius);};
            const ImU32 glyph_color=ImGui::GetColorU32(toggle->on?ImVec4(.78f,1.f,.85f,1.f):ImVec4(.79f,.82f,.86f,1.f));
            auto* glyph_draw=ImGui::GetWindowDrawList();
            if(toggle->pending){
                for(int n=-1;n<=1;++n)glyph_draw->AddCircleFilled(at(n*.7f,0.f),glyph.radius*.19f,glyph_color,12);
            }else if(toggle->on){
                glyph_draw->AddLine(at(-1.f,-.08f),at(-.32f,.62f),glyph_color,glyph.stroke);
                glyph_draw->AddLine(at(-.32f,.62f),at(1.f,-.62f),glyph_color,glyph.stroke);
            }else{
                glyph_draw->AddLine(at(-.72f,-.72f),at(.72f,.72f),glyph_color,glyph.stroke);
                glyph_draw->AddLine(at(-.72f,.72f),at(.72f,-.72f),glyph_color,glyph.stroke);
            }
            ImGui::EndDisabled();
            if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)){
                if(!disabled)ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                ImGui::SetTooltip("%s %s\n%s",toggle->pending?"Switching":toggle->on?"Disable":"Enable",studio_page_name(page),toggle->reason);
            }
            ImGui::PopStyleColor(3);
            nav_rects=wouff::dashboard_header_navigation(width,header,switch_min.x-p.x,switch_min.y-p.y,switch_max.x-switch_min.x,switch_max.y-switch_min.y);
            for(std::size_t n=0;n<nav_rects.size();++n){
                const auto& rect=nav_rects[n];if(rect.width<=0.f||rect.height<=0.f)continue;
                ImGui::PushID(static_cast<int>(n));
                ImGui::SetCursorScreenPos({p.x+rect.x,p.y+rect.y});
                // Default InvisibleButton is not a keyboard tab stop. The visible
                // body button keeps its original keyboard focus/activation.
                header_clicked=ImGui::InvisibleButton("##tile_header_nav",{rect.width,rect.height})||header_clicked;
                header_hovered=ImGui::IsItemHovered()||header_hovered;
                header_active=ImGui::IsItemActive()||header_active;
                ImGui::PopID();
            }
            ImGui::SetCursorScreenPos({p.x,p.y+header});
        }
        const bool clicked=ImGui::Button("##dashboard_tile",{width,vertical.height-header})||header_clicked;
        const bool hovered=ImGui::IsItemHovered()||header_hovered;
        const bool active=ImGui::IsItemActive()||header_active;
        const bool focused=ImGui::IsItemFocused();
        ImGui::EndGroup();
        ImGui::PopStyleColor(4);ImGui::PopStyleVar(2);
        if(hovered){
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            std::string details;for(const auto& row:summary)if(!row.text.empty()){if(!details.empty())details+='\n';details+=row.text;}
            if(!details.empty())ImGui::SetTooltip("%s",details.c_str());
        }
        auto* draw=ImGui::GetWindowDrawList();
        const auto col=ImGui::ColorConvertFloat4ToU32(accent);
        const auto background=ImGui::ColorConvertFloat4ToU32(active&&hovered?held:hovered?hover:normal);
        draw->PushClipRect(p,q,true);
        if(has_switch&&hovered){
            // Highlight every navigation region as one card, but never paint over
            // (or intercept input at) the independent section toggle.
            const ImU32 wash=IM_COL32(133,128,180,18);
            for(const auto& rect:nav_rects)if(rect.width>0.f&&rect.height>0.f)
                draw->AddRectFilled({p.x+rect.x,p.y+rect.y},{p.x+rect.x+rect.width,p.y+rect.y+rect.height},wash);
            if(header_hovered)draw->AddRectFilled({p.x,p.y+header},q,wash,7.f);
        }
        draw->AddRect({p.x+1,p.y+1},{q.x-1,q.y-1},hovered||focused?col:IM_COL32(59,64,79,255),7.f,0,hovered||focused?1.8f:1.f);
        draw->AddRectFilled({p.x+1,p.y+8},{p.x+4.f,q.y-8},col,2.f);
        draw_studio_icon(draw,page,{p.x+horizontal.padding,p.y+14},col,background);
        const float badge_width=std::min(horizontal.badge_available,badge_size.x+2.f*horizontal.badge_padding);
        const ImVec2 badge_min{p.x+horizontal.badge_x,p.y+horizontal.badge_y};
        const ImVec2 badge_max{badge_min.x+badge_width,badge_min.y+vertical.badge_height};
        draw->AddRectFilled(badge_min,badge_max,IM_COL32(42,46,62,255),5.f);
        const auto badge_color=std::string_view(status)=="Restart required"?IM_COL32(245,191,99,255):col;
        draw->AddText(font,font_size,{badge_min.x+horizontal.badge_padding,badge_min.y+5.f},badge_color,status,nullptr,horizontal.badge_wrap);
        draw->AddText(font,21.f,{p.x+horizontal.padding,p.y+vertical.title_y},IM_COL32(230,235,245,255),title.c_str(),nullptr,horizontal.content_width);
        // One measured line per reserved slot: no wrap/height changes as settings change.
        for(std::size_t n=0;n<summary.size();++n){
            auto text=summary[n].text;
            const auto fits=[&](const std::string& candidate){return summary_font->CalcTextSizeA(summary_size,std::numeric_limits<float>::max(),0.f,candidate.c_str()).x<=horizontal.content_width;};
            if(!fits(text)){while(!text.empty()&&!fits(text+"...")){do{text.pop_back();}while(!text.empty()&&(static_cast<unsigned char>(text.back())&0xc0u)==0x80u);if(!text.empty()&&(static_cast<unsigned char>(text.back())&0xc0u)==0xc0u)text.pop_back();}text=fits(text+"...")?text+"...":std::string{};}
            const auto color=summary[n].profile_accent?IM_COL32(184,140,255,255):summary[n].enabled&&!dimmed?IM_COL32(110,224,171,255):IM_COL32(168,175,190,255);
            draw->AddText(summary_font,summary_size,{p.x+horizontal.padding,p.y+vertical.description_y+static_cast<float>(n)*summary_pitch},color,text.c_str());
        }
        const ImVec2 footer_min{p.x+horizontal.padding,p.y+vertical.footer_y},footer_max{q.x-horizontal.padding,q.y-13.f};
        const auto footer=ImGui::ColorConvertFloat4ToU32(dimmed?(hovered?ImVec4(.34f,.37f,.43f,1.f):ImVec4(.23f,.25f,.30f,1.f)):
            hovered?ImVec4(.48f,.37f,.76f,1.f):primary?ImVec4(.40f,.31f,.66f,1.f):ImVec4(.28f,.19f,.45f,1.f));
        draw->AddRectFilled(footer_min,footer_max,footer,6.f);
        draw->AddText(font,font_size,{footer_min.x+std::max(0.f,(footer_max.x-footer_min.x-action_size.x)*.5f),
            footer_min.y+(footer_max.y-footer_min.y-action_size.y)*.5f},ImGui::GetColorU32(ImGuiCol_Text),action,nullptr,horizontal.footer_wrap);
        draw->PopClipRect();
        ImGui::PopID();
        return clicked;
    }
    static int studio_hud_count(){
        return static_cast<int>(g_speedrun_enabled.load())+static_cast<int>(g_input_overlay_requested.load())+
            static_cast<int>(wouff::feature_registry::enabled(wouff::feature_id::coordinates_hud))+
            static_cast<int>(g_race_height_enabled.load())+static_cast<int>(g_ghost_race_cards.load())+
            static_cast<int>(g_ghost_height_hud.load());
    }
    static std::string studio_race_duration(){
        const int seconds=g_requested_race_seconds.load();
        if(seconds<=0)return "30 min (default)";
        if(seconds%60==0)return std::to_string(seconds/60)+" min race";
        return std::to_string(seconds)+" sec race";
    }
    static const char* master_block_text(wouff::session_master_block block){
        using B=wouff::session_master_block;
        switch(block){
            case B::active_run:return "Finish or leave the active run first.";
            case B::active_fly:return "Turn Fly off first.";
            case B::active_camera:return "Exit Free Camera first.";
            case B::active_recording:return "Stop recording or playback first.";
            case B::resetting:return "Wait for the map reload to finish.";
            case B::pending_action:return "Wait for the current action to finish.";
            case B::race_countdown:return "Return to the main menu to preserve this Race countdown.";
            case B::unavailable:return "Available in the main menu or character-selection lobby.";
            default:return "";
        }
    }
    static const char* section_block_text(section_id section,wouff::session_master_block block) noexcept{
        using B=wouff::session_master_block;
        if(section==section_id::speedrun&&block==B::active_run)return "Stop the active timer or finish this attempt first.";
        if(section==section_id::ghosts&&block==B::active_recording)return "Stop and save the current recording, or finish the run first.";
        if(section==section_id::training&&block==B::active_recording)return "Stop the active telemetry capture first.";
        return master_block_text(block);
    }
    static std::optional<section_id> dashboard_section(wouff::studio_page p) noexcept{
        using P=wouff::studio_page;
        switch(p){case P::training:return section_id::training;case P::race:return section_id::race;
            case P::ghosts:case P::ghost_library:return section_id::ghosts;case P::speedrun:return section_id::speedrun;
            case P::hud:return section_id::hud;default:return {};}
    }
    static bool dashboard_section_configured(section_id section){
        using F=wouff::feature_id;
        switch(section){
            case section_id::training:return wouff::feature_registry::configured(F::fly_mode)||wouff::feature_registry::configured(F::teleport)||wouff::feature_registry::configured(F::free_camera);
            case section_id::race:return true; // native Race menu support, independently of PAKs
            case section_id::ghosts:return g_ghost_auto_record_enabled.load()||g_ghost_auto_play_enabled.load();
            case section_id::speedrun:return g_speedrun_enabled.load();
            case section_id::hud:return g_speedrun_enabled.load()||g_input_overlay_requested.load()||wouff::feature_registry::configured(F::coordinates_hud)||g_race_height_enabled.load()||g_ghost_race_cards.load()||g_ghost_height_hud.load();
            default:return false;
        }
    }
    namespace lb=wouff::speedrun_leaderboard;
    // The renderer is explicitly destroyed by the main worker after hook
    // disable, before FreeLibrary. Avoid a client static destructor joining
    // threads under the loader lock during process termination.
    static std::mutex g_lb_owner_mutex;
    static lb::cache_client* g_lb_client=nullptr;
    static std::future<wouff::wiki_open_result>* g_lb_link_request=nullptr;
    static bool g_lb_stopping=false;
    static std::string g_lb_link_status,g_lb_link_kind;
    static bool g_lb_link_failed=false;
    static lb::filter g_lb_filter{lb::map_id::hell,1,lb::category::any_restricted,lb::device::main,lb::major::current,50};
    void stop_leaderboard_client()noexcept{
        lb::cache_client* client=nullptr;
        std::future<wouff::wiki_open_result>* link=nullptr;
        {
            std::lock_guard lock(g_lb_owner_mutex);g_lb_stopping=true;
            client=g_lb_client;g_lb_client=nullptr;link=g_lb_link_request;g_lb_link_request=nullptr;
        }
        // An in-flight synchronous WinHTTP operation is bounded by the
        // transport's phase timeouts. Never wait here from DllMain.
        if(client){client->shutdown();delete client;}
        if(link)delete link;
    }
    static lb::cached_view leaderboard_view(lb::filter filter,bool manual=false)noexcept{
        try{
            std::lock_guard lock(g_lb_owner_mutex);
            if(g_lb_stopping)return {lb::view_state::unavailable,{},lb::failure::cancelled};
            if(!g_lb_client)g_lb_client=new lb::cache_client(lb::fetch_winhttp);
            return g_lb_client->view(filter,manual);
        }catch(...){return {lb::view_state::unavailable,{},lb::failure::offline};}
    }
    static void leaderboard_compact_text(std::string_view text,ImVec4 color){
        const float width=std::max(1.f,ImGui::GetContentRegionAvail().x);
        const auto measure=[](std::string_view value){
            return ImGui::CalcTextSize(value.data(),value.data()+value.size()).x;
        };
        const auto fitted=lb::fit_compact_text(text,width,measure);
        ImGui::PushStyleColor(ImGuiCol_Text,color);
        // Keep a text line even at the narrowest possible width.
        ImGui::TextUnformatted(fitted.empty()?" ":fitted.c_str());
        ImGui::PopStyleColor();
        if(fitted!=text&&ImGui::IsItemHovered())ImGui::SetTooltip("%.*s",static_cast<int>(text.size()),text.data());
    }
    static void leaderboard_poll_link(){
        std::lock_guard lock(g_lb_owner_mutex);
        if(g_lb_link_request&&g_lb_link_request->wait_for(std::chrono::milliseconds(0))==std::future_status::ready){
            auto out=wouff::wiki_open_result::failed;
            try{out=g_lb_link_request->get();}catch(...){}
            delete g_lb_link_request;g_lb_link_request=nullptr;
            g_lb_link_failed=out==wouff::wiki_open_result::failed;
            g_lb_link_status=g_lb_link_kind+(g_lb_link_failed?": open failed":
                out==wouff::wiki_open_result::steam_requested?": Steam Overlay requested":": Browser requested");
        }
    }
    static std::pair<std::string,bool> leaderboard_link_feedback(){
        std::lock_guard lock(g_lb_owner_mutex);
        return {g_lb_link_status,g_lb_link_failed};
    }
    static bool leaderboard_link_pending(){
        std::lock_guard lock(g_lb_owner_mutex);
        return g_lb_link_request||g_lb_stopping;
    }
    template<class Work> static bool leaderboard_queue_link(const char* kind,Work work){
        std::lock_guard lock(g_lb_owner_mutex);
        if(g_lb_link_request||g_lb_stopping)return false;
        g_lb_link_kind=kind;g_lb_link_failed=false;g_lb_link_status=g_lb_link_kind+": opening...";
        try{
            g_lb_link_request=new std::future<wouff::wiki_open_result>(std::async(std::launch::async,std::move(work)));
            return true;
        }catch(...){g_lb_link_failed=true;g_lb_link_status=g_lb_link_kind+": open failed";return false;}
    }
    static void leaderboard_open_source_button(){
        const bool disabled=leaderboard_link_pending();
        if(disabled)ImGui::BeginDisabled();
        if(ImGui::Button("Open Speedrun.com")&&!disabled){
            const auto preference=selected_link_preference();
            leaderboard_queue_link("Speedrun.com",[preference]{return open_wiki_page(wiki_page::speedrun,preference);});
        }
        if(disabled)ImGui::EndDisabled();
        if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s",disabled?"Opening another link...":link_route_hint(selected_link_preference()));
    }
    static void leaderboard_runner_link(const lb::record& record,std::string_view name,bool compact){
        const auto target=lb::destination_for(record);
        const bool disabled=target.url.empty()||leaderboard_link_pending();
        const float width=std::max(1.f,ImGui::GetContentRegionAvail().x);
        auto* font=ImGui::GetFont();const float font_size=ImGui::GetFontSize();
        const auto shown=compact?lb::fit_compact_text(name,width,[](std::string_view value){
            return ImGui::CalcTextSize(value.data(),value.data()+value.size()).x;
        }):std::string(name);
        const float wrap=compact?0.f:width;
        const auto size=font->CalcTextSizeA(font_size,std::numeric_limits<float>::max(),wrap,shown.data(),shown.data()+shown.size());
        const float height=compact?ImGui::GetTextLineHeight():std::max(ImGui::GetTextLineHeight(),size.y);
        const auto pos=ImGui::GetCursorScreenPos();
        if(disabled)ImGui::BeginDisabled();
        const bool pressed=ImGui::InvisibleButton("##runner_link",{width,height});
        if(disabled)ImGui::EndDisabled();
        const bool hovered=ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
        const bool focus=ImGui::IsItemFocused();
        const auto color=disabled?ImVec4(.68f,.70f,.75f,1.f):
            hovered||focus?ImVec4(.72f,.91f,1.f,1.f):ImVec4(.47f,.79f,.95f,1.f);
        auto* draw=ImGui::GetWindowDrawList();
        draw->PushClipRect(pos,{pos.x+width,pos.y+height},true);
        if(!shown.empty())draw->AddText(font,font_size,pos,ImGui::GetColorU32(color),shown.data(),shown.data()+shown.size(),wrap);
        if(!disabled&&(hovered||focus)&&!shown.empty()){
            if(height<=ImGui::GetTextLineHeight()+.5f)
                draw->AddLine({pos.x,pos.y+height-1.f},{pos.x+std::min(width,size.x),pos.y+height-1.f},ImGui::GetColorU32(color));
            if(focus)draw->AddRect(pos,{pos.x+width,pos.y+height},ImGui::GetColorU32(color),2.f);
        }
        draw->PopClipRect();
        if(hovered){
            if(!disabled)ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            ImGui::SetTooltip("%.*s\n%s\n%s",static_cast<int>(name.size()),name.data(),
                target.video?"Open verified run video":"Open official run page (no supported video link)",
                disabled?"Opening another link...":link_route_hint(selected_link_preference()));
        }
        if(pressed&&!disabled){
            lb::record link;link.run_id=record.run_id;link.video_url=record.video_url;
            const auto preference=selected_link_preference();
            leaderboard_queue_link(target.video?"Run video":"Run page",[link=std::move(link),preference]{
                return lb::request_run_destination(link,preference,open_steam_url,open_browser_url);
            });
        }
    }
    static void draw_leaderboards_dashboard(wouff::studio_navigation& nav){
        leaderboard_poll_link();
        const ImVec4 accent(.47f,.79f,.95f,1.f),muted(.68f,.70f,.75f,1.f),text_color=ImGui::GetStyleColorVec4(ImGuiCol_Text);
        const ImVec4 warning(.96f,.75f,.39f,1.f);
        studio_card("Leaderboards overview","Leaderboards",accent,ImGui::GetContentRegionAvail().x,[&]{
            ImGui::TextWrapped("Official rankings - Any%% Restricted / Main / v1.7.3+");
            const auto layout=wouff::make_leaderboard_dashboard_layout(ImGui::GetContentRegionAvail().x,ImGui::GetWindowHeight(),ImGui::GetTextLineHeight());
            const auto render_team=[&](unsigned map_index,unsigned team){
                ImGui::PushID(static_cast<int>(team));
                const auto filter=lb::dashboard_filters[map_index*2+team];
                const auto view=leaderboard_view(filter);
                const auto state=lb::presentation_state(view,filter);
                const bool stale=state==lb::ui_board_state::stale||state==lb::ui_board_state::stale_empty;
                const bool has_records=(state==lb::ui_board_state::fresh||state==lb::ui_board_state::stale)&&view.data&&view.data->selection==filter;
                const char* badge=state==lb::ui_board_state::fresh?(view.refreshing?"Refreshing":"Verified"):
                    state==lb::ui_board_state::fresh_empty?"Verified empty":
                    state==lb::ui_board_state::stale?"Cached":
                    state==lb::ui_board_state::stale_empty?"Cached empty":
                    state==lb::ui_board_state::unavailable?"Unavailable":
                    state==lb::ui_board_state::busy?"Waiting...":"Loading...";
                const float button_width=std::max(ImGui::CalcTextSize("Solo").x,ImGui::CalcTextSize("Duo").x)+2.f*ImGui::GetStyle().FramePadding.x+4.f;
                if(ImGui::Button(lb::team_names[team].data(),{button_width,0})){
                    g_lb_filter=filter;g_lb_filter.top=50;nav.open(wouff::studio_page::leaderboards);
                }
                if(ImGui::IsItemHovered())ImGui::SetTooltip("View this official leaderboard.");
                // Use a width threshold independent of the current status
                // string so a cache transition cannot move the rankings.
                studio_next_item(100.f);
                ImGui::AlignTextToFramePadding();
                leaderboard_compact_text(badge,stale||state==lb::ui_board_state::unavailable?warning:muted);
                if(ImGui::IsItemHovered()){
                    const auto status=lb::board_status(view,filter);
                    if(view.last_error!=lb::failure::none)ImGui::SetTooltip("%s\n%s",status.c_str(),lb::failure_label(view.last_error));
                    else ImGui::SetTooltip("%s",status.c_str());
                }
                std::array<const lb::record*,3> records{};
                unsigned shown=0;std::size_t verified=0;
                if(has_records){
                    for(const auto& record:view.data->records){
                        if(!wouff::leaderboard_dashboard_rank_in_range(record.rank,3))continue;
                        ++verified;
                        if(shown<static_cast<unsigned>(layout.rank_rows)&&wouff::leaderboard_dashboard_rank_in_range(record.rank,layout.rank_rows))
                            records[shown++]=&record;
                    }
                }
                const auto width=ImGui::GetContentRegionAvail().x;
                const float rank_width=std::max(28.f,ImGui::CalcTextSize("Rank").x+6.f);
                const float time_width=ImGui::CalcTextSize("8760:59:59.999").x+6.f;
                const bool compact=width<rank_width+time_width+95.f;
                const auto flags=ImGuiTableFlags_BordersInnerH|ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_NoSavedSettings;
                ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,{4.f,3.f});
                if(ImGui::BeginTable("##preview_ranks",compact?2:3,flags)){
                    ImGui::TableSetupColumn("Rank",ImGuiTableColumnFlags_WidthFixed,std::min(rank_width,std::max(1.f,width*.25f)));
                    ImGui::TableSetupColumn(compact?"Runners / IGT":"Runners",ImGuiTableColumnFlags_WidthStretch);
                    if(!compact)ImGui::TableSetupColumn("IGT",ImGuiTableColumnFlags_WidthFixed,time_width);
                    ImGui::TableHeadersRow();
                    // The same number and height of rows are allocated
                    // while loading, cached, empty and verified. Empty slots
                    // contain no fictitious ranks or placeholder runners.
                    const float row_height=ImGui::GetTextLineHeightWithSpacing()*static_cast<float>(filter.players+(compact?1u:0u))+6.f;
                    for(int i=0;i<layout.rank_rows;++i){
                        ImGui::TableNextRow(ImGuiTableRowFlags_None,row_height);
                        const auto* record=records[static_cast<unsigned>(i)];
                        ImGui::TableSetColumnIndex(1);
                        if(!record){
                            if(i==0){
                                const char* message=state==lb::ui_board_state::fresh_empty?"No verified run yet":
                                    state==lb::ui_board_state::stale_empty?"Current board not verified":
                                    state==lb::ui_board_state::unavailable?"Could not retrieve results":
                                    state==lb::ui_board_state::busy?"Awaiting request slot":
                                    state==lb::ui_board_state::loading?"Awaiting results":"No rank in this preview";
                                leaderboard_compact_text(message,stale||state==lb::ui_board_state::unavailable?warning:muted);
                            }
                            continue;
                        }
                        ImGui::TableSetColumnIndex(0);ImGui::TextColored(stale?warning:text_color,"%u",record->rank);
                        ImGui::TableSetColumnIndex(1);
                        ImGui::PushID(record->run_id.c_str());
                        for(unsigned n=0;n<record->names.size()&&n<filter.players;++n){
                            ImGui::PushID(static_cast<int>(n));leaderboard_runner_link(*record,record->names[n],true);ImGui::PopID();
                        }
                        ImGui::PopID();
                        if(!compact)ImGui::TableSetColumnIndex(2);
                        leaderboard_compact_text(lb::igt_text(record->igt_ms),stale?warning:text_color);
                    }
                    ImGui::EndTable();
                }
                ImGui::PopStyleVar();
                // API rankings can tie. Keep their true rank values, and
                // expose any additional matching entries via the full board.
                const auto extra=verified>shown?"+ "+std::to_string(verified-shown)+" more results":"";
                leaderboard_compact_text(extra,muted);
                ImGui::PopID();
            };
            const auto render_map=[&](unsigned map_index){
                ImGui::PushID(static_cast<int>(map_index));
                // Separate maps visually without an additional scroll area.
                studio_card("map_records",lb::map_names[map_index].data(),map_index?accent:ImVec4(.96f,.75f,.39f,1.f),ImGui::GetContentRegionAvail().x,[&]{
                    if(layout.team_columns==2){
                        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,{7.f,0.f});
                        constexpr ImGuiTableFlags flags=ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_NoPadOuterX|ImGuiTableFlags_NoSavedSettings|ImGuiTableFlags_BordersInnerV;
                        if(ImGui::BeginTable("##teams",2,flags,{ImGui::GetContentRegionAvail().x,0.f})){
                            ImGui::TableNextRow();ImGui::TableSetColumnIndex(0);render_team(map_index,0);
                            ImGui::TableSetColumnIndex(1);render_team(map_index,1);ImGui::EndTable();
                        }
                        ImGui::PopStyleVar();
                    }else{render_team(map_index,0);ImGui::Separator();render_team(map_index,1);}
                });
                ImGui::PopID();
            };
            if(layout.map_columns==2){
                ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,{7.f,0.f});
                constexpr ImGuiTableFlags flags=ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_NoPadOuterX|ImGuiTableFlags_NoSavedSettings;
                if(ImGui::BeginTable("##official_wr_maps",2,flags,{ImGui::GetContentRegionAvail().x,0.f})){
                    ImGui::TableNextRow();ImGui::TableSetColumnIndex(0);render_map(0);
                    ImGui::TableSetColumnIndex(1);render_map(1);ImGui::EndTable();
                }
                ImGui::PopStyleVar();
            }else{render_map(0);ImGui::Spacing();render_map(1);}
            ImGui::Separator();
            if(ImGui::Button("View leaderboards"))nav.open(wouff::studio_page::leaderboards);
            studio_next_item(ImGui::CalcTextSize(lb::source_label.data()).x);
            ImGui::TextWrapped("%s",lb::source_label.data());
            const auto [link_status,link_failed]=leaderboard_link_feedback();
            leaderboard_compact_text(link_status.empty()?"Select a runner to open the video or run.":link_status,
                link_failed?ImVec4(1.f,.55f,.45f,1.f):muted);
        });
    }
    static void draw_leaderboards_page(){
        leaderboard_poll_link();
        // All choices are compile-time validated filter labels/IDs. These
        // are read-only official runs, unrelated to the player's local times.
        auto& f=g_lb_filter;
        if(!lb::valid(f))f={lb::map_id::hell,1,lb::category::any_restricted,lb::device::main,lb::major::current,50};
        f.top=50;
        ImGui::TextWrapped("Official verified rankings. Game Time (IGT). Local split records are not uploaded.");
        const auto combo=[&](const char* title,const char* id,int selected,int count,auto label,auto change){
            ImGui::TextWrapped("%s",title);
            ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
            if(ImGui::BeginCombo(id,label(selected))){
                for(int n=0;n<count;++n){
                    if(ImGui::Selectable(label(n),selected==n))change(n);
                    if(selected==n)ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
        };
        const int columns=ImGui::GetContentRegionAvail().x>=780.f?3:ImGui::GetContentRegionAvail().x>=480.f?2:1;
        if(ImGui::BeginTable("##leaderboard_filters",columns,ImGuiTableFlags_NoSavedSettings|ImGuiTableFlags_SizingStretchSame)){
            for(int i=0;i<5;++i){
                if(i%columns==0)ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(i%columns);
                switch(i){
                    case 0:combo("Map","##lb_map",static_cast<int>(f.map),static_cast<int>(lb::map_names.size()),[](int n){return lb::map_names[n].data();},[&](int n){f.map=static_cast<lb::map_id>(n);});break;
                    case 1:combo("Players","##lb_team",static_cast<int>(f.players)-1,static_cast<int>(lb::team_names.size()),[](int n){return lb::team_names[n].data();},[&](int n){f.players=static_cast<unsigned>(n+1);});break;
                    case 2:combo("Category","##lb_category",static_cast<int>(f.mode),static_cast<int>(lb::categories.size()),[](int n){return lb::categories[n].label.data();},[&](int n){f.mode=static_cast<lb::category>(n);});break;
                    case 3:combo("Device","##lb_device",static_cast<int>(f.input),static_cast<int>(lb::device_names.size()),[](int n){return lb::device_names[n].data();},[&](int n){f.input=static_cast<lb::device>(n);});break;
                    case 4:combo("Game version","##lb_version",static_cast<int>(f.version),static_cast<int>(lb::version_names.size()),[](int n){return lb::version_names[n].data();},[&](int n){f.version=static_cast<lb::major>(n);});break;
                }
            }
            ImGui::EndTable();
        }
        ImGui::Spacing();
        auto view=leaderboard_view(f);
        const bool can_refresh=view.manual_allowed;
        if(!can_refresh)ImGui::BeginDisabled();
        if(ImGui::Button("Refresh"))view=leaderboard_view(f,true);
        if(!can_refresh)ImGui::EndDisabled();
        if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))ImGui::SetTooltip("Automatic refresh every 15 minutes. Manual refresh is rate-limited to once a minute.");
        studio_next_button("Open Speedrun.com");leaderboard_open_source_button();
        const bool can_copy=view.data&&view.data->selection==f&&lb::valid_board_link(view.data->official_url);
        if(!can_copy)ImGui::BeginDisabled();
        if(ImGui::Button("Copy exact board link")){
            ImGui::SetClipboardText(view.data->official_url.c_str());
            const char* copied=ImGui::GetClipboardText();
            const bool ok=copied&&view.data->official_url==copied;
            std::lock_guard lock(g_lb_owner_mutex);
            g_lb_link_status=ok?"Board link copied.":"Clipboard copy could not be verified.";g_lb_link_failed=!ok;
        }
        if(!can_copy)ImGui::EndDisabled();
        if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))ImGui::SetTooltip("Copy the currently selected official filtered board URL.");
        const auto [link_status,link_failed]=leaderboard_link_feedback();
        const auto feedback=link_status.empty()?std::string("Click a runner to open the run video or official run page."):link_status;
        studio_status_row(feedback.c_str(),{"Click a runner to open the run video or official run page.","Run video: Steam Overlay requested","Run page: Browser requested","Speedrun.com: Steam Overlay requested","Clipboard copy could not be verified."},
            link_failed?ImVec4(1.f,.55f,.45f,1.f):ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextWrapped("%s",lb::source_label.data());
        const auto state=lb::presentation_state(view,f);
        const auto status=lb::board_status(view,f);
        const bool cached=state==lb::ui_board_state::stale||state==lb::ui_board_state::stale_empty;
        const bool unavailable=state==lb::ui_board_state::unavailable;
        studio_status_row(status.c_str(),{"Loading official results...","Official results unavailable","Retrying official request...","Cached (999 d old) - refreshing","Updated 999 d ago","Busy - waiting for a request slot"},cached||unavailable?ImVec4(.96f,.75f,.39f,1.f):ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        if((cached||unavailable)&&view.last_error!=lb::failure::none)ImGui::TextWrapped("%s",lb::failure_label(view.last_error));
        ImGui::SeparatorText("Rankings (top 50 ranks)");
        if(state==lb::ui_board_state::fresh_empty)ImGui::TextWrapped("No verified run yet for this selection.");
        else if(state==lb::ui_board_state::stale_empty)ImGui::TextWrapped("The last cached board was empty. Current results have not been verified.");
        else if(state==lb::ui_board_state::loading||state==lb::ui_board_state::busy)ImGui::TextWrapped("Waiting for the official leaderboard.");
        else if(unavailable)ImGui::TextWrapped("Could not retrieve this leaderboard. Try again when refresh is available.");
        else if(view.data&&view.data->selection==f){
            const auto width=ImGui::GetContentRegionAvail().x;
            const bool compact=width<300.f;
            const float rank_width=std::max(38.f,ImGui::CalcTextSize("Rank").x+6.f);
            const float time_width=ImGui::CalcTextSize("8760:59:59.999").x+6.f;
            const auto flags=ImGuiTableFlags_BordersInnerH|ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_NoSavedSettings;
            if(ImGui::BeginTable("##official_rankings",compact?2:3,flags)){
                ImGui::TableSetupColumn("Rank",ImGuiTableColumnFlags_WidthFixed,rank_width);
                ImGui::TableSetupColumn(compact?"Runners / IGT":"Runners",ImGuiTableColumnFlags_WidthStretch);
                if(!compact)ImGui::TableSetupColumn("IGT",ImGuiTableColumnFlags_WidthFixed,time_width);
                ImGui::TableHeadersRow();
                unsigned row_index=0;
                for(const auto& record:view.data->records){
                    ImGui::TableNextRow();ImGui::TableSetColumnIndex(0);ImGui::Text("%u",record.rank);
                    ImGui::TableSetColumnIndex(1);ImGui::PushID(static_cast<int>(row_index++));
                    for(unsigned runner=0;runner<record.names.size();++runner){
                        ImGui::PushID(static_cast<int>(runner));leaderboard_runner_link(record,record.names[runner],false);ImGui::PopID();
                    }
                    ImGui::PopID();
                    if(!compact)ImGui::TableSetColumnIndex(2);
                    ImGui::TextWrapped("%s",lb::igt_text(record.igt_ms).c_str());
                }
                ImGui::EndTable();
            }
        }
        ImGui::TextWrapped("Updates every 15 minutes. Speedrun.com is the authoritative source.");
    }
    static void draw_studio_dashboard(wouff::studio_navigation& nav,const game_snapshot_t& snapshot,bool valid,bool checkpoint_browser_open){
        using P=wouff::studio_page;
        using B=wouff::session_master_block;
        const int mode=g_master_mode.load(std::memory_order_acquire);
        const bool suspended=mode>=2,pending=mode==1||mode==3,locked=mode!=0;
        const int section_pending=g_section_request.load(std::memory_order_acquire);
        const auto block=static_cast<B>(g_master_block.load(std::memory_order_acquire));
        const bool work_pending=checkpoint_browser_open||!g_mod_profiles_loaded||ghost_import_busy()||ghost_export_busy()||
            split_import_busy()||split_export_busy()||g_ghost_limit_restage.pending()||
            !g_ghost_remove_request.empty()||g_ghost_undo_requested||g_ghost_profile_restage.load();
        const float row_left=ImGui::GetCursorPosX(),row_width=ImGui::GetContentRegionAvail().x;
        const auto title_size=ImGui::GetFont()->CalcTextSizeA(24.f,1000.f,0.f,"Dashboard",nullptr);
        ImGui::GetWindowDrawList()->AddText(ImGui::GetFont(),24.f,ImGui::GetCursorScreenPos(),IM_COL32(230,235,245,255),"Dashboard");
        ImGui::Dummy({title_size.x,27.f});
        const char* master_label=pending?"Switching...###master_toggle":suspended?"Session mods: OFF###master_toggle":"Session mods: ON###master_toggle";
        const float max_master_width=std::max({ImGui::CalcTextSize("Switching...").x,ImGui::CalcTextSize("Session mods: OFF").x,ImGui::CalcTextSize("Session mods: ON").x})+24.f;
        const auto master_geometry=wouff::dashboard_master_header(row_width,title_size.x,27.f,max_master_width,30.f,
            ImGui::GetStyle().ItemSpacing.x,ImGui::GetStyle().ItemSpacing.y);
        if(master_geometry.inline_button)ImGui::SameLine();
        ImGui::SetCursorPosX(row_left+master_geometry.button_x);
        const ImVec4 active_color(.20f,.47f,.31f,1.f),off_color(.30f,.30f,.34f,1.f);
        ImGui::PushStyleColor(ImGuiCol_Button,suspended?off_color:active_color);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered,suspended?ImVec4(.38f,.38f,.42f,1.f):ImVec4(.27f,.57f,.38f,1.f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,suspended?off_color:active_color);
        ImGui::BeginDisabled(pending||section_pending||work_pending);
        if(ImGui::Button(master_label,{master_geometry.button_width,30.f})){
            int expected=suspended?2:0;g_master_mode.compare_exchange_strong(expected,suspended?3:1);
        }
        ImGui::EndDisabled();ImGui::PopStyleColor(3);
        const int rejected=g_section_rejected.load();
        const std::string block_reason=pending&&block==B::active_fly?"Stopping Fly...":pending&&block==B::active_camera?"Exit Free Camera with its hotkey.":pending&&block==B::unavailable?"Waiting for game state...":pending&&block!=B::none?master_block_text(block):work_pending?"Wait for the current action to finish.":"";
        const std::string rejected_reason=rejected?std::string("Section unchanged: ")+master_block_text(static_cast<B>(rejected)):"";
        if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)){
            ImGui::SetTooltip("%s",!block_reason.empty()?block_reason.c_str():!rejected_reason.empty()?rejected_reason.c_str():"Session only. Pausing preserves your selected settings.");
        }
        std::string enabled;unsigned enabled_count=0;
        const auto add=[&](bool on,const char* label){if(on){++enabled_count;if(!enabled.empty())enabled+="  |  ";enabled+=label;}};
        using F=wouff::feature_id;
        add(wouff::feature_registry::enabled(F::fly_mode),"Fly hotkey");
        add(wouff::feature_registry::enabled(F::teleport),"Checkpoint shortcuts");
        add(wouff::feature_registry::enabled(F::free_camera),"Free Camera");
        const auto& installed=installed_profile_info();
        add(g_race_dev_channel.load()&&(installed.race_pak||wouff::feature_registry::enabled(F::native_race_unlock)),"Race Unlock");
        add(installed.known==1,"GPT Strict Revert B-Hop");add(installed.known==2,"JnkProd B-Hop");
        add(section_on(section_id::ghosts)&&g_ghost_auto_record_enabled.load(),"Record Ghost");
        add(section_on(section_id::ghosts)&&g_ghost_auto_play_enabled.load(),"Play Ghost");
        const bool timer=section_on(section_id::speedrun)&&g_speedrun_enabled.load(),splits=timer&&g_speedrun_splits_enabled.load();
        add(timer,"Timer");add(splits,"Splits");add(splits&&g_speedrun_autosplit_enabled.load(),"AutoSplit");
        add(section_on(section_id::hud)&&g_race_height_enabled.load(),"Height minimap");
        add(section_on(section_id::hud)&&g_input_overlay_requested.load(),"Input overlay");
        add(section_on(section_id::hud)&&wouff::feature_registry::enabled(F::coordinates_hud),"Coordinates");
        add(section_on(section_id::hud)&&section_on(section_id::ghosts)&&g_ghost_race_cards.load(),"Ghost height cards");add(section_on(section_id::hud)&&section_on(section_id::ghosts)&&g_ghost_height_hud.load(),"Ghost status");
        add(native_full_reset::behavior()!=0,"Full map reload");
        add(startup_intro_state().enabled.value_or(false),"Skip game intro");
        add(g_discord_choice.load()==1,"Discord Rich Presence");
        auto* summary_font=studio_summary_font();
        if(summary_font)ImGui::PushFont(summary_font);
        const ImVec4 enabled_text(.43f,.88f,.67f,1.f),disabled_text(1.f,.46f,.47f,1.f),warning_text(.96f,.75f,.39f,1.f);
        const bool pak_remaining=installed.race_pak||installed.known!=0;
        const auto startup=startup_intro_state().enabled;
        const bool startup_remaining=!startup.has_value()||*startup;
        const bool active_race_countdown=snapshot.race_mode_active&&g_current_race_seconds.load()!=1800;
        const bool retained_timing=g_master_retaining_timer.load();
        const bool native_race_residual=g_solo_race_option_count.load()!=0||g_native_menu_flag_repairs.load()!=0||snapshot.play_button_forced_frames!=0||active_race_countdown;
        const auto ghost_state=snapshot.ghost_status.state;
        const bool stopping=suspended&&(g_ghost_command.load()!=0||g_ghost_pending.load()!=0||
            ghost_state==wouff::ghost_state::armed_record||ghost_state==wouff::ghost_state::armed_play);
        const bool discord_pending=suspended&&g_discord_presence.status()!=0;
        const bool all_off=wouff::session_master_fully_off(suspended,pak_remaining,startup_remaining,native_race_residual,pending||stopping||discord_pending||retained_timing);
        std::string active_paks;
        if(installed.race_pak)active_paks="Race Unlock";
        if(installed.known!=0){if(!active_paks.empty())active_paks+=" | ";active_paks+=installed.known==1?"GPT B-Hop":installed.known==2?"JnkProd B-Hop":"Unverified PAKs";}
        const std::string count_label=std::to_string(enabled_count)+" enabled features";
        const std::string full_status=pending?"Switching session mods...":stopping?"Stopping armed ghost":discord_pending?"Disconnecting Discord":
            suspended?(all_off?"Mods off":"Runtime mods suspended"):enabled.empty()?"No enabled settings":"Enabled features: "+enabled;
        const std::string compact_status=suspended||pending?(all_off?"Mods off":pending?"Switching...":"Runtime paused"):enabled.empty()?"No enabled settings":count_label;
        const ImVec4 status_color=all_off?disabled_text:suspended||pending||enabled.empty()?warning_text:enabled_text;
        std::string context,compact_context;
        ImVec4 context_color=ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
        if(suspended&&pak_remaining){
            context="Still active: "+active_paks+" - restart via launcher";
            compact_context="PAKs active - restart via launcher";
            if(startup_remaining){context+=startup.has_value()?" | Skip intro ON next launch":" | Skip intro unverified";compact_context=startup.has_value()?"PAKs: restart | Intro ON next launch":"PAKs: restart | Intro unverified";}
            context_color=warning_text;
        }else if(suspended&&native_race_residual){
            context=active_race_countdown?"Current Race countdown retained":"Native menu changes - restart required";compact_context=active_race_countdown?"Race countdown retained":"Restart required";context_color=warning_text;
        }else if(suspended&&startup_remaining){
            context=startup.has_value()?"Skip game intro: ON next launch":"Skip game intro: preference unverified";
            compact_context=startup.has_value()?"Skip intro ON next launch":"Skip intro unverified";context_color=warning_text;
        }else if(retained_timing){context="Current run timing retained (hidden)";compact_context="Timing retained";context_color=warning_text;
        }else if(section_pending){context="Switching section...";compact_context="Switching...";}
        else if(!rejected_reason.empty()){context=rejected_reason;compact_context="Section unchanged";context_color=warning_text;}
        else if(!block_reason.empty()){context=block_reason;compact_context="Waiting for action";}
        else{context="Session only. Settings preserved.";compact_context="Session only";}
        const auto& summary_style=ImGui::GetStyle();
        const float summary_width=std::max(1.f,ImGui::GetContentRegionAvail().x);
        const float line_height=ImGui::GetTextLineHeight(),details_height=ImGui::GetFrameHeight();
        const float details_width=ImGui::CalcTextSize("Details").x+2.f*summary_style.FramePadding.x+4.f;
        const auto summary=wouff::dashboard_summary(summary_width,line_height,details_height,details_width,summary_style.ItemSpacing.x,summary_style.ItemSpacing.y);
        const auto status_text=dashboard_fit_line(summary.status_width,{full_status,compact_status,suspended?"Paused":pending?"Switching":"Features"});
        const auto context_text=dashboard_fit_line(summary_width,{context,compact_context,suspended&&(pak_remaining||native_race_residual)?"Restart required":suspended&&startup_remaining?"Next launch":"Session only"});
        ImGui::BeginGroup();
        const auto origin=ImGui::GetCursorScreenPos();
        dashboard_draw_line({origin.x,origin.y+summary.status_y},summary.status_width,line_height,status_text,status_color);
        dashboard_draw_line({origin.x,origin.y+summary.context_y},summary_width,line_height,context_text,context_color);
        ImGui::Dummy({summary_width,summary.height});
        ImGui::SetCursorScreenPos({origin.x+summary.details_x,origin.y+summary.details_y});
        if(ImGui::Button("Details###master_details",{summary.details_width,std::max(line_height,details_height)}))
            ImGui::OpenPopup("Session mod details##dashboard");
        ImGui::EndGroup();
        if(summary_font)ImGui::PopFont();
        static wouff::studio_information_dismiss details_dismiss;
        const bool details_open=begin_profile_modal("Session mod details##dashboard",true);
        if(details_open){
            const auto mouse=ImGui::GetMousePos(),pos=ImGui::GetWindowPos(),size=ImGui::GetWindowSize();
            const bool inside=mouse.x>=pos.x&&mouse.y>=pos.y&&mouse.x<pos.x+size.x&&mouse.y<pos.y+size.y;
            const bool outside_release=details_dismiss.observe(ImGui::IsWindowAppearing(),ImGui::IsMouseClicked(ImGuiMouseButton_Left),ImGui::IsMouseDown(ImGuiMouseButton_Left),inside);
            ImGui::PushStyleColor(ImGuiCol_Text,status_color);ImGui::TextWrapped("%s",full_status.c_str());ImGui::PopStyleColor();
            if(!block_reason.empty())ImGui::TextWrapped("%s",block_reason.c_str());
            if(!rejected_reason.empty())ImGui::TextWrapped("%s",rejected_reason.c_str());
            if(pak_remaining){
                ImGui::TextWrapped("Loaded PAKs: %s",active_paks.c_str());
                ImGui::TextWrapped("Disable Race/B-Hop in the launcher and restart. Keep the DLL on for this menu.");
            }
            if(startup_remaining)ImGui::TextWrapped("%s",startup.has_value()?"Skip game intro: ON next launch.":"Skip game intro: unverified.");
            if(native_race_residual&&!active_race_countdown)ImGui::TextWrapped("Native menu changes: restart required.");
            if(active_race_countdown)ImGui::TextWrapped("Current Race countdown is unchanged.");
            ImGui::TextWrapped("When paused, current timing stays hidden; no new split attempts start.");
            ImGui::TextWrapped("Partial ghosts use your save filter and are not automatic best ghosts.");
            ImGui::TextDisabled("Session only. Resume restores your settings.");
            ImGui::Spacing();
            const auto close_width=std::min(ImGui::GetContentRegionAvail().x,std::max(100.f,ImGui::CalcTextSize("Close").x+2.f*ImGui::GetStyle().FramePadding.x));
            ImGui::SetCursorPosX(ImGui::GetCursorPosX()+std::max(0.f,ImGui::GetContentRegionAvail().x-close_width));
            if(ImGui::Button("Close",{close_width,0.f})||outside_release)ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
        ImGui::Spacing();
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{14.f,14.f});
        ImGui::BeginDisabled(locked||section_pending||details_open);
        const float width=ImGui::GetContentRegionAvail().x;
        const auto grid=wouff::make_studio_grid(width,14.f);
        int index=0;
        const auto tile=[&](P page,const char* state,dashboard_tile_summary summary,const char* action,ImVec4 accent,bool primary=false){
            if(index%grid.columns)ImGui::SameLine();
            dashboard_section_switch control;
            const auto section=dashboard_section(page);
            if(section){
                const bool enabled=section_on(*section),configured=dashboard_section_configured(*section);
                control.present=true;control.on=enabled&&configured&&!locked;
                control.pending=std::abs(section_pending)==static_cast<int>(*section)+1;
                const bool hud=*section==section_id::hud;
                const auto section_block=section_permission_snapshot(*section);
                control.available=!locked&&!section_pending&&wouff::section_can_resume(configured,!enabled)&&(hud||(!work_pending&&section_block==B::none));
                control.reason=locked?"Resume session mods first.":!configured&&enabled?"Choose a feature in this category first.":!hud&&section_block!=B::none?section_block_text(*section,section_block):
                    !hud&&work_pending?"Wait for the current action to finish.":enabled&&*section==section_id::ghosts&&snapshot.ghost_status.state==wouff::ghost_state::running_record?"Stop recording using your save filter, then pause Ghosts.":enabled&&*section==section_id::ghosts&&snapshot.ghost_status.state==wouff::ghost_state::running_play?"Stop playback and pause Ghosts.":enabled?"Pause this section for this session.":snapshot.split_native_running&&(*section==section_id::ghosts||*section==section_id::speedrun)?"Resume settings. Automatic recording/timing starts on the next run.":snapshot.split_native_running&&*section==section_id::race?"Resume settings. Current Race duration stays unchanged.":"Resume your previously selected settings.";
                if(*section==section_id::race&&!g_race_dev_channel.load()){control.available=false;control.reason="Race mods are temporarily Dev only.";}
                if(!control.on)accent=ImVec4(.58f,.60f,.66f,1.f);
            }
            if(draw_studio_tile(page,state,summary,action,grid.card_width,accent,primary,section?&control:nullptr)&&!section_pending)nav.open(page);
            if(section&&control.clicked&&(*section!=section_id::race||g_race_dev_channel.load())){
                const bool on=!section_on(*section);
                g_section_rejected.store(0);
                if(*section==section_id::hud)wouff::session_sections::set_enabled(*section,on);
                else{int expected=0;const int command=(static_cast<int>(*section)+1)*(on?1:-1);g_section_request.compare_exchange_strong(expected,command);}
            }
            ++index;
        };
        const ImVec4 purple(.72f,.55f,1.f,1.f),amber(.96f,.75f,.39f,1.f),green(.43f,.88f,.67f,1.f),cyan(.47f,.79f,.95f,1.f);
        const bool fly=wouff::feature_registry::enabled(wouff::feature_id::fly_mode);
        const bool tp=wouff::feature_registry::enabled(wouff::feature_id::teleport);
        const bool free_camera=wouff::feature_registry::enabled(wouff::feature_id::free_camera);
        const int training_count=static_cast<int>(fly)+static_cast<int>(tp)+static_cast<int>(free_camera);
        const auto training_status=std::to_string(training_count)+"/3 enabled";
        const auto onoff=[](bool on){return on?"ON":"OFF";};
        const auto key=[](unsigned vk){return dashboard_key_name(vk);};
        tile(P::training,!section_on(section_id::training)?"Paused":training_status.c_str(),{{
            {std::string("Fly ")+onoff(fly)+" / "+(g_fly_hold_mode.load()?"Hold":"Toggle")+" / Key: "+key(g_wouff_fly_mode.get_vk_value()),fly},
            {std::string("Speed: ")+std::to_string(static_cast<int>(g_fly_speed.load()))+" cm/s",fly},
            {std::string("TP ")+onoff(tp)+" / "+key(g_wouff_tp_to_latest_saved_position.get_vk_value())+" | Camera "+onoff(free_camera)+" / "+key(g_wouff_freecam_hotkey.get_vk_value()),tp||free_camera}
        }},"Configure",purple,true);
        const bool race_on=section_on(section_id::race)&&!locked;
        const bool race_restart=wouff::section_restart_remaining(installed.race_pak,installed.known!=0,native_race_residual);
        const bool race_unlock=installed.race_pak||wouff::feature_registry::enabled(F::native_race_unlock);
        if(!g_race_dev_channel.load())tile(P::race,"Dev only",{{{installed.race_pak?"Remove Race PAK and restart":"Temporarily unavailable in Public",false}}},"Details",amber);
        else tile(P::race,!race_on?(race_restart?"Restart required":"Paused"):(valid&&snapshot.race_countdown_editable?"Host controls":"Host only"),{{
            {(snapshot.race_height_mode&&snapshot.split_native_running?"Next Race: ":"Duration: ")+studio_race_duration(),race_on},
            {std::string("Race Unlock ")+onoff(race_unlock)+(installed.race_pak?" / PAK":""),race_unlock},
            {!race_on&&race_restart?"Restart via launcher":valid&&snapshot.race_countdown_editable?"Host controls available":"Host only",race_on&&valid&&snapshot.race_countdown_editable}
        }},"Race settings",amber);
        const bool record=section_on(section_id::ghosts)&&g_ghost_auto_record_enabled.load(),play=section_on(section_id::ghosts)&&g_ghost_auto_play_enabled.load();
        const bool ghost_next=snapshot.split_native_running&&snapshot.ghost_status.state!=wouff::ghost_state::running_record&&snapshot.ghost_status.state!=wouff::ghost_state::running_play&&(record||play);
        tile(P::ghosts,!section_on(section_id::ghosts)?"Paused":record?(play?"Record & Play":"Record"):play?"Play":"Off",{{
            {std::string("Record ")+onoff(record)+" | Play "+onoff(play),record||play},
            {"Playback limit: "+std::to_string(g_ghost_playback_limit.load()),play},
            {ghost_next?"Starts next run":snapshot.ghost_status.state==wouff::ghost_state::running_record?"Recording":snapshot.ghost_status.state==wouff::ghost_state::running_play?"Playing":record||play?"Automatic next run":"Automatic off",record||play}
        }},"My ghosts",green,true);
        tile(P::speedrun,!section_on(section_id::speedrun)?"Paused":timer?"Enabled":"Off",{{
            {std::string("Timer ")+onoff(timer)+" | Splits "+onoff(splits),timer},
            {std::string("AutoSplit ")+onoff(splits&&g_speedrun_autosplit_enabled.load()),splits&&g_speedrun_autosplit_enabled.load()},
            {snapshot.split_native_running&&snapshot.basic_timer.phase==wouff::basic_timer_phase::waiting?"Auto-start next run":"Action: "+key(g_split_action_hotkey.get_vk_value())+" / Reset: "+key(g_split_reset_hotkey.get_vk_value()),timer}
        }},"Configure",cyan);
        const bool hud_on=section_on(section_id::hud)&&!locked,ghost_on=section_on(section_id::ghosts);
        const bool hud_timer=hud_on&&timer,hud_input=hud_on&&g_input_overlay_requested.load(),
            hud_coords=hud_on&&wouff::feature_registry::enabled(F::coordinates_hud),hud_height=hud_on&&g_race_height_enabled.load(),
            hud_cards=hud_on&&ghost_on&&g_ghost_race_cards.load(),hud_ghost=hud_on&&ghost_on&&g_ghost_height_hud.load();
        const auto hud_status=section_on(section_id::hud)?std::to_string(studio_hud_count())+" configured":std::string{"Hidden"};
        tile(P::hud,hud_status.c_str(),{{
            {std::string("Timer ")+onoff(hud_timer)+" | Input "+onoff(hud_input),hud_timer||hud_input},
            {std::string("Coordinates ")+onoff(hud_coords)+" | Height "+onoff(hud_height),hud_coords||hud_height},
            {std::string("Ghost cards ")+onoff(hud_cards)+" | Status "+onoff(hud_ghost),hud_cards||hud_ghost}
        }},"Customize HUD",purple);
        const bool reload=native_full_reset::behavior()!=0,discord=g_discord_choice.load()==1;
        const char* bhop_summary=installed.known==1?"B-Hop: GPT":installed.known==2?"B-Hop: Claude":installed.known==0?"B-Hop: No known override":"B-Hop: Unknown";
        tile(P::profiles,"Settings",{{
            {bhop_summary,installed.known==1||installed.known==2},
            {std::string("Full map reload ")+onoff(reload)+" | Discord "+onoff(discord),reload||discord},
            {"Menu: "+menu_shortcut_summary(),true}
        }},"Open settings",amber);
        ImGui::EndDisabled();ImGui::PopStyleVar();
        ImGui::Spacing();ImGui::BeginDisabled(details_open);draw_leaderboards_dashboard(nav);ImGui::EndDisabled();
        ImGui::Separator();ImGui::TextDisabled(locked?"Resume session mods to configure your settings.":"Choose a category to configure your next run.");
    }
    static void draw_quick_training(const game_snapshot_t& snapshot,bool valid,bool& browser_open){
        const bool tp=wouff::feature_registry::enabled(wouff::feature_id::teleport);
        const bool fly=wouff::feature_registry::enabled(wouff::feature_id::fly_mode);
        const bool freecam=wouff::feature_registry::enabled(wouff::feature_id::free_camera);
        studio_stacked_pair([&]{
            studio_card("Checkpoints","Checkpoints",studio_feature_accent(tp),ImGui::GetContentRegionAvail().x,[&]{
                ImGui::TextWrapped("Save positions and practice difficult sections.");
                const float browser_width=std::min(ImGui::GetContentRegionAvail().x,std::max(220.f,ImGui::CalcTextSize("Open Checkpoint Browser").x+2.f*ImGui::GetStyle().FramePadding.x));
                if(ImGui::Button("Open Checkpoint Browser",{browser_width,38.f})){browser_open=true;g_checkpoint_scan_requested.fetch_add(1);}
                ImGui::Spacing();
                if(studio_toggle("Checkpoint shortcuts",tp))wouff::feature_registry::set(wouff::feature_id::teleport,!tp);
                ImGui::SeparatorText("Shortcuts");
                ImGui::Hotkey("Save current position",g_wouff_save_current_position);
                ImGui::Hotkey("Recall last position",g_wouff_tp_to_latest_saved_position);
                const int state=g_tp_runtime_status.load();
                const char* status[]={"No teleport requested","Position reached","Blocked: private host required or shortcuts disabled","Character not ready","Teleport did not reach target"};
                const std::string checkpoint_status=!valid||!snapshot.pawn_valid?"Enter a game to use checkpoints.":!tp?"Enable shortcuts to save or recall positions.":state>0&&state<=4?std::string("Last teleport: ")+status[state]:"Shortcuts ready.";
                studio_status_row(checkpoint_status.c_str(),{"Enter a game to use checkpoints.","Enable shortcuts to save or recall positions.","Last teleport: Blocked: private host required or shortcuts disabled","Last teleport: Teleport did not reach target","Shortcuts ready."});
                ImGui::TextWrapped("Teleports affect your character only. Private host practice.");
            });
            ImGui::Spacing();
            return studio_card("Free Camera","Free Camera",studio_feature_accent(freecam),ImGui::GetContentRegionAvail().x,[&]{
                ImGui::TextWrapped("Move the camera without moving your character.");
                bool freecam_enabled=wouff::feature_registry::enabled(wouff::feature_id::free_camera);
                if(studio_toggle("Enable Free Camera",freecam_enabled)){
                    freecam_enabled=!freecam_enabled;
                    wouff::feature_registry::set(wouff::feature_id::free_camera,freecam_enabled);
                }
                ImGui::Hotkey("Free Camera hotkey",g_wouff_freecam_hotkey);
                    const bool pending=g_freecam_request.load();
                    if(pending||!freecam_enabled)ImGui::BeginDisabled();
                    if(ImGui::Button("Toggle Free Camera")){
                        g_freecam_request_status.store(1);
                        g_freecam_request.store(true);
                    }
                    if(pending||!freecam_enabled)ImGui::EndDisabled();
                    const int camera_status=g_freecam_request_status.load();
                    const char* camera_text=!freecam_enabled?"Free Camera off.":g_freecam_request.load()||camera_status==1?"Camera request queued.":camera_status==2?"Native camera toggle requested.":camera_status<0?"Camera unavailable. Enter a game and retry.":"Ready.";
                    studio_status_row(camera_text,{"Free Camera off.","Camera request queued.","Native camera toggle requested.","Camera unavailable. Enter a game and retry.","Ready."});
                    if(g_wouff_freecam_hotkey.get_vk_value()==g_wouff_fly_mode.get_vk_value())
                        ImGui::TextColored(ImVec4(1.f,.62f,.36f,1.f),"Hotkey conflict: choose a different Free Camera key.");
            });
        },[&]{
            return studio_card("Flight","Flight",studio_feature_accent(fly),ImGui::GetContentRegionAvail().x,[&]{
                draw_fly_activation_controls(valid&&snapshot.pawn_valid);
                ImGui::Spacing();ImGui::SeparatorText("Controls");
            bool hold=g_fly_hold_mode.load();
            const char* fly_mode_labels[]={"Toggle","Hold"};
            int activation=hold?1:0;
            ImGui::TextUnformatted("Activation mode");
            ImGui::SetNextItemWidth(std::min(160.f,ImGui::GetContentRegionAvail().x));
            if(ImGui::Combo("##flight_activation",&activation,fly_mode_labels,2)){
                g_fly_hold_mode.store(activation==1);
                g_wouff_fly_mode_state.store(false);
            }
            ImGui::Hotkey("Fly hotkey", g_wouff_fly_mode);
            bool use_pitch=g_fly_camera_pitch.load();
            if(studio_toggle("Follow camera pitch",use_pitch))g_fly_camera_pitch.store(!use_pitch);
            ImGui::TextWrapped("W/A/S/D: move | Space/Ctrl: altitude | Shift: boost");
                ImGui::Spacing();
                draw_fly_speed_controls();
            });
        });
        ImGui::Spacing();
    }
    static void draw_race_custom_minutes(){
        static std::string text;
        static bool editing=false;
        static std::string status;
        static int status_for=-1;
        const int current=g_requested_race_seconds.load();
        if(status_for!=current)status.clear();
        if(!editing)text=std::to_string(current>0?current/60:30);
        ImGui::TextUnformatted("Custom duration (minutes)");
        const float region=ImGui::GetContentRegionAvail().x;
        const float action=ImGui::CalcTextSize("Maximum duration").x+2.f*ImGui::GetStyle().FramePadding.x;
        const float field=wouff::studio_input_action_width(region,action,ImGui::GetStyle().ItemSpacing.x);
        ImGui::SetNextItemWidth(std::min(field,260.f));
        const bool submitted=ImGui::InputText("##custom_race_minutes",&text,ImGuiInputTextFlags_CharsDecimal|ImGuiInputTextFlags_EnterReturnsTrue);
        const bool committed=submitted||ImGui::IsItemDeactivatedAfterEdit();
        editing=ImGui::IsItemActive();
        if(committed){
            if(const auto parsed=wouff::race_minutes_to_seconds(text)){
                g_requested_race_seconds.store(*parsed);
                status=*parsed==wouff::race_duration_max_seconds?"Maximum duration selected.":*parsed==60?"Duration set to 1 minute.":"Duration set to "+std::to_string(*parsed/60)+" minutes.";
            }else status="Enter a whole number. Previous setting kept.";
            const int accepted=g_requested_race_seconds.load();
            status_for=accepted;
            text=std::to_string(accepted>0?accepted/60:30);
            editing=false;
        }
        studio_next_button("Maximum duration");
        if(ImGui::Button("Maximum duration")){g_requested_race_seconds.store(wouff::race_duration_max_seconds);status_for=wouff::race_duration_max_seconds;status="Maximum duration selected.";}
        studio_status_row(status.empty()?"Whole minutes; out-of-range values are adjusted automatically.":status.c_str(),{"Whole minutes; out-of-range values are adjusted automatically.","Enter a whole number. Previous setting kept.","Maximum duration selected.","Duration set to 999999 minutes."});
    }
    static void draw_quick_race(const game_snapshot_t& snapshot,bool valid){
        const bool edit=valid&&snapshot.race_countdown_editable;
        const bool in_race=valid&&snapshot.race_height_mode;
        studio_card("Race duration","Race duration",ImVec4(.96f,.75f,.39f,1.f),ImGui::GetContentRegionAvail().x,[&]{
            const auto& style=ImGui::GetStyle();
            float min_button=0.f;
            for(const auto& preset:wouff::studio_race_presets)
                min_button=std::max(min_button,ImGui::CalcTextSize(preset.label).x+2.f*style.FramePadding.x+2.f);
            const float preset_width=4.f*std::max(100.f,min_button)+3.f*style.ItemSpacing.x;
            const float custom_width=260.f+ImGui::CalcTextSize("Maximum duration").x+2.f*style.FramePadding.x+style.ItemSpacing.x;
            float text_width=0.f;
            for(const char* line:{"Configured duration: 86400 sec race","Whole minutes; out-of-range values are adjusted automatically.",
                "Select Race in Training Solo or host a private Race lobby to change duration.","Race already started. Changes apply to the next Race.",
                "Native duration: 86400 s | Remaining: 1440:00","B-Hop profiles are local to each player."})
                text_width=std::max(text_width,ImGui::CalcTextSize(line).x+2.f);
            const auto group=wouff::make_studio_race_controls(ImGui::GetContentRegionAvail().x,preset_width,custom_width,text_width);
            ImGui::SetCursorPosX(ImGui::GetCursorPosX()+group.offset);
            ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,{0.f,0.f});
            constexpr auto flags=ImGuiTableFlags_SizingFixedFit|ImGuiTableFlags_NoPadOuterX|ImGuiTableFlags_NoSavedSettings;
            if(ImGui::BeginTable("##race_controls_center",1,flags,{group.width,0.f})){
            ImGui::TableSetupColumn("##controls",ImGuiTableColumnFlags_WidthFixed,group.width);
            ImGui::TableNextRow();ImGui::TableSetColumnIndex(0);
            ImGui::TextWrapped("Configured duration: %s",studio_race_duration().c_str());
            if(!edit)ImGui::BeginDisabled();
            const auto presets=wouff::make_studio_preset_grid(ImGui::GetContentRegionAvail().x,style.ItemSpacing.x,min_button);
            int index=0;
            for(const auto& preset:wouff::studio_race_presets){
                if(index++%presets.columns)ImGui::SameLine();
                const bool selected=g_requested_race_seconds.load()==preset.seconds||
                    (preset.seconds==0&&g_requested_race_seconds.load()==1800);
                if(selected)ImGui::PushStyleColor(ImGuiCol_Button,ImVec4(.40f,.31f,.66f,1.f));
                if(ImGui::Button(preset.label,{presets.card_width,34.f}))g_requested_race_seconds.store(preset.seconds);
                if(preset.seconds==0&&ImGui::IsItemHovered())ImGui::SetTooltip("Game default");
                if(selected)ImGui::PopStyleColor();
            }
            draw_race_custom_minutes();
            if(!edit)ImGui::EndDisabled();
            const int native_status=g_race_timer_status.load();
            const char* feedback=!edit?"Select Race in Training Solo or host a private Race lobby to change duration.":
                !in_race?"Configured for your next Race.":
                native_status==1&&g_requested_race_seconds.load()>=60&&g_current_race_seconds.load()==g_requested_race_seconds.load()?"Applied to the native Race countdown.":
                native_status==2?"Race already started. Changes apply to the next Race.":
                native_status<0?"Native countdown update failed.":"Waiting for the native Race countdown.";
            studio_status_row(feedback,{"Select Race in Training Solo or host a private Race lobby to change duration.","Configured for your next Race.","Applied to the native Race countdown.","Race already started. Changes apply to the next Race.","Native countdown update failed.","Waiting for the native Race countdown."});
            std::string native="No native Race active.";
            if(in_race){
                const int seconds=g_current_race_seconds.load();
                native="Native duration: "+std::to_string(seconds%60==0?seconds/60:seconds)+(seconds%60==0?" min":" s");
                const int remaining=g_race_remaining_seconds.load();
                if(snapshot.split_native_running&&remaining>=0){
                    char clock[64]{};std::snprintf(clock,sizeof(clock)," | Remaining: %d:%02d",remaining/60,remaining%60);native+=clock;
                }
            }
            studio_status_row(native.c_str(),{"No native Race active.","Native duration: 86400 s | Remaining: 1440:00"});
            const char* rules=!edit?"Race rules: lobby host":snapshot.race_countdown_training_solo?"Race rules: Training Solo":"Race rules: private host";
            studio_status_row(rules,{"Race rules: lobby host","Race rules: Training Solo","Race rules: private host"});
            if(ImGui::IsItemHovered()){
                ImGui::SetTooltip("Native authority: %s | Local controller: %s | Local pawn: %s\nActive player records: %d | GameState records: %d\nNo remote connections: %s",
                    snapshot.race_countdown_game_authority?"yes":"no",snapshot.race_countdown_local_controller?"yes":"no",snapshot.race_countdown_local_pawn?"yes":"no",
                    snapshot.active_player_states,snapshot.gamestate_player_states,snapshot.race_countdown_no_remote?"yes":"no");
            }
            ImGui::TextWrapped("B-Hop profiles are local to each player.");
            ImGui::EndTable();
            }
            ImGui::PopStyleVar();
        });
    }
    static void draw_enabled_hud_placement(){
        static int selected=-1;
        const auto enabled=wouff::hud_placement_groups(section_on(section_id::speedrun)&&g_speedrun_enabled.load()&&stream_to_game(wouff::stream_widget::timer),
            g_input_overlay_requested.load()&&stream_to_game(wouff::stream_widget::input),wouff::feature_registry::enabled(wouff::feature_id::coordinates_hud),
            g_race_height_enabled.load(),section_on(section_id::ghosts)&&g_ghost_race_cards.load(),
            section_on(section_id::ghosts)&&g_ghost_height_hud.load());
        const char* labels[]={"Timer","Input overlay","Coordinates","Height minimap","Ghost height cards","Ghost status"};
        wouff::hud_placement* placements[]={&timer_hud_placement,&input_hud_placement,&coordinates_hud_placement,&race_hud_placement,&ghost_cards_placement,&ghost_hud_placement};
        selected=wouff::hud_placement_selection(enabled,selected);
        ImGui::SeparatorText("HUD placement");
        ImGui::PushItemWidth(std::min(300.f,std::max(1.f,ImGui::GetContentRegionAvail().x-95.f)));
        const bool available=selected>=0;
        if(!available)ImGui::BeginDisabled();
        if(ImGui::BeginCombo("Overlay",available?labels[selected]:"No enabled HUDs")){
            for(int n=0;n<6;++n)if(enabled[static_cast<std::size_t>(n)]){
                if(ImGui::Selectable(labels[n],selected==n))selected=n;
                if(selected==n)ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        if(!available)ImGui::EndDisabled();
        ensure_hud_layout_loaded();
        wouff::hud_placement empty{};
        auto& placement=available?*placements[selected]:empty;
        bool changed=false,save_now=false;
        if(!available)ImGui::BeginDisabled();
        if(studio_toggle("Custom placement",placement.custom)){placement.custom=!placement.custom;changed=true;save_now=true;}
        if(!available)ImGui::EndDisabled();
        // Keep one common editor in a fixed footprint. Custom OFF does not
        // change its height or destroy the saved horizontal/vertical values.
        const bool coordinates_enabled=available&&placement.custom;
        ImGui::PushID(selected); // prevent an active drag carrying into another overlay
        ImGui::BeginDisabled(!coordinates_enabled);
        changed=ImGui::SliderInt("Horizontal",&placement.horizontal,0,100,"%d%%")||changed;
        save_now=ImGui::IsItemDeactivatedAfterEdit()||save_now;
        changed=ImGui::SliderInt("Vertical",&placement.vertical,0,100,"%d%%")||changed;
        save_now=ImGui::IsItemDeactivatedAfterEdit()||save_now;
        if(ImGui::Button("Reset default placement")){placement.custom=false;changed=true;save_now=true;}
        ImGui::EndDisabled();
        ImGui::PopID();
        ImGui::PopItemWidth();
        if(available&&changed)mark_hud_layout_dirty();
        if(available&&save_now&&g_hud_layout_dirty)flush_hud_layout(true);
        // A single status row, independent of the selected widget.
        const char* status=!available?"Enable a HUD to customize placement.":g_hud_layout_status.c_str();
        dashboard_profile_line({status,g_hud_layout_save_failed?"HUD save failed":"HUD layout status"},ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled),status);
        if(g_hud_layout_save_failed){if(ImGui::Button("Save HUD layout now"))flush_hud_layout(true);}
        else ImGui::Dummy({1.f,ImGui::GetFrameHeight()}); // reserve one retry slot; never shift debug controls
    }
    static void draw_quick_hud(){
        const auto grid=wouff::make_studio_grid(ImGui::GetContentRegionAvail().x,14.f);
        int index=0;
        const auto tile=[&](const char* title,const char* desc,bool value,auto setter){
            if(index++%grid.columns)ImGui::SameLine(0,14.f);
            studio_card(title,title,studio_feature_accent(value),grid.card_width,[&]{
                if(studio_toggle(desc,value))setter(!value);
            });
        };
        const auto stream_card=[&](wouff::stream_widget widget,const char* title,bool enabled,auto setter){
            if(index++%grid.columns)ImGui::SameLine(0,14.f);
            studio_card(title,title,studio_feature_accent(enabled),grid.card_width,[&]{
                const unsigned n=stream_slot(widget);
                auto& route=g_stream_routes[n];auto& bg=g_stream_backgrounds[n];
                int selected=enabled?static_cast<int>(route)+1:0;
                constexpr const char* destinations[]={"Off","In game","OBS only","Both"};
                ImGui::TextDisabled("Display");
                ImGui::SetNextItemWidth(-1);
                if(ImGui::Combo("##Display destination",&selected,destinations,4)){
                    if(selected){route=wouff::stream_route_from(selected-1);setter(true);g_stream_windows.reopen(widget);}
                    else setter(false);
                    g_stream_prefs_dirty=true;
                }
                const bool external=enabled&&wouff::stream_external_requested(route);
                ImGui::TextDisabled("Capture background");
                int selected_bg=static_cast<int>(bg);
                constexpr const char* backgrounds[]={"Dark","Green screen","Transparent (experimental)"};
                ImGui::BeginDisabled(!external);ImGui::SetNextItemWidth(-1);
                if(ImGui::Combo("##Capture background",&selected_bg,backgrounds,3)){
                    bg=wouff::stream_background_from(selected_bg);g_stream_prefs_dirty=true;
                }
                if(ImGui::Button("Open / reopen capture window"))g_stream_windows.reopen(widget);
                ImGui::EndDisabled();
                const char* state=!external?"Desktop window off":g_stream_windows.failed(widget)?"Unavailable; HUD shown in game":
                    g_stream_windows.closed(widget)?"Closed; HUD shown in game":g_stream_windows.ready(widget)?"Capture window ready":"Opening capture window...";
                ImGui::TextWrapped("%s",state);
            });
        };
        stream_card(wouff::stream_widget::timer,"Timer",g_speedrun_enabled.load(),[](bool v){g_speedrun_enabled.store(v);});
        stream_card(wouff::stream_widget::input,"Input overlay",g_input_overlay_requested.load(),[](bool v){
            g_input_overlay_requested.store(v);g_input_wheel_up_until.store(0);g_input_wheel_down_until.store(0);g_mouse_raw_x.store(0);g_mouse_raw_y.store(0);g_mouse_raw_last.store(0);
        });
        ImGui::NewLine();
        index=0;
        tile("Coordinates","Show player coordinates",wouff::feature_registry::enabled(wouff::feature_id::coordinates_hud),[](bool v){wouff::feature_registry::set(wouff::feature_id::coordinates_hud,v);});
        ImGui::BeginDisabled(!g_race_dev_channel.load());
        tile("Height minimap",g_race_dev_channel.load()?"Show Race height":"Dev only",g_race_dev_channel.load()&&g_race_height_enabled.load(),[](bool v){g_race_height_enabled.store(v);});
        ImGui::EndDisabled();
        tile("Ghost height cards","Compare ghost height",g_ghost_race_cards.load(),[](bool v){g_ghost_race_cards.store(v);});
        tile("Ghost status","Show ghost session status",g_ghost_height_hud.load(),[](bool v){g_ghost_height_hud.store(v);});
        ImGui::TextWrapped("Drag any in-game overlay while the mod menu is open. Positions save automatically.");
        ImGui::TextWrapped("OBS only hides a HUD in game. In OBS, add Window Capture and select Wouff Together - Timer and Splits or Wouff Together - Input Overlay. Use the Windows 10 capture method for covered windows; do not minimize them. Resize/move the desktop window normally. Green screen works with an OBS Chroma Key filter; transparent desktop capture depends on the capture method.");
    }

	void gui::dx_on_tick()
	{
        poll_profile_restart();
		if (!g_lua_manager)
		{
			return;
		}

		g_lua_manager->process_file_watcher_queue();

		push_theme_colors();
		g_lua_manager->always_draw_independent_gui();

		if (!m_onboarded->ref<bool>())
		{
			static bool onboarding_open = false;
			if (!onboarding_open)
			{
				toggle(true);
				ImGui::OpenPopup("w0uFF Together — First launch");
				onboarding_open = true;
			}

			const auto window_size = ImVec2{600, 400};
			ImGui::SetNextWindowSize(window_size, ImGuiCond_Always);

			RECT rect;
			ImVec2 window_position = ImVec2(640, 360);
			if (GetWindowRect(g_renderer->m_window_handle, &rect))
			{
				float width     = rect.right - rect.left;
				float height    = rect.bottom - rect.top;
				window_position = ImVec2{(width - window_size.x) / 2, (height - window_size.y) / 2};
			}
			ImGui::SetNextWindowPos(window_position, ImGuiCond_Always);

			if (ImGui::BeginPopupModal("w0uFF Together — First launch"))
			{
				draw_menu_shortcuts();

				ImGui::TextWrapped("Welcome to w0uFF Together. Choose a category to configure your run. Enable Fly or Teleport only when you need them.");
                ImGui::TextWrapped("Advanced settings are available inside each category.");

				if (ImGui::Button("Enter Studio"))
				{
					m_onboarded->ref<bool>() = true;
					cancel_menu_capture();
					save_pref();
					ImGui::CloseCurrentPopup();
				}

				ImGui::EndPopup();
			}
		}

		// ===== 渲染线程只消费游戏主线程快照，不再直接解引用 UE 对象（联机崩溃修复）=====
		// 游戏对象遍历 / SetFlyMode / 传送 / 自由视角全部挪到主线程 snapshot_on_game_thread() 执行
		static game_snapshot_t s_snap{};
		    static bool s_snap_valid = false;
        static bool checkpoint_browser_open=false;
        wouff::audit_scope maintenance_audit(wouff::audit_stage::render_maintenance);
		if (snapshot_try_read(&s_snap))
		{
			s_snap_valid = true;
		}

        static uint64_t discord_last_poll=0;
        static int discord_last_choice=-2;
        const auto discord_now=::GetTickCount64();
        const int discord_choice=g_discord_choice.load();
        if(discord_now-discord_last_poll>=200||discord_choice!=discord_last_choice){
            discord_last_poll=discord_now;discord_last_choice=discord_choice;
            std::optional<wouff::discord_activity> a;
            if(discord_choice==1&&s_snap_valid&&s_snap.discord.sampled_ms&&discord_now>=s_snap.discord.sampled_ms&&discord_now-s_snap.discord.sampled_ms<=5000&&s_snap.discord.details[0]){
                a=wouff::discord_activity{s_snap.discord.details,s_snap.discord.state,s_snap.discord.start,s_snap.discord.end};
            }
            g_discord_presence.publish(discord_choice==1,std::move(a));
        }
        ensure_hud_layout_loaded();
        if(menu_shortcuts_ready()){
            static bool checked_new_secondary=false;
            if(!checked_new_secondary){
                checked_new_secondary=true;
                if(g_gui_toggle.get_vk_value()==VK_F1&&g_gui_toggle_secondary.get_vk_value()==VK_F1){
                    g_gui_toggle_secondary.set_vk_value(VK_INSERT);hotkey::save_hotkeys_if_needed();
                }
            }
        }
        if(g_timer_keys_migration_pending&&mod_profile_hotkeys_ready()){
            if(g_split_action_hotkey.get_vk_value()==VK_F9)g_split_action_hotkey.set_vk_value(VK_PRIOR);
            if(g_split_reset_hotkey.get_vk_value()==VK_F10)g_split_reset_hotkey.set_vk_value(VK_NEXT);
            normalize_timer_modifier_keys();hotkey::save_hotkeys();
            m_table.insert_or_assign("timer_hotkeys_paged_v2",true);save_pref();g_timer_keys_migration_pending=false;
        }
        ensure_mod_profiles_loaded();
        if(const auto open=load_global_json()){
            m_is_open_at_startup->ref<bool>()=*open;
            m_table.insert_or_assign("discord_presence_choice",g_discord_choice.load());
            save_pref();
            if(m_onboarded->ref<bool>())toggle(*open);
        }
        flush_global_json(m_is_open_at_startup->ref<bool>());
        flush_current_settings_json();
        flush_hud_layout();poll_ghost_export();poll_ghost_import();process_split_autosave();poll_split_export();poll_split_import(s_snap_valid?&s_snap:nullptr);
        if(g_mod_profile_applied=="Default"&&(
            m_table["wouff_splits_path"].value_or(std::string{})!=g_split_source.path||
            m_table["wouff_splits_map"].value_or(std::string{"L_Game02"})!=g_split_source.map||
            m_table["wouff_splits_match_legacy"].value_or(false)!=g_split_source.match_legacy||
            m_table["wouff_splits_match_corporate"].value_or(true)!=g_split_source.match_corporate)){
            m_table.insert_or_assign("wouff_splits_path",g_split_source.path);
            m_table.insert_or_assign("wouff_splits_map",g_split_source.map);
            m_table.insert_or_assign("wouff_splits_match_legacy",g_split_source.match_legacy);
            m_table.insert_or_assign("wouff_splits_match_corporate",g_split_source.match_corporate);save_pref();
        }
        if(g_mod_profile_applied=="Default"&&m_table["wouff_autosplit_enabled"].value_or(true)!=g_speedrun_autosplit_enabled.load()){
            m_table.insert_or_assign("wouff_autosplit_enabled",g_speedrun_autosplit_enabled.load());save_pref();
        }
        if(g_mod_profile_applied=="Default"&&(m_table["wouff_timing_rta"].value_or(true)!=g_speedrun_timing_rta.load()||m_table["wouff_save_both_timing_methods"].value_or(true)!=g_save_both_timing_methods.load())){
            m_table.insert_or_assign("wouff_timing_rta",g_speedrun_timing_rta.load());
            m_table.insert_or_assign("wouff_save_both_timing_methods",g_save_both_timing_methods.load());save_pref();
        }
        if(m_table["wouff_splits_auto_save"].value_or(true)!=g_split_auto_save){
            m_table.insert_or_assign("wouff_splits_auto_save",g_split_auto_save);save_pref();
        }
        if(s_snap_valid){
            save_completed_ghost(s_snap.ghost_status.completion);
            if(!master_runtime_suspended()){
                restore_ghost_profile_choices(s_snap);
                process_ghost_library_edits(s_snap);
                if(section_on(section_id::ghosts)){process_ghost_trash(s_snap);process_ghost_auto_cleanup(s_snap);}
            }
            static uint64_t restaged_completion=0;
            const auto completion=s_snap.ghost_status.completion;
            if(section_on(section_id::ghosts)&&completion&&restaged_completion!=completion&&g_ghost_auto_play_enabled.load()&&!g_ghost_native_live.load()&&
                (s_snap.ghost_status.state==wouff::ghost_state::saved||s_snap.ghost_status.state==wouff::ghost_state::saved_prefix||s_snap.ghost_status.state==wouff::ghost_state::stopped)){
                restaged_completion=completion;
                // Manual mode pins the chosen file(s); automatic mode re-ranks after saving.
                if(!prepare_ghost_bank(s_snap,g_ghost_auto_record_enabled.load()))g_ghost_session.replace_bank({},true);
            }
        }

        maintenance_audit.finish();
        // Named cut presets: reliable only after the player captures coordinates.
        // This initialization runs even when the ImGui window is closed.
        static auto practice_file_path = g_file_manager.get_project_file("./practice_checkpoints.json").get_path();
        static auto practice_cuts = wouff::make_practice_catalog();
        static int selected_practice_cut = 0;
        static bool practice_initialized = false;
        static bool practice_save_error = false;
        static bool practice_load_error = false;
        if (!practice_initialized)
        {
            practice_initialized = true;
            if (std::filesystem::exists(practice_file_path))
                practice_load_error = !load_practice_checkpoints(practice_file_path, practice_cuts);
            else
                practice_save_error = !save_practice_checkpoints(practice_file_path, practice_cuts);
        }
        if (g_repeat_checkpoint_request.exchange(false) &&
            wouff::feature_registry::enabled(wouff::feature_id::teleport) &&
            s_snap_valid && s_snap.pawn_valid)
        {
            const auto& selected = practice_cuts[static_cast<std::size_t>(selected_practice_cut)];
            if (selected.position)
            {
                const auto& p = *selected.position;
                request_teleport(SDK::FVector{p.x, p.y, p.z});
            }
        }

		// w0uFF: no keybd_event / automatic bunny hop, preserving native jump inputs.

		// debug 绘制：hitbox 框线 / debug 球 / 脚底位置（全部来自快照 POD）
		if (s_snap_valid && wouff::feature_registry::enabled(wouff::feature_id::hitbox_debug))
		{
			auto draw_list = ImGui::GetBackgroundDrawList();

			if (g_draw_hitbox_proximity_based)
			{
				for (int ai = 0; ai < s_snap.actor_count; ai++)
				{
					const auto& a = s_snap.actors[ai];
					for (int li = 0; li < a.line_count; li++)
					{
						draw_list->AddLine({(float)a.lines[li].a.X, (float)a.lines[li].a.Y},
						                   {(float)a.lines[li].b.X, (float)a.lines[li].b.Y},
						                   IM_COL32(255, 255, 255, 255),
						                   2);
					}
				}
			}

			if (g_draw_g_pawn_hitbox && s_snap.sphere_center_on_screen && s_snap.sphere_pixel_radius > 0)
			{
				draw_list->AddText(ImVec2(ImGui::GetIO().DisplaySize.x / 2.0f, ImGui::GetIO().DisplaySize.y * 0.075f),
				                   s_snap.inside_sphere ? IM_COL32(0, 255, 0, 255) : IM_COL32(255, 0, 0, 255),
				                   s_snap.inside_sphere ? "Is Inside Sphere" : "Is Outside Sphere");
				draw_list->AddCircle({(float)s_snap.sphere_center_screen.X, (float)s_snap.sphere_center_screen.Y},
				                     s_snap.sphere_pixel_radius,
				                     g_draw_pawn_sphere_hitbox_color_final);
			}

			if (g_draw_g_pawn_foot_pos && s_snap.foot_on_screen)
			{
				draw_list->AddCircleFilled({(float)s_snap.foot_screen.X, (float)s_snap.foot_screen.Y},
				                           3.5f,
				                           IM_COL32(255, 255, 255, 255));
			}
		}


		// New w0uFF Together module: no SDK object dereferences on the render thread.

		if (m_is_open)
		{
            ImGui::SetMouseCursor(g_gui->m_mouse_cursor);

            if (true)
            {
                const auto display=ImGui::GetIO().DisplaySize;
                // Respect the actual viewport even on a small display; the
                // minimum never exceeds it, and layout wraps instead of clipping.
                const ImVec2 available{std::max(1.f,display.x-20.f),std::max(1.f,display.y-20.f)};
                ImGui::SetNextWindowSizeConstraints({std::min(340.f,available.x),std::min(240.f,available.y)},available);
                ImGui::SetNextWindowSize(ImVec2(std::min(1180.f,std::max(1.f,display.x-40.f)),
                    std::min(760.f,std::max(1.f,display.y-40.f))), ImGuiCond_FirstUseEver);
                if (ImGui::Begin("w0uFF Together  |  Practice Studio##wouff_main", nullptr, ImGuiWindowFlags_NoCollapse|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse))
                {
                    static wouff::studio_navigation studio;
                    draw_studio_header(studio,s_snap_valid&&s_snap.pawn_valid);
                    using P=wouff::studio_page;
                    if(studio.page!=P::profiles&&m_onboarded->ref<bool>())cancel_menu_capture();
                    ImGui::PushID(static_cast<int>(studio.page));
                    // The single Studio scroll region fills the menu. Only compact control groups center within their own cards.
                    if(ImGui::BeginChild("##studio_content",ImVec2(0,0),false)){
                    if(studio.page==P::dashboard){
                        draw_studio_dashboard(studio,s_snap,s_snap_valid,checkpoint_browser_open);
                    }else if(studio.page==P::race&&!g_race_dev_channel.load()){
                        studio_heading("Race");
                        ImGui::TextWrapped("Race mods are temporarily available only on Dev while performance and multiplayer issues are investigated. Native Race remains available.");
                        if(installed_profile_info().race_pak)ImGui::TextWrapped("A Race PAK is still installed. Restart through the updated launcher or remove the approved Race PAK with your own tool before launching again.");
                    }else if(const auto section=dashboard_section(studio.page);section&&!section_on(*section)){
                        studio_heading(studio_page_name(studio.page));
                        ImGui::TextWrapped("This section is paused for this session. Resume it to edit its settings.");
                        const auto reason=section_permission_snapshot(*section);
                        const bool waiting=g_section_request.load()!=0;
                        const bool can_resume=reason==wouff::session_master_block::none;
                        ImGui::BeginDisabled(waiting||!can_resume||g_master_mode.load()!=0);
                        if(ImGui::Button(waiting?"Resuming...###resume_section":"Resume section###resume_section")){
                            g_section_rejected.store(0);
                            if(*section==section_id::hud)wouff::session_sections::set_enabled(*section,true);
                            else{int expected=0;g_section_request.compare_exchange_strong(expected,static_cast<int>(*section)+1);}
                        }
                        ImGui::EndDisabled();
                        if(!can_resume)ImGui::TextWrapped("%s",section_block_text(*section,reason));
                        else if(s_snap.split_native_running&&(*section==section_id::ghosts||*section==section_id::speedrun))ImGui::TextWrapped("Automatic recording or timing starts on the next run.");
                        else if(s_snap.split_native_running&&*section==section_id::race)ImGui::TextWrapped("Current Race duration stays unchanged.");
                        if(*section==section_id::race)ImGui::TextWrapped("To disable loaded Race/B-Hop PAKs, turn them off in the launcher and restart. Keep the Wouff Together DLL on to use this menu.");
                    }else{
                    studio_heading(studio_page_name(studio.page));
                    switch(studio.page){
                        case P::training:draw_quick_training(s_snap,s_snap_valid,checkpoint_browser_open);break;
                        case P::race:draw_quick_race(s_snap,s_snap_valid);break;
                        case P::ghosts:draw_ghost_controls(s_snap,studio);break;
                        case P::ghost_library:draw_ghost_controls(s_snap,studio,true);break;
                        case P::speedrun:draw_speedrun_controls(s_snap,g_gui_toggle.get_vk_value(),g_renderer->m_window_handle);break;
                        case P::hud:draw_quick_hud();break;
                        case P::leaderboards:draw_leaderboards_page();break;
                        case P::profiles:{
                            const ImVec4 settings_accent(.96f,.75f,.39f,1.f);
                            // First visible Settings card, not hidden under Advanced diagnostics.
                            studio_card("Menu shortcuts","Menu shortcuts",settings_accent,ImGui::GetContentRegionAvail().x,[&]{
                                if(m_onboarded->ref<bool>()){
                                    bool startup=m_is_open_at_startup->ref<bool>();
                                    draw_menu_shortcuts(&startup);
                                    if(startup!=m_is_open_at_startup->ref<bool>()){
                                        m_is_open_at_startup->ref<bool>()=startup;save_pref();
                                    }
                                }
                            });
                            ImGui::Spacing();
                            studio_card("B-Hop profile","B-Hop profile",settings_accent,ImGui::GetContentRegionAvail().x,[]{draw_bhop_settings();});
                            ImGui::Spacing();
                            studio_stacked_pair([&]{
                                return studio_card("Profiles","Profiles",settings_accent,ImGui::GetContentRegionAvail().x,[&]{draw_mod_profiles();});
                            },[&]{
                                // Feature state uses the same green ON / purple OFF accent as other cards.
                                studio_card("Full map reload","Full map reload",studio_feature_accent(native_full_reset::behavior()!=0),ImGui::GetContentRegionAvail().x,[]{native_full_reset::draw_settings();});
                                ImGui::Spacing();
                                bool share=g_discord_choice.load()==1;
                                return studio_card("Discord Rich Presence","Discord Rich Presence",studio_feature_accent(share),ImGui::GetContentRegionAvail().x,[&]{
                                    if(studio_toggle("Enable Rich Presence",share)){
                                        share=!share;g_discord_choice.store(share?1:0);
                                        m_table.insert_or_assign("discord_presence_choice",share?1:0);save_pref();
                                        if(!share)g_discord_presence.publish(false,{});
                                    }
                                    const auto connection=g_discord_presence.status();
                                    studio_status_row(!share?"Off":connection==2?"Activity acknowledged by Discord":connection==3?"Discord unavailable; retrying":"Waiting for Discord",{"Off","Activity acknowledged by Discord","Discord unavailable; retrying","Waiting for Discord"});
                                });
                            });
                            ImGui::Spacing();
                            studio_stacked_pair([&]{return studio_card("Startup","Startup",studio_feature_accent(startup_intro_state().enabled.value_or(false)),ImGui::GetContentRegionAvail().x,[]{draw_startup_intro_settings();});},
                                [&]{return studio_card("External links","External links",settings_accent,ImGui::GetContentRegionAvail().x,[]{draw_external_link_settings();});});
                            break;
                        }
                        default:break;
                    }
                    if(studio.page!=P::race&&studio.page!=P::ghosts&&studio.page!=P::ghost_library&&studio.page!=P::speedrun&&studio.page!=P::leaderboards&&ImGui::CollapsingHeader("Advanced settings")){
                    ImGui::PushID("advanced_details");
                    int selected_tab=wouff::studio_advanced_tab(studio.page);
                    static int training_detail=0;
                    if(studio.page==P::training){
                        const char* labels[]={"Cuts & saved positions","Character logs"};
                        training_detail=std::clamp(training_detail,0,1);
                        ImGui::Combo("Tools",&training_detail,labels,2);
                        const int tabs[]={0,4};selected_tab=tabs[training_detail];
                    }
                    const auto tick_calls = g_tick_calls.load(std::memory_order_relaxed);
                    if (selected_tab==4)
                    {
                        ImGui::TextColored(ImVec4(.78f,.55f,1.f,1.f), "CHARACTER TELEMETRY");
                        ImGui::TextWrapped("Record local physics directly to CSV in the background. Arm before a run or start a manual calibration capture.");
                        static std::string csv_status;
                        static std::string last_csv_path;
                        static std::filesystem::path last_csv_file;
                        const auto completed=g_character_telemetry.completed_path();
                        if(!completed.empty()&&completed!=last_csv_file){
                            const auto utf8=completed.u8string();
                            last_csv_path=std::string(utf8.begin(),utf8.end());last_csv_file=completed;
                            csv_status="Saved: "+last_csv_path;
                        }
                        if(!g_character_telemetry.running()&&!g_character_telemetry.finalizing()){
                            ImGui::Checkbox("Detailed physics (recommended)",&g_character_detailed_capture);
                            const auto begin_capture=[&](bool next_run){
                                try{
                                    auto fname=std::format("./character_telemetry_{}.csv",std::chrono::system_clock::now().time_since_epoch().count());
                                    auto path=g_file_manager.get_project_file(fname.c_str()).get_path();
                                    g_character_calibration_enabled.store(g_character_detailed_capture);
                                    g_character_capture_state.store(next_run?1:0);
                                    if(g_character_telemetry.start(path))csv_status=next_run?"Armed for next native run.":"Recording local physics.";
                                    else csv_status="Capture could not start.";
                                }catch(...){csv_status="Capture setup failed.";}
                            };
                            if(ImGui::Button("Start recording"))begin_capture(false);
                            ImGui::SameLine();
                            if(ImGui::Button("Record next run"))begin_capture(true);
                        }else if(g_character_telemetry.running()){
                            if(ImGui::Button("Stop recording")){g_character_telemetry.stop();csv_status="Finalizing CSV...";}
                            ImGui::SameLine();
                            const auto mode=g_character_capture_state.load();
                            ImGui::TextDisabled(mode==1?"Waiting for idle game":mode==2?"Armed - waiting for native start":
                                g_character_calibration_enabled.load()?"Detailed recording":"Basic recording");
                        }else ImGui::TextDisabled("Finalizing CSV in background...");
                        ImGui::Text("Samples: %zu",g_character_telemetry.size());
                        ImGui::Text("Dropped: %llu",static_cast<unsigned long long>(g_character_telemetry.dropped()));
                        if(g_character_telemetry.failed())ImGui::TextColored(ImVec4(1,.5f,.4f,1),"Disk write failed; capture incomplete. A partial CSV may remain.");
                        if(g_character_telemetry.dropped())ImGui::TextColored(ImVec4(1,.7f,.4f,1),"Some samples were missed; gaps are reported, not reconstructed.");
                        ImGui::TextDisabled("Automatically exported when stopped. No fixed 120,000-sample limit.");
                        if(!last_csv_path.empty()){
                            if(ImGui::Button("Show CSV in Explorer")){
                                try{
                                    wchar_t windows[4096]{};auto n=::GetWindowsDirectoryW(windows,4096);
                                    if(!n||n>=4096)throw std::runtime_error("Windows path unavailable");
                                    const auto explorer=std::filesystem::path(windows)/L"explorer.exe";
                                    std::wstring command=L"\""+explorer.wstring()+L"\" /select,\""+last_csv_file.wstring()+L"\"";
                                    STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
                                    if(!::CreateProcessW(explorer.c_str(),command.data(),nullptr,nullptr,FALSE,0,nullptr,nullptr,&si,&pi))throw std::runtime_error("Explorer unavailable");
                                    ::CloseHandle(pi.hThread);::CloseHandle(pi.hProcess);
                                }catch(...){csv_status="Could not open Explorer; copy the CSV path instead.";}
                            }
                            ImGui::SameLine();
                            if(ImGui::Button("Copy latest CSV path"))ImGui::SetClipboardText(last_csv_path.c_str());
                            if(ImGui::Button("Copy CSV content")){
                                try{
                                    constexpr std::uintmax_t clipboard_limit=512*1024;
                                    if(!hud_regular_file(last_csv_file)||std::filesystem::file_size(last_csv_file)>clipboard_limit){
                                        csv_status="Capture too large for chat clipboard; attach the full CSV instead.";
                                    }else{
                                        std::ifstream input(last_csv_file,std::ios::binary);
                                        std::string csv((std::istreambuf_iterator<char>(input)),std::istreambuf_iterator<char>());
                                        if(input.bad()||csv.empty()||csv.size()>clipboard_limit)csv_status="CSV content could not be copied.";
                                        else{ImGui::SetClipboardText(csv.c_str());csv_status="CSV content copied to clipboard.";}
                                    }
                                }catch(...){csv_status="CSV clipboard unavailable; attach the exported file.";}
                            }
                        }
                        ImGui::TextWrapped("%s",csv_status.c_str());
                        ImGui::TextDisabled("Frame samples are not a complete substep/ProcessEvent trace.");
                    }
                    else if (selected_tab==3)
                    {
                        ImGui::TextColored(ImVec4(.78f,.55f,1.f,1.f), "MODULE SETTINGS");
                        ImGui::SeparatorText("Discord Rich Presence");
                        const bool share_discord=g_discord_choice.load()==1;
                        ImGui::TextDisabled("%s",!share_discord?"Off":g_discord_presence.status()==2?"Activity acknowledged by Discord":g_discord_presence.status()==3?"Discord rejected/unavailable; retrying":"Waiting for Discord");
                        ImGui::TextWrapped("Enabled by default. Shares map, mode, player count, height, run peak, time and training status through the local Discord client. Turn off Rich Presence in Settings if you hide the game in Discord. No names, account IDs or lobby details.");
                        ImGui::SeparatorText("Startup launcher");
                        draw_show_launcher_setting();
                        // Wrap diagnostic readouts and acknowledge clipboard commands.
                        const auto disabled_wrap=[](const char* format,auto... args){
                            ImGui::PushStyleColor(ImGuiCol_Text,ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                            ImGui::TextWrapped(format,args...);
                            ImGui::PopStyleColor();
                        };
                        static int diagnostic_copied=0;
                        ImGui::SeparatorText("Frame pacing diagnostics");
                        const auto perf_row=[&](const char* title,const wouff::perf_metrics& m){
                            if(!m.count.load()){disabled_wrap("%s: collecting...",title);return;}
                            ImGui::TextWrapped("%s: mean %.2f ms | p95 %.2f | p99 %.2f | peak %.2f",
                                title,m.mean_us.load()/1000.,m.p95_us.load()/1000.,m.p99_us.load()/1000.,m.max_us.load()/1000.);
                        };
                        perf_row("Present interval",wouff::present_perf);perf_row("HUD CPU",wouff::overlay_perf);perf_row("Game snapshot CPU",wouff::snapshot_perf);
                        disabled_wrap("Skipped stale reads: %llu | GPU busy: %llu | Empty HUD: %llu | Nested Present: %llu",
                            static_cast<unsigned long long>(wouff::stale_snapshot_reads.load()),
                            static_cast<unsigned long long>(wouff::busy_overlay_frames.load()),
                            static_cast<unsigned long long>(wouff::empty_overlay_frames.load()),
                            static_cast<unsigned long long>(wouff::nested_present_calls.load()));
                        disabled_wrap("Input sample age: %llu ms | stale frames: %llu | mailbox misses: %llu",
                            static_cast<unsigned long long>(g_input_sample_age.load()),
                            static_cast<unsigned long long>(g_input_stale_frames.load()),
                            static_cast<unsigned long long>(g_input_mailbox_misses.load()));
                        if(ImGui::Button("Copy frame pacing diagnostics")){
                            char report[768]{};
                            std::snprintf(report,sizeof(report),"Present mean %.2f ms p95 %.2f p99 %.2f peak %.2f; HUD CPU mean %.2f p95 %.2f peak %.2f; Snapshot CPU mean %.2f p95 %.2f peak %.2f; stale %llu busy %llu empty %llu nested %llu; Input sample age %llu ms stale frames %llu mailbox misses %llu",
                                wouff::present_perf.mean_us.load()/1000.,wouff::present_perf.p95_us.load()/1000.,wouff::present_perf.p99_us.load()/1000.,wouff::present_perf.max_us.load()/1000.,
                                wouff::overlay_perf.mean_us.load()/1000.,wouff::overlay_perf.p95_us.load()/1000.,wouff::overlay_perf.max_us.load()/1000.,
                                wouff::snapshot_perf.mean_us.load()/1000.,wouff::snapshot_perf.p95_us.load()/1000.,wouff::snapshot_perf.max_us.load()/1000.,
                                static_cast<unsigned long long>(wouff::stale_snapshot_reads.load()),static_cast<unsigned long long>(wouff::busy_overlay_frames.load()),
                                static_cast<unsigned long long>(wouff::empty_overlay_frames.load()),static_cast<unsigned long long>(wouff::nested_present_calls.load()),
                                static_cast<unsigned long long>(g_input_sample_age.load()),static_cast<unsigned long long>(g_input_stale_frames.load()),
                                static_cast<unsigned long long>(g_input_mailbox_misses.load()));
                            ImGui::SetClipboardText(report);diagnostic_copied=1;
                        }
                        if(diagnostic_copied==1)disabled_wrap("Frame pacing copy requested.");
                        disabled_wrap("Last 144 samples. CPU timings exclude GPU execution.");
                        if(ImGui::Button(wouff::perf_audit.running()?"Audit running...###subsystem_audit":"Record 10-second performance audit###subsystem_audit")&&!wouff::perf_audit.running())
                            wouff::perf_audit.begin(::GetTickCount64());
                        disabled_wrap("Close this menu within 2 seconds. Play normally for 10 seconds, then reopen diagnostics.");
                        if(wouff::perf_audit.running())disabled_wrap(wouff::perf_audit.collecting()?"Collecting in-game CPU stage timings...":"Waiting for menu closure...");
                        else if(wouff::perf_audit.generation()){
                            std::ostringstream audit_report;
                            audit_report<<"Wouff Together "<<wouff_display_build<<" | 10-second subsystem CPU audit (not GPU)\n";
                            const auto present=wouff::perf_audit.get(wouff::audit_stage::present_interval);
                            if(present.calls&&present.total_us)audit_report<<"Measured mean FPS "<<1000000.0*present.calls/present.total_us<<"\n";
                            for(unsigned i=0;i<static_cast<unsigned>(wouff::audit_stage::count);++i){
                                const auto row=wouff::perf_audit.get(static_cast<wouff::audit_stage>(i));
                                const double mean=row.calls?static_cast<double>(row.total_us)/row.calls:0.;
                                audit_report<<wouff::audit_stage_names[i]<<": "<<row.calls<<" calls, mean "<<mean<<" us, peak "<<row.peak_us<<" us, total "<<row.total_us/1000.<<" ms\n";
                            }
                            if(ImGui::Button("Copy subsystem audit")){const auto report=audit_report.str();ImGui::SetClipboardText(report.c_str());}
                        }
                        ImGui::SeparatorText("Native teleport diagnostic");
                        static int native_tp_trace_copy=0;static bool native_tp_trace_armed=false;
                        if(ImGui::Button("Start native TP trace")){native_full_reset::arm_native_rescue_trace();native_tp_trace_copy=0;native_tp_trace_armed=true;}
                        studio_next_button("Copy TP trace");
                        if(ImGui::Button("Copy TP trace")){
                            try{
                                const auto report=native_full_reset::native_rescue_trace_report();
                                ImGui::SetClipboardText(report.c_str());
                                const auto* copied=ImGui::GetClipboardText();native_tp_trace_copy=copied&&report==copied?1:2;
                            }catch(...){native_tp_trace_copy=2;}
                        }
                        ImGui::TextWrapped("Start, close the mod menu, use one native Teleport command, then return and copy. Local event flags only; 45 seconds max.");
                        const auto trace_count=native_full_reset::native_rescue_trace_size();
                        const std::string tp_trace_status=native_tp_trace_copy==1?"Trace copied.":native_tp_trace_copy==2?"Trace copy failed.":
                            native_full_reset::native_rescue_trace_running()?"Capturing ("+std::to_string(trace_count)+" events)":native_tp_trace_armed?"Trace ready ("+std::to_string(trace_count)+" events)":"Ready to capture.";
                        studio_status_row(tp_trace_status.c_str(),{"Ready to capture.","Capturing (96 events)","Trace ready (96 events)","Trace copied.","Trace copy failed."},
                            native_tp_trace_copy==2?ImVec4(1.f,.55f,.42f,1.f):ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                        ImGui::SeparatorText("Runtime diagnostics");
                        DWORD console_pids[2]{};
                        const HWND diagnostic_console=::GetConsoleWindow();
                        if(diagnostic_console&&::GetConsoleProcessList(console_pids,2)==1&&console_pids[0]==::GetCurrentProcessId()){
                            bool visible=::IsWindowVisible(diagnostic_console)!=FALSE;
                            if(ImGui::Checkbox("Show diagnostic console",&visible))::ShowWindow(diagnostic_console,visible?SW_SHOW:SW_HIDE);
                        }
                        if(ImGui::Button("Copy log file path")){
                            const auto path=g_file_manager.get_project_file("./LogOutput.log").get_path().string();
                            ImGui::SetClipboardText(path.c_str());diagnostic_copied=2;
                        }

                        if(diagnostic_copied==2)disabled_wrap("Log path copy requested.");
                        if(ImGui::Button("Copy loaded build diagnostics")){
                            const auto report=build_support_report(s_snap,s_snap_valid);
                            ImGui::SetClipboardText(report.c_str());diagnostic_copied=3;
                        }
                        if(diagnostic_copied==3)disabled_wrap("Build diagnostics copy requested.");
                        disabled_wrap("Copy only when you want to share these local details.");
                        if(ImGui::TreeNode("Local chain state (read-only)")){
                            const auto& chain=s_snap.chain;
                            if(!s_snap_valid||!chain.available)disabled_wrap("No local gameplay chain snapshot.");
                            else{
                                ImGui::TextWrapped("Authority (local / game): %s / %s",chain.local_authority?"yes":"no",chain.game_authority?"yes":"no");
                                ImGui::TextWrapped("Flags: game attached %s | pawn Chained %s",chain.game_attached_flag?"yes":"no",chain.pawn_chained_flag?"yes":"no");
                                auto row=[&](const char* name,const wouff::chain_reference_counts& counts){
                                    if(counts.valid)ImGui::TextWrapped("%s: %d refs | %d null | %d repeated | %d self",name,counts.count,counts.nulls,counts.duplicates,counts.self_refs);
                                    else disabled_wrap("%s: unavailable / out of bounds",name);
                                };
                                row("Initial attached",chain.initial);row("Replicated attached",chain.replicated);
                                row("Connected chain",chain.connected);
                                ImGui::TextWrapped("Chain locations: %d",chain.replicated_locations);
                                disabled_wrap("Reference counts and flags are not physical constraint validation.");
                            }
                            ImGui::TreePop();
                        }

                        ImGui::TextWrapped("Unreal tick callbacks: %llu", static_cast<unsigned long long>(tick_calls));
                        ImGui::TextWrapped("Snapshot read failures: %llu", static_cast<unsigned long long>(g_snapshot_faults.load(std::memory_order_relaxed)));
                        ImGui::TextWrapped("Local resolver exceptions: %llu", static_cast<unsigned long long>(g_resolver_faults.load(std::memory_order_relaxed)));
                        // All counters are read on the render thread through atomics.
                        disabled_wrap("Controller route failures (total / last SEH code)");
                        static const char* controller_names[] = {"LocalPlayers", "GameplayStatics", "LocalActor"};
                        for (int route = 0; route < 3; ++route)
                            ImGui::TextWrapped("C%d %s: %llu / 0x%08lX",
                                route + 1, controller_names[route],
                                static_cast<unsigned long long>(g_controller_route_faults[route].load(std::memory_order_relaxed)),
                                g_controller_route_codes[route].load(std::memory_order_relaxed));
                        disabled_wrap("Pawn route failures (total / last SEH code)");
                        static const char* pawn_names[] = {"Pawn", "K2_GetPawn", "GetPlayerPawn", "GetPlayerCharacter", "LocalActor"};
                        for (int route = 0; route < 5; ++route)
                            ImGui::TextWrapped("P%d %s: %llu / 0x%08lX",
                                route + 1, pawn_names[route],
                                static_cast<unsigned long long>(g_pawn_route_faults[route].load(std::memory_order_relaxed)),
                                g_pawn_route_codes[route].load(std::memory_order_relaxed));

                        disabled_wrap("Native Solo Race options added: %u | Settings flags repaired: %u | faults: %u",
                            g_solo_race_option_count.load(),g_native_menu_flag_repairs.load(),g_native_menu_faults.load());
                        ImGui::TextWrapped("World / persistent level: %s / %s", s_snap.world_valid ? "FOUND" : "NOT FOUND", s_snap.level_valid ? "FOUND" : "NOT FOUND");
                        ImGui::TextWrapped("World source: %s", g_world_acquisition_path.load(std::memory_order_relaxed) == 1
                            ? "Current SDK GWorld" : "no validated world");

                        ImGui::TextWrapped("Current GObjects count: %d", g_reference_object_count.load(std::memory_order_relaxed));
                        ImGui::TextWrapped("Reference GObjects probe exceptions: %llu",
                            static_cast<unsigned long long>(g_reference_object_probe_faults.load(std::memory_order_relaxed)));
                        ImGui::TextWrapped("Session GI / hosting online session: %s / %s",
                            s_snap.session_gi_valid ? "YES" : "NO",
                            s_snap.hosting_online_session ? "YES" : "NO");
                        ImGui::TextWrapped("Players in session (GI): %d, GameState PlayerStates: %d, active: %d",
                            s_snap.gi_players_in_session, s_snap.gamestate_player_states, s_snap.active_player_states);
                        ImGui::TextWrapped("Race lobby widget: %s | race mode active: %s | Start forced frames: %lu",
                            s_snap.race_lobby_widget_found ? "FOUND" : "not found",
                            s_snap.race_mode_active ? "YES" : "no",
                            (unsigned long)s_snap.play_button_forced_frames);
                        ImGui::TextWrapped("Guest debug teleport markers hidden: %u",g_race_debug_markers_hidden.load());
                        ImGui::TextWrapped("Race unlock internals: last walk scanned %d objects | UW_Lobby_C class resolved: %s",
                            g_race_scan_objects.load(std::memory_order_relaxed),
                            s_race_lobby_class_tried ? (s_race_lobby_class ? "YES" : "NO") : "not tried");
                        ImGui::TextWrapped("Session GI read exceptions: %llu | race widget scan/apply faults: %llu / %llu",
                            static_cast<unsigned long long>(g_session_gi_read_faults.load(std::memory_order_relaxed)),
                            static_cast<unsigned long long>(g_race_widget_scan_faults.load(std::memory_order_relaxed)),
                            static_cast<unsigned long long>(g_race_apply_faults.load(std::memory_order_relaxed)));
                        ImGui::TextWrapped("GWorld read exceptions: %llu",
                            static_cast<unsigned long long>(g_reference_world_faults.load(std::memory_order_relaxed)));

                        ImGui::TextWrapped("Controller resolution path: %d", s_snap.controller_source);
                        ImGui::TextWrapped("Pawn resolution path: %d", s_snap.pawn_source);
                        disabled_wrap("Controller: 1=LocalPlayers 2=GameplayStatics 3=LocalActor");
                        disabled_wrap("Pawn: 1=Pawn 2=K2 3=GetPlayerPawn 4=Character 5=Actor");
                        ImGui::TextWrapped("Local player controller: %s", (s_snap_valid && s_snap.player_controller_valid) ? "FOUND" : "NOT FOUND");
                        ImGui::TextWrapped("Local pawn: %s", (s_snap_valid && s_snap.pawn_valid) ? "FOUND" : "NOT FOUND");
                        if (!tick_calls)
                            ImGui::TextColored(ImVec4(1.f,.52f,.44f,1.f), "Legacy UE game-tick hook inactive; gameplay actions cannot run.");
                        else if (!s_snap_valid || !s_snap.pawn_valid)
                            ImGui::TextColored(ImVec4(1.f,.62f,.36f,1.f), "Tick active; local pawn not detected. Report this status.");
                        else
                            ImGui::TextColored(ImVec4(.54f,.88f,.69f,1.f), "Pawn detected; in-game compatibility not yet verified.");
                        disabled_wrap("Code provenance & license: see NOTICE.md / LICENSE in sources.");
                    }
                    else if (selected_tab==1)
                    {
                        // Reserved legacy tab; Training owns Flight and Free Camera controls.
                    }
                    else if (selected_tab==0)
                    {
                        ImGui::TextWrapped("Capture and repeat community cuts or save custom positions. Private host practice only.");
                        if(!wouff::feature_registry::enabled(wouff::feature_id::teleport))
                            ImGui::TextWrapped("Enable Checkpoint shortcuts above to use these tools.");
                    }
                    else
                    {
                        draw_enabled_hud_placement();
                        bool hitbox=wouff::feature_registry::enabled(wouff::feature_id::hitbox_debug);
                        if(ImGui::Checkbox("Enable hitbox debug",&hitbox))wouff::feature_registry::set(wouff::feature_id::hitbox_debug,hitbox);
                    }
                    if ((selected_tab==0 || selected_tab==2) && (!s_snap_valid || !s_snap.pawn_valid))
                        ImGui::TextColored(ImVec4(1.f,.60f,.37f,1.f), "No active local character detected. See Settings > Advanced settings.");

					// ===== 游戏内功能：全部消费游戏主线程快照，渲染线程不再解引用 UE 对象 =====
					if (s_snap_valid && s_snap.pawn_valid)
					{
						const auto& current_pos = s_snap.pawn_translation;

						static auto positions_file_path =
						    g_file_manager.get_project_file("./positions.json").get_path();

								if (selected_tab == 0 && s_snap.gs_game_valid)
                        ImGui::Text("Game timer: %d", s_snap.gs_game_timer);

					if (selected_tab == 0 && wouff::feature_registry::enabled(wouff::feature_id::teleport))
						{

                            static wouff::practice::custom_cut_panel s_custom_cuts;
                            static auto s_custom_cut_path =
                                g_file_manager.get_project_file("./practice_custom_cuts.json").get_path();
                            s_custom_cuts.draw(s_custom_cut_path, current_pos.X, current_pos.Y, current_pos.Z,
                                s_snap_valid && s_snap.pawn_valid,
                                [](double x, double y, double z)
                                {
                                    request_teleport(SDK::FVector{x,y,z});
                                });
                            if (ImGui::CollapsingHeader("w0uFF Practice — Known Cuts", ImGuiTreeNodeFlags_DefaultOpen))
                            {
                                ImGui::TextWrapped("Community cuts by area. Precise X/Y/Z are NOT publicly verified: capture each start once before teleporting.");
                                ImGui::TextDisabled("Local character only. Coop/chain synchronization is NOT validated.");
                                ImGui::Hotkey("Repeat selected cut (F8)", g_repeat_checkpoint_hotkey);
                                const auto cut_count = static_cast<int>(practice_cuts.size());
                                if (selected_practice_cut < 0 || selected_practice_cut >= cut_count)
                                    selected_practice_cut = 0;
                                if (ImGui::BeginCombo("Known cut", practice_cuts[static_cast<std::size_t>(selected_practice_cut)].reference.title.data()))
                                {
                                    for (int i = 0; i < cut_count; ++i)
                                    {
                                        const auto& entry = practice_cuts[static_cast<std::size_t>(i)];
                                        const bool chosen = i == selected_practice_cut;
                                        if (ImGui::Selectable(entry.reference.title.data(), chosen))
                                            selected_practice_cut = i;
                                        if (chosen)
                                            ImGui::SetItemDefaultFocus();
                                    }
                                    ImGui::EndCombo();
                                }
                                auto& cut = practice_cuts[static_cast<std::size_t>(selected_practice_cut)];
                                ImGui::TextWrapped("%s", cut.reference.description.data());
                                ImGui::TextDisabled("Evidence: %s", cut.reference.evidence.data());
                                if (ImGui::TreeNode("Comment faire le cut — SOLO / DUO"))
                                {
                                    ImGui::TextColored(ImVec4(.8f, .8f, .3f, 1.f), "Conseils d entrainement, pas execution garantie.");
                                    ImGui::SeparatorText("SOLO");
                                    ImGui::TextWrapped("%s", cut.reference.solo_tip.data());
                                    ImGui::SeparatorText("DUO");
                                    ImGui::TextWrapped("%s", cut.reference.duo_tip.data());
                                    ImGui::TextDisabled("Le partenaire et la chaine ne sont PAS teletransportes ensemble.");
                                    ImGui::TreePop();
                                }
                                if (ImGui::Button("Copier le lien du guide"))
                                    ImGui::SetClipboardText(cut.reference.guide_url.data());
                                if (cut.position)
                                    ImGui::Text("Calibrated: X %.2f / Y %.2f / Z %.2f",
                                        cut.position->x, cut.position->y, cut.position->z);
                                else
                                    ImGui::TextDisabled("NOT CALIBRATED — teleport disabled");

                                if (ImGui::Button("Capture current position as this cut start"))
                                {
                                    const wouff::cut_position pos{current_pos.X, current_pos.Y, current_pos.Z};
                                    if (pos.valid())
                                    {
                                        cut.position = pos;
                                        practice_save_error = !save_practice_checkpoints(practice_file_path, practice_cuts);
                                    }
                                }
                                ImGui::SameLine();
                                if (!cut.position)
                                    ImGui::BeginDisabled();
                                if (ImGui::Button("Teleport / Repeat"))
                                {
                                    if (cut.position)
                                    {
                                        const auto& pos = *cut.position;
                                        request_teleport(SDK::FVector{pos.x, pos.y, pos.z});
                                    }
                                }
                                if (!cut.position)
                                    ImGui::EndDisabled();
                                if (cut.position && ImGui::Button("Clear this cut calibration"))
                                {
                                    cut.position.reset();
                                    practice_save_error = !save_practice_checkpoints(practice_file_path, practice_cuts);
                                }
                                if (ImGui::Button("Reload presets from JSON"))
                                    practice_load_error = !load_practice_checkpoints(practice_file_path, practice_cuts);
                                if (practice_load_error)
                                    ImGui::TextColored(ImVec4(1.f, .4f, .4f, 1.f), "Invalid/unreadable checkpoint JSON (not overwritten on startup)");
                                if (practice_save_error)
                                    ImGui::TextColored(ImVec4(1.f, .4f, .4f, 1.f), "Could not save practice_checkpoints.json");
                                ImGui::TextDisabled("Guide: %s", cut.reference.guide_url.data());
                                ImGui::TextDisabled("Saved file: practice_checkpoints.json");
                                ImGui::Separator();
                            }
								ImGui::Separator();

								// Show the player's current position
							ImGui::Text("Player Position: X: %.2f | Y: %.2f | Z: %.2f",
							            current_pos.X,
							            current_pos.Y,
							            current_pos.Z);

							ImGui::SeparatorText("Custom Position");
							static SDK::FVector3f new_set_position{current_pos.X, current_pos.Y, current_pos.Z};
							ImGui::InputFloat("X", &new_set_position.X);
							ImGui::InputFloat("Y", &new_set_position.Y);
							ImGui::InputFloat("Z", &new_set_position.Z);

							static nlohmann::json json;
							static std::vector<std::string> positionNames;

							if (ImGui::Button("Teleport To Custom Position"))
							{
								SDK::FVector pos{new_set_position.X, new_set_position.Y, new_set_position.Z};
								request_teleport(pos);
							}

							ImGui::SeparatorText("JSON File");

							// Load JSON file and display named positions
							static std::string selectedPosition;

							static bool load_once = true;
							if (ImGui::Button("Refresh Positions From JSON File") || load_once)
							{
								load_once = false;
								std::ifstream file(positions_file_path);
								if (file.is_open())
								{
									try
									{
										file >> json;
										positionNames.clear();
										for (auto& el : json["positions"].items())
										{
											positionNames.push_back(el.key());
										}
										std::sort(positionNames.begin(), positionNames.end());
									}
									catch (const std::exception& e)
									{
										LOG(ERROR) << e.what();
									}
								}
							}

							static int currentIndex = 0;
							static bool once        = true;
							if (once && positionNames.size())
							{
								once             = false;
								selectedPosition = positionNames[0];
							}

							if (ImGui::Combo(
							        "Selected Position",
							        &currentIndex,
							        [](void* vec, int idx, const char** out_text)
							        {
								        std::vector<std::string>* vector = reinterpret_cast<std::vector<std::string>*>(vec);
								        if (idx < 0 || idx >= vector->size())
								        {
									        return false;
								        }
								        *out_text = vector->at(idx).c_str();
								        return true;
							        },
							        reinterpret_cast<void*>(&positionNames),
							        positionNames.size()))
							{
								selectedPosition = positionNames[currentIndex];
							}

							if (selectedPosition.size() && ImGui::Button("Teleport To Selected Position"))
							{
								SDK::FVector teleport_pos = current_pos;
								try
								{
									teleport_pos.X = json["positions"][selectedPosition]["X"];
									teleport_pos.Y = json["positions"][selectedPosition]["Y"];
									teleport_pos.Z = json["positions"][selectedPosition]["Z"];
								}
								catch (const std::exception& e)
								{
									LOG(ERROR) << e.what();
								}

								request_teleport(teleport_pos);
							}

							if (selectedPosition.size() && ImGui::Button("Delete Selected Position From File"))
							{
								try
								{
									json["positions"].erase(selectedPosition);

									save_to_json_file(positions_file_path,
									                  json,
									                  [&]()
									                  {
										                  std::erase_if(positionNames,
										                                [&](auto& a)
										                                {
											                                return a == selectedPosition;
										                                });
										                  std::sort(positionNames.begin(), positionNames.end());
									                  });
								}
								catch (const std::exception& e)
								{
									LOG(ERROR) << e.what();
								}
							}

							ImGui::Separator();

							static char positionName[128] = "";
							ImGui::InputText("Position Name", positionName, IM_ARRAYSIZE(positionName));
							if (strlen(positionName) > 0)
							{
								if (ImGui::Button("Save Current Position To JSON File"))
								{
									try
									{
										json["positions"][positionName] = {{"X", current_pos.X},
										                                   {"Y", current_pos.Y},
										                                   {"Z", current_pos.Z}};

										save_to_json_file(positions_file_path,
										                  json,
										                  [&]()
										                  {
											                  positionNames.push_back(positionName);
											                  std::sort(positionNames.begin(), positionNames.end());
										                  });
									}
									catch (const std::exception& e)
									{
										LOG(ERROR) << e.what();
									}
								}
							}
							else
							{
								ImGui::Text("Please enter a valid position name for saving to JSON File");
							}

						} // Teleport controls
						if (selected_tab == 2 && wouff::feature_registry::enabled(wouff::feature_id::hitbox_debug) && ImGui::CollapsingHeader("Hitbox Debug"))
						{
							ImGui::Checkbox("Proximity Based", &g_draw_hitbox_proximity_based);
							ImGui::Checkbox("Draw Player Foot Position", &g_draw_g_pawn_foot_pos);
							ImGui::Checkbox("Draw Debug Sphere", &g_draw_g_pawn_hitbox);
							ImGui::SliderFloat("Debug Sphere Sphere Radius", &g_draw_g_pawn_sphere_radius_hitbox, 1, 5000);
							ImGui::InputFloat("Debug Sphere Sphere Radius##2", &g_draw_g_pawn_sphere_radius_hitbox);
							ImGui::SliderInt("Debug Sphere Sphere Segment Count", &g_draw_g_pawn_sphere_segment_count, 1, 100);
							ImGui::InputInt("Debug Sphere Sphere Segment Count##2", &g_draw_g_pawn_sphere_segment_count);
							if (ImGui::ColorEdit4("Debug Sphere Sphere Color",
							                      &g_draw_pawn_sphere_hitbox_color_edit.x))
							{
								g_draw_pawn_sphere_hitbox_color_final = ImGui::ColorConvertFloat4ToU32(g_draw_pawn_sphere_hitbox_color_edit);
							}
							static float debug_sphere_x = 0;
							static float debug_sphere_y = 0;
							static float debug_sphere_z = 0;
							if (ImGui::InputFloat("Sphere X", &debug_sphere_x))
							{
								g_draw_pawn_sphere_position = {debug_sphere_x, debug_sphere_y, debug_sphere_z};
							}
							if (ImGui::InputFloat("Sphere Y", &debug_sphere_y))
							{
								g_draw_pawn_sphere_position = {debug_sphere_x, debug_sphere_y, debug_sphere_z};
							}
							if (ImGui::InputFloat("Sphere Z", &debug_sphere_z))
							{
								g_draw_pawn_sphere_position = {debug_sphere_x, debug_sphere_y, debug_sphere_z};
							}
							if (ImGui::Button("Debug Sphere - Place At Custom Position"))
							{
								g_draw_pawn_sphere_position = {debug_sphere_x, debug_sphere_y, debug_sphere_z};
							}
							if (ImGui::Button("Debug Sphere - Place At Current Position"))
							{
								g_draw_pawn_sphere_position = s_snap.pawn_translation;
							}
							if (ImGui::Button("Debug Sphere - Attach To Player"))
							{
								g_draw_pawn_sphere_position = {};
							}

							// 500m 内 actor 列表（主线程采集进快照，这里只显示）
							for (int ai = 0; ai < s_snap.actor_count; ai++)
							{
								const auto& a = s_snap.actors[ai];
								ImGui::PushID(ai);
								ImGui::Text("[%d] %s (%.2f | Y: %.2f | Z: %.2f)", ai + 1, a.name, a.pos.X, a.pos.Y, a.pos.Z);
								if (wouff::feature_registry::enabled(wouff::feature_id::teleport) && ImGui::Button("Teleport To"))
								{
									SDK::FVector pos = a.pos;
									request_teleport(pos);
								}
								ImGui::PopID();
							}
						}
					}
                    ImGui::PopID();
                    } // Category Advanced settings
                    } // Category page
                    }
                    ImGui::EndChild();
                    ImGui::PopID();
				}
				ImGui::End();
			}
		}

        if(m_is_open && checkpoint_browser_open){
            ImGui::SetNextWindowSize(ImVec2(880,690),ImGuiCond_FirstUseEver);
            if(ImGui::Begin("Checkpoint Browser | Experimental",&checkpoint_browser_open)){
                ImGui::TextUnformatted("LOADED WORLD / NATIVE CHECKPOINTS");
                ImGui::TextWrapped("Experimental local host practice. Points are discovered from the loaded world. Rescue teleport checks the native capsule destination, ground and clearance before moving your character; game testing is still required.");
                const bool was_pending=g_checkpoint_scan_requested.load()!=s_snap.checkpoint_scan_sequence;
                if(was_pending)ImGui::BeginDisabled();
                if(ImGui::Button("Refresh loaded checkpoints"))g_checkpoint_scan_requested.fetch_add(1);
                if(was_pending)ImGui::EndDisabled();
                const bool scan_pending=g_checkpoint_scan_requested.load()!=s_snap.checkpoint_scan_sequence;
                if(scan_pending)ImGui::TextDisabled("Refresh queued / scanning...");
                else{
                    studio_next_item(ImGui::CalcTextSize("999 loaded landmarks").x);ImGui::TextDisabled("%d loaded landmarks",s_snap.checkpoint_count);
                    if(s_snap.checkpoint_scan_status==0)ImGui::TextDisabled("Waiting for world scan.");
                    if(s_snap.checkpoint_scan_status<0)ImGui::TextColored(ImVec4(1,.6f,.4f,1),"Scan unavailable; refresh in the loaded map.");
                    if(s_snap.checkpoint_scan_status==2)ImGui::TextDisabled("Partial scan: loaded points only.");
                }
                static int selected=-1, selected_world=-1, filter=0;
                static std::string copy_feedback;
                if(selected_world!=s_snap.checkpoint_world_index){selected_world=s_snap.checkpoint_world_index;selected=-1;copy_feedback.clear();g_rescue_preview_status.store(0);}
                const char* filters[]={"All","Rescue points","Visible checkpoints"};ImGui::Combo("Filter",&filter,filters,3);
                static std::string query;ImGui::InputText("Filter altitude / ID",&query);
                const int count=scan_pending?0:std::clamp(s_snap.checkpoint_count,0,kMaxCheckpointPreviews);
                int order[kMaxCheckpointPreviews]{};int visible=0;
                double min_x=0,max_x=1,min_z=0,max_z=1;
                const double zero=s_snap.checkpoint_origin_valid?s_snap.checkpoint_origin_z:0.0;
                for(int i=0;i<count;++i){
                    const auto& p=s_snap.checkpoint_previews[i];if(filter && p.kind!=filter)continue;
                    char line[120];snprintf(line,sizeof(line),"%.1f m | %s %d",(p.center.Z-zero)/100.0,p.kind==1?"Rescue":"Checkpoint",p.actor_index);
                    if(!query.empty() && std::string(line).find(query)==std::string::npos)continue;
                    if(!visible){min_x=max_x=p.center.X;min_z=max_z=p.center.Z;}
                    min_x=std::min(min_x,p.center.X);max_x=std::max(max_x,p.center.X);min_z=std::min(min_z,p.center.Z);max_z=std::max(max_z,p.center.Z);
                    order[visible++]=i;
                }
                const bool selection_visible=std::any_of(order,order+visible,[&](int i){return s_snap.checkpoint_previews[i].actor_index==selected;});
                if(selected>=0&&!selection_visible){selected=-1;copy_feedback.clear();}
                std::sort(order,order+visible,[&](int a,int b){return s_snap.checkpoint_previews[a].center.Z<s_snap.checkpoint_previews[b].center.Z;});
                ImGui::TextDisabled(s_snap.checkpoint_origin_valid?"Altitude relative to map Height0":"World Z in metres; map origin not uniquely resolved.");
                // The preview has a bounded height; the window owns the one
                // scroll region, so neither the plot nor the list can trap it.
                const float height=std::clamp(ImGui::GetWindowHeight()*.36f,160.f,280.f);
                const float width=std::max(1.f,std::min(520.f,ImGui::GetContentRegionAvail().x));
                const ImVec2 plot_min=ImGui::GetCursorScreenPos();
                ImGui::InvisibleButton("##checkpoint_profile",ImVec2(width,height));
                const bool clicked=ImGui::IsItemClicked();const ImVec2 mp=ImGui::GetIO().MousePos;
                auto* draw=ImGui::GetWindowDrawList();draw->AddRectFilled(plot_min,ImVec2(plot_min.x+width,plot_min.y+height),IM_COL32(19,24,36,255),5.f);
                const double dx=std::max(100.0,max_x-min_x),dz=std::max(100.0,max_z-min_z);
                const auto project=[&](const SDK::FVector& p){return ImVec2(plot_min.x+12.f+static_cast<float>((p.X-min_x)/dx)*(width-24.f),plot_min.y+height-12.f-static_cast<float>((p.Z-min_z)/dz)*(height-24.f));};
                float best=81.f;int nearest=-1;
                for(int j=0;j<visible;++j){const auto& p=s_snap.checkpoint_previews[order[j]];const auto pos=project(p.center);const auto color=p.kind==1?IM_COL32(90,220,210,255):IM_COL32(200,165,255,255);
                    draw->AddCircleFilled(pos,3.f,color);if(p.actor_index==selected)draw->AddCircle(pos,8.f,IM_COL32(255,255,255,255),0,2.f);
                    const float d=(pos.x-mp.x)*(pos.x-mp.x)+(pos.y-mp.y)*(pos.y-mp.y);if(d<best){best=d;nearest=p.actor_index;}
                }
                if(clicked&&nearest>=0&&selected!=nearest){selected=nearest;copy_feedback.clear();}
                if(visible && s_snap.pawn_valid && s_snap.pawn_translation.Z>=min_z && s_snap.pawn_translation.Z<=max_z && s_snap.pawn_translation.X>=min_x && s_snap.pawn_translation.X<=max_x){const auto p=project(s_snap.pawn_translation);draw->AddCircleFilled(p,5.f,IM_COL32(255,182,72,255));}
                const float details_y=ImGui::GetCursorPosY();
                ImGui::SeparatorText("Selected checkpoint");
                if(selected<0)ImGui::TextDisabled("Select a point to view details and teleport.");
                for(int i=0;i<count;++i){const auto& p=s_snap.checkpoint_previews[i];if(p.actor_index!=selected)continue;
                    ImGui::TextWrapped("Actor centre: %.1f, %.1f, %.1f",p.center.X,p.center.Y,p.center.Z);
                    if(p.native_candidate_valid){
                        ImGui::TextWrapped("Native rescue base: %.1f, %.1f, %.1f",p.native_candidate.X,p.native_candidate.Y,p.native_candidate.Z);
                        if(ImGui::Button("Copy candidate coordinates")){
                            char coords[120];snprintf(coords,sizeof(coords),"%.1f, %.1f, %.1f",p.native_candidate.X,p.native_candidate.Y,p.native_candidate.Z);
                            ImGui::SetClipboardText(coords);
                            const char* copied=ImGui::GetClipboardText();
                            copy_feedback=copied&&std::strcmp(copied,coords)==0?"Coordinates copied.":"Clipboard copy could not be verified.";
                        }
                        studio_next_button("Check & teleport (experimental)");
                        // A deliberate browser click does not require arming the global hotkeys.
                        // The game-thread revalidates the host, native destination and clearance.
                        const bool can_test=s_snap.checkpoint_world_index>=0&&p.actor_index>=0;
                        if(!can_test)ImGui::BeginDisabled();
                        if(ImGui::Button("Check & teleport (experimental)")){
                            const uint64_t encoded=(static_cast<uint64_t>(static_cast<uint32_t>(s_snap.checkpoint_world_index))<<32)|(static_cast<uint32_t>(p.actor_index)+1ull);
                            g_rescue_preview_status.store(1);
                            g_rescue_preview_request.store(encoded);
                        }
                        if(!can_test)ImGui::EndDisabled();
                        if(!copy_feedback.empty())ImGui::TextWrapped("%s",copy_feedback.c_str());
                        ImGui::TextWrapped("Private host practice only; Fly off. Hotkey toggle is not required for this button.");
                    }else ImGui::TextWrapped("This visible landmark has no native rescue destination; pick a nearby rescue point.");
                    break;
                }
                const char* rescue_status[]={"Idle","Checking native destination...","Arrived at checked capsule target (experimental)","Blocked: local host authority or Fly is active","Stale or invalid native destination","No walkable floor detected","Capsule clearance test failed","Native movement did not confirm arrival"};
                const int rs=g_rescue_preview_status.load();
                ImGui::TextWrapped("Rescue teleport: %s",rescue_status[rs>=0&&rs<=7?rs:7]);
                ImGui::SeparatorText("Loaded checkpoints");
                ImGui::TextDisabled("%d shown",visible);
                if(!visible&&!scan_pending)ImGui::TextDisabled("No checkpoints match the current filters.");
                for(int j=0;j<visible;++j){
                    const auto& p=s_snap.checkpoint_previews[order[j]];char line[120];
                    snprintf(line,sizeof(line),"%.1f m | %s %d",(p.center.Z-zero)/100.0,p.kind==1?"Rescue":"Checkpoint",p.actor_index);
                    if(ImGui::Selectable(line,p.actor_index==selected)){
                        if(selected!=p.actor_index){selected=p.actor_index;copy_feedback.clear();}
                        // A deliberate list selection reveals its actions without
                        // making the player scroll back through every landmark.
                        ImGui::SetScrollY(std::max(0.f,details_y-8.f));
                    }
                }
            }
            ImGui::End();
        }
        // Archive reads and validation are expensive. Do not repeat them on
        // every slider movement. A pending edit survives tab/menu closure
        // and waits until native gameplay and interaction have both ended.
        if(master_runtime_suspended()||!section_on(section_id::ghosts)){} // retain selected ghost configuration
        else if(!g_ghost_auto_play_enabled.load())g_ghost_limit_restage.clear();
        else if(s_snap_valid&&g_ghost_limit_restage.pending()&&
            g_ghost_limit_restage.take(ImGui::IsAnyItemActive()||ImGui::IsMouseDown(ImGuiMouseButton_Left),
                ghost_edit_idle()&&g_ghost_remove_request.empty()&&!g_ghost_undo_requested&&!g_ghost_profile_restage.load())){
            if(!prepare_ghost_bank(s_snap,g_ghost_auto_record_enabled.load()))g_ghost_session.replace_bank({},true);
        }
        // HUD windows are submitted after the studio menu so placement
        // previews are available as independent, focusable windows.
        wouff::audit_scope hud_audit(wouff::audit_stage::hud);
        g_frame_hud_layout.clear();
        const bool hud_visible=section_on(section_id::hud)&&!master_runtime_suspended();
        using stream_widget=wouff::stream_widget;
        g_stream_windows.request(stream_widget::timer,hud_visible&&section_on(section_id::speedrun)&&g_speedrun_enabled.load()&&stream_to_desktop(stream_widget::timer),g_stream_backgrounds[0],g_renderer->m_window_handle);
        g_stream_windows.request(stream_widget::input,hud_visible&&g_input_overlay_requested.load()&&stream_to_desktop(stream_widget::input),g_stream_backgrounds[1],g_renderer->m_window_handle);
        g_stream_windows.begin_frame();
        if(hud_visible){draw_race_height_hud(s_snap);draw_local_input_overlay();draw_speedrun_hud(s_snap,s_snap_valid,m_is_open);}
        g_stream_windows.end_frame();
        for(unsigned n=0;n<2;++n){
            wouff::stream_window_rect geometry;
            if(g_stream_windows.take_rect(static_cast<stream_widget>(n),geometry)){
                const std::string prefix=n?"wouff_stream_input_":"wouff_stream_timer_";
                g_json_window_rects[n]={geometry.x,geometry.y,geometry.width,geometry.height};
                m_table.insert_or_assign(prefix+"x",geometry.x);m_table.insert_or_assign(prefix+"y",geometry.y);
                m_table.insert_or_assign(prefix+"width",geometry.width);m_table.insert_or_assign(prefix+"height",geometry.height);
                g_stream_prefs_dirty=true;
            }
        }
        if(g_stream_prefs_dirty){
            g_stream_prefs_dirty=false;
            m_table.insert_or_assign("wouff_stream_timer_route",static_cast<int>(g_stream_routes[0]));
            m_table.insert_or_assign("wouff_stream_input_route",static_cast<int>(g_stream_routes[1]));
            m_table.insert_or_assign("wouff_stream_timer_background",static_cast<int>(g_stream_backgrounds[0]));
            m_table.insert_or_assign("wouff_stream_input_background",static_cast<int>(g_stream_backgrounds[1]));
            save_pref();
        }
        if(s_snap_valid&&!master_runtime_suspended()&&section_on(section_id::ghosts)){draw_practice_ghosts(s_snap);if(hud_visible)draw_race_ghost_cards(s_snap);}
        if(hud_visible&&wouff::feature_registry::enabled(wouff::feature_id::coordinates_hud)&&((s_snap_valid&&s_snap.pawn_valid)||m_is_open)){
            const auto display=ImGui::GetIO().DisplaySize;
            ImDrawList* draw=nullptr;
            const auto origin=draggable_hud("##coordinates_hud_drag",display,330.f,56.f,{16.f,48.f},coordinates_hud_placement,&draw);
            if(draw){
                draw->AddRectFilled(origin,{origin.x+330.f,origin.y+56.f},IM_COL32(13,20,30,200),7.f);
                draw->AddText({origin.x+10.f,origin.y+6.f},IM_COL32(226,235,247,255),"COORDINATES");
                char height[32]{};
                if(s_snap_valid&&s_snap.pawn_valid&&s_snap.player_height_valid)
                    std::snprintf(height,sizeof(height),"H: %.0f m",s_snap.player_height_m);
                else std::snprintf(height,sizeof(height),"H: --");
                draw->AddText({origin.x+320.f-ImGui::CalcTextSize(height).x,origin.y+6.f},IM_COL32(170,187,209,255),height);
                char coords[128]{};
                if(s_snap_valid&&s_snap.pawn_valid)std::snprintf(coords,sizeof(coords),"X: %.1f  Y: %.1f  Z: %.1f",s_snap.pawn_translation.X,s_snap.pawn_translation.Y,s_snap.pawn_translation.Z);
                else std::snprintf(coords,sizeof(coords),"Waiting for local character");
                draw->AddText({origin.x+10.f,origin.y+28.f},IM_COL32(170,187,209,255),coords);
            }
        }

		pop_theme_colors();
	}

	void gui::save_default_style()
	{
		memcpy(&m_default_config, &ImGui::GetStyle(), sizeof(ImGuiStyle));
	}

	void gui::restore_default_style() const
	{
		memcpy(&ImGui::GetStyle(), &m_default_config, sizeof(ImGuiStyle));
	}

	void gui::push_theme_colors()
    {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(.27f,.18f,.44f,1.f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(.39f,.24f,.63f,1.f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(.53f,.32f,.79f,1.f));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(.12f,.12f,.19f,1.f));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(.20f,.17f,.33f,1.f));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(.28f,.19f,.49f,1.f));
    }

    void gui::pop_theme_colors()
    {
        ImGui::PopStyleColor(6);
    }

    bool gui::consume_menu_keyboard(UINT msg,WPARAM wparam) const{
        const bool keyboard=msg==WM_KEYDOWN||msg==WM_KEYUP||msg==WM_SYSKEYDOWN||msg==WM_SYSKEYUP;
        return keyboard&&((m_is_open&&g_menu_capture_slot.load())||is_menu_shortcut(static_cast<unsigned>(wparam)));
    }

	void gui::wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
	{
        if(msg==WM_KILLFOCUS)cancel_menu_capture();
        const bool release=msg==WM_KEYUP||msg==WM_SYSKEYUP;
        const bool press=msg==WM_KEYDOWN||msg==WM_SYSKEYDOWN;
        if(m_is_open&&g_menu_capture_slot.load()&&(release||press)){
            // Capture an explicit release before any gameplay/mod shortcut.
            // No config value is cleared until a valid new key is accepted.
            const auto key=static_cast<unsigned>(wparam)&0xffu;
            if(press&&key&&!(lparam&(1LL<<30))){
                unsigned expected=0;g_menu_capture_pressed.compare_exchange_strong(expected,key);
            }
            if(release&&key&&g_menu_capture_pressed.load()==key){
                const auto slot=g_menu_capture_slot.exchange(0);
                g_menu_capture_pressed.store(0);
                if(slot)g_menu_capture_result.store((slot<<8)|key);
            }
            return;
        }
        if((release||press)&&is_menu_shortcut(static_cast<unsigned>(wparam))){
            if(release){
                static POINT cursor_coords{};
                if(m_is_open)GetCursorPos(&cursor_coords);
                else if(cursor_coords.x+cursor_coords.y!=0)SetCursorPos(cursor_coords.x,cursor_coords.y);
                cancel_menu_capture();
                toggle(!m_is_open);
                LOG(DEBUG)<<"w0uFF menu toggled: "<<(m_is_open?"visible":"hidden");
            }
            return; // exactly one toggle, never another mod action on this edge
        }

        if(g_master_mode.load()==0&&msg==WM_KEYUP&&!m_is_open&&section_on(section_id::speedrun)&&g_speedrun_enabled.load()&&!split_key_conflicts(static_cast<unsigned>(wparam),g_gui_toggle.get_vk_value())){
            if(wparam==g_split_action_hotkey.get_vk_value())g_speedrun_action.store(1);
            if(wparam==g_split_reset_hotkey.get_vk_value())g_speedrun_action.store(3);
        }

		// 存档：位置取自游戏主线程快照（消息线程不解引用 UE 对象）
		if (wouff::feature_registry::enabled(wouff::feature_id::teleport) && msg == WM_KEYUP && wparam == g_wouff_save_current_position.get_vk_value())
		{
			game_snapshot_t snap;
			if (snapshot_read(&snap) && snap.pawn_valid)
			{
				g_latest_saved_position = snap.pawn_translation;
			}
		}

        // F8: repeat the selected, already calibrated cut without reopening the menu.
        // The UI thread resolves the selected position, avoiding cross-thread reads.
        if (g_master_mode.load()==0&&msg == WM_KEYUP && wparam != 0 &&
            wparam == g_repeat_checkpoint_hotkey.get_vk_value() &&
            wouff::feature_registry::enabled(wouff::feature_id::teleport))
            g_repeat_checkpoint_request.store(true);

		// 传送：只发请求，由游戏主线程执行
		if (wouff::feature_registry::enabled(wouff::feature_id::teleport) && msg == WM_KEYUP && wparam == g_wouff_tp_to_latest_saved_position.get_vk_value() && g_latest_saved_position)
		{
			request_teleport(*g_latest_saved_position);
		}

        if(msg==WM_KILLFOCUS){g_input_wheel_up_until.store(0);g_input_wheel_down_until.store(0);g_mouse_raw_x.store(0);g_mouse_raw_y.store(0);g_mouse_raw_last.store(0);}
        if(msg==WM_INPUT&&!m_is_open&&g_input_overlay_requested.load()){
            DWORD pid=0;const auto focus=::GetForegroundWindow();
            if(focus&&::GetWindowThreadProcessId(focus,&pid)&&pid==::GetCurrentProcessId()){
                RAWINPUT raw{};UINT size=sizeof(raw);
                const auto read=::GetRawInputData(reinterpret_cast<HRAWINPUT>(lparam),RID_INPUT,&raw,&size,sizeof(RAWINPUTHEADER));
                if(read!=static_cast<UINT>(-1)&&read>=sizeof(RAWINPUTHEADER)&&raw.header.dwType==RIM_TYPEMOUSE&&
                   !(raw.data.mouse.usFlags&MOUSE_MOVE_ABSOLUTE)){
                    g_mouse_raw_x.fetch_add(static_cast<int>(std::clamp(raw.data.mouse.lLastX,-1024L,1024L)));
                    g_mouse_raw_y.fetch_add(static_cast<int>(std::clamp(raw.data.mouse.lLastY,-1024L,1024L)));
                    g_mouse_raw_last.store(::GetTickCount64());
                }
            }
        }
        if(msg==WM_MOUSEWHEEL&&!m_is_open&&g_input_overlay_requested.load()){
            DWORD pid=0;const auto focus=::GetForegroundWindow();
            if(focus&&::GetWindowThreadProcessId(focus,&pid)&&pid==::GetCurrentProcessId()){
                const auto until=::GetTickCount64()+125;
                const auto wheel=GET_WHEEL_DELTA_WPARAM(wparam);
                if(wheel>0)g_input_wheel_up_until.store(until);
                else if(wheel<0)g_input_wheel_down_until.store(until);
            }
        }
        if (msg == WM_MOUSEWHEEL && !m_is_open &&
            wouff::feature_registry::enabled(wouff::feature_id::fly_mode) &&
            g_wouff_fly_mode_state.load(std::memory_order_acquire) &&
            g_fly_scroll_adjust.load(std::memory_order_relaxed))
        {
            const float delta = static_cast<float>(GET_WHEEL_DELTA_WPARAM(wparam)) / WHEEL_DELTA;
            const float speed = g_fly_speed.load(std::memory_order_relaxed);
            const float step=std::max(100.f,speed*0.025f);
            g_fly_speed.store(std::clamp(speed + delta * step, kFlyMinSpeed, kFlyMaxSpeed),
                std::memory_order_relaxed);
            return;
        }
        // An armed module is required; opening the menu to rebind cannot start Fly.
        if(g_fly_hold_mode.load() && msg==WM_KILLFOCUS)g_wouff_fly_mode_state.store(false);
        if(g_master_mode.load()==0&&wparam==g_wouff_fly_mode.get_vk_value() && wouff::feature_registry::enabled(wouff::feature_id::fly_mode)){
            if(g_fly_hold_mode.load()){
                if(msg==WM_KEYDOWN && !m_is_open)g_wouff_fly_mode_state.store(true);
                if(msg==WM_KEYUP)g_wouff_fly_mode_state.store(false);
            } else if(msg==WM_KEYUP && !m_is_open) {
                g_wouff_fly_mode_state.store(!g_wouff_fly_mode_state.load());
            }
        }


		// 自由视角：只发请求，由游戏主线程执行（CheatManager 创建 + ToggleDebugCamera）
		if (wouff::feature_registry::enabled(wouff::feature_id::free_camera) && msg == WM_KEYUP && wparam == g_wouff_freecam_hotkey.get_vk_value() && wparam != g_wouff_fly_mode.get_vk_value())
		{
			g_freecam_request = true;
		}
	}

	// TODO: Cleanup all this
	using ClipCursor_t           = BOOL (*)(const RECT* lpRect);
	ClipCursor_t orig_ClipCursor = nullptr;

	static BOOL hook_ClipCursor(const RECT* lpRect)
	{
		if (!g_gui || !g_gui->is_open())
		{
			return orig_ClipCursor(lpRect);
		}

		return 1;
	}

	// TODO: Cleanup all this
	template<class F>
	bool EachImportFunction(HMODULE module, const char* dllname, const F& f)
	{
		if (module == 0)
		{
			return false;
		}

		size_t ImageBase             = (size_t)module;
		PIMAGE_DOS_HEADER pDosHeader = (PIMAGE_DOS_HEADER)ImageBase;
		if (pDosHeader->e_magic != IMAGE_DOS_SIGNATURE)
		{
			return false;
		}
		PIMAGE_NT_HEADERS pNTHeader = (PIMAGE_NT_HEADERS)(ImageBase + pDosHeader->e_lfanew);

		size_t RVAImports = pNTHeader->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
		if (RVAImports == 0)
		{
			return false;
		}

		IMAGE_IMPORT_DESCRIPTOR* pImportDesc = (IMAGE_IMPORT_DESCRIPTOR*)(ImageBase + RVAImports);
		while (pImportDesc->Name != 0)
		{
			if (!dllname || stricmp((const char*)(ImageBase + pImportDesc->Name), dllname) == 0)
			{
				IMAGE_IMPORT_BY_NAME** func_names = (IMAGE_IMPORT_BY_NAME**)(ImageBase + pImportDesc->Characteristics);
				void** import_table               = (void**)(ImageBase + pImportDesc->FirstThunk);
				for (size_t i = 0;; ++i)
				{
					if ((size_t)func_names[i] == 0)
					{
						break;
					}
					const char* funcname = (const char*)(ImageBase + (size_t)func_names[i]->Name);
					f(funcname, import_table[i]);
				}
			}
			++pImportDesc;
		}
		return true;
	}

	// TODO: Cleanup all this
	template<class T>
	static void ForceWrite(T& dst, const T& src)
	{
		DWORD old_flag;
		::VirtualProtect(&dst, sizeof(T), PAGE_EXECUTE_READWRITE, &old_flag);
		dst = src;
		::VirtualProtect(&dst, sizeof(T), old_flag, &old_flag);
	}

	void gui::toggle_mouse() const
	{
		auto& io = ImGui::GetIO();

		if (m_is_open)
		{
			io.MouseDrawCursor  = true;
			io.ConfigFlags     &= ~ImGuiConfigFlags_NoMouse;
			io.ConfigFlags     &= ~ImGuiConfigFlags_NoMouseCursorChange;

			// TODO: Cleanup all this
			static bool first_time = true;
			if (first_time)
			{
				first_time = false;

				if (GetModuleHandleA("user32.dll"))
				{
					orig_ClipCursor = &ClipCursor;

					EachImportFunction(::GetModuleHandleA(0),
					                   "user32.dll",
					                   [](const char* funcname, void*& func)
					                   {
						                   //if (strcmp(funcname, "SetCursorPos") == 0)
						                   if (strcmp(funcname, "ClipCursor") == 0)
						                   {
							                   ForceWrite<void*>(func, hook_ClipCursor);
						                   }
					                   });
				}
				else
				{
					LOG(ERROR) << "no user32 hook setcus";
				}
			}
		}
		else
		{
			io.MouseDrawCursor  = false;
			io.ConfigFlags     |= ImGuiConfigFlags_NoMouse;
			io.ConfigFlags     |= ImGuiConfigFlags_NoMouseCursorChange;
		}
	}

	void gui::init_pref()
	{
		try
		{
			const auto file_name = rom::g_project_name + '-' + rom::g_project_name + '-' + "GUI.cfg";
			m_file_path          = g_file_manager.get_project_folder("config").get_path() / file_name;
			if (std::filesystem::exists(m_file_path))
			{
				m_table = toml::parse_file(m_file_path.c_str());
			}

			auto init_node = [](toml::table& table, toml::node*& node, const char* node_name, bool default_value)
			{
				const auto entry_doesnt_exist = !table.contains(node_name);
				if (entry_doesnt_exist)
				{
					table.insert_or_assign(node_name, default_value);
				}

				node = table.get(node_name);
				if (node == nullptr)
				{
					LOG(ERROR) << "what";
				}

				if (node == nullptr || node->type() != toml::node_type::boolean)
				{
					LOG(WARNING) << "Invalid serialized data. Clearing " << node_name;

					table.insert_or_assign(node_name, default_value);
					node = table.get(node_name);
					if (node == nullptr)
					{
						LOG(ERROR) << "what2";
					}
				}
			};

            g_stream_routes[0]=wouff::stream_route_from(m_table["wouff_stream_timer_route"].value_or(0));
            g_stream_routes[1]=wouff::stream_route_from(m_table["wouff_stream_input_route"].value_or(0));
            g_stream_backgrounds[0]=wouff::stream_background_from(m_table["wouff_stream_timer_background"].value_or(0));
            g_stream_backgrounds[1]=wouff::stream_background_from(m_table["wouff_stream_input_background"].value_or(0));
            for(unsigned n=0;n<2;++n){
                const std::string prefix=n?"wouff_stream_input_":"wouff_stream_timer_";
                g_json_window_rects[n]={m_table[prefix+"x"].value_or(0),m_table[prefix+"y"].value_or(0),m_table[prefix+"width"].value_or(0),m_table[prefix+"height"].value_or(0)};
                const auto& r=g_json_window_rects[n];
                g_stream_windows.restore_rect(static_cast<wouff::stream_widget>(n),{r[0],r[1],r[2],r[3]});
            }
            {const int choice=m_table["discord_presence_choice"].value_or(-1);g_discord_choice.store(wouff::discord_choice_default(choice));}
            g_timer_keys_migration_pending=!m_table["timer_hotkeys_paged_v2"].value_or(false);
            g_speedrun_autosplit_enabled.store(m_table["wouff_autosplit_enabled"].value_or(true));
            g_default_timing_rta=m_table["wouff_timing_rta"].value_or(true);g_default_save_both_timing_methods=m_table["wouff_save_both_timing_methods"].value_or(true);
            g_speedrun_timing_rta.store(g_default_timing_rta);g_save_both_timing_methods.store(g_default_save_both_timing_methods);
            g_practice_timer.set_timing_preferences(g_speedrun_timing_rta.load(),g_save_both_timing_methods.load());
            g_split_auto_save=m_table["wouff_splits_auto_save"].value_or(true);g_practice_timer.set_auto_save(g_split_auto_save);
            const wouff::split_source default_source{m_table["wouff_splits_path"].value_or(std::string{}),
                m_table["wouff_splits_map"].value_or(std::string{"L_Game02"}),m_table["wouff_splits_match_legacy"].value_or(false),m_table["wouff_splits_match_corporate"].value_or(true)};
            if(wouff::valid_split_source(default_source))set_split_profile_source(default_source);
			constexpr auto is_open_at_startup_name = "is_open_at_startup";
			init_node(m_table, m_is_open_at_startup, is_open_at_startup_name, false);
			constexpr auto onboarded_name = "onboarded";
			init_node(m_table, m_onboarded, onboarded_name, false);

			// Separate persisted feature gates from hotkey and UI settings.
			auto* feature_table = m_table["wouff_features"].as_table();
			if (!feature_table)
			{
				m_table.insert_or_assign("wouff_features", toml::table{});
				feature_table = m_table["wouff_features"].as_table();
			}
			for (const auto& feature : wouff::features)
			{
				// Deliberately ignore persisted ON values: user requests an all-OFF launch.
				wouff::feature_registry::set(feature.id, false);
				feature_table->insert_or_assign(feature.key, false);
			}

			save_pref();

			toggle(m_is_open_at_startup->ref<bool>());
		}
		catch (const std::exception& e)
		{
			LOG(INFO) << "Failed init hotkeys: " << e.what();

			toggle(false);
		}
	}

	void gui::save_feature_pref(const char* feature_key, bool enabled)
	{
		if (auto* table = m_table["wouff_features"].as_table())
		{
			table->insert_or_assign(feature_key, enabled);
			save_pref();
		}
	}

	void gui::save_pref() const
	{
		std::ofstream file_stream(m_file_path, std::ios::out | std::ios::trunc);
		if (file_stream.is_open())
		{
			file_stream << m_table;
		}
		else
		{
			LOG(WARNING) << "Failed to save pref.";
		}
	}
} // namespace big
