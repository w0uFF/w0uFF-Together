#pragma once
#include <cstdint>
#include <mutex>
#include <array>
#include <string_view>
#include <algorithm>
#include <cmath>

namespace wouff {
enum class input_action : unsigned {forward,left,back,right,jump,sprint,use,pull,count};
inline int input_action_index(std::string_view action,int axis_sign=1) noexcept {
    using A=input_action;
    if(action=="MoveForward")return axis_sign==0?-1:static_cast<int>(axis_sign>0?A::forward:A::back);
    if(action=="MoveRight")return axis_sign==0?-1:static_cast<int>(axis_sign>0?A::right:A::left);
    if(action=="Jump")return static_cast<int>(A::jump);
    if(action=="Sprint")return static_cast<int>(A::sprint);
    if(action=="Use")return static_cast<int>(A::use);
    if(action=="Pull")return static_cast<int>(A::pull);
    return -1;
}
inline constexpr unsigned input_binding_actions=static_cast<unsigned>(input_action::count);
inline constexpr unsigned input_binding_slots=4;
struct input_binding_key {
    char name[64]{};
    bool down=false;
};
struct input_action_bindings {
    std::array<input_binding_key,input_binding_slots> keys{};
    unsigned count=0;
    bool partial=false;
};
struct input_binding_set {
    std::array<input_action_bindings,input_binding_actions> actions{};
    bool resolved=false,controller=false;
};
inline std::string_view input_key_name(const input_binding_key& key) noexcept {return key.name;}
inline int append_input_binding(input_action_bindings& row,std::string_view name) noexcept {
    if(name.empty()||name.size()>=sizeof(input_binding_key::name)){row.partial=true;return -1;}
    for(unsigned i=0;i<row.count;++i)if(input_key_name(row.keys[i])==name)return -1;
    if(row.count>=row.keys.size()){row.partial=true;return -1;}
    const unsigned i=row.count++;
    std::copy(name.begin(),name.end(),row.keys[i].name);
    return static_cast<int>(i);
}
inline std::string_view input_key_label(std::string_view name) noexcept {
    if(name=="SpaceBar")return "Space";
    if(name=="LeftShift")return "L Shift";if(name=="RightShift")return "R Shift";
    if(name=="LeftControl")return "L Ctrl";if(name=="RightControl")return "R Ctrl";
    if(name=="LeftAlt")return "L Alt";if(name=="RightAlt")return "R Alt";
    if(name=="LeftMouseButton")return "LMB";if(name=="RightMouseButton")return "RMB";
    if(name=="MiddleMouseButton")return "MMB";if(name=="ThumbMouseButton")return "Mouse 4";if(name=="ThumbMouseButton2")return "Mouse 5";
    if(name=="MouseScrollUp")return "Wheel Up";if(name=="MouseScrollDown")return "Wheel Down";
    if(name=="Gamepad_FaceButton_Bottom")return "Pad South";if(name=="Gamepad_FaceButton_Top")return "Pad North";
    if(name=="Gamepad_FaceButton_Left")return "Pad West";if(name=="Gamepad_FaceButton_Right")return "Pad East";
    if(name=="Gamepad_LeftX")return "L Stick X";if(name=="Gamepad_LeftY")return "L Stick Y";
    if(name=="Gamepad_RightX")return "R Stick X";if(name=="Gamepad_RightY")return "R Stick Y";
    return name;
}
inline bool input_wheel_pressed(std::string_view name,bool up,bool down) noexcept {
    return (name=="MouseScrollUp"&&up)||(name=="MouseScrollDown"&&down);
}
inline bool input_binding_refresh_due(uint64_t now,uint64_t last,bool identity_changed) noexcept {
    return identity_changed||!last||now<last||now-last>=250;
}
// An axis-1D digital mapping begins with X=+1. Apply verified native
// modifiers in order; an unknown transform must never invent a direction.
using input_axis_vector=std::array<double,3>;
inline void input_axis_negate(input_axis_vector& v,bool x,bool y,bool z) noexcept {
    if(x)v[0]=-v[0];if(y)v[1]=-v[1];if(z)v[2]=-v[2];
}
inline void input_axis_scale(input_axis_vector& v,double x,double y,double z) noexcept {
    v[0]*=x;v[1]*=y;v[2]*=z;
}
inline void input_axis_swizzle(input_axis_vector& v,unsigned a,unsigned b,unsigned c) noexcept {
    if(a<3&&b<3&&c<3)v={v[a],v[b],v[c]};else v={};
}
inline int input_axis_sign(const input_axis_vector& v) noexcept {
    return std::isfinite(v[0])&&std::abs(v[0])>1e-8?(v[0]>0?1:-1):0;
}
// Small independent channel: copied native bindings and state, no game
// objects, no button history, no allocations in the render mailbox.

struct input_overlay_sample {
    bool input_overlay_valid=false, input_native_jump=false,input_grounded=false;
    double input_forward=0,input_right=0,input_yaw=0,input_pitch=0,input_speed=0;
    uint64_t captured_ms=0;
    input_binding_set bindings{};
};
inline constexpr uint64_t input_overlay_max_age_ms=250;
inline bool input_sample_fresh(const input_overlay_sample& s,uint64_t now) noexcept {
    return s.input_overlay_valid && now>=s.captured_ms &&
           now-s.captured_ms<=input_overlay_max_age_ms;
}
class input_overlay_mailbox {
    std::mutex mutex_;
    input_overlay_sample sample_{};
public:
    void publish(const input_overlay_sample& sample) noexcept {
        const std::lock_guard<std::mutex> guard(mutex_);
        sample_=sample;
    }
    bool try_read(input_overlay_sample& out) noexcept {
        const std::unique_lock<std::mutex> guard(mutex_,std::try_to_lock);
        if(!guard.owns_lock())return false;
        out=sample_;
        return true;
    }
};
}
