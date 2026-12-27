#include "features/session_master_policy.hpp"
#include <cassert>
using namespace wouff;
int main(){
    using B=session_master_block;
    session_master_context c{};
    assert(session_master_permission(c)==B::unavailable);
    c.verified_lobby=true;
    assert(session_master_permission(c)==B::none);
    c.active_run=true;assert(session_master_permission(c)==B::active_run);c.active_run=false;
    c.fly=true;assert(session_master_permission(c)==B::active_fly);c.fly=false;
    c.camera=true;assert(session_master_permission(c)==B::active_camera);c.camera=false;
    c.recording=true;assert(session_master_permission(c)==B::active_recording);c.recording=false;
    c.resetting=true;assert(session_master_permission(c)==B::resetting);c.resetting=false;
    c.pending=true;assert(session_master_permission(c)==B::pending_action);c.pending=false;
    c.race_countdown=true;assert(session_master_permission(c)==B::race_countdown);c.race_countdown=false;
    assert(session_master_permission(c)==B::none);
    const session_master_flags configured{0x15,true,false,true,true,true,false,true,false,true,true,7200,2,1};
    const session_master_flags saved=configured;
    const session_master_flags suspended{};
    assert(suspended.features==0&&!suspended.input&&!suspended.minimap&&!suspended.timer&&!suspended.splits&&
        !suspended.record&&!suspended.play&&!suspended.ghost_mesh&&!suspended.ghost_height&&!suspended.ghost_cards&&!suspended.calibration&&
        suspended.race_seconds==0&&suspended.reset==0&&suspended.discord==0);
    assert(saved.features==configured.features&&saved.timer==configured.timer&&saved.record==configured.record&&saved.play==configured.play&&
        saved.race_seconds==configured.race_seconds&&saved.reset==configured.reset&&saved.discord==configured.discord);
    assert(session_master_fully_off(true,false,false,false,false));
    assert(!session_master_fully_off(false,false,false,false,false));
    assert(!session_master_fully_off(true,true,false,false,false));
    assert(!session_master_fully_off(true,false,true,false,false));
    assert(!session_master_fully_off(true,false,false,true,false));
    assert(!session_master_fully_off(true,false,false,false,true));
}
