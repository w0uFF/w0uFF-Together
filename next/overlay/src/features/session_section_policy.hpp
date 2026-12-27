#pragma once
#include <atomic>
#include <algorithm>
#include <cstdint>
#include "session_master_policy.hpp"
namespace wouff {
enum class session_section : unsigned { training, race, ghosts, speedrun, hud, count };
constexpr unsigned section_bit(session_section s) noexcept {return 1u<<static_cast<unsigned>(s);}
class session_sections {
    inline static std::atomic_uint suspended_{0};
public:
    static bool enabled(session_section s) noexcept{return (suspended_.load(std::memory_order_acquire)&section_bit(s))==0;}
    static void set_enabled(session_section s,bool on) noexcept{
        const auto bit=section_bit(s);
        if(on)suspended_.fetch_and(~bit,std::memory_order_acq_rel);
        else suspended_.fetch_or(bit,std::memory_order_acq_rel);
    }
};
struct section_tile_header_layout{float badge_x,badge_y,badge_available,switch_x,switch_y,switch_width;};
constexpr section_tile_header_layout section_tile_header(float width,float padding,float content,float badge_x,float badge_y,float badge_available) noexcept{
    const float button=std::min(38.f,std::max(1.f,content)),right=width-padding-button;
    if(content<96.f)return {padding,86.f,content,right,52.f,button}; // icon, switch, badge on separate rows
    if(badge_y<40.f){
        if(badge_available-button-8.f>=60.f)badge_available-=button+8.f;
        else{badge_x=padding;badge_y=56.f;badge_available=content;}
    }
    return {badge_x,badge_y,badge_available,right,14.f,button};
}
// Glyphs are drawn from the actual button bounds, independent of font
// metrics or frame padding. Both check and cross use symmetric bounds.
struct section_switch_glyph_layout {float center_x,center_y,radius,stroke;};
constexpr section_switch_glyph_layout section_switch_glyph(float left,float top,float width,float height) noexcept{
    width=std::max(0.f,width);height=std::max(0.f,height);
    const float radius=std::min(width,height)*.27f;
    return {left+width*.5f,top+height*.5f,radius,std::min(2.4f,radius*.45f)};
}
// Section availability is distinct from the global master lifecycle. Enabling
// a section must not manufacture a start edge or mutate an established run.
struct session_section_context {
    session_master_context master{};
    bool verified_local_run=false,training_capture=false,training_pending=false;
    bool ghost_recording=false,speedrun_timing=false,race_duration_editable=false;
};
constexpr session_master_block session_section_permission(session_section section,bool enabling,session_section_context c) noexcept{
    using B=session_master_block;
    if(section==session_section::hud)return B::none; // display-only
    if(c.master.resetting)return B::resetting;
    if(c.master.pending)return B::pending_action;
    switch(section){
        case session_section::training:
            if(c.master.fly)return B::active_fly;
            if(c.master.camera)return B::active_camera;
            if(c.training_capture)return B::active_recording;
            if(c.training_pending)return B::pending_action;
            break;
        case session_section::ghosts:
            // The caller uses the existing Stop/save lifecycle on pause;
            // enabling never arms an automatic mid-run recording.
            break;
        case session_section::speedrun:
            // Enabling mid-run waits for the next observed GO. Do not pause
            // a currently running timing attempt through a generic switch.
            if(!enabling&&c.speedrun_timing)return B::active_run;
            break;
        case session_section::race:
            // An established native countdown cannot be rebased. In the
            // lobby, refuse a pause only if a written override cannot be restored.
            if(!enabling&&c.master.race_countdown&&!c.master.active_run&&!c.race_duration_editable)return B::race_countdown;
            break;
        default:break;
    }
    if(!c.master.verified_lobby&&!c.verified_local_run)return B::unavailable;
    return B::none;
}
constexpr bool section_stops_ghost(session_section s,bool enabling,bool active_or_armed) noexcept{
    return s==session_section::ghosts&&!enabling&&active_or_armed;
}
constexpr bool section_can_resume(bool configured,bool paused) noexcept{return configured||paused;}
constexpr bool section_effective(bool configured,bool section_enabled,bool master_enabled) noexcept{return configured&&section_enabled&&master_enabled;}
constexpr bool section_restart_remaining(bool loaded_pak,bool unknown_pak,bool native_residual) noexcept{return loaded_pak||unknown_pak||native_residual;}
}
