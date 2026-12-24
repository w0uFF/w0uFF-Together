#pragma once
namespace wouff {
enum class ui_input_edge { other, pointer_down, pointer_up, key_up, focus, capture_changed };
class passive_ui_input {
    unsigned held_=0;
public:
    bool route(bool was_open,bool open,ui_input_edge edge,unsigned bit=0) noexcept {
        const bool interactive=was_open||open;
        const bool prior=bit&&(held_&bit);
        if(edge==ui_input_edge::pointer_down&&interactive)held_|=bit;
        if(edge==ui_input_edge::pointer_up)held_&=~bit;
        if(edge==ui_input_edge::focus)return true;
        if(edge==ui_input_edge::capture_changed)return interactive||held_!=0;
        if(interactive)return true;
        // A release can finish a gesture started while the mod was open,
        // but passive HUDs never acquire native mouse capture.
        return (edge==ui_input_edge::pointer_up&&prior)||edge==ui_input_edge::key_up;
    }
};
}
