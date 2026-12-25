#pragma once
#include <algorithm>
#include <cmath>
#include <array>
#include <istream>
#include <ostream>
#include <optional>
#include <sstream>
#include <locale>
#include <string>

namespace wouff {
struct hud_position {float x=0.f,y=0.f;};
struct hud_placement {
    bool custom=false;
    int horizontal=0,vertical=0;
    bool operator==(const hud_placement&) const = default;

    static hud_placement from_position(float screen_w,float screen_h,float width,float height,
                                       hud_position target,float margin=8.f) noexcept {
        if(!std::isfinite(screen_w)||!std::isfinite(screen_h)||!std::isfinite(width)||!std::isfinite(height)||
           !std::isfinite(target.x)||!std::isfinite(target.y)||!std::isfinite(margin)||
           screen_w<=0.f||screen_h<=0.f||width<=0.f||height<=0.f)return {};
        margin=std::max(0.f,margin);
        const float safe_x=width+margin*2.f<=screen_w?margin:0.f;
        const float safe_y=height+margin*2.f<=screen_h?margin:0.f;
        const float max_x=std::max(safe_x,screen_w-width-safe_x);
        const float max_y=std::max(safe_y,screen_h-height-safe_y);
        const auto scale=[](float v,float lo,float hi){
            return hi>lo?static_cast<int>(std::lround(100.f*std::clamp((v-lo)/(hi-lo),0.f,1.f))):0;
        };
        return {true,scale(target.x,safe_x,max_x),scale(target.y,safe_y,max_y)};
    }

    static hud_position locate(float screen_w,float screen_h,float width,float height,
                               hud_position preferred,const hud_placement& choice,float margin=8.f) noexcept {
        if(!std::isfinite(screen_w)||!std::isfinite(screen_h)||!std::isfinite(width)||!std::isfinite(height)||
           !std::isfinite(margin)||screen_w<=0.f||screen_h<=0.f||width<=0.f||height<=0.f)return {};
        margin=std::max(0.f,margin);
        const float safe_x=width+margin*2.f<=screen_w?margin:0.f;
        const float safe_y=height+margin*2.f<=screen_h?margin:0.f;
        const float max_x=std::max(safe_x,screen_w-width-safe_x);
        const float max_y=std::max(safe_y,screen_h-height-safe_y);
        if(choice.custom){
            const auto x=std::clamp(choice.horizontal,0,100)/100.f;
            const auto y=std::clamp(choice.vertical,0,100)/100.f;
            return {safe_x+(max_x-safe_x)*x,safe_y+(max_y-safe_y)*y};
        }
        if(!std::isfinite(preferred.x))preferred.x=safe_x;
        if(!std::isfinite(preferred.y))preferred.y=safe_y;
        return {std::clamp(preferred.x,safe_x,max_x),std::clamp(preferred.y,safe_y,max_y)};
    }
};

struct hud_layout_settings {
    hud_placement input{false,97,86},race{false,100,10},ghost{false,100,100},timer{false,0,25},coordinates{false,0,0},race_cards{false,0,45};
    bool operator==(const hud_layout_settings&) const = default;
};
inline bool valid_hud_layout(const hud_layout_settings& s) noexcept {
    const auto valid=[](const hud_placement& p){return p.horizontal>=0&&p.horizontal<=100&&p.vertical>=0&&p.vertical<=100;};
    return valid(s.input)&&valid(s.race)&&valid(s.ghost)&&valid(s.timer)&&valid(s.coordinates)&&valid(s.race_cards);
}
inline bool write_hud_layout(std::ostream& out,const hud_layout_settings& s){
    if(!valid_hud_layout(s))return false;
    out.imbue(std::locale::classic());
    out<<"WOUFF_HUD_LAYOUT_V3\n";
    const auto line=[&](const char* key,const hud_placement& p){
        out<<key<<' '<<(p.custom?1:0)<<' '<<p.horizontal<<' '<<p.vertical<<'\n';
    };
    line("input",s.input);line("race",s.race);line("ghost",s.ghost);line("timer",s.timer);line("coordinates",s.coordinates);line("race_cards",s.race_cards);
    return out.good();
}
inline std::optional<hud_layout_settings> read_hud_layout(std::istream& in){
    std::string text;char ch{};
    while(in.get(ch)){
        if(text.size()>=512)return {};
        text.push_back(ch);
    }
    if(!in.eof())return {};
    std::istringstream parser(text);parser.imbue(std::locale::classic());
    std::string header;
    if(!(parser>>header)||(header!="WOUFF_HUD_LAYOUT_V1"&&header!="WOUFF_HUD_LAYOUT_V2"&&header!="WOUFF_HUD_LAYOUT_V3"))return {};
    hud_layout_settings result;
    const auto parse=[&](const char* expected,hud_placement& p){
        std::string key;int custom=-1;
        if(!(parser>>key>>custom>>p.horizontal>>p.vertical)||key!=expected||(custom!=0&&custom!=1))return false;
        p.custom=custom==1;return true;
    };
    if(!parse("input",result.input)||!parse("race",result.race)||!parse("ghost",result.ghost)||!parse("timer",result.timer)||
        (header!="WOUFF_HUD_LAYOUT_V1"&&!parse("coordinates",result.coordinates))||
        (header=="WOUFF_HUD_LAYOUT_V3"&&!parse("race_cards",result.race_cards))||!valid_hud_layout(result))return {};
    std::string extra;if(parser>>extra)return {};
    return result;
}
}
