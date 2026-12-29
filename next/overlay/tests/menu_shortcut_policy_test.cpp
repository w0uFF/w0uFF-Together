#include "features/menu_shortcut_policy.hpp"
#include <cassert>
#include <array>
int main(){
    using namespace wouff;
    constexpr std::array<unsigned,7> actions{'Z','Q','N',0x76,0x77,0x21,0x22};
    static_assert(menu_shortcut_matches(0x2d,menu_primary_default,menu_secondary_default,actions));
    static_assert(menu_shortcut_matches(0x70,menu_primary_default,menu_secondary_default,actions));
    static_assert(!menu_shortcut_matches('A',menu_primary_default,menu_secondary_default,actions));
    static_assert(!menu_shortcut_matches(0,0,0,actions));
    // Existing custom primary is unchanged; old Insert is no longer active.
    static_assert(menu_shortcut_matches(0x75,0x75,menu_secondary_default,actions));
    static_assert(!menu_shortcut_matches(0x2d,0x75,menu_secondary_default,actions));
    static_assert(menu_shortcut_matches(0x72,0x75,0x72,actions));
    static_assert(!menu_shortcut_matches(0x70,0x75,0x72,actions));
    // Existing action on F1: do not activate the new secondary over that action.
    constexpr std::array<unsigned,2> conflicting{0x70,0x71};
    static_assert(!menu_shortcut_matches(0x70,0x2d,0x70,conflicting));
    static_assert(menu_shortcut_matches(0x2d,0x2d,0x70,conflicting));
    static_assert(menu_shortcut_matches(0x2d,0,0x70,conflicting));
    static_assert(menu_shortcut_matches(0x2d,0,0,actions));
    static_assert(validate_menu_rebind(0x1b,0x70,actions)==menu_rebind_result::cancelled);
    static_assert(validate_menu_rebind(0x10,0x70,actions)==menu_rebind_result::invalid);
    static_assert(validate_menu_rebind(0x70,0x70,actions)==menu_rebind_result::duplicate);
    static_assert(validate_menu_rebind('Q',0x70,actions)==menu_rebind_result::conflict);
    static_assert(validate_menu_rebind(0x73,0x70,actions)==menu_rebind_result::accepted);
    static_assert(validate_menu_rebind(0xba,0x70,actions)==menu_rebind_result::accepted);
    native_menu_key_input input;
    assert(!input.route('W',true,false)); // down forwarded in gameplay
    assert(!input.route('W',true,true)); // repeated down retains same owner
    assert(!input.route('W',false,true)); // capture opened: matching game release forwarded
    assert(input.route(0x70,true,true)); // F1 down captured
    assert(input.route(0x70,false,false)); // F1 up still consumed after menu closes
    assert(!input.route('W',true,false));
    input.focus_lost();
    assert(input.route('W',false,true)); // actual focus clear resets ownership

}
