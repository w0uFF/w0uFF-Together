#pragma once
#include <algorithm>
#include <cstddef>
#include <string_view>

namespace wouff {
enum class studio_mode { easy, advanced };
enum class studio_page { dashboard, training, race, ghosts, speedrun, hud, profiles };
inline constexpr studio_mode studio_mode_from_pref(std::string_view value){
    return value=="advanced"?studio_mode::advanced:studio_mode::easy;
}
inline constexpr std::string_view studio_mode_pref(studio_mode value){
    return value==studio_mode::advanced?"advanced":"easy";
}
inline constexpr int studio_advanced_tab(studio_page page){
    switch(page){
        case studio_page::training:return 0;
        case studio_page::race:return 5;
        case studio_page::ghosts:return 9;
        case studio_page::speedrun:return 8;
        case studio_page::hud:return 2;
        case studio_page::profiles:return 3;
        default:return -1;
    }
}
struct studio_navigation {
    studio_mode mode=studio_mode::easy;
    studio_page page=studio_page::dashboard;
    int advanced_tab=0;
    bool select_mode(studio_mode next){
        if(next==mode)return false;
        if(next==studio_mode::advanced){
            const auto mapped=studio_advanced_tab(page);
            if(mapped>=0)advanced_tab=mapped;
        }else page=studio_page::dashboard;
        mode=next;
        return true;
    }
    void open(studio_page next){if(mode==studio_mode::easy)page=next;}
};
struct studio_grid {int columns=1;float card_width=1.f;};
inline studio_grid make_studio_grid(float width,float gap=14.f){
    width=std::max(1.f,width);gap=std::max(0.f,gap);
    constexpr float min_card=245.f;
    const auto columns=width>=3.f*min_card+2.f*gap?3:width>=2.f*min_card+gap?2:1;
    return {columns,std::max(1.f,(width-gap*(columns-1))/columns)};
}
}
