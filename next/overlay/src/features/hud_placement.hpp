#pragma once
#include <algorithm>
#include <cmath>

namespace wouff {
struct hud_position {float x=0.f,y=0.f;};
struct hud_placement {
    bool custom=false;
    int horizontal=0,vertical=0;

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
}
