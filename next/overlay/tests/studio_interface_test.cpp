#include "features/studio_interface.hpp"
#include <cassert>
#include <cmath>
using namespace wouff;
int main(){
    assert(studio_mode_from_pref("")==studio_mode::easy);
    assert(studio_mode_from_pref("easy")==studio_mode::easy);
    assert(studio_mode_from_pref("corrupt")==studio_mode::easy);
    assert(studio_mode_from_pref("advanced")==studio_mode::advanced);
    assert(studio_mode_pref(studio_mode::easy)=="easy"&&studio_mode_pref(studio_mode::advanced)=="advanced");
    studio_navigation nav;
    assert(nav.mode==studio_mode::easy&&nav.page==studio_page::dashboard);
    nav.open(studio_page::ghosts);assert(nav.page==studio_page::ghosts);
    assert(!nav.select_mode(studio_mode::easy)&&nav.page==studio_page::ghosts);
    assert(nav.select_mode(studio_mode::advanced)&&nav.advanced_tab==9);
    nav.open(studio_page::race);assert(nav.page==studio_page::ghosts);
    nav.advanced_tab=4;
    assert(nav.select_mode(studio_mode::easy)&&nav.page==studio_page::dashboard);
    assert(nav.select_mode(studio_mode::advanced)&&nav.advanced_tab==4);
    assert(nav.select_mode(studio_mode::easy));nav.open(studio_page::speedrun);
    assert(nav.select_mode(studio_mode::advanced)&&nav.advanced_tab==8);
    assert(studio_advanced_tab(studio_page::training)==0&&studio_advanced_tab(studio_page::race)==5);
    assert(studio_advanced_tab(studio_page::hud)==2&&studio_advanced_tab(studio_page::profiles)==3);
    for(const float width:{320.f,490.f,504.f,740.f,763.f,940.f,1410.f}){
        const auto grid=make_studio_grid(width);
        assert(grid.columns>=1&&grid.columns<=3&&grid.card_width>0.f);
        assert(grid.card_width*grid.columns+14.f*(grid.columns-1)<=width+.01f);
        if(grid.columns>1)assert(grid.card_width>=245.f);
    }
    assert(make_studio_grid(940.f).columns==3);
    assert(make_studio_grid(600.f).columns==2);
    assert(make_studio_grid(450.f).columns==1);
}
