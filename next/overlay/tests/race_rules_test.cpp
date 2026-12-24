#include "features/race_rules.hpp"
#include <cassert>
using namespace wouff;
int main(){
 std::vector<roster_member> r{{1,"Host"},{2,"Guest"}};std::vector<player_capability> p;
 auto check=[&](bhop_variant v, bool private_lobby=true, bool host=true){return evaluate_race_start(host,private_lobby,99,10,r,v,"sha256",p,10000,true,2);};
 assert(check(bhop_variant::vanilla).allowed);
 assert(!check(bhop_variant::vanilla,false).allowed);
 assert(!check(bhop_variant::vanilla,true,false).allowed);
 assert(check(bhop_variant::gpt_strict).missing.size()==2);
 p.push_back({99,1,10,9990,bhop_variant::gpt_strict,peer_support::wouff,"Host","sha256",true,true});
 auto missing=check(bhop_variant::gpt_strict);assert(!missing.allowed&&missing.missing==std::vector<std::string>{"Guest"});
 p.push_back({99,2,10,9990,bhop_variant::gpt_strict,peer_support::standalone_pak,"Guest","sha256",true,true});
 assert(check(bhop_variant::gpt_strict).allowed);
 p[1].authenticated=false;assert(!check(bhop_variant::gpt_strict).allowed);p[1].authenticated=true;
 p[1].digest="different";assert(!check(bhop_variant::gpt_strict).allowed);p[1].digest="sha256";
 p[1].nonce=9;assert(!check(bhop_variant::gpt_strict).allowed);p[1].nonce=10;
 p[1].seen_ms=100;assert(!check(bhop_variant::gpt_strict).allowed);p[1].seen_ms=9990;
 assert(!check(bhop_variant::jnkprod).allowed);
 p[1].local_loaded=false;assert(!check(bhop_variant::gpt_strict).allowed);
 assert(!evaluate_race_start(true,true,99,10,r,bhop_variant::vanilla,"",p,10000,true,1).allowed);
}
