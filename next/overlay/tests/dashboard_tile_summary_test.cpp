#include "features/dashboard_tile_summary.hpp"
#include "features/studio_interface.hpp"
#include <cassert>
#include <array>
#include <iostream>
using namespace wouff;
int main(){
    assert(dashboard_key_name('N')=="N");
    assert(dashboard_key_name('M')=="M");
    assert(dashboard_key_name(0x74)=="F5");
    assert(dashboard_key_name(0x21)=="Page Up");
    assert(dashboard_key_name(0x22)=="Page Down");
    assert(dashboard_key_name(0x00)=="Unbound");
    assert(dashboard_key_name(0x65)=="Num 5");
    assert(dashboard_key_name(0x05)=="Mouse 4");
    assert(dashboard_key_name(0xff).empty());
    for(float width:{760.f,430.f,280.f,245.f,180.f,96.f}){
        const auto h=studio_tile_horizontal(width);
        for(float line:{11.f,14.f,19.f,24.f}){
            const auto body=dashboard_tile_summary_height(line,4.f);
            const auto expected=3.f*line+8.f;
            assert(body==expected);
            const auto normal=studio_tile_vertical(h,36.f,24.f,body,0.f,20.f);
            for(const auto& selected:std::array{std::string{"Fly ON / Toggle / N"},std::string{"Fly OFF / Hold / Mouse 5"},std::string{"Playback limit: 100"},std::string{"Profile: a long profile name that should not move the card"}}){
                assert(!selected.empty());
                const auto changed=studio_tile_vertical(h,36.f,24.f,dashboard_tile_summary_height(line,4.f),0.f,20.f);
                assert(changed.description_y==normal.description_y&&changed.footer_y==normal.footer_y&&changed.height==normal.height);
                assert(changed.description_y+body<=changed.footer_y);
            }
        }
    }
    std::cout<<"DASHBOARD_TILE_SUMMARY_PASS\n";
}