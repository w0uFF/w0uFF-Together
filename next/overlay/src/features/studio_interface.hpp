#pragma once
#include <algorithm>
#include <cstddef>
#include <array>

namespace wouff {
enum class studio_page { dashboard, training, race, ghosts, speedrun, hud, profiles, ghost_library, leaderboards };
inline constexpr int studio_advanced_tab(studio_page page){
    switch(page){
        case studio_page::training:return 0;
        case studio_page::race:return 5;
        case studio_page::hud:return 2;
        case studio_page::profiles:return 3;
        default:return -1; // Ghosts, Ghost Library and Speedrun own their detailed controls.
    }
}
struct studio_navigation {
    studio_page page=studio_page::dashboard;
    void open(studio_page next){page=next;}
    void back(){page=page==studio_page::ghost_library?studio_page::ghosts:studio_page::dashboard;}
};
inline constexpr bool ghost_library_inline(std::size_t visible_count) noexcept {return visible_count<=5;}
// Keep the controls together on the left, while granting the list a
// wider work rectangle. Preview count depends on the stable viewport,
// not the parent's scroll position or the preceding frame's card height.
struct ghost_page_layout {int columns;float left_width,right_width;std::size_t preview_rows;};
inline constexpr ghost_page_layout make_ghost_page_layout(float width,float viewport_height,float line_height) noexcept {
    width=std::max(1.f,width);line_height=std::max(1.f,line_height);
    constexpr float gap=14.f;
    const auto rows=static_cast<std::size_t>(std::clamp((viewport_height-330.f)/(2.f*line_height),1.f,5.f));
    if(width<850.f)return {1,width,width,rows};
    const float left=std::max(310.f,(width-gap)*.44f);
    return {2,left,width-gap-left,rows};
}
// Top-three previews only when each team has a real work rectangle.
// A map stays together; narrower windows stack maps before stacking teams.
struct leaderboard_dashboard_layout {int map_columns,team_columns,rank_rows;float map_width,team_width;};
inline constexpr leaderboard_dashboard_layout make_leaderboard_dashboard_layout(float width,float viewport_height,float line_height) noexcept {
    width=std::max(1.f,width);line_height=std::max(1.f,line_height);
    constexpr float gap=14.f,map_padding=30.f;
    const float minimum_team=std::max(270.f,line_height*18.f);
    const float minimum_map=2.f*minimum_team+gap+map_padding;
    const int maps=width>=2.f*minimum_map+gap?2:1;
    const float map_width=(width-gap*static_cast<float>(maps-1))/static_cast<float>(maps);
    const float map_content=std::max(1.f,map_width-map_padding);
    const int teams=map_content>=2.f*minimum_team+gap?2:1;
    const float team_width=(map_content-gap*static_cast<float>(teams-1))/static_cast<float>(teams);
    const float top_three_height=maps==2?std::max(380.f,line_height*19.f):std::max(640.f,line_height*31.f);
    const int ranks=teams==2&&viewport_height>=top_three_height?3:1;
    return {maps,teams,ranks,map_width,team_width};
}
inline constexpr bool leaderboard_dashboard_rank_in_range(unsigned rank,int rows) noexcept {return rank>0&&rank<=static_cast<unsigned>(std::max(1,rows));}
inline constexpr bool ghost_archive_row_visible(bool favorites_only,bool favorite,bool sdk_only,bool sdk_matches,bool selected) noexcept {
    return (!favorites_only||favorite)&&(!sdk_only||sdk_matches||selected);
}
struct studio_grid {int columns=1;float card_width=1.f;};
struct profile_dialog_layout {float width,max_height,padding;};
inline constexpr profile_dialog_layout make_profile_dialog(float viewport_width,float viewport_height,float scale=1.f)noexcept{
    scale=std::clamp(scale,.75f,1.6f);
    const float safe=12.f*scale;
    const float width=std::max(1.f,std::min(420.f*scale,viewport_width-2.f*safe));
    const float max_height=std::max(1.f,viewport_height-2.f*safe);
    return {width,max_height,std::min(18.f*scale,width*.08f)};
}
struct profile_action_layout {bool same_row;float cancel_width,primary_width,offset;};
inline constexpr profile_action_layout make_profile_action_layout(float available,float cancel,float primary,float gap)noexcept{
    available=std::max(1.f,available);gap=std::max(0.f,gap);
    cancel=std::clamp(cancel,1.f,available);primary=std::clamp(primary,1.f,available);
    const bool same=cancel+primary+gap<=available;
    return {same,same?cancel:available,same?primary:available,same?available-cancel-primary-gap:0.f};
}
inline constexpr float studio_status_height(float a,float b) noexcept{return std::max(a,b);}
inline constexpr bool studio_autosplit_available(bool timer,bool splits) noexcept{return timer&&splits;}
// Only modest, same-frame differences are filled. Major content differences
// use their own logical sections instead of empty stretched panels.
inline constexpr float studio_stack_extension(float own_bottom,float peer_bottom) noexcept{
    const float gap=peer_bottom-own_bottom;return gap>1.f&&gap<=96.f?gap:0.f;
}
// Center only a compact control group inside its card, never the Studio page.
inline constexpr float studio_group_offset(float available,float item_width,int count,float gap=0.f) noexcept {
    available=std::max(0.f,available);item_width=std::max(0.f,item_width);gap=std::max(0.f,gap);
    count=std::max(1,count);
    return std::max(0.f,(available-(count*item_width+(count-1)*gap))*.5f);
}
struct studio_header_layout {int columns;};
// Reserve extra room for two ImGui table cell gutters and rounding. Narrow
// headers put the identity first and then wrap the action groups.
inline constexpr studio_header_layout make_studio_header_layout(float available,float title,float profiles,float guides,float gap,float cell_padding) noexcept {
    const float reserve=2.f*std::max(0.f,gap)+6.f*std::max(0.f,cell_padding)+4.f;
    if(available>=title+profiles+guides+reserve)return {3};
    if(available>=profiles+guides+reserve)return {2};
    return {1};
}
inline studio_grid make_studio_grid(float width,float gap=14.f){
    width=std::max(1.f,width);gap=std::max(0.f,gap);
    constexpr float min_card=245.f;
    const auto columns=width>=3.f*min_card+2.f*gap?3:width>=2.f*min_card+gap?2:1;
    return {columns,std::max(1.f,(width-gap*(columns-1))/columns)};
}
// Detailed cards need more space than dashboard tiles because they contain controls.
inline constexpr studio_grid make_studio_pair(float width,float gap=14.f){
    width=std::max(1.f,width);gap=std::max(0.f,gap);
    const int columns=width>=2.f*418.f+gap?2:1;
    return {columns,std::max(1.f,(width-gap*(columns-1))/columns)};
}
struct studio_speed_row {bool inline_value;float slider_width,value_width;};
// Reserve sufficient space for the numeric input including its step buttons.
// Keep the slider useful and stack the value when the row is too narrow.
inline constexpr studio_speed_row make_studio_speed_row(float width,float gap) noexcept {
    width=std::max(1.f,width);gap=std::max(0.f,gap);
    constexpr float value=150.f,minimum_slider=180.f;
    const bool inline_value=width>=value+minimum_slider+gap+2.f;
    return {inline_value,inline_value?width-value-gap-2.f:width,
        inline_value?value:std::min(185.f,width)};
}
inline constexpr studio_grid make_studio_preset_grid(float width,float gap,float min_button) noexcept {
    width=std::max(1.f,width);gap=std::max(0.f,gap);min_button=std::max(1.f,min_button);
    const int columns=width>=4.f*min_button+3.f*gap?4:width>=2.f*min_button+gap?2:1;
    return {columns,std::min(std::max(min_button,100.f),std::max(1.f,(width-gap*(columns-1))/columns))};
}
// Center only the coherent Race controls, preserving the full-width card.
// Informational modal only: consume the press behind the still-open modal,
// then dismiss on release so the dashboard cannot inherit a click.
struct studio_information_dismiss {
    bool pending=false;
    constexpr bool observe(bool appearing,bool pressed,bool down,bool inside) noexcept{
        if(appearing)pending=false;
        if(!appearing&&pressed&&!inside)pending=true;
        if(pending&&!down){pending=false;return true;}
        return false;
    }
};
struct studio_race_control_layout{float width,offset;};
inline constexpr studio_race_control_layout make_studio_race_controls(float available,float preset_width,float custom_width,float text_width) noexcept{
    available=std::max(1.f,available);
    const float natural=std::max({1.f,preset_width,custom_width,text_width});
    const float width=std::min(natural,available);
    return {width,(available-width)*.5f};
}
inline constexpr bool studio_item_fits(float previous_right,float region_right,float item_width,float gap) noexcept {
    return previous_right+std::max(0.f,gap)+std::max(0.f,item_width)<=region_right;
}
// Natural-width controls form rows. Unlike a stretch grid, increasing the
// window width never enlarges a keycap, reset action or other compact control.
struct studio_compact_item {float x=0.f,width=1.f;std::size_t row=0;};
template<std::size_t N>
inline constexpr std::array<studio_compact_item,N> make_studio_compact_row(float available,
    const std::array<float,N>& natural,float gap) noexcept {
    available=std::max(1.f,available);gap=std::max(0.f,gap);
    std::array<studio_compact_item,N> items{};
    float right=0.f;std::size_t row=0;
    for(std::size_t i=0;i<N;++i){
        const float width=std::clamp(natural[i],1.f,available);
        if(i&&!studio_item_fits(right,available,width,gap)){++row;right=0.f;}
        const float x=right>0.f?right+gap:0.f;
        items[i]={x,width,row};right=x+width;
    }
    return items;
}
// Leave enough width for a useful field and its adjacent action. Reserve
// two pixels for ImGui rounding; narrow cards keep a full-width field.
inline constexpr float studio_input_action_width(float width,float action,float gap) noexcept {
    width=std::max(1.f,width);
    const auto remaining=width-std::max(0.f,action)-std::max(0.f,gap)-2.f;
    return remaining>=160.f?remaining:width;
}
// Measure painted dashboard text at the same wrapped width used for drawing.
// Below the inline badge threshold, the badge moves under the icon.
struct studio_tile_horizontal_layout {
    float padding,content_width,badge_x,badge_y,badge_available,badge_padding,badge_wrap,footer_wrap;
};
inline constexpr studio_tile_horizontal_layout studio_tile_horizontal(float width) noexcept {
    width=std::max(1.f,width);
    const float padding=std::min(15.f,width*.08f);
    const float content=std::max(1.f,width-2.f*padding);
    const bool inline_badge=content>=130.f;
    const float badge_x=padding+(inline_badge?40.f:0.f),badge_y=inline_badge?14.f:56.f;
    const float badge_available=std::max(1.f,width-padding-badge_x);
    const float badge_padding=std::min(6.f,badge_available*.20f);
    return {padding,content,badge_x,badge_y,badge_available,badge_padding,
        std::max(1.f,badge_available-2.f*badge_padding),std::max(1.f,content-12.f)};
}
struct studio_tile_vertical_layout {float badge_height,title_y,description_y,value_y,footer_y,height;};
inline constexpr studio_tile_vertical_layout studio_tile_vertical(const studio_tile_horizontal_layout& horizontal,
    float badge_text,float title,float description,float value,float action) noexcept {
    const float badge_height=std::max(25.f,badge_text+10.f);
    const float title_y=std::max(48.f,horizontal.badge_y+badge_height)+11.f;
    const float description_y=title_y+std::max(1.f,title)+6.f;
    const float value_y=std::max(135.f,description_y+std::max(1.f,description)+12.f);
    const float footer_y=std::max(197.f,value_y+std::max(1.f,value)+12.f);
    const float height=std::max(240.f,footer_y+std::max(30.f,action+12.f)+13.f);
    return {badge_height,title_y,description_y,value_y,footer_y,height};
}
struct studio_toggle_row {float label_width=1.f,button_width=1.f,button_offset=0.f;bool inline_label=false;};
inline constexpr studio_toggle_row make_studio_toggle_row(float width) noexcept {
    width=std::max(1.f,width);
    constexpr float preferred_button=66.f,gap=12.f,min_label=105.f;
    const auto button=std::min(width,preferred_button),offset=width-button;
    const auto label=offset-gap;
    const bool inline_label=label>=min_label;
    return {inline_label?label:width,button,offset,inline_label};
}
inline constexpr bool studio_wide_split_table(float width,float metric_width,float name_width,float padding) noexcept {
    // All five columns need padding on both edges; keep a small rounding reserve.
    return width>=4.f*metric_width+name_width+10.f*padding+4.f;
}
enum class studio_fly_action { enable_and_start, start, stop, stopping };
struct studio_fly_ui {
    studio_fly_action action;
    bool clickable;
    const char* status;
};
inline constexpr studio_fly_ui make_studio_fly_ui(bool enabled,bool requested,int native_status,
    bool hold,bool pawn_ready,bool host) noexcept {
    if(requested){
        const char* status=!pawn_ready?"Flight: waiting for player":!host?"Flight: host only":
            native_status==1?"Flight: active":native_status==4?"Flight: not confirmed":
            native_status==3?"Flight: waiting for player":"Flight: starting";
        return {studio_fly_action::stop,true,status};
    }
    if(native_status==1||native_status==5)return {studio_fly_action::stopping,false,"Flight: stopping"};
    return {enabled?studio_fly_action::start:studio_fly_action::enable_and_start,
        !hold&&pawn_ready&&host,
        !pawn_ready?"Enter a game to fly.":!host?"Only the host can start Fly.":
        hold?(enabled?"Hold your Fly hotkey.":"Enable the Fly hotkey to use Hold mode."):"Flight: off"};
}
struct studio_race_preset {const char* label;int seconds;};
inline constexpr studio_race_preset studio_race_presets[]={
    {"15 min",900},{"30 min",0},{"60 min",3600},{"120 min",7200}
};

}
