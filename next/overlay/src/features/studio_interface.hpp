#pragma once
#include <algorithm>
#include <cstddef>

namespace wouff {
enum class studio_page { dashboard, training, race, ghosts, speedrun, hud, profiles };
inline constexpr int studio_advanced_tab(studio_page page){
    switch(page){
        case studio_page::training:return 0;
        case studio_page::race:return 5;
        case studio_page::hud:return 2;
        case studio_page::profiles:return 3;
        default:return -1; // Ghosts and Speedrun own their detailed controls.
    }
}
struct studio_navigation {
    studio_page page=studio_page::dashboard;
    void open(studio_page next){page=next;}
};
struct studio_grid {int columns=1;float card_width=1.f;};
inline studio_grid make_studio_grid(float width,float gap=14.f){
    width=std::max(1.f,width);gap=std::max(0.f,gap);
    constexpr float min_card=245.f;
    const auto columns=width>=3.f*min_card+2.f*gap?3:width>=2.f*min_card+gap?2:1;
    return {columns,std::max(1.f,(width-gap*(columns-1))/columns)};
}
}
