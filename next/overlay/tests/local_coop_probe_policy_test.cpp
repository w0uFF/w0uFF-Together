#include "features/local_coop_probe_policy.hpp"
#include <cassert>
#include <iostream>
using namespace wouff::local_coop_probe;
int main(){
 signals x{}; x.compatible=x.host=x.local=x.lobby_ready=true;
 x.game_begun=x.race=x.resetting=false;x.players=4;x.children=4;x.slots.fill(true);x.actors.fill(true);x.named_slots.fill(true);
 assert(eligible(x));x.players=2;assert(eligible(x));x.actors[3]=false;assert(eligible(x));
 x.local=false;assert(!eligible(x));x.local=true;x.race=true;assert(!eligible(x));x.race=false;
 x.game_begun=true;assert(!eligible(x));x.game_begun=false;x.children=3;assert(!eligible(x));x.children=4;
 x.slots[2]=false;assert(!eligible(x));x.slots[2]=true;x.actors[1]=false;assert(!eligible(x));x.actors[1]=true;
 assert(passive_eligible(x));x.lobby_ready=false;assert(passive_eligible(x)&&!eligible(x));x.lobby_ready=true;x.actors[1]=false;assert(passive_eligible(x)&&!eligible(x));x.actors[1]=true;x.named_slots[1]=false;assert(passive_eligible(x)&&!eligible(x));x.named_slots[1]=true;
 x.host=false;assert(!eligible(x)&&!passive_eligible(x));x.host=true;x.compatible=false;assert(!eligible(x));x.compatible=true;x.resetting=true;assert(!eligible(x));
 stability s;assert(!s.observe(true,1,2,4));assert(s.observe(true,1,2,4));
 assert(!s.observe(true,1,3,4));assert(s.observe(true,1,3,4));assert(!s.observe(false,1,3,4));assert(!s.observe(true,1,3,4));
 assert(!s.observe(true,1,3,2));assert(s.observe(true,1,3,2));assert(!s.observe(true,2,3,2));
 assert(selection_allowed(true,true,true,true,1,4));
 assert(!selection_allowed(true,true,true,false,1,4));
 assert(!selection_allowed(true,true,true,true,4,4));
 assert(!selection_allowed(false,true,true,true,1,4));
 assert(!selection_allowed(true,false,true,true,1,4));
 assert(!selection_allowed(true,true,false,true,1,4));
 std::array<int,4> old{7,8,9,10},current=old;current[1]=11;
 for(unsigned i=0;i<4;++i)assert(i==1?current[i]==11:current[i]==old[i]);
 assert(catalog_allowed(true,2,true,true));assert(!catalog_allowed(true,2,false,true));assert(!catalog_allowed(true,2,true,false));assert(!catalog_allowed(false,2,true,true));assert(!catalog_allowed(true,-1,true,true));
 assert(restore_eligible(true,true,true,true,false,true));assert(!restore_eligible(false,true,true,true,false,true));assert(!restore_eligible(true,false,true,true,false,true));assert(!restore_eligible(true,true,false,true,false,true));assert(!restore_eligible(true,true,true,false,false,true));assert(!restore_eligible(true,true,true,true,true,true));assert(!restore_eligible(true,true,true,true,false,false));
 assert(chain_allowed(true,true,true,true,true,true));
 assert(!chain_allowed(false,true,true,true,true,true));assert(!chain_allowed(true,true,false,true,true,true));assert(!chain_allowed(true,true,true,false,true,true));assert(!chain_allowed(true,true,true,true,false,true));assert(!chain_allowed(true,true,true,true,true,false));
 assert(live_request(true,true,true,false));assert(!live_request(false,true,true,false));assert(!live_request(true,false,true,false));assert(!live_request(true,true,false,false));assert(!live_request(true,true,true,true));
 assert(set_allowed(true,true,false,false,false,false));assert(set_allowed(false,false,true,true,true,true));assert(!set_allowed(false,false,false,false,false,false));assert(!set_allowed(true,true,true,false,false,false));assert(!set_allowed(false,false,true,true,true,false));
 std::cout<<"NATIVE_LOCAL_COOP_POLICY_PASS\n";
}

