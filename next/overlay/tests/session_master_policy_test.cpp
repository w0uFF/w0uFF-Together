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
    // Global controls deliberately accept an active run while section controls
    // retain their stricter domain-specific safety checks.
    assert(session_master_transition_permission(true,false,false,false,false,false)==B::none);
    assert(session_master_transition_permission(true,true,false,false,true,true)==B::none);
    assert(session_master_transition_permission(true,false,false,false,true,false)==B::active_fly);
    assert(session_master_transition_permission(true,false,false,false,false,true)==B::active_camera);
    assert(session_master_transition_permission(true,false,true,false,false,false)==B::resetting);
    assert(session_master_transition_permission(true,true,false,true,false,false)==B::pending_action);
    assert(session_master_transition_permission(false,false,false,false,false,false)==B::unavailable);
    session_master_run_gate gate;
    gate.suspend(7,true);assert(gate.retain(7)&&gate.retain(-1));
    gate.observe(-1,false);assert(gate.retain(7));
    gate.resume(7,true,true);assert(!gate.retain(7)&&gate.allow_splits(7));
    gate.suspend(7,true);gate.observe(8,false);assert(!gate.retain(8));
    gate.resume(8,true,true);assert(!gate.allow_splits(8));
    gate.observe(8,false);assert(!gate.allow_splits(8));
    gate.observe(8,true);assert(gate.allow_splits(8));
    gate.suspend(9,false);gate.resume(9,true,true);assert(!gate.allow_splits(9));
    gate.observe(10,false);assert(gate.allow_splits(10));
    gate.suspend(10,true);gate.skip_splits_attempt=10;gate.resume(10,true,true);
    assert(!gate.allow_splits(10)); // uncertain samples cannot produce a clean PB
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
