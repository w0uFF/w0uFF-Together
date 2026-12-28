#pragma once
#include <cstdint>
namespace wouff {
// Windows XInput values copied into a platform-independent snapshot.
struct menu_pad_state {
    unsigned buttons=0,left_trigger=0,right_trigger=0;
    int lx=0,ly=0,rx=0,ry=0;
};
constexpr bool menu_pad_neutral(const menu_pad_state& s) noexcept {
    const auto within=[](int v,int z){return v>=-z&&v<=z;};
    return !s.buttons&&s.left_trigger<=30&&s.right_trigger<=30&&
        within(s.lx,7849)&&within(s.ly,7849)&&within(s.rx,8689)&&within(s.ry,8689);
}
constexpr bool menu_pad_navigation(const menu_pad_state& s) noexcept {
    return (s.buttons&15u)!=0||s.lx>10000||s.lx< -10000||s.ly>10000||s.ly< -10000;
}
// Opt-in shortcut from a genuinely neutral native menu packet only.
// A separately pressed View/Menu is passed unchanged and cannot become a chord.
struct menu_pad_chord {
    bool ready=false;
    bool poll(bool allowed,const menu_pad_state& s) noexcept {
        constexpr unsigned chord=0x0010u|0x0020u;
        if(!allowed){ready=false;return false;}
        if(menu_pad_neutral(s)){ready=true;return false;}
        const bool fire=ready&&s.buttons==chord&&s.left_trigger<=30&&s.right_trigger<=30&&
            s.lx>=-7849&&s.lx<=7849&&s.ly>=-7849&&s.ly<=7849&&s.rx>=-8689&&s.rx<=8689&&s.ry>=-8689&&s.ry<=8689;
        ready=false;return fire;
    }
};
struct menu_pad_route {
    bool owned=false,armed=false,releasing=false,nav_held=false;
    // The verified local game poll is the only source authorized to route a pad.
    bool poll(bool open,bool foreground,bool connected,const menu_pad_state& s) noexcept {
        if(!connected){owned=armed=releasing=nav_held=false;return false;}
        if(open){
            if(!owned){owned=true;armed=false;}
            if(!foreground)armed=false;
            else if(menu_pad_neutral(s))armed=true;
            return true;
        }
        if(owned){owned=armed=false;releasing=true;}
        if(releasing){
            if(!menu_pad_neutral(s))return true;
            releasing=false;
        }
        return false;
    }
    bool navigation_pressed(const menu_pad_state& s) noexcept {
        const bool held=menu_pad_navigation(s);const bool edge=held&&!nav_held;nav_held=held;return edge;
    }
};
}
