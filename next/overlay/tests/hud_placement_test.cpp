#include "features/hud_placement.hpp"
#include "features/settings_profiles.hpp"
#include <cassert>
#include <cmath>
#include <limits>
int main(){
    using wouff::hud_placement;
    auto enabled=wouff::hud_placement_groups(false,true,false,true,false,false);
    assert(wouff::hud_placement_selection(enabled,-1)==1);
    assert(wouff::hud_placement_selection(enabled,3)==3);
    const hud_placement retained{true,25,75};
    enabled[3]=false;assert(wouff::hud_placement_selection(enabled,3)==1);
    enabled[1]=false;assert(wouff::hud_placement_selection(enabled,1)==-1);
    enabled[3]=true;assert(wouff::hud_placement_selection(enabled,-1)==3);
    assert(retained.custom&&retained.horizontal==25&&retained.vertical==75);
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

    // A race map and custom timer used to share the same top-right anchor.
    wouff::hud_layout_frame frame;
    const auto race=frame.resolve(1280,720,300,298,{960,100});assert(race&&race->x==960&&race->y==100);
    frame.reserve(*race,300,298);
    const hud_placement timer_anchor{true,100,15};
    const auto desired=hud_placement::locate(1280,720,310,197,{20,155},timer_anchor);
    const auto timer=frame.resolve(1280,720,310,197,desired);
    assert(timer&&(timer->y>=race->y+298+8||timer->x+310+8<=race->x));
    assert(timer_anchor.custom&&timer_anchor.horizontal==100&&timer_anchor.vertical==15);
    frame.clear();
    const auto restored=frame.resolve(1280,720,310,197,desired);
    assert(restored&&restored->x==desired.x&&restored->y==desired.y);
    // Simulate six visible HUD panels wanting the same preferred area.
    frame.clear();
    const std::array<std::array<float,2>,6> sizes{{{300,229},{292,250},{298,49},{282,149},{310,197},{330,56}}};
    for(const auto& size:sizes){
        const auto pos=frame.resolve(1280,720,size[0],size[1],{600,180});
        assert(pos&&pos->x>=8&&pos->y>=8&&pos->x+size[0]<=1272&&pos->y+size[1]<=712);
        for(size_t i=0;i<frame.count;++i){
            const auto& r=frame.occupied[i];
            assert(pos->x+size[0]+8<=r.origin.x||r.origin.x+r.width+8<=pos->x||
                   pos->y+size[1]+8<=r.origin.y||r.origin.y+r.height+8<=pos->y);
        }
        frame.reserve(*pos,size[0],size[1]);
    }
    // When the display cannot accommodate a panel, do not overlap or clip.
    frame.clear();frame.reserve({8,8},284,184);
    assert(!frame.resolve(300,200,100,100,{0,0}));
    assert(!frame.resolve(300,200,301,100,{0,0}));
    frame.clear();assert(frame.resolve(300,200,300,200,{99,99})->x==0);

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
    settings.input={true,14,83};settings.ghost={true,99,0};settings.coordinates={true,21,32};settings.race_cards={true,5,45};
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
    wouff::settings_profiles profiles;wouff::mod_settings config;
    config.telemetry_detailed=false;config.ghost_cancel_on_assist=true;config.ghost_auto_record=true;config.ghost_auto_play=true;config.ghost_auto_best=true;config.ghost_compatible_only=false;config.ghost_selection={{"L_Game02","SDK_27499314","Run_1"},{"Workshop_123","SDK_27499314","Run_2"}};config.ghost_model=true;config.ghost_height=false;config.ghost_cards=true;config.ghost_opacity=.71f;config.hud=settings;
    assert(profiles.upsert("Ghost practice",config,false));
    profiles.startup="Ghost practice";
    std::stringstream profile_bytes;assert(wouff::write_settings_profiles(profile_bytes,profiles));
    auto parsed=wouff::read_settings_profiles(profile_bytes);assert(parsed&&*parsed==profiles);
    // A former V5 physical-pose opt-in is accepted but not retained or enabled.
    auto v6_bytes=profile_bytes.str();assert(v6_bytes.ends_with(" 1\n"));v6_bytes.erase(v6_bytes.size()-3);v6_bytes+="\n";v6_bytes.replace(0,17,"WOUFF_SETTINGS_V6");
    std::stringstream previous_v6(v6_bytes);assert(wouff::read_settings_profiles(previous_v6)==profiles);
    auto retired=v6_bytes;
    assert(retired.ends_with(" 0\n"));retired.erase(retired.size()-3);retired+="\n";retired.replace(0,17,"WOUFF_SETTINGS_V5");
    const auto flag=retired.rfind(" 1 1 1 0 0 2 ");
    assert(flag!=std::string::npos);retired.replace(flag,13," 1 1 1 1 0 2 ");
    std::stringstream previous_v5(retired);auto migrated_v5=wouff::read_settings_profiles(previous_v5);
    auto legacy_expected=profiles;legacy_expected.entries[0].settings.telemetry_detailed=true;assert(migrated_v5&&*migrated_v5==legacy_expected);
    // V4 migration retains data and uses the new Record-on / Play-off default.
    auto v4_bytes=v6_bytes;v4_bytes.erase(v4_bytes.size()-3);v4_bytes+="\n";
    const std::string extension=" 1 1 1 0 0 2 L_Game02 SDK_27499314 Run_1 Workshop_123 SDK_27499314 Run_2\n";
    assert(v4_bytes.ends_with(extension));v4_bytes.erase(v4_bytes.size()-extension.size());
    v4_bytes+="\n";v4_bytes.replace(0,17,"WOUFF_SETTINGS_V4");
    std::stringstream v4(v4_bytes);auto migrated_v4=wouff::read_settings_profiles(v4);
    assert(migrated_v4&&migrated_v4->find("Ghost practice")->ghost_cancel_on_assist);
    const auto* old_settings=migrated_v4->find("Ghost practice");
    assert(old_settings->ghost_auto_record&&!old_settings->ghost_auto_play&&!old_settings->ghost_auto_best&&old_settings->ghost_selection.empty());
    // V3 migration retains user data while cancel option defaults OFF.
    auto v3_bytes=v4_bytes;v3_bytes.replace(0,17,"WOUFF_SETTINGS_V3");
    v3_bytes.erase(v3_bytes.size()-3,2);
    std::stringstream v3(v3_bytes);auto prev=wouff::read_settings_profiles(v3);
    assert(prev&&prev->find("Ghost practice")&&!prev->find("Ghost practice")->ghost_cancel_on_assist);
    auto invalid_choice=config;invalid_choice.ghost_selection.push_back(config.ghost_selection.front());
    assert(!wouff::valid_mod_settings(invalid_choice));
    auto expanded=config;expanded.ghost_limit=100;expanded.ghost_playback_limit=100;expanded.ghost_selection.clear();
    for(int i=0;i<100;++i)expanded.ghost_selection.push_back({"L_Game02","SDK_27499314","Run_"+std::to_string(i)});
    assert(wouff::valid_mod_settings(expanded));
    wouff::settings_profiles expanded_profiles;assert(expanded_profiles.upsert("Mass ghosts",expanded,false));
    std::stringstream expanded_bytes;assert(wouff::write_settings_profiles(expanded_bytes,expanded_profiles));
    assert(expanded_bytes.str().starts_with("WOUFF_SETTINGS_V8"));assert(wouff::read_settings_profiles(expanded_bytes)==expanded_profiles);
    expanded.ghost_selection.push_back({"L_Game02","SDK_27499314","Run_extra"});
    assert(!wouff::valid_mod_settings(expanded));
    invalid_choice=config;invalid_choice.ghost_selection.front().label="../unsafe";
    assert(!wouff::valid_mod_settings(invalid_choice));
    assert(wouff::training_settings().ghost_auto_record&&wouff::mod_settings{}.ghost_auto_record);
    auto disabled=config;disabled.ghost_auto_record=false;disabled.ghost_auto_play=false;
    wouff::settings_profiles optout;assert(optout.upsert("No ghosts",disabled,false));optout.startup="No ghosts";
    std::stringstream optout_bytes;assert(wouff::write_settings_profiles(optout_bytes,optout));
    auto optout_loaded=wouff::read_settings_profiles(optout_bytes);assert(optout_loaded&&*optout_loaded==optout&&!optout_loaded->choose(optout_loaded->startup).ghost_auto_record);
    assert(!wouff::mod_settings{}.ghost_cancel_on_assist);
    assert(wouff::mod_settings{}.ghost_model);
    // Format V2 profiles still load; new Race card placement and opacity use defaults.
    std::stringstream old_profile("WOUFF_SETTINGS_V2 \"Default\" 0\n");
    auto old=wouff::read_settings_profiles(old_profile);assert(old&&old->startup=="Default");
}
