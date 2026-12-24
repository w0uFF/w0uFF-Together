#include "features/ghost_archive.hpp"
#include <cassert>
#include <sstream>
#include <limits>
using namespace wouff;
int main(){
    ghost_run r{"Map_A","SteamBuild_123","Practice_1",false,{{0,0,0,100,170},{50,10,20,110,-170},{100,30,40,130,-160}}};
    assert(valid_ghost_run(r));
    std::stringstream s;assert(write_ghost_archive(s,r));auto parsed=read_ghost_archive(s);
    assert(parsed&&parsed->poses.size()==3&&parsed->map_key==r.map_key);
    auto mid=ghost_sample(*parsed,25);assert(mid&&mid->x==5&&mid->y==10&&mid->z==105&&std::abs(mid->yaw)==180);
    assert(!ghost_sample(*parsed,101));
    assert(ghost_compatible(*parsed,"Map_A","SteamBuild_123",{0,100,0,100,0}));
    assert(!ghost_compatible(*parsed,"Map_B","SteamBuild_123",{0,0,0,100,0}));
    assert(!ghost_compatible(*parsed,"Map_A","SteamBuild_124",{0,0,0,100,0}));
    assert(!ghost_compatible(*parsed,"Map_A","SteamBuild_123",{0,500,0,100,0}));
    auto bad=r;bad.poses[1].elapsed_ms=0;assert(!valid_ghost_run(bad));
    bad=r;bad.poses[1].z=std::numeric_limits<double>::quiet_NaN();assert(!valid_ghost_run(bad));
    bad=r;bad.label="../path";assert(!valid_ghost_run(bad));
    bad=r;bad.poses[2].elapsed_ms=1000;assert(valid_ghost_run(bad));assert(!ghost_sample(bad,500));
    std::stringstream excess("WOUFF_GHOST_V1\nMap_A Build Label 0 999999999\n");assert(!read_ghost_archive(excess));
    std::stringstream duplicate("WOUFF_GHOST_V1\nMap_A Build Label 0 2\n0 0 0 0 0\n0 0 0 0 0\n");assert(!read_ghost_archive(duplicate));
    std::stringstream trailing("WOUFF_GHOST_V1\nMap_A Build Label 0 1\n0 0 0 0 0\nadditional data\n");assert(!read_ghost_archive(trailing));
    std::stringstream oversize("WOUFF_GHOST_V1\n"+std::string(400,'a'));assert(!read_ghost_archive(oversize));
}
