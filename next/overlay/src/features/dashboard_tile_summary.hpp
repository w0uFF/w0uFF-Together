#pragma once
#include <algorithm>
#include <array>
#include <string>
namespace wouff {
struct dashboard_hit_rect{float x,y,width,height;};
// Partition the header around the independent toggle. Edges are half-open;
// zero-size strips are skipped and never become input items.
constexpr std::array<dashboard_hit_rect,4> dashboard_header_navigation(float width,float height,float switch_x,float switch_y,float switch_width,float switch_height) noexcept{
    width=std::max(0.f,width);height=std::max(0.f,height);
    const float x=std::clamp(switch_x,0.f,width),y=std::clamp(switch_y,0.f,height);
    const float right=std::clamp(switch_x+std::max(0.f,switch_width),x,width),bottom=std::clamp(switch_y+std::max(0.f,switch_height),y,height);
    return {{{0.f,0.f,width,y},{0.f,y,x,bottom-y},{right,y,width-right,bottom-y},{0.f,bottom,width,height-bottom}}};
}
constexpr bool dashboard_hit_contains(dashboard_hit_rect r,float x,float y) noexcept{return r.width>0.f&&r.height>0.f&&x>=r.x&&y>=r.y&&x<r.x+r.width&&y<r.y+r.height;}
// Keep the summary region independent of text width, key choice and toggle state.
inline constexpr float dashboard_tile_summary_height(float line,float gap) noexcept{
    return 3.f*std::max(1.f,line)+2.f*std::max(0.f,gap);
}
// Common virtual keys are rendered the same way regardless of current language.
inline std::string dashboard_key_name(unsigned vk){
    if(vk>=0x30&&vk<=0x39)return std::string(1,static_cast<char>(vk));
    if(vk>=0x41&&vk<=0x5a)return std::string(1,static_cast<char>(vk));
    if(vk>=0x70&&vk<=0x87)return "F"+std::to_string(vk-0x6f);
    if(vk>=0x60&&vk<=0x69)return "Num "+std::to_string(vk-0x60);
    switch(vk){
        case 0:return "Unbound";case 1:return "Mouse 1";case 2:return "Mouse 2";
        case 4:return "Mouse 3";case 5:return "Mouse 4";case 6:return "Mouse 5";
        case 8:return "Backspace";case 9:return "Tab";case 13:return "Enter";
        case 16:return "Shift";case 17:return "Ctrl";case 18:return "Alt";case 19:return "Pause";
        case 20:return "Caps Lock";case 27:return "Esc";case 32:return "Space";
        case 33:return "Page Up";case 34:return "Page Down";case 35:return "End";case 36:return "Home";
        case 37:return "Left";case 38:return "Up";case 39:return "Right";case 40:return "Down";
        case 45:return "Insert";case 46:return "Delete";case 0xa0:return "L Shift";case 0xa1:return "R Shift";
        case 0xa2:return "L Ctrl";case 0xa3:return "R Ctrl";case 0xa4:return "L Alt";case 0xa5:return "R Alt";
        default:return {};
    }
}
}
