#pragma once
#include <atomic>
#include <algorithm>
#include <cstdint>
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
constexpr bool section_can_resume(bool configured,bool paused) noexcept{return configured||paused;}
constexpr bool section_effective(bool configured,bool section_enabled,bool master_enabled) noexcept{return configured&&section_enabled&&master_enabled;}
constexpr bool section_restart_remaining(bool loaded_pak,bool unknown_pak,bool native_residual) noexcept{return loaded_pak||unknown_pak||native_residual;}
}
