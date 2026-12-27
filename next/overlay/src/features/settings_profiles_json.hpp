#pragma once
#include "settings_profiles.hpp"
#include <nlohmann/json.hpp>
#include <limits>
#include <type_traits>
#include <cstdint>

namespace wouff {
using profile_json = nlohmann::json;

// Names remain readable on disk where safe; escape every unsafe byte instead
// of replacing it (replacement would allow two distinct names to collide).
inline std::string profile_directory_name(const std::string& name){
    static constexpr char hex[]="0123456789ABCDEF";
    std::string result;
    for(unsigned char c:name){
        if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c==' ')result+=static_cast<char>(c);
        else {result+='%';result+=hex[c>>4];result+=hex[c&15];}
    }
    const auto key=profile_key(result);
    const bool reserved=key=="con"||key=="prn"||key=="aux"||key=="nul"||
       (key.size()==4&&(key.substr(0,3)=="com"||key.substr(0,3)=="lpt")&&key[3]>='0'&&key[3]<='9');
    if(reserved){const auto c=static_cast<unsigned char>(result[0]);result="%"+std::string{hex[c>>4],hex[c&15]}+result.substr(1);}
    return result;
}

inline profile_json profile_placement_json(const hud_placement& p){
    return {{"custom",p.custom},{"horizontal",p.horizontal},{"vertical",p.vertical}};
}
inline constexpr const char* ghost_save_mode_name(ghost_save_mode mode){
    switch(mode){
        case ghost_save_mode::height:return "height";
        case ghost_save_mode::duration:return "duration";
        case ghost_save_mode::either:return "height_or_duration";
        case ghost_save_mode::both:return "height_and_duration";
        default:return "off";
    }
}
inline profile_json serialize_profile_json(const settings_profile& p){
    const auto& s=p.settings;
    const auto bit=[&](unsigned i){return (s.feature_mask&(1u<<i))!=0;};
    profile_json ghosts=profile_json::array();
    for(const auto& g:s.ghost_selection)ghosts.push_back({{"map",g.map},{"build",g.build},{"label",g.label}});
    return {
        {"schema_version",1},{"name",p.name},
        {"splits_auto_save",s.splits_auto_save},{"splits_auto",s.splits_auto},{"timing_rta",s.timing_rta},{"save_both_timing_methods",s.save_both_timing_methods},{"splits_path",s.splits_source.path},{"splits_map",s.splits_source.map},{"splits_match_legacy",s.splits_source.match_legacy},{"splits_match_corporate",s.splits_source.match_corporate},
        {"[FLY]",{{"fly_enabled",bit(0)},{"speed",s.fly_speed},{"scroll_adjustment",s.fly_scroll},{"camera_pitch",s.fly_pitch},{"hold_to_activate",s.fly_hold}}},
        {"[TRAINING]",{{"free_camera_enabled",bit(1)},{"teleport_enabled",bit(2)}}},
        {"[HUD]",{{"input_overlay",s.input},{"race_height_minimap",s.minimap},{"timer",s.timer},{"splits",s.splits},{"coordinates",bit(4)},
                {"layout",{{"input_overlay",profile_placement_json(s.hud.input)},{"race_height_minimap",profile_placement_json(s.hud.race)},
                    {"ghost_height",profile_placement_json(s.hud.ghost)},{"timer",profile_placement_json(s.hud.timer)},
                    {"coordinates",profile_placement_json(s.hud.coordinates)},{"race_cards",profile_placement_json(s.hud.race_cards)}}}}},
        {"[RACE]",{{"native_race_unlock",bit(5)},{"duration_seconds",s.race_seconds}}},
        {"[RESET]",{{"behavior",s.reset_behavior}}},
        {"[GHOSTS]",{{"limit",s.ghost_limit},{"playback_limit",s.ghost_playback_limit},{"native_model",s.ghost_model},{"height_hud",s.ghost_height},{"race_cards",s.ghost_cards},
                   {"opacity",s.ghost_opacity},{"cancel_on_assist",s.ghost_cancel_on_assist},{"auto_record",s.ghost_auto_record},
                   {"auto_play",s.ghost_auto_play},{"auto_best",s.ghost_auto_best},{"compatible_only",s.ghost_compatible_only},{"selected",ghosts},{"minimum_run_to_save",{{"mode",ghost_save_mode_name(s.ghost_save_minimum.mode)},
                   {"minimum_height_m",s.ghost_save_minimum.height_m},{"minimum_duration_minutes",s.ghost_save_minimum.minutes}}}}},
        {"[HOTKEYS]",{{"fly",s.action_keys[0]},{"free_camera",s.action_keys[1]},{"save_position",s.action_keys[2]},
                   {"teleport_to_saved_position",s.action_keys[3]},{"repeat_checkpoint",s.action_keys[4]},
                   {"split",s.action_keys[5]},{"reset_timer",s.action_keys[6]}}},
        {"[HITBOX]",{{"enabled",bit(3)},{"foot_position",s.foot},{"draw_hitbox",s.hitbox},{"proximity_based",s.nearby},
                   {"radius",s.radius},{"segments",s.segments},{"color",s.color}}},
        {"[TELEMETRY]",{{"detailed_capture",s.telemetry_detailed}}}
    };
}
template<typename T> inline bool profile_read_value(const profile_json& j,const char* key,T& out){
    auto i=j.find(key);if(i==j.end())return false;
    if constexpr(std::is_same_v<T,bool>){if(!i->is_boolean())return false;}
    else if constexpr(std::is_integral_v<T>){
        if(!i->is_number_integer())return false;
        if(i->is_number_unsigned()){if(i->get<std::uint64_t>()>static_cast<std::uint64_t>(std::numeric_limits<T>::max()))return false;}
        else {const auto v=i->get<std::int64_t>();if(v<std::numeric_limits<T>::min()||v>std::numeric_limits<T>::max())return false;}
    }else if constexpr(std::is_floating_point_v<T>){if(!i->is_number())return false;}
    else if constexpr(std::is_same_v<T,std::string>){if(!i->is_string())return false;}
    out=i->get<T>();return true;
}
inline bool read_profile_placement_json(const profile_json& j,hud_placement& p){
    return j.is_object()&&profile_read_value(j,"custom",p.custom)&&profile_read_value(j,"horizontal",p.horizontal)&&profile_read_value(j,"vertical",p.vertical);
}
inline std::optional<settings_profile> deserialize_profile_json(const profile_json& j){
    try{
        int version=0;settings_profile p;auto& s=p.settings;settings_profiles existing;
        if(!j.is_object()||!profile_read_value(j,"schema_version",version)||version!=1||
           !profile_read_value(j,"name",p.name)||!valid_profile_name(p.name)||existing.builtin(p.name))return {};
        if(j.contains("splits_auto")&&!profile_read_value(j,"splits_auto",s.splits_auto))return {};
        if(j.contains("splits_auto_save")&&!profile_read_value(j,"splits_auto_save",s.splits_auto_save))return {};
        if(j.contains("timing_rta")&&!profile_read_value(j,"timing_rta",s.timing_rta))return {};
        if(j.contains("save_both_timing_methods")&&!profile_read_value(j,"save_both_timing_methods",s.save_both_timing_methods))return {};
        if(j.contains("splits_path")&&!profile_read_value(j,"splits_path",s.splits_source.path))return {};
        if(j.contains("splits_map")&&!profile_read_value(j,"splits_map",s.splits_source.map))return {};
        if(j.contains("splits_match_legacy")&&!profile_read_value(j,"splits_match_legacy",s.splits_source.match_legacy))return {};
        if(j.contains("splits_match_corporate")&&!profile_read_value(j,"splits_match_corporate",s.splits_source.match_corporate))return {};
        if(!valid_split_source(s.splits_source))return {};
        const auto read_bit=[&](const profile_json& section,const char* key,unsigned bit){
            bool value=false;if(!profile_read_value(section,key,value))return false;
            if(value)s.feature_mask|=1u<<bit;return true;
        };
        const auto& f=j.at("[FLY]");const auto& t=j.at("[TRAINING]");const auto& h=j.at("[HUD]");const auto& r=j.at("[RACE]");
        const auto& g=j.at("[GHOSTS]");const auto& k=j.at("[HOTKEYS]");const auto& b=j.at("[HITBOX]");const auto& te=j.at("[TELEMETRY]");
        if(!read_bit(f,"fly_enabled",0)||!read_bit(t,"free_camera_enabled",1)||!read_bit(t,"teleport_enabled",2)||
           !read_bit(b,"enabled",3)||!read_bit(h,"coordinates",4)||!read_bit(r,"native_race_unlock",5)||
           !profile_read_value(f,"speed",s.fly_speed)||!profile_read_value(f,"scroll_adjustment",s.fly_scroll)||
           !profile_read_value(f,"camera_pitch",s.fly_pitch)||!profile_read_value(f,"hold_to_activate",s.fly_hold)||
           !profile_read_value(h,"input_overlay",s.input)||!profile_read_value(h,"race_height_minimap",s.minimap)||
           !profile_read_value(h,"timer",s.timer)||!profile_read_value(h,"splits",s.splits)||
           !profile_read_value(r,"duration_seconds",s.race_seconds)||!profile_read_value(g,"limit",s.ghost_limit)||
           !profile_read_value(g,"native_model",s.ghost_model)||!profile_read_value(g,"height_hud",s.ghost_height)||
           !profile_read_value(g,"race_cards",s.ghost_cards)||!profile_read_value(g,"opacity",s.ghost_opacity)||
           !profile_read_value(g,"cancel_on_assist",s.ghost_cancel_on_assist)||!profile_read_value(g,"auto_record",s.ghost_auto_record)||
           !profile_read_value(g,"auto_play",s.ghost_auto_play)||!profile_read_value(g,"auto_best",s.ghost_auto_best)||
           !profile_read_value(g,"compatible_only",s.ghost_compatible_only)||!profile_read_value(b,"foot_position",s.foot)||
           !profile_read_value(b,"draw_hitbox",s.hitbox)||!profile_read_value(b,"proximity_based",s.nearby)||
           !profile_read_value(b,"radius",s.radius)||!profile_read_value(b,"segments",s.segments)||
           !profile_read_value(te,"detailed_capture",s.telemetry_detailed))return {};
        if(const auto reset=j.find("[RESET]");reset!=j.end()){
            if(!reset->is_object()||!profile_read_value(*reset,"behavior",s.reset_behavior)||!valid_full_reset_behavior(s.reset_behavior))return {};
        }
        // Original "limit" controlled automatic picks only. Old profiles keep
        // that preference and default manual simultaneous playback to 16.
        if(g.contains("playback_limit")&&!profile_read_value(g,"playback_limit",s.ghost_playback_limit))return {};
        // Earlier JSON files and legacy text profiles default to saving every run.
        if(const auto filter=g.find("minimum_run_to_save");filter!=g.end()){
            std::string mode;
            if(!filter->is_object()||!profile_read_value(*filter,"mode",mode)||
               !profile_read_value(*filter,"minimum_height_m",s.ghost_save_minimum.height_m)||
               !profile_read_value(*filter,"minimum_duration_minutes",s.ghost_save_minimum.minutes))return {};
            if(mode=="off")s.ghost_save_minimum.mode=ghost_save_mode::all;
            else if(mode=="height")s.ghost_save_minimum.mode=ghost_save_mode::height;
            else if(mode=="duration")s.ghost_save_minimum.mode=ghost_save_mode::duration;
            else if(mode=="height_or_duration")s.ghost_save_minimum.mode=ghost_save_mode::either;
            else if(mode=="height_and_duration")s.ghost_save_minimum.mode=ghost_save_mode::both;
            else return {};
        }
        const auto& layout=h.at("layout");
        if(!read_profile_placement_json(layout.at("input_overlay"),s.hud.input)||
           !read_profile_placement_json(layout.at("race_height_minimap"),s.hud.race)||
           !read_profile_placement_json(layout.at("ghost_height"),s.hud.ghost)||
           !read_profile_placement_json(layout.at("timer"),s.hud.timer)||
           !read_profile_placement_json(layout.at("coordinates"),s.hud.coordinates)||
           !read_profile_placement_json(layout.at("race_cards"),s.hud.race_cards))return {};
        static constexpr const char* keys[]={"fly","free_camera","save_position","teleport_to_saved_position","repeat_checkpoint","split","reset_timer"};
        for(size_t i=0;i<s.action_keys.size();++i)if(!profile_read_value(k,keys[i],s.action_keys[i]))return {};
        const auto& color=b.at("color");
        if(!color.is_array()||color.size()!=s.color.size())return {};
        for(size_t i=0;i<s.color.size();++i){if(!color[i].is_number())return {};s.color[i]=color[i].get<float>();}
        const auto& selected=g.at("selected");
        if(!selected.is_array()||selected.size()>ghost_max_active)return {};
        for(const auto& item:selected){
            ghost_profile_choice choice;
            if(!item.is_object()||!profile_read_value(item,"map",choice.map)||!profile_read_value(item,"build",choice.build)||
               !profile_read_value(item,"label",choice.label))return {};
            s.ghost_selection.push_back(std::move(choice));
        }
        if(!valid_mod_settings(s))return {};
        return p;
    } catch(...) {return {};}
}
}
