#include "features/session_section_policy.hpp"
#include "features/feature_registry.hpp"
#include <cassert>
using namespace wouff;
int main(){
    using S=session_section;using F=feature_id;
    for(unsigned i=0;i<static_cast<unsigned>(S::count);++i)assert(session_sections::enabled(static_cast<S>(i)));
    feature_registry::set(F::fly_mode,true);feature_registry::set(F::teleport,false);feature_registry::set(F::native_race_unlock,true);
    session_sections::set_enabled(S::training,false);
    assert(!feature_registry::enabled(F::fly_mode)&&feature_registry::configured(F::fly_mode));
    assert(!feature_registry::configured(F::teleport));
    assert(feature_registry::enabled(F::native_race_unlock));
    session_sections::set_enabled(S::training,true);
    assert(feature_registry::enabled(F::fly_mode)&&!feature_registry::enabled(F::teleport));
    session_sections::set_enabled(S::race,false);
    assert(!feature_registry::enabled(F::native_race_unlock)&&feature_registry::configured(F::native_race_unlock));
    assert(feature_registry::enabled(F::fly_mode));
    session_sections::set_enabled(S::hud,false);
    assert(session_sections::enabled(S::speedrun)&&session_sections::enabled(S::ghosts));
    assert(!section_effective(true,true,false)); // global master off
    assert(!section_effective(true,false,true));
    assert(!section_effective(false,true,true));
    assert(section_effective(true,true,true));
    assert(!section_can_resume(false,false)); // no blind enabling of assists
    assert(section_can_resume(false,true)&&section_can_resume(true,false));
    assert(section_restart_remaining(true,false,false)&&section_restart_remaining(false,true,false)&&section_restart_remaining(false,false,true));
    assert(!section_restart_remaining(false,false,false));
    const auto wide=section_tile_header(300,15,270,55,14,230);
    assert(wide.switch_width==38.f);
    assert(wide.badge_y==wide.switch_y&&wide.badge_x+wide.badge_available+8<=wide.switch_x);
    const auto medium=section_tile_header(160,12,136,52,14,96);
    assert(medium.badge_y>=medium.switch_y+26);
    const auto narrow=section_tile_header(90,7,76,7,56,76);
    assert(narrow.switch_y>=14+36&&narrow.badge_y>=narrow.switch_y+26);
    assert(narrow.switch_x+narrow.switch_width<=90-7);
    for(float width:{1.f,12.f,26.f,38.f,52.f}){
        const auto glyph=section_switch_glyph(123.f,456.f,width,26.f);
        assert(glyph.center_x==123.f+width*.5f&&glyph.center_y==469.f);
        assert(glyph.radius>0.f&&glyph.stroke>0.f);
        assert(glyph.radius+glyph.stroke*.5f<=width*.5f);
        assert(glyph.radius+glyph.stroke*.5f<=13.f);
    }
}
