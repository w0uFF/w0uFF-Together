#include "features/hud_placement.hpp"
#include <cassert>
#include <cmath>
#include <limits>
int main(){
    using wouff::hud_placement;
    auto d=hud_placement::locate(2560,1440,300,194,{20,1226},{});
    assert(d.x==20&&d.y==1226);
    auto a=hud_placement::locate(800,600,300,194,{900,-40},{});
    assert(a.x==492&&a.y==8);
    auto b=hud_placement::locate(800,600,300,194,{0,0},{true,100,100});
    assert(b.x==492&&b.y==398);
    auto c=hud_placement::locate(800,600,300,194,{0,0},{true,50,50});
    assert(c.x==250&&c.y==203);
    auto e=hud_placement::locate(200,100,300,194,{20,20},{true,999,-20});
    assert(e.x==0&&e.y==0);
    auto f=hud_placement::locate(800,600,300,194,{std::numeric_limits<float>::quiet_NaN(),0},{});
    assert(f.x==8&&f.y==8);
    auto g=hud_placement::locate(-1,600,300,194,{0,0},{});
    assert(g.x==0&&g.y==0);
}
