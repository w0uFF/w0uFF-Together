#include "features/menu_controller_policy.hpp"
#include <cassert>
#include <cstdio>
using namespace wouff;
int main(){
    menu_pad_route policy;
    const menu_pad_state neutral{},a{0x1000},dpad{8},drift{0,0,0,7800,-7800,0,0},stick{0,0,0,11000,0,0,0},trigger{0,31};
    assert(menu_pad_neutral(neutral)&&menu_pad_neutral(drift)&&!menu_pad_neutral(stick)&&!menu_pad_neutral(trigger));
    assert(!policy.poll(false,true,true,a)&&!policy.owned);
    // Opening on held gameplay input gives the game a neutral packet, but
    // must not activate overlay until all controls return to neutral.
    assert(policy.poll(true,true,true,a)&&!policy.armed);
    assert(policy.poll(true,true,true,neutral)&&policy.armed);
    assert(policy.poll(true,true,true,dpad)&&policy.armed);
    // Closing on a held confirm/direction drains the transition.
    assert(policy.poll(false,true,true,a)&&policy.releasing&&!policy.armed);
    assert(policy.poll(false,true,true,stick)&&policy.releasing);
    assert(!policy.poll(false,true,true,neutral)&&!policy.releasing);
    assert(!policy.poll(false,true,true,a));
    // Focus loss and disconnect do not repeat or preserve a held action.
    assert(policy.poll(true,true,true,neutral)&&policy.armed);
    assert(policy.poll(true,false,true,dpad)&&!policy.armed);
    assert(policy.poll(true,true,true,dpad)&&!policy.armed);
    assert(policy.poll(true,true,true,neutral)&&policy.armed);
    assert(!policy.poll(true,true,false,a)&&!policy.armed&&!policy.owned);
    assert(policy.poll(true,true,true,a)&&!policy.armed);
    // Native focus only reacts to fresh directional intent, never confirm.
    assert(!policy.navigation_pressed(a));
    assert(policy.navigation_pressed(dpad));
    assert(!policy.navigation_pressed(dpad));
    assert(!policy.navigation_pressed(stick)); // another direction while held
    assert(!policy.navigation_pressed(neutral));
    assert(policy.navigation_pressed(stick));
    assert(!policy.navigation_pressed(drift));
    assert(policy.navigation_pressed(dpad));
    // The shortcut has no default, no gameplay activation and no
    // sequential-press interception. Holding either constituent is native.
    menu_pad_chord chord;
    const menu_pad_state view{0x20},combo{0x30},with_confirm{0x1030};
    assert(!chord.poll(false,neutral)&&!chord.poll(false,combo));
    assert(!chord.poll(true,combo)); // must first see neutral
    assert(!chord.poll(true,neutral)&&chord.poll(true,combo));
    assert(!chord.poll(true,combo));
    assert(!chord.poll(true,neutral)&&!chord.poll(true,view)&&!chord.poll(true,combo));
    assert(!chord.poll(true,neutral)&&!chord.poll(true,with_confirm));
    assert(!chord.poll(false,neutral)&&!chord.poll(true,combo));
    std::puts("MENU_CONTROLLER_POLICY_FIXTURE_OK");
}
