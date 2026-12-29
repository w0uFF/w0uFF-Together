#pragma once
#include "settings_profiles_json.hpp"
#include "menu_shortcut_policy.hpp"
#include <array>

namespace wouff {
// Machine-local preferences are independent from named practice presets.
struct global_preferences_json {
    unsigned menu_primary=menu_primary_default,menu_secondary=menu_secondary_default;
    bool menu_open_at_startup=false,discord_enabled=true;
    std::string external_links="steam_overlay";
    std::array<std::string,2> hud_destination{{"in_game","in_game"}};
    std::array<std::string,2> hud_background{{"dark","dark"}};
    bool operator==(const global_preferences_json&) const=default;
};
inline bool global_destination_valid(const std::string& value){return value=="in_game"||value=="obs_only"||value=="both";}
inline bool global_background_valid(const std::string& value){return value=="dark"||value=="green_screen"||value=="transparent";}
inline profile_json serialize_global_preferences(const global_preferences_json& g){
    return {{"menu_primary_vk",g.menu_primary},{"menu_secondary_vk",g.menu_secondary},
        {"menu_open_at_startup",g.menu_open_at_startup},{"discord_rich_presence",g.discord_enabled},
        {"external_links",g.external_links},{"timer_destination",g.hud_destination[0]},
        {"input_overlay_destination",g.hud_destination[1]},{"timer_capture_background",g.hud_background[0]},
        {"input_overlay_capture_background",g.hud_background[1]}};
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
        return g;
    }catch(...){return {};}
}
}
