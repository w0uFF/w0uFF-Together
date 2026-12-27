#include "features/discord_presence.hpp"
#include <cassert>
#include <iostream>
using namespace wouff;
int main(){
    discord_run_tracker tracker;
    discord_run_sample x;
    x.world=1;x.mode=1;x.players=1;x.map="L_Game02";
    auto a=tracker.observe(x);
    assert(a.details=="Hell To Heaven"&&a.state=="Beginner \xC2\xB7 Solo | Waiting to start");
    x.live=true;x.height=100.;x.seconds=20;x.unix_seconds=1000;
    a=tracker.observe(x);
    assert(a.state=="Beginner \xC2\xB7 Solo | 100m (Peak 100m) | IGT 00:20"&&a.start==980);
    x.teleported=true;x.height=200.;
    a=tracker.observe(x);
    assert(a.state=="[Training] \xC2\xB7 Beginner \xC2\xB7 Solo | 200m (Peak 200m) | IGT 00:20");
    x.flying=true;x.teleported=false;x.height=250.;
    a=tracker.observe(x);
    assert(a.state=="[FLYING] \xC2\xB7 Beginner \xC2\xB7 Solo | 250m (Peak 250m) | IGT 00:20");
    x.flying=false;x.height=150.;
    a=tracker.observe(x);
    assert(a.state=="[Training] \xC2\xB7 Beginner \xC2\xB7 Solo | 150m (Peak 250m) | IGT 00:20");
    x.world=2;x.mode=0;x.players=2;x.map="L_ReturnToHell_P";x.flying=true;
    a=tracker.observe(x);
    assert(a.details=="The Corporate Ladder"&&a.state=="[FLYING] \xC2\xB7 Normal \xC2\xB7 Duo | 150m (Peak 150m) | IGT 00:20");
    x.flying=false;x.resetting=true;x.live=false;a=tracker.observe(x);
    assert(a.state=="Normal \xC2\xB7 Duo | Resetting run");
    x.world=3;x.mode=5;x.players=-1;x.resetting=false;x.flying=true;
    a=tracker.observe(x);
    assert(a.state=="[FLYING] \xC2\xB7 Race | Waiting to start");
    x.flying=false;a=tracker.observe(x);assert(a.state=="Race | Waiting to start");
    std::cout<<"DISCORD_PRESENCE_ORDER_PASS\n";
}