#pragma once
#include "hud_placement.hpp"
#include "ghost_save_filter.hpp"
#include "full_reset_policy.hpp"
#include "ghost_limits.hpp"
#include "split_source.hpp"
#include <array>
#include <algorithm>
#include <string_view>
#include <cmath>
#include <iomanip>
#include <locale>
#include <optional>
#include <string>
#include <vector>
namespace wouff {
struct ghost_profile_choice {
    std::string map,build,label;
    bool operator==(const ghost_profile_choice&)const=default;
};
inline bool valid_profile_ghost_token(std::string_view token) noexcept{
    if(token.empty()||token.size()>96)return false;
    return std::all_of(token.begin(),token.end(),[](char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-';});
}
struct mod_settings {
    // feature gates are indexed by the registry; no transient action state.
    unsigned feature_mask=0;
    bool input=false,minimap=false,timer=false,splits=false;
    split_source splits_source{};
    bool splits_auto_save=true,splits_auto=true;
    bool timing_rta=true,save_both_timing_methods=true;
    bool fly_scroll=true,fly_pitch=true,fly_hold=false;
    float fly_speed=600.f;
    int race_seconds=0,ghost_limit=10,ghost_playback_limit=static_cast<int>(ghost_default_active);
    int reset_behavior=static_cast<int>(full_reset_behavior::restart);
    bool ghost_model=true,ghost_height=true,ghost_cards=true,ghost_cancel_on_assist=false;float ghost_opacity=.82f;
    bool ghost_auto_record=true,ghost_auto_play=false,ghost_auto_best=false,ghost_compatible_only=true;
    std::vector<ghost_profile_choice> ghost_selection;
    ghost_save_filter ghost_save_minimum{};
    bool telemetry_detailed=true;
    std::array<int,7> action_keys{{'N',118,'Z','Q',119,33,34}};
    hud_layout_settings hud{};
    bool foot=false,hitbox=false,nearby=false;
    float radius=200.f;int segments=32;
    std::array<float,4> color{{1.f,1.f,1.f,1.f}};
    bool operator==(const mod_settings&)const=default;
};
inline mod_settings training_settings(){
    mod_settings s;s.feature_mask=(1u<<0)|(1u<<2);
    s.input=true;s.timer=true;s.splits=true;s.ghost_auto_record=true;return s;
}
inline bool valid_mod_settings(const mod_settings& s){
    if(s.feature_mask>63||!std::isfinite(s.fly_speed)||s.fly_speed<100||s.fly_speed>100000||
       (s.race_seconds!=0&&s.race_seconds<60)||!valid_ghost_playback_limit(s.ghost_limit)||!valid_ghost_playback_limit(s.ghost_playback_limit)||
       !std::isfinite(s.ghost_opacity)||s.ghost_opacity<.10f||s.ghost_opacity>1.f||!valid_hud_layout(s.hud)||!std::isfinite(s.radius)||s.radius<1||s.radius>5000||
       s.segments<1||s.segments>100)return false;
    if(!valid_split_source(s.splits_source)||s.ghost_selection.size()>ghost_max_active||!valid_ghost_save_filter(s.ghost_save_minimum)||!valid_full_reset_behavior(s.reset_behavior))return false;
    for(size_t i=0;i<s.ghost_selection.size();++i){const auto& g=s.ghost_selection[i];
        if(!valid_profile_ghost_token(g.map)||!valid_profile_ghost_token(g.build)||!valid_profile_ghost_token(g.label)||
           std::find(s.ghost_selection.begin(),s.ghost_selection.begin()+i,g)!=s.ghost_selection.begin()+i)return false;
    }
    for(int k:s.action_keys)if(k<1||k>254)return false;
    for(float c:s.color)if(!std::isfinite(c)||c<0||c>1)return false;
    return true;
}
inline std::string profile_key(std::string name){for(auto& c:name)if(c>='A'&&c<='Z')c=static_cast<char>(c+32);return name;}
inline void retarget_profile_reference(std::string& ref,const std::string& old_name,const std::string& new_name){
    if(profile_key(ref)==profile_key(old_name))ref=new_name;
}
inline bool valid_profile_name(const std::string& n){
    if(n.empty()||n.size()>80||n.front()==' '||n.back()==' ')return false;
    for(unsigned char c:n)if(c<32||c==127)return false;
    return true;
}
struct settings_profile {std::string name;mod_settings settings;bool operator==(const settings_profile&)const=default;};
struct settings_profiles {
    std::vector<settings_profile> entries;
    std::string startup="Default";
    const mod_settings* find(const std::string& name)const{
        const auto key=profile_key(name);
        for(const auto& p:entries)if(profile_key(p.name)==key)return &p.settings;
        return nullptr;
    }
    bool builtin(const std::string& n)const{auto k=profile_key(n);return k=="default"||k=="speedrun training";}
    bool contains(const std::string& n)const{return builtin(n)||find(n);}
    bool upsert(const std::string& name,const mod_settings& s,bool overwrite){
        if(!valid_profile_name(name)||builtin(name)||!valid_mod_settings(s))return false;
        for(auto& p:entries)if(profile_key(p.name)==profile_key(name)){
            if(!overwrite)return false;
            p.settings=s;return true;
        }
        if(entries.size()>=4096)return false;
        entries.push_back({name,s});return true;
    }
    // Case-only renames are rejected: Windows treats those paths as the same
    // file. The target must be an unused, valid non-built-in name.
    bool rename(const std::string& old_name,const std::string& new_name){
        const auto old_key=profile_key(old_name),new_key=profile_key(new_name);
        if(builtin(old_name)||!valid_profile_name(new_name)||builtin(new_name)||old_key==new_key||contains(new_name))return false;
        for(auto& p:entries)if(profile_key(p.name)==old_key){
            p.name=new_name;
            retarget_profile_reference(startup,old_name,new_name);
            return true;
        }
        return false;
    }
    bool remove(const std::string& name){
        if(builtin(name))return false;
        for(auto i=entries.begin();i!=entries.end();++i)if(profile_key(i->name)==profile_key(name)){
            if(profile_key(startup)==profile_key(name))startup="Default";
            entries.erase(i);return true;
        }
        return false;
    }
    mod_settings choose(const std::string& name)const{
        if(profile_key(name)=="speedrun training")return training_settings();
        if(auto p=find(name))return *p;
        return {};
    }
    bool operator==(const settings_profiles&)const=default;
};
inline bool write_settings_profiles(std::ostream& out,const settings_profiles& p){
    if(!p.contains(p.startup)||p.entries.size()>4096)return false;
    out.imbue(std::locale::classic());out<<std::setprecision(9);
    const bool with_timing=std::any_of(p.entries.begin(),p.entries.end(),[](const auto& e){return !e.settings.timing_rta||!e.settings.save_both_timing_methods;});
    const bool with_autosplit=with_timing||std::any_of(p.entries.begin(),p.entries.end(),[](const auto& e){return !e.settings.splits_auto;});
    const bool with_corporate=with_autosplit||std::any_of(p.entries.begin(),p.entries.end(),[](const auto& e){return !e.settings.splits_source.match_corporate;});
    const bool with_source=with_corporate||std::any_of(p.entries.begin(),p.entries.end(),[](const auto& e){return e.settings.splits_source!=split_source{}||!e.settings.splits_auto_save;});
    const bool extended=with_source||std::any_of(p.entries.begin(),p.entries.end(),[](const auto& e){const auto& s=e.settings;return s.ghost_playback_limit!=static_cast<int>(ghost_default_active)||s.ghost_limit>static_cast<int>(ghost_default_active)||s.ghost_selection.size()>ghost_default_active;});
    out<<(with_timing?"WOUFF_SETTINGS_V12 ":with_autosplit?"WOUFF_SETTINGS_V11 ":with_corporate?"WOUFF_SETTINGS_V10 ":with_source?"WOUFF_SETTINGS_V9 ":extended?"WOUFF_SETTINGS_V8 ":"WOUFF_SETTINGS_V7 ")<<std::quoted(p.startup)<<' '<<p.entries.size()<<'\n';
    for(const auto& e:p.entries){
        const auto& s=e.settings;
        if(!valid_profile_name(e.name)||p.builtin(e.name)||!valid_mod_settings(s))return false;
        out<<std::quoted(e.name)<<' '<<s.feature_mask<<' '<<s.input<<' '<<s.minimap<<' '<<s.timer<<' '<<s.splits<<' '
           <<s.fly_scroll<<' '<<s.fly_pitch<<' '<<s.fly_hold<<' '<<s.fly_speed<<' '<<s.race_seconds<<' '<<s.ghost_limit;
        for(auto k:s.action_keys)out<<' '<<k;
        for(auto v:{s.hud.input,s.hud.race,s.hud.ghost,s.hud.timer,s.hud.coordinates,s.hud.race_cards})out<<' '<<v.custom<<' '<<v.horizontal<<' '<<v.vertical;
        out<<' '<<s.foot<<' '<<s.hitbox<<' '<<s.nearby<<' '<<s.radius<<' '<<s.segments;
        for(auto c:s.color)out<<' '<<c;
        out<<' '<<s.ghost_model<<' '<<s.ghost_height<<' '<<s.ghost_cards<<' '<<s.ghost_opacity<<' '<<s.ghost_cancel_on_assist;
        out<<' '<<s.ghost_auto_record<<' '<<s.ghost_auto_play<<' '<<s.ghost_auto_best<<' '<<false<<' '<<s.ghost_compatible_only<<' '<<s.ghost_selection.size();
        for(const auto& g:s.ghost_selection)out<<' '<<g.map<<' '<<g.build<<' '<<g.label;
        out<<' '<<s.telemetry_detailed<<' '<<s.reset_behavior;if(extended)out<<' '<<s.ghost_playback_limit;if(with_source)out<<' '<<std::quoted(s.splits_source.path)<<' '<<std::quoted(s.splits_source.map)<<' '<<s.splits_source.match_legacy<<' '<<s.splits_auto_save;if(with_corporate)out<<' '<<s.splits_source.match_corporate;if(with_autosplit)out<<' '<<s.splits_auto;if(with_timing)out<<' '<<s.timing_rta<<' '<<s.save_both_timing_methods;out<<'\n';
    }
    return out.good();
}
inline std::optional<settings_profiles> read_settings_profiles(std::istream& source){
    std::string bytes;char c;while(source.get(c)){if(bytes.size()>=2*1024*1024)return {};bytes+=c;}if(!source.eof())return {};
    std::istringstream in(bytes);in.imbue(std::locale::classic());
    settings_profiles p;std::string magic;size_t n=0;
    if(!(in>>magic>>std::quoted(p.startup)>>n)||(magic!="WOUFF_SETTINGS_V1"&&magic!="WOUFF_SETTINGS_V2"&&magic!="WOUFF_SETTINGS_V3"&&magic!="WOUFF_SETTINGS_V4"&&magic!="WOUFF_SETTINGS_V5"&&magic!="WOUFF_SETTINGS_V6"&&magic!="WOUFF_SETTINGS_V7"&&magic!="WOUFF_SETTINGS_V8"&&magic!="WOUFF_SETTINGS_V9"&&magic!="WOUFF_SETTINGS_V10"&&magic!="WOUFF_SETTINGS_V11"&&magic!="WOUFF_SETTINGS_V12")||n>4096)return {};
    const bool v12=magic=="WOUFF_SETTINGS_V12";const bool v11=v12||magic=="WOUFF_SETTINGS_V11";const bool v10=v11||magic=="WOUFF_SETTINGS_V10";if(v10)magic="WOUFF_SETTINGS_V9";
    for(size_t i=0;i<n;++i){
        std::string name;mod_settings s;
        if(!(in>>std::quoted(name)>>s.feature_mask>>s.input>>s.minimap>>s.timer>>s.splits>>
             s.fly_scroll>>s.fly_pitch>>s.fly_hold>>s.fly_speed>>s.race_seconds>>s.ghost_limit))return {};
        for(auto& k:s.action_keys)if(!(in>>k))return {};
        for(auto v:{&s.hud.input,&s.hud.race,&s.hud.ghost,&s.hud.timer})if(!(in>>v->custom>>v->horizontal>>v->vertical))return {};
        if(magic!="WOUFF_SETTINGS_V1"){auto& v=s.hud.coordinates;if(!(in>>v.custom>>v.horizontal>>v.vertical))return {};}
        if(magic=="WOUFF_SETTINGS_V3"||magic=="WOUFF_SETTINGS_V4"||magic=="WOUFF_SETTINGS_V5"||magic=="WOUFF_SETTINGS_V6"||magic=="WOUFF_SETTINGS_V7"||magic=="WOUFF_SETTINGS_V8"||magic=="WOUFF_SETTINGS_V9"){auto& v=s.hud.race_cards;if(!(in>>v.custom>>v.horizontal>>v.vertical))return {};}
        if(!(in>>s.foot>>s.hitbox>>s.nearby>>s.radius>>s.segments))return {};
        for(auto& color:s.color)if(!(in>>color))return {};
        if((magic=="WOUFF_SETTINGS_V3"||magic=="WOUFF_SETTINGS_V4"||magic=="WOUFF_SETTINGS_V5"||magic=="WOUFF_SETTINGS_V6"||magic=="WOUFF_SETTINGS_V7"||magic=="WOUFF_SETTINGS_V8"||magic=="WOUFF_SETTINGS_V9")&&!(in>>s.ghost_model>>s.ghost_height>>s.ghost_cards>>s.ghost_opacity))return {};
        if((magic=="WOUFF_SETTINGS_V4"||magic=="WOUFF_SETTINGS_V5"||magic=="WOUFF_SETTINGS_V6"||magic=="WOUFF_SETTINGS_V7"||magic=="WOUFF_SETTINGS_V8"||magic=="WOUFF_SETTINGS_V9")&&!(in>>s.ghost_cancel_on_assist))return {};
        if(magic=="WOUFF_SETTINGS_V5"||magic=="WOUFF_SETTINGS_V6"||magic=="WOUFF_SETTINGS_V7"||magic=="WOUFF_SETTINGS_V8"||magic=="WOUFF_SETTINGS_V9"){
            size_t count=0;bool retired_physical_pose=false; // V5 legacy field: consume, never enable.
            if(!(in>>s.ghost_auto_record>>s.ghost_auto_play>>s.ghost_auto_best>>retired_physical_pose>>s.ghost_compatible_only>>count)||count>((magic=="WOUFF_SETTINGS_V8"||magic=="WOUFF_SETTINGS_V9")?ghost_max_active:ghost_default_active))return {};
            for(size_t j=0;j<count;++j){ghost_profile_choice g;if(!(in>>g.map>>g.build>>g.label))return {};s.ghost_selection.push_back(std::move(g));}
        }
        if((magic=="WOUFF_SETTINGS_V6"||magic=="WOUFF_SETTINGS_V7"||magic=="WOUFF_SETTINGS_V8"||magic=="WOUFF_SETTINGS_V9")&&!(in>>s.telemetry_detailed))return {};
        if((magic=="WOUFF_SETTINGS_V7"||magic=="WOUFF_SETTINGS_V8"||magic=="WOUFF_SETTINGS_V9")&&!(in>>s.reset_behavior))return {};
        if((magic=="WOUFF_SETTINGS_V8"||magic=="WOUFF_SETTINGS_V9")&&!(in>>s.ghost_playback_limit))return {};
        if(magic=="WOUFF_SETTINGS_V9"&&!(in>>std::quoted(s.splits_source.path)>>std::quoted(s.splits_source.map)>>s.splits_source.match_legacy>>s.splits_auto_save))return {};
        if(v10&&!(in>>s.splits_source.match_corporate))return {};
        if(v11&&!(in>>s.splits_auto))return {};
        if(v12&&!(in>>s.timing_rta>>s.save_both_timing_methods))return {};
        if(!p.upsert(name,s,false))return {};
    }
    std::string rest;if(in>>rest||!p.contains(p.startup))return {};
    return p;
}
}
