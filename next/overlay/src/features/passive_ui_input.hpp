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
        if(edge==ui_input_edge::focus){held_=0;return true;}
        if(edge==ui_input_edge::capture_changed)return interactive||held_!=0;
        if(interactive)return true;
        // A release can finish a gesture started while the mod was open,
        // but passive HUDs never acquire native mouse capture.
        return (edge==ui_input_edge::pointer_up&&prior)||edge==ui_input_edge::key_up;
    }
};
// Native dispatch is independent of ImGui's routing. Keep gesture ownership
// until the release so closing the mod cannot click the game underneath.
class native_pointer_input {
    unsigned overlay_held_=0;
    unsigned game_held_=0;
public:
    void focus_lost() noexcept { overlay_held_=game_held_=0; }
    bool route_buttons(bool open,unsigned down,unsigned up) noexcept {
        // The same routine handles both legacy mouse edges and raw packets.
        // A game-owned release must reach the game even if the menu opened
        // during the press; otherwise native controls can remain held.
        const bool consume=!(game_held_&up) && (open||(overlay_held_&up));
        if(consume){
            overlay_held_|=down;
            game_held_&=~down;
        }else{
            game_held_|=down;
            overlay_held_&=~down;
        }
        game_held_&=~up;
        overlay_held_&=~up;
        return consume;
    }
    bool route_motion(bool open,unsigned physical_buttons=~0u) const noexcept {
        return open || (overlay_held_&physical_buttons)!=0;
    }
    bool route_scroll(bool open) const noexcept { return open; }
};
}
