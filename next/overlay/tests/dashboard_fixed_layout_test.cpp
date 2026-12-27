#include "features/dashboard_fixed_layout.hpp"
#include "features/studio_interface.hpp"
#include <array>
#include <cassert>
#include <iostream>
using namespace wouff;
struct geometry {float tile_y,master_x,master_y,status_width,status_y,context_y,details_x,details_y;};
geometry render(float width,float line,std::span<const float> status,std::span<const float> profile,std::span<const float> feedback,std::span<const float> guide){
    const auto back=dashboard_back_slot(width,75.f,line+8.f);
    assert(back.width<=width&&back.width>0.f&&back.height==line+8.f);
    const auto header=dashboard_master_header(width,120.f,27.f,168.f,30.f,8.f,5.f);
    const auto summary=dashboard_summary(width,line,line+8.f,64.f,8.f,5.f);
    // Fitting differs by state, but it never participates in row geometry.
    const auto status_index=dashboard_fit_text(status,summary.status_width);
    const auto profile_index=dashboard_fit_text(profile,width);
    const auto feedback_index=dashboard_fit_text(feedback,width),guide_index=dashboard_fit_text(guide,width);
    assert(status_index<status.size()&&profile_index<profile.size()&&feedback_index<feedback.size()&&guide_index<guide.size());
    assert(header.button_x>=0.f&&header.button_x+header.button_width<=width);
    if(header.inline_button)assert(header.button_x>=120.f+8.f);
    else assert(header.button_y>=27.f+5.f);
    assert(summary.status_y>=0.f&&summary.context_y>=summary.status_y+line);
    assert(summary.details_x>=0.f&&summary.details_x+summary.details_width<=width);
    if(summary.inline_details)assert(summary.status_width+8.f<=summary.details_x);
    else assert(summary.details_y>=summary.context_y+line+5.f);
    assert(summary.height>=summary.context_y+line);
    return {dashboard_profile_status_height(line)*3.f+back.height+header.height+summary.height+15.f,header.button_x,header.button_y,
        summary.status_width,summary.status_y,summary.context_y,summary.details_x,summary.details_y};
}
int main(){
    constexpr std::array<float,3> on{970.f,115.f,52.f},off{240.f,96.f,43.f},
        pending{180.f,76.f,54.f},rejected{650.f,126.f,53.f},
        short_profile{98.f,94.f,42.f},long_profile{1240.f,94.f,42.f},
        empty{0.f,0.f,0.f},save_complete{105.f,70.f,36.f},save_failed{100.f,50.f,35.f},load_complete{105.f,70.f,36.f},rename_complete{126.f,70.f,36.f},
        guide_idle{180.f,45.f,20.f},guide_pending{240.f,85.f,45.f},guide_error{280.f,80.f,40.f},guide_open{250.f,80.f,40.f};
    for(float width:{1100.f,760.f,500.f,340.f,260.f,180.f,110.f,64.f}){
        for(float line:{13.f,16.f,24.f}){
            const auto first=render(width,line,on,short_profile,empty,guide_idle);
            for(const auto& state:{off,pending,rejected}){
                for(const auto& feedback:{empty,save_complete,save_failed,load_complete,rename_complete})for(const auto& guide:{guide_idle,guide_pending,guide_error,guide_open}){
                const auto changed=render(width,line,state,long_profile,feedback,guide);
                assert(first.tile_y==changed.tile_y);
                assert(first.master_x==changed.master_x&&first.master_y==changed.master_y);
                assert(first.status_width==changed.status_width&&first.status_y==changed.status_y&&first.context_y==changed.context_y);
                assert(first.details_x==changed.details_x&&first.details_y==changed.details_y);
                }
            }
        }
    }
    studio_navigation nav;
    for(auto page:{studio_page::training,studio_page::race,studio_page::ghosts,studio_page::speedrun,studio_page::hud,studio_page::profiles,studio_page::leaderboards}){
        nav.open(page);nav.back();assert(nav.page==studio_page::dashboard);
    }
    nav.open(studio_page::ghost_library);nav.back();assert(nav.page==studio_page::ghosts);
    nav.back();assert(nav.page==studio_page::dashboard);
    assert(dashboard_fit_text(on,1000.f)==0);
    assert(dashboard_fit_text(on,200.f)==1);
    assert(dashboard_fit_text(on,80.f)==2);
    assert(dashboard_fit_text(long_profile,200.f)==1);
    assert(dashboard_fit_text(long_profile,60.f)==2);
    std::cout<<"DASHBOARD_FIXED_LAYOUT_PASS\n";
}
