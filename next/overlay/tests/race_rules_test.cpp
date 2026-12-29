#include "features/race_rules.hpp"
#include <cassert>
using namespace wouff;
int main(){
 for(int mode=-1;mode<=8;++mode)for(bool guest:{false,true})for(bool enabled:{false,true})for(bool debug:{false,true})
  assert(hide_race_debug_marker(mode,guest,enabled,debug)==(mode==5&&guest&&enabled&&debug));
 // A paused Race section still observes native GO with requested=0.
 // Resuming it after GO must not rebase the active countdown.
 {race_countdown_session r;
  r.observe(10,11,true,true,true,false,false,1800,0,0);
  auto started=r.observe(10,11,true,true,true,true,false,1800,1800,0);
  assert(!started.set_initial&&!started.set_remaining);
  auto resumed=r.observe(10,11,true,true,true,true,false,1800,1799,3600);
  assert(!resumed.set_initial&&!resumed.set_remaining&&resumed.remaining==1799);
 }

 assert(race_minutes_to_seconds("-900")==60);
 assert(race_minutes_to_seconds("0")==60);
 assert(race_minutes_to_seconds("+15")==900);
 assert(race_minutes_to_seconds("35791394")==2147483640);
 assert(race_minutes_to_seconds("35791395")==race_duration_max_seconds);
 assert(race_minutes_to_seconds("9999999999999999999999999")==race_duration_max_seconds);
 assert(race_minutes_to_seconds("-9999999999999999999999999")==60);
 assert(!race_minutes_to_seconds("-")&&!race_minutes_to_seconds("12.5")&&!race_minutes_to_seconds("1x"));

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

 // Height minimap follows the native live game mode and fails closed during transitions.
 for(int mode=-1;mode<=8;++mode)assert(race_height_mode_allowed(mode)==(mode==5));
 assert(race_height_mode_allowed(5));assert(!race_height_mode_allowed(0));assert(!race_height_mode_allowed(-1));assert(race_height_mode_allowed(5));
 auto lane=make_race_height_view({{2,1000,false},{3,0,false},{1,500,true}});
 assert(lane.valid&&lane.points.size()==3&&lane.points[0].local&&lane.points[0].gap_cm==0);
 assert(lane.points[1].gap_cm==500&&lane.points[2].gap_cm==-500);
 assert(lane.points[1].fraction>lane.points[0].fraction&&lane.points[2].fraction<lane.points[0].fraction);
 auto far=make_race_height_view({{1,1000,true},{2,200000,false}});
 assert(far.valid&&far.high_cm>199000&&far.points[1].fraction<1.0);
 auto equal=make_race_height_view({{1,1000,true},{2,1000,false}});
 assert(equal.valid&&equal.points[0].fraction==.5&&equal.points[1].fraction==.5);
 assert(!make_race_height_view({{1,0,false}}).valid);
 assert(!make_race_height_view({{1,0,true},{1,100,false}}).valid);
 assert(!make_race_height_view({{1,0,true},{2,NAN,false}}).valid);
 // Native Solo Race may begin before the first mod tick. Preserve elapsed time.
 race_countdown_session solo;
 auto u=solo.observe(1,2,true,true,true,true,false,1800,1799,900);
 assert(u.set_initial&&u.set_remaining&&u.initial==900&&u.remaining==899);
 u=solo.observe(1,2,true,true,true,true,false,900,898,1200);assert(!u.set_remaining&&!u.set_initial);
 u=solo.observe(2,3,true,true,true,true,false,1800,1795,900);assert(!u.set_initial&&!u.set_remaining);
 u=solo.observe(2,3,true,true,true,false,false,1800,0,600);assert(u.set_initial&&u.initial==600&&!u.set_remaining);
 u=solo.observe(2,3,true,true,true,true,false,600,600,900);assert(!u.set_remaining&&u.initial==600);
 u=solo.observe(3,4,false,true,true,true,false,1800,1800,900);assert(!u.set_initial&&!u.set_remaining);
 u=solo.observe(3,4,true,false,true,true,false,1800,1800,900);assert(!u.set_initial&&!u.set_remaining);
 u=solo.observe(3,4,true,true,false,true,false,1800,1800,900);assert(!u.set_initial&&!u.set_remaining);
 // Training solo does not need Steam metadata, a valid GI or a null NetDriver.
 const auto local=resolve_race_countdown_access(true,true,true,1,true,false,false,false,false);
 assert(local.permitted&&local.training_solo);
 const auto stale_gi=resolve_race_countdown_access(true,true,true,1,true,false,false,true,false);
 assert(stale_gi.permitted&&stale_gi.training_solo);
 assert(!resolve_race_countdown_access(true,true,true,2,true,false,false,false,false).permitted);
 assert(!resolve_race_countdown_access(true,true,true,1,false,false,false,false,false).permitted);
 assert(!resolve_race_countdown_access(true,false,true,1,true,false,false,false,false).permitted);
 // Exact Training Solo screenshot: authority and controller yes, pawn no,
 // one player and no remote connection. Permit edits before possession.
 const auto training_unpossessed=resolve_race_countdown_access(true,true,false,1,true,false,false,false,false);
 assert(training_unpossessed.permitted&&training_unpossessed.training_solo);
 assert(!resolve_race_countdown_access(true,true,false,1,false,false,false,false,false).permitted);
 assert(!resolve_race_countdown_access(true,true,false,2,true,false,false,false,false).permitted);
 assert(!resolve_race_countdown_access(false,true,false,1,true,false,false,false,false).permitted);
 assert(!resolve_race_countdown_access(true,false,false,1,true,false,false,false,false).permitted);
 assert(!resolve_race_countdown_access(false,true,true,1,true,true,true,true,true).permitted);
 const auto host=resolve_race_countdown_access(true,false,false,4,false,false,false,true,true);
 assert(host.permitted&&!host.training_solo);
 assert(resolve_race_countdown_access(true,false,false,-1,true,true,false,false,false).training_solo);
 assert(race_countdown_lobby_editable(false,true,false,true));
 assert(!race_countdown_lobby_editable(false,false,false,true));
 race_countdown_session menu_before_possession;
 u=menu_before_possession.observe(23,24,true,true,training_unpossessed.permitted,false,false,1800,0,600,training_unpossessed.training_solo,false);
 assert(u.set_initial&&u.initial==600&&!u.set_remaining);
 u=menu_before_possession.observe(23,24,true,true,local.permitted,false,false,600,1798,600,local.training_solo,true);
 assert(u.set_remaining&&u.remaining==598);
 race_countdown_session training;
 u=training.observe(6,7,true,true,local.permitted,true,false,1800,0,600,local.training_solo,true);
 assert(!u.set_remaining&&u.status==0);
 u=training.observe(6,7,true,true,local.permitted,false,false,1800,1797,600,local.training_solo,true);
 assert(u.set_initial&&u.set_remaining&&u.initial==600&&u.remaining==597);
 u=training.observe(6,7,true,true,true,true,false,600,596,1200,true,true);
 assert(!u.set_initial&&!u.set_remaining);
 race_countdown_session delayed;
 u=delayed.observe(7,8,true,true,true,false,false,1800,0,600,true,false);
 assert(u.set_initial&&u.initial==600);
 u=delayed.observe(7,8,true,true,true,true,false,600,1797,600,true,true);
 assert(!u.set_initial&&u.set_remaining&&u.remaining==597);
 race_countdown_session begun_only;
 u=begun_only.observe(8,9,true,true,true,false,false,1800,1797,900,true,true);
 assert(u.set_initial&&u.set_remaining&&u.remaining==897);
 u=begun_only.observe(8,9,true,true,true,false,false,900,896,1200,true,true);
 assert(!u.set_initial&&!u.set_remaining);
 race_countdown_session late;
 u=late.observe(9,10,true,true,true,true,false,1800,1700,600,true,true);
 assert(!u.set_initial&&!u.set_remaining);
 u=late.observe(10,11,false,true,true,true,false,1800,1799,600,true,true);
 assert(!u.set_initial&&!u.set_remaining);
 race_countdown_session toggle;
 u=toggle.observe(5,6,true,true,true,false,false,1800,0,600);assert(u.set_initial&&u.initial==600);
 u=toggle.observe(5,6,true,true,true,false,false,600,0,0);assert(u.set_initial&&u.initial==1800);
}
