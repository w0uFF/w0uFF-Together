#pragma once
#include <algorithm>
#include <string>
namespace wouff {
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
