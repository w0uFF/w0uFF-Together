#include "features/studio_interface.hpp"
#include <cassert>
#include <cmath>
using namespace wouff;
static_assert(make_studio_pair(849.f).columns==1);
static_assert(make_studio_pair(850.f).card_width==418.f);
static_assert(studio_item_fits(100.f,300.f,180.f,20.f));
static_assert(!studio_item_fits(100.f,299.f,180.f,20.f));
static_assert(studio_wide_split_table(600.f,105.f,130.f,4.f));
static_assert(!studio_wide_split_table(593.f,105.f,130.f,4.f));
int main(){
    // Measured example: 260 title, 230 profile buttons, 300 guide buttons,
    // 8px spacing and 6px cell padding. Header wraps before overlap.
    assert(make_studio_header_layout(1542,260,230,300,8,6).columns==3);
    assert(make_studio_header_layout(846,260,230,300,8,6).columns==3);
    assert(make_studio_header_layout(845,260,230,300,8,6).columns==2);
    assert(make_studio_header_layout(730,260,230,300,8,6).columns==2);
    assert(make_studio_header_layout(586,260,230,300,8,6).columns==2);
    assert(make_studio_header_layout(585,260,230,300,8,6).columns==1);
    assert(make_studio_header_layout(320,260,230,300,8,6).columns==1);
    assert(studio_status_height(18.f,36.f)==36.f&&studio_status_height(36.f,18.f)==36.f);
    static_assert(studio_autosplit_available(true,true));
    static_assert(!studio_autosplit_available(false,true));
    static_assert(!studio_autosplit_available(true,false));
    static_assert(!studio_autosplit_available(false,false));
    assert(studio_stack_extension(400.f,440.f)==40.f);
    assert(studio_stack_extension(400.f,475.f)==75.f);
    assert(studio_stack_extension(400.f,496.f)==96.f);
    assert(studio_stack_extension(400.f,570.f)==0.f); // reorganize larger differences
    assert(studio_stack_extension(400.f,590.f)==0.f);
    assert(studio_stack_extension(400.f,400.f)==0.f);
    assert(studio_stack_extension(440.f,400.f)==0.f);
    for(float width:{180.f,220.f,320.f,420.f,730.f,1542.f,2560.f}){
        const auto dialog=make_profile_dialog(width,400.f,1.f);
        assert(dialog.width>0&&dialog.width<=width-24.f&&dialog.max_height<=376.f);
        assert(dialog.width==std::min(420.f,width-24.f));
        const float content=dialog.width-2.f*dialog.padding;
        const auto buttons=make_profile_action_layout(content,92.f,140.f,12.f);
        if(buttons.same_row)assert(std::abs(buttons.offset+buttons.cancel_width+buttons.primary_width+12.f-content)<.01f);
        else assert(buttons.cancel_width==content&&buttons.primary_width==content);
    }
    assert(make_profile_dialog(1542,850,1).width==420);
    assert(make_profile_dialog(1542,850,1.25f).width==525);
    assert(make_profile_action_layout(380,92,140,12).same_row);
    assert(!make_profile_action_layout(170,92,140,12).same_row);
    studio_navigation nav;
    assert(nav.page==studio_page::dashboard);
    for(auto page:{studio_page::training,studio_page::race,studio_page::ghosts,studio_page::speedrun,studio_page::hud,studio_page::profiles}){
        nav.open(page);assert(nav.page==page);
        nav.open(studio_page::dashboard);assert(nav.page==studio_page::dashboard);
    }
    nav.open(studio_page::leaderboards);assert(nav.page==studio_page::leaderboards);nav.back();assert(nav.page==studio_page::dashboard);
    assert(studio_advanced_tab(studio_page::leaderboards)==-1);
    nav.open(studio_page::ghosts);nav.open(studio_page::ghost_library);nav.back();assert(nav.page==studio_page::ghosts);
    nav.back();assert(nav.page==studio_page::dashboard);
    assert(studio_advanced_tab(studio_page::ghost_library)==-1);
    // Compact controls never inherit a stretched cell width. Resize wraps
    // a logical control before overlap, without increasing its width.
    constexpr std::array<float,4> compact_widths={174.f,188.f,146.f,244.f};
    for(float width:{90.f,180.f,308.f,480.f,720.f,1076.f,1584.f,2568.f}){
        const auto controls=make_studio_compact_row(width,compact_widths,12.f);
        for(std::size_t i=0;i<controls.size();++i){
            const auto& item=controls[i];
            assert(item.x>=0&&item.x+item.width<=width+.01f&&item.width==std::min(width,compact_widths[i]));
            if(i&&item.row==controls[i-1].row)assert(item.x>=controls[i-1].x+controls[i-1].width+12.f);
            else assert(item.x==0.f);
        }
        if(width>=1076.f)assert(controls[3].row==0);
    }
    assert(studio_input_action_width(388.f,60.f,8.f)==318.f);
    assert(studio_input_action_width(388.f,130.f,8.f)==248.f);
    assert(studio_input_action_width(240.f,100.f,8.f)==240.f);
    assert(studio_input_action_width(0.f,50.f,8.f)==1.f);
    // At every viewport, the grid uses the whole supplied content width.
    // Compact rows alone are centered, leaving equal on-card margins.
    for(const float width:{40.f,320.f,730.f,1280.f,1542.f,1920.f,2560.f}){
        const auto grid=make_studio_grid(width);
        assert(std::abs(grid.card_width*grid.columns+14.f*(grid.columns-1)-width)<.01f);
        const auto pair=make_studio_pair(width);
        assert(std::abs(pair.card_width*pair.columns+14.f*(pair.columns-1)-width)<.01f);
        const float button=std::min(width,190.f),offset=studio_group_offset(width,button,1);
        assert(offset>=0.f&&std::abs(2.f*offset+button-width)<.01f);
        const auto preset=make_studio_preset_grid(width,8.f,80.f);
        const float group=preset.columns*preset.card_width+(preset.columns-1)*8.f;
        assert(std::abs(2.f*studio_group_offset(width,preset.card_width,preset.columns,8.f)+group-width)<.01f);
    }
    for(const float width:{40.f,180.f,210.f,320.f,344.f,388.f,730.f,1542.f}){
        const auto presets=make_studio_preset_grid(width,8.f,80.f);
        assert(presets.columns==((width>=344.f)?4:width>=168.f?2:1));
        assert(presets.card_width>0.f&&presets.columns*presets.card_width+(presets.columns-1)*8.f<=width+.01f);
        if(width>=80.f)assert(presets.card_width>=80.f);
    }
    for(const float width:{40.f,180.f,210.f,320.f,339.f,340.f,388.f,730.f,1542.f}){
        const auto row=make_studio_speed_row(width,8.f);
        assert(row.slider_width>0.f&&row.value_width>0.f);
        assert(row.slider_width<=width&&row.value_width<=width);
        assert(row.inline_value==(width>=340.f));
        if(row.inline_value)assert(row.slider_width+row.value_width+8.f<=width&&row.slider_width>=180.f);
    }
    for(const float width:{90.f,160.f,183.f,215.f,388.f,481.f,730.f}){
        const auto toggle=make_studio_toggle_row(width);
        assert(toggle.button_width==66.f&&toggle.button_offset+toggle.button_width==width);
        assert(toggle.inline_label==(width>=183.f));
        if(toggle.inline_label)assert(toggle.label_width+12.f==toggle.button_offset);
    }
    for(const float width:{90.f,140.f,160.f,245.f,320.f,480.f}){
        const auto horizontal=studio_tile_horizontal(width);
        assert(horizontal.content_width+2.f*horizontal.padding<=width+.01f);
        assert(horizontal.badge_x+horizontal.badge_available+horizontal.padding<=width+.01f);
        assert(horizontal.badge_wrap+2.f*horizontal.badge_padding<=horizontal.badge_available+.01f);
        assert(horizontal.footer_wrap<=horizontal.content_width);
        assert((horizontal.badge_y==14.f)==(horizontal.content_width>=130.f));
        const auto normal=studio_tile_vertical(horizontal,18.f,21.f,36.f,36.f,18.f);
        const auto wrapped=studio_tile_vertical(horizontal,54.f,42.f,90.f,72.f,36.f);
        assert(normal.height>=240.f&&wrapped.height>normal.height);
        assert(wrapped.title_y>=horizontal.badge_y+wrapped.badge_height);
        assert(wrapped.description_y>=wrapped.title_y+42.f);
        assert(wrapped.value_y>=wrapped.description_y+90.f);
        assert(wrapped.footer_y>=wrapped.value_y+72.f);
        assert(wrapped.height>=wrapped.footer_y+36.f+12.f+13.f);
    }
    const auto tiny_toggle=make_studio_toggle_row(40.f);
    assert(!tiny_toggle.inline_label&&tiny_toggle.button_width==40.f&&tiny_toggle.button_offset==0.f);
    assert(ghost_library_inline(0)&&ghost_library_inline(5)&&!ghost_library_inline(6)&&!ghost_library_inline(1000));
    // Ghost controls occupy a smaller column; the bounded preview never
    // creates a nested scroller and can open the dedicated library.
    for(float width:{240.f,600.f,849.f,850.f,1000.f,1600.f}){
        const auto layout=make_ghost_page_layout(width,600.f,18.f);
        assert(layout.preview_rows>=1&&layout.preview_rows<=5);
        if(width<850.f)assert(layout.columns==1&&layout.left_width==width&&layout.right_width==width);
        else assert(layout.columns==2&&layout.left_width>=310.f&&layout.right_width>layout.left_width&&
                    std::abs(layout.left_width+layout.right_width+14.f-width)<.01f);
    }
    const auto desktop_ghosts=make_ghost_page_layout(1540.f,760.f,18.f);
    assert(desktop_ghosts.columns==2&&desktop_ghosts.left_width>640.f&&desktop_ghosts.left_width<720.f&&desktop_ghosts.right_width>desktop_ghosts.left_width);
    const auto leaderboard_desktop=make_leaderboard_dashboard_layout(1500.f,760.f,18.f);
    assert(leaderboard_desktop.map_columns==2&&leaderboard_desktop.team_columns==2&&leaderboard_desktop.rank_rows==3);
    const auto leaderboard_medium=make_leaderboard_dashboard_layout(900.f,620.f,18.f);
    assert(leaderboard_medium.map_columns==1&&leaderboard_medium.team_columns==2&&leaderboard_medium.rank_rows==1);
    const auto leaderboard_narrow=make_leaderboard_dashboard_layout(420.f,760.f,18.f);
    assert(leaderboard_narrow.map_columns==1&&leaderboard_narrow.team_columns==1&&leaderboard_narrow.rank_rows==1);
    const auto leaderboard_scaled=make_leaderboard_dashboard_layout(1500.f,760.f,26.f);
    assert(leaderboard_scaled.map_columns==1&&leaderboard_scaled.team_columns==2&&leaderboard_scaled.rank_rows==1);
    assert(leaderboard_dashboard_rank_in_range(1,1)&&!leaderboard_dashboard_rank_in_range(0,3)&&!leaderboard_dashboard_rank_in_range(2,1)&&leaderboard_dashboard_rank_in_range(3,3));
    assert(make_ghost_page_layout(1000.f,330.f,18.f).preview_rows==1);
    assert(make_ghost_page_layout(1000.f,402.f,18.f).preview_rows==2);
    assert(make_ghost_page_layout(1000.f,1000.f,18.f).preview_rows==5);
    assert(make_ghost_page_layout(1000.f,450.f,28.f).preview_rows==2);

    assert(ghost_archive_row_visible(false,false,false,false,false));
    assert(!ghost_archive_row_visible(true,false,false,true,true));
    assert(ghost_archive_row_visible(true,true,true,true,false));
    assert(!ghost_archive_row_visible(false,false,true,false,false));
    assert(ghost_archive_row_visible(false,false,true,false,true)); // retain selected SDK mismatches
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
    for(const float width:{320.f,480.f,600.f,849.f,850.f,940.f,1410.f}){
        const auto pair=make_studio_pair(width);
        assert(pair.columns==(width>=850.f?2:1));
        assert(pair.card_width*pair.columns+14.f*(pair.columns-1)<=width+.01f);
        if(pair.columns==2)assert(pair.card_width>=418.f);
    }
    assert(studio_item_fits(100.f,300.f,180.f,20.f));
    assert(!studio_item_fits(100.f,299.f,180.f,20.f));
    assert(studio_wide_split_table(600.f,105.f,130.f,4.f));
    assert(!studio_wide_split_table(593.f,105.f,130.f,4.f));
    assert(!studio_wide_split_table(600.f,140.f,130.f,8.f));
    assert(studio_wide_split_table(800.f,140.f,130.f,8.f));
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
