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
struct session_master_flags {
    std::uint32_t features{};
    bool input{},minimap{},timer{},splits{},record{},play{},ghost_mesh{},ghost_height{},ghost_cards{},calibration{};
    int race_seconds{},reset{},discord{};
};
constexpr bool session_master_fully_off(bool suspended,bool pak_active_or_unknown,bool startup_on_or_unknown,bool native_race_residual,bool transition_pending) noexcept {
    return suspended&&!pak_active_or_unknown&&!startup_on_or_unknown&&!native_race_residual&&!transition_pending;
}
}
