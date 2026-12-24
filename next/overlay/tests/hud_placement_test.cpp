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

    const auto mid=hud_placement::from_position(800,600,300,194,{250,203});
    assert(mid.custom&&mid.horizontal==50&&mid.vertical==50);
    const auto edge=hud_placement::from_position(800,600,300,194,{999,-80});
    assert(edge.custom&&edge.horizontal==100&&edge.vertical==0);
    const auto tiny=hud_placement::from_position(200,100,300,194,{50,50});
    assert(tiny.custom&&tiny.horizontal==0&&tiny.vertical==0);
    const auto invalid_drag=hud_placement::from_position(800,600,300,194,{std::numeric_limits<float>::quiet_NaN(),0});
    assert(!invalid_drag.custom);
    wouff::hud_layout_settings settings;
    assert(settings.input.horizontal==97&&settings.input.vertical==86);
    settings.input={true,14,83};settings.ghost={true,99,0};settings.coordinates={true,21,32};
    std::stringstream saved;assert(wouff::write_hud_layout(saved,settings));
    auto loaded=wouff::read_hud_layout(saved);assert(loaded&&*loaded==settings);
    std::stringstream legacy("WOUFF_HUD_LAYOUT_V1\ninput 1 14 83\nrace 0 0 0\nghost 1 99 0\ntimer 0 0 0\n");
    auto migrated=wouff::read_hud_layout(legacy);assert(migrated&&migrated->input==settings.input&&!migrated->coordinates.custom);
    auto invalid=settings;invalid.timer.horizontal=101;
    std::stringstream output;assert(!wouff::write_hud_layout(output,invalid));
    std::stringstream bad("WOUFF_HUD_LAYOUT_V1\ninput 1 101 0\nrace 0 0 0\nghost 0 0 0\ntimer 0 0 0\n");
    assert(!wouff::read_hud_layout(bad));
    std::stringstream missing("WOUFF_HUD_LAYOUT_V1\ninput 1 0 0\nrace 0 0 0\nghost 0 0 0\n");
    assert(!wouff::read_hud_layout(missing));
    std::stringstream trailing("WOUFF_HUD_LAYOUT_V1\ninput 1 0 0\nrace 0 0 0\nghost 0 0 0\ntimer 0 0 0\nextra");
    assert(!wouff::read_hud_layout(trailing));
    std::stringstream large(std::string(600,'x'));assert(!wouff::read_hud_layout(large));
}
