#pragma once
#include "settings_profiles_json.hpp"
#include "menu_shortcut_policy.hpp"
#include "stream_overlay_frame.hpp"
#include <array>

namespace wouff {
// Machine-local preferences are independent from named practice presets.
struct global_preferences_json {
    unsigned menu_primary=menu_primary_default,menu_secondary=menu_secondary_default;
    bool menu_open_at_startup=false,discord_enabled=true;
    std::string external_links="steam_overlay";
    std::array<std::string,2> hud_destination{{"in_game","in_game"}};
    std::array<std::string,2> hud_background{{"dark","dark"}};
    bool ghost_favorites_only=false;
    std::optional<bool> ghost_auto_cleanup,diagnostic_console_visible;
    std::optional<int> ghost_retention_days;
    std::array<std::array<int,4>,2> hud_windows{};
    bool operator==(const global_preferences_json&) const=default;
};
inline bool global_destination_valid(const std::string& value){return value=="in_game"||value=="obs_only"||value=="both";}
inline bool global_background_valid(const std::string& value){return value=="dark"||value=="green_screen"||value=="transparent";}
inline profile_json serialize_global_preferences(const global_preferences_json& g){
    return {{"menu_primary_vk",g.menu_primary},{"menu_secondary_vk",g.menu_secondary},
        {"menu_open_at_startup",g.menu_open_at_startup},{"discord_rich_presence",g.discord_enabled},
        {"external_links",g.external_links},{"timer_destination",g.hud_destination[0]},
        {"input_overlay_destination",g.hud_destination[1]},{"timer_capture_background",g.hud_background[0]},
        {"input_overlay_capture_background",g.hud_background[1]},
        {"ghost_favorites_only",g.ghost_favorites_only},
        {"ghost_auto_cleanup",g.ghost_auto_cleanup?profile_json(*g.ghost_auto_cleanup):profile_json(nullptr)},
        {"ghost_retention_days",g.ghost_retention_days?profile_json(*g.ghost_retention_days):profile_json(nullptr)},
        {"diagnostic_console_visible",g.diagnostic_console_visible?profile_json(*g.diagnostic_console_visible):profile_json(nullptr)},
        {"timer_window",g.hud_windows[0]},{"input_overlay_window",g.hud_windows[1]}};
}
inline std::optional<global_preferences_json> deserialize_global_preferences(const profile_json& j){
    try{
        global_preferences_json g;
        if(!j.is_object()||!profile_read_value(j,"menu_primary_vk",g.menu_primary)||!profile_read_value(j,"menu_secondary_vk",g.menu_secondary)||
           !profile_read_value(j,"menu_open_at_startup",g.menu_open_at_startup)||!profile_read_value(j,"discord_rich_presence",g.discord_enabled)||
           !profile_read_value(j,"external_links",g.external_links)||!profile_read_value(j,"timer_destination",g.hud_destination[0])||
           !profile_read_value(j,"input_overlay_destination",g.hud_destination[1])||!profile_read_value(j,"timer_capture_background",g.hud_background[0])||
           !profile_read_value(j,"input_overlay_capture_background",g.hud_background[1]))return {};
        if(!menu_key_valid(g.menu_primary)||!menu_key_valid(g.menu_secondary)||g.menu_primary==g.menu_secondary||
           (g.external_links!="steam_overlay"&&g.external_links!="browser")||!global_destination_valid(g.hud_destination[0])||!global_destination_valid(g.hud_destination[1])||
           !global_background_valid(g.hud_background[0])||!global_background_valid(g.hud_background[1]))return {};
        if(j.contains("ghost_favorites_only")&&!profile_read_value(j,"ghost_favorites_only",g.ghost_favorites_only))return {};
        for(const auto* name:{"ghost_auto_cleanup","diagnostic_console_visible"}){
            if(!j.contains(name)||j.at(name).is_null())continue;
            bool v=false;if(!profile_read_value(j,name,v))return {};
            if(std::string_view(name)=="ghost_auto_cleanup")g.ghost_auto_cleanup=v;else g.diagnostic_console_visible=v;
        }
        if(j.contains("ghost_retention_days")&&!j.at("ghost_retention_days").is_null()){
            int days=0;if(!profile_read_value(j,"ghost_retention_days",days)||days<1||days>365)return {};g.ghost_retention_days=days;
        }
        for(unsigned n=0;n<2;++n){
            const char* name=n?"input_overlay_window":"timer_window";
            if(!j.contains(name))continue;
            const auto& rect=j.at(name);if(!rect.is_array()||rect.size()!=4)return {};
            for(unsigned k=0;k<4;++k){const auto& v=rect.at(k);if(!v.is_number_integer()||v.get<int64_t>()<-32768||v.get<int64_t>()>32767)return {};g.hud_windows[n][k]=v.get<int>();}
            const auto& a=g.hud_windows[n];if(a!=std::array<int,4>{}&&!stream_rect_valid({a[0],a[1],a[2],a[3]}))return {};
        }
        return g;
    }catch(...){return {};}
}
}
