#pragma once
#include <array>
namespace wouff::local_coop_probe {
struct signals {
 bool compatible=false,host=false,local=false,game_begun=true,race=true,resetting=true,lobby_ready=false;
 unsigned players=0,children=0;
 std::array<bool,4> slots{},actors{};
};
constexpr bool eligible(const signals& x) noexcept {
 if(!x.compatible||!x.host||!x.local||x.game_begun||x.race||x.resetting||!x.lobby_ready||x.players<2||x.players>4||x.children!=4)return false;
 for(unsigned i=0;i<4;++i)if(!x.slots[i]||(i<x.players&&!x.actors[i]))return false;
 return true;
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
