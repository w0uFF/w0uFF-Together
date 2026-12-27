#pragma once
#include <cstdint>
namespace wouff {
enum class session_master_block : int {
    none, unavailable, active_run, active_fly, active_camera, active_recording, resetting, pending_action, race_countdown
};
struct session_master_context {
    bool verified_lobby=false,active_run=false,fly=false,camera=false,recording=false,resetting=false,pending=false,race_countdown=false;
};
constexpr session_master_block session_master_permission(session_master_context c) noexcept {
    if(c.resetting)return session_master_block::resetting;
    if(c.active_run)return session_master_block::active_run;
    if(c.fly)return session_master_block::active_fly;
    if(c.camera)return session_master_block::active_camera;
    if(c.recording)return session_master_block::active_recording;
    if(c.pending)return session_master_block::pending_action;
    if(c.race_countdown)return session_master_block::race_countdown;
    if(!c.verified_lobby)return session_master_block::unavailable;
    return session_master_block::none;
}
// The global session switch is direction-aware and independent of the
// narrower section/configuration policy. Active runs and recordings are not
// blanket blockers; the caller preserves timing and finalizes partial data.
constexpr session_master_block session_master_transition_permission(bool verified_world,bool resume,bool resetting,bool pending,bool owned_fly,bool camera) noexcept{
    if(resetting)return session_master_block::resetting;
    if(pending)return session_master_block::pending_action;
    if(!verified_world)return session_master_block::unavailable;
    if(!resume&&owned_fly)return session_master_block::active_fly;
    if(!resume&&camera)return session_master_block::active_camera;
    return session_master_block::none;
}
struct session_master_run_gate {
    int retained_attempt=-1,skip_splits_attempt=-1;
    constexpr void observe(int attempt,bool genuine_reset) noexcept{
        if(genuine_reset||(attempt>=0&&retained_attempt>=0&&attempt!=retained_attempt))retained_attempt=-1;
        if(genuine_reset||(attempt>=0&&skip_splits_attempt>=0&&attempt!=skip_splits_attempt))skip_splits_attempt=-1;
    }
    constexpr void suspend(int attempt,bool timer_was_running) noexcept{retained_attempt=attempt>=0&&timer_was_running?attempt:-1;}
    constexpr bool retain(int attempt)const noexcept{return retained_attempt>=0&&(attempt<0||attempt==retained_attempt);}
    constexpr void resume(int attempt,bool native_live,bool configured_splits) noexcept{
        if(attempt>=0&&native_live&&configured_splits&&!retain(attempt))skip_splits_attempt=attempt;
        retained_attempt=-1;
    }
    constexpr bool allow_splits(int attempt)const noexcept{return attempt<0||attempt!=skip_splits_attempt;}
};
struct session_master_flags {
    std::uint32_t features{};
    bool input{},minimap{},timer{},splits{},record{},play{},ghost_mesh{},ghost_height{},ghost_cards{},calibration{};
    int race_seconds{},reset{},discord{};
};
constexpr bool session_master_fully_off(bool suspended,bool pak_active_or_unknown,bool startup_on_or_unknown,bool native_race_residual,bool transition_pending) noexcept {
    return suspended&&!pak_active_or_unknown&&!startup_on_or_unknown&&!native_race_residual&&!transition_pending;
}
}
