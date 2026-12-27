#include "features/studio_interface.hpp"
#include <cassert>
#include <cmath>
using namespace wouff;
int main(){
    studio_navigation nav;
    assert(nav.page==studio_page::dashboard);
    for(auto page:{studio_page::training,studio_page::race,studio_page::ghosts,studio_page::speedrun,studio_page::hud,studio_page::profiles}){
        nav.open(page);assert(nav.page==page);
        nav.open(studio_page::dashboard);assert(nav.page==studio_page::dashboard);
    }
    assert(studio_advanced_tab(studio_page::training)==0&&studio_advanced_tab(studio_page::race)==5);
    assert(studio_advanced_tab(studio_page::hud)==2&&studio_advanced_tab(studio_page::profiles)==3);
    assert(studio_advanced_tab(studio_page::ghosts)==-1&&studio_advanced_tab(studio_page::speedrun)==-1);
    for(const float width:{320.f,490.f,504.f,740.f,763.f,940.f,1410.f}){
        const auto grid=make_studio_grid(width);
        assert(grid.columns>=1&&grid.columns<=3&&grid.card_width>0.f);
        assert(grid.card_width*grid.columns+14.f*(grid.columns-1)<=width+.01f);
        if(grid.columns>1)assert(grid.card_width>=245.f);
    }
    assert(make_studio_grid(940.f).columns==3);
    assert(make_studio_grid(600.f).columns==2);
    assert(make_studio_grid(450.f).columns==1);
    assert(make_studio_fly_ui(false,false,0,false,true,true).action==studio_fly_action::enable_and_start);
    assert(make_studio_fly_ui(false,false,0,false,true,true).clickable);
    assert(make_studio_fly_ui(true,false,0,false,true,true).action==studio_fly_action::start);
    assert(!make_studio_fly_ui(true,false,0,true,true,true).clickable);
    assert(!make_studio_fly_ui(true,false,0,false,false,true).clickable);
    assert(!make_studio_fly_ui(true,false,0,false,true,false).clickable);
    assert(make_studio_fly_ui(true,true,1,false,true,true).action==studio_fly_action::stop);
    assert(make_studio_fly_ui(true,true,4,false,true,true).clickable);
    assert(make_studio_fly_ui(true,true,2,false,true,false).clickable);
    assert(make_studio_fly_ui(false,false,5,false,true,true).action==studio_fly_action::stopping);
    assert(!make_studio_fly_ui(false,false,5,false,true,true).clickable);
    assert(sizeof(studio_race_presets)/sizeof(studio_race_presets[0])==4);
    assert(studio_race_presets[0].seconds==900&&studio_race_presets[1].seconds==0&&
        studio_race_presets[2].seconds==3600&&studio_race_presets[3].seconds==7200);

}
