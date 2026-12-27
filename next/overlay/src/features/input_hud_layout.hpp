#pragma once
#include "features/input_overlay_sample.hpp"

namespace wouff {
// The original keyboard-shaped HUD has semantic movement positions and
// four physical mouse indicators. Each digital key is shown once, even
// when several active native actions share it.
enum class input_hud_slot : unsigned {
    forward,left,back,right,sprint,use_pull,jump,mouse_left,mouse_right,wheel_up,wheel_down,count
};
struct input_hud_key {
    std::string_view name;
    unsigned actions=0;
    bool down=false;
    bool directional=false; // opposing stick directions are distinct indicators
};
struct input_hud_group {
    std::array<input_hud_key,8> keys{};
    unsigned count=0;
    bool unknown=false,partial=false,claimed=false;
};
struct input_hud_layout {
    std::array<input_hud_group,static_cast<unsigned>(input_hud_slot::count)> groups{};
    const input_hud_group& operator[](input_hud_slot slot)const noexcept{return groups[static_cast<unsigned>(slot)];}
};
inline constexpr unsigned input_hud_action_bit(input_action a)noexcept{return 1u<<static_cast<unsigned>(a);}
inline constexpr bool input_hud_stick_axis(std::string_view name)noexcept{
    return name=="Gamepad_LeftX"||name=="Gamepad_LeftY"||name=="Gamepad_RightX"||name=="Gamepad_RightY";
}
inline input_hud_layout make_input_hud_layout(const input_binding_set& native,bool fresh,
        const std::array<bool,4>& mouse) noexcept {
    using A=input_action;using S=input_hud_slot;
    input_hud_layout out;
    const auto add=[&](S slot,std::string_view name,bool down,unsigned actions,bool directional){
        auto& group=out.groups[static_cast<unsigned>(slot)];
        if(name.empty()){group.partial=true;return;}
        for(auto& existing_group:out.groups)for(unsigned i=0;i<existing_group.count;++i){
            auto& key=existing_group.keys[i];
            if(key.name!=name||(directional&&key.directional))continue;
            key.actions|=actions;key.down|=fresh&&down;group.claimed=true;return;
        }
        if(group.count>=group.keys.size()){group.partial=true;return;}
        group.keys[group.count++]={name,actions,fresh&&down,directional};
    };
    const auto action=[&](S slot,A a,bool movement=false){
        auto& group=out.groups[static_cast<unsigned>(slot)];
        if(!native.resolved){group.unknown=true;return;}
        const auto& row=native.actions[static_cast<unsigned>(a)];
        group.partial|=row.partial;
        for(unsigned n=0;n<row.count&&n<row.keys.size();++n){
            const auto& key=row.keys[n];const auto name=input_key_name(key);
            add(slot,name,key.down,input_hud_action_bit(a),movement&&native.controller&&input_hud_stick_axis(name));
        }
    };
    action(S::forward,A::forward,true);action(S::left,A::left,true);
    action(S::back,A::back,true);action(S::right,A::right,true);
    constexpr std::array<S,4> mouse_slots{S::mouse_left,S::mouse_right,S::wheel_up,S::wheel_down};
    constexpr std::array<std::string_view,4> mouse_names{"LeftMouseButton","RightMouseButton","MouseScrollUp","MouseScrollDown"};
    for(unsigned n=0;n<mouse_slots.size();++n)add(mouse_slots[n],mouse_names[n],mouse[n],0,false);
    action(S::sprint,A::sprint);
    action(S::use_pull,A::use);action(S::use_pull,A::pull);
    action(S::jump,A::jump);
    return out;
}
inline std::string_view input_hud_key_label(std::string_view name,bool wide)noexcept{
    if(name=="MouseScrollUp")return wide?"SCROLL UP":"Scr Up";
    if(name=="MouseScrollDown")return wide?"SCROLL DOWN":"Scr Dn";
    if(name=="Gamepad_LeftX")return "LS X";if(name=="Gamepad_LeftY")return "LS Y";
    if(name=="Gamepad_RightX")return "RS X";if(name=="Gamepad_RightY")return "RS Y";
    return input_key_label(name);
}
struct input_hud_rect {float x,y,w,h;};
inline constexpr std::array<input_hud_rect,static_cast<unsigned>(input_hud_slot::count)> input_hud_rects{{
    {54,34,36,31},{14,70,36,31},{54,70,36,31},{94,70,36,31},
    {14,106,58,31},{76,106,54,31},{14,142,116,31},
    {144,34,62,31},{210,34,68,31},{144,70,134,31},{144,106,134,31}
}};
inline constexpr float input_hud_width=292.f,input_hud_height=250.f;
struct input_hud_chip_layout {unsigned count,columns,rows;float width,height,gap;bool overflow;};
inline constexpr input_hud_chip_layout make_input_hud_chips(input_hud_rect rect,unsigned keys)noexcept{
    const unsigned capacity=rect.w>=90.f?4u:2u;
    const unsigned count=std::min(keys,capacity);
    const unsigned columns=count>=2&&rect.w>=90.f?2u:1u;
    const unsigned rows=std::max(1u,(count+columns-1u)/columns);
    constexpr float gap=3.f;
    return {count,columns,rows,(rect.w-gap*static_cast<float>(columns-1))/static_cast<float>(columns),
        (rect.h-gap*static_cast<float>(rows-1))/static_cast<float>(rows),gap,keys>capacity};
}
}
