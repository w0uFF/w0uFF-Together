#pragma once
#include <array>
namespace wouff::local_coop_probe {
struct signals {
 bool compatible=false,host=false,local=false,game_begun=true,race=true,resetting=true,lobby_ready=false;
 unsigned players=0,children=0;
 std::array<bool,4> slots{},actors{},named_slots{};
};
constexpr bool passive_eligible(const signals& x) noexcept {
 if(!x.compatible||!x.host||!x.local||x.game_begun||x.race||x.resetting||x.players<2||x.players>4||x.children!=4)return false;
 for(unsigned i=0;i<4;++i)if(!x.slots[i])return false;
 return true;
}
constexpr bool eligible(const signals& x) noexcept {
 if(!passive_eligible(x)||!x.lobby_ready)return false;
 for(unsigned i=0;i<x.players;++i)if(!x.actors[i]||!x.named_slots[i])return false;
 return true;
}
constexpr bool selection_allowed(bool active,bool exact_slot,bool arrays,bool owned,unsigned index,unsigned players) noexcept {
 return active&&exact_slot&&arrays&&owned&&players>=2&&players<=4&&index<players;
}
constexpr bool catalog_allowed(bool native_record,int index,bool unlocked,bool completionist) noexcept {
 return native_record&&index>=0&&index<512&&unlocked&&completionist;
}
constexpr bool set_allowed(bool has_head,bool owned_head,bool has_body,bool owned_body,bool has_hair,bool owned_hair) noexcept {
 return (has_head||has_body||has_hair)&&(!has_head||owned_head)&&(!has_body||owned_body)&&(!has_hair||owned_hair);
}
constexpr bool chain_allowed(bool local,bool arrays,bool index_matches,bool id_matches,bool unlocked,bool completionist) noexcept {
 return local&&arrays&&index_matches&&id_matches&&unlocked&&completionist;
}
constexpr bool live_request(bool clicked,bool changed,bool valid,bool pending) noexcept {
 return clicked&&changed&&valid&&!pending;
}
constexpr bool restore_eligible(bool ran,bool same_gi,bool same_count,bool local,bool race,bool explicit_choice) noexcept {
 return ran&&same_gi&&same_count&&local&&!race&&explicit_choice;
}
struct stability {
 unsigned long long world=0,lobby=0;unsigned count=0,samples=0;
 bool observe(bool valid,unsigned long long w,unsigned long long l,unsigned n) noexcept {
  if(!valid){*this={};return false;}
  if(world!=w||lobby!=l||count!=n){world=w;lobby=l;count=n;samples=1;return false;}
  if(samples<2)++samples;
  return samples>=2;
 }
};
}

