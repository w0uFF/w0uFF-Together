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
enum class studio_fly_action { enable_and_start, start, stop, stopping };
struct studio_fly_ui {
    studio_fly_action action;
    bool clickable;
    const char* status;
};
inline constexpr studio_fly_ui make_studio_fly_ui(bool enabled,bool requested,int native_status,
    bool hold,bool pawn_ready,bool host) noexcept {
    if(requested){
        const char* status=!pawn_ready?"Flight: waiting for player":!host?"Flight: host only":
            native_status==1?"Flight: active":native_status==4?"Flight: not confirmed":
            native_status==3?"Flight: waiting for player":"Flight: starting";
        return {studio_fly_action::stop,true,status};
    }
    if(native_status==1||native_status==5)return {studio_fly_action::stopping,false,"Flight: stopping"};
    return {enabled?studio_fly_action::start:studio_fly_action::enable_and_start,
        !hold&&pawn_ready&&host,
        !pawn_ready?"Enter a game to fly.":!host?"Only the host can start Fly.":
        hold?(enabled?"Hold your Fly hotkey.":"Enable the Fly hotkey to use Hold mode."):"Flight: off"};
}
struct studio_race_preset {const char* label;int seconds;};
inline constexpr studio_race_preset studio_race_presets[]={
    {"15 min",900},{"30 min (default)",0},{"60 min",3600},{"120 min",7200}
};

}
