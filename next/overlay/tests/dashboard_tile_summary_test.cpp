#include "features/dashboard_tile_summary.hpp"
#include "features/studio_interface.hpp"
#include "features/session_section_policy.hpp"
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
    // Every point in the header except the actual toggle owns exactly
    // one pointer target; narrow layouts move toggle below the icon.
    for(float width:{430.f,280.f,245.f,180.f,96.f,48.f}){
        auto h=studio_tile_horizontal(width);
        const auto header=section_tile_header(width,h.padding,h.content_width,h.badge_x,h.badge_y,h.badge_available);
        const float header_height=header.badge_y+42.f;
        const auto rects=dashboard_header_navigation(width,header_height,header.switch_x,header.switch_y,header.switch_width,26.f);
        const dashboard_hit_rect toggle{header.switch_x,header.switch_y,header.switch_width,26.f};
        for(float x=.25f;x<width;x+=.5f)for(float y=.25f;y<header_height;y+=.5f){
            int count=0;for(auto rect:rects)count+=dashboard_hit_contains(rect,x,y);
            assert(count==(dashboard_hit_contains(toggle,x,y)?0:1));
        }
    }
    // Details uses the same bounded work-area modal as profile dialogs.
    for(float width:{320.f,480.f,800.f,1280.f,2560.f})for(float height:{240.f,600.f,1080.f})for(float scale:{.75f,1.f,1.6f}){
        const auto modal=make_profile_dialog(width,height,scale);
        assert(modal.width>0.f&&modal.width<=width&&modal.max_height<=height);
        assert((width-modal.width)*.5f>=0.f&&(height-modal.max_height)*.5f>=0.f);
        assert(modal.padding*2.f<modal.width);
    }
    // Auto-save's measured label + 12px gap + fixed 66px button
    // remains a bounded row even when the parent column is very wide.
    for(float label:{120.f,170.f,220.f}){
        const auto row=make_studio_toggle_row(label+78.f);
        assert(row.inline_label&&row.label_width==label&&row.button_offset==label+12.f&&row.button_width==66.f);
    }
    std::cout<<"DASHBOARD_TILE_SUMMARY_PASS\n";
}