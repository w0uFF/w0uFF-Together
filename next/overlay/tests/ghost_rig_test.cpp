#include "features/ghost_rig.hpp"
#include <cassert>
#include <sstream>
using namespace wouff;
int main(){
    assert(rig_bone_priority("Root")>rig_bone_priority("Spine2"));
    assert(rig_bone_priority("LeftUpLeg")==95);
    assert(rig_bone_priority("upper_arm_l")==85);
    assert(rig_bone_priority("ik_foot_l")==0);
    assert(rig_bone_priority("thigh_twist_01")==0);

    ghost_rig_transform t;t.translation={12.36,-4.21,100};t.rotation={0.,0.,.70710678118,.70710678118};
    auto b=encode_rig_bone(t);assert(b);
    auto d=decode_rig_bone(*b);assert(d&&std::abs(d->translation[0]-12.4)<1e-8);
    auto v=t;v.rotation={0,0,-.70710678118,-.70710678118};
    auto blend=blend_rig_bone(t,v,.5);assert(std::abs(blend.rotation[2]-.70710678)<1e-6);
    v.translation[0]=NAN;assert(!encode_rig_bone(v));
    ghost_rig r;r.mesh="Josh";r.names={"root","pelvis"};ghost_rig_frame a,bf;
    a.bones[0]=a.bones[1]=*b;
    t.translation[0]=22.4;auto b2=encode_rig_bone(t);assert(b2);
    bf=a;bf.ms=100;bf.bones[0]=*b2;r.frames={a,bf};
    assert(valid_rig(r,100));
    auto mid=sample_rig(r,50);assert(mid&&std::abs(mid->bones[0].translation[0]-17.4)<1e-8);
    r.frames[1].cut=true;assert(std::abs(sample_rig(r,50)->bones[0].translation[0]-12.4)<1e-8);
    std::stringstream s;assert(write_rig_frames(s,r));
    auto raw=s.str();assert(raw.size()==2*(5+2*20));
    ghost_rig decoded=r;decoded.frames.clear();assert(read_rig_frames(s,decoded,2,100));assert(decoded.frames[1].cut);
    std::istringstream bad(raw.substr(0,raw.size()-1));assert(!read_rig_frames(bad,decoded,2,100));
    std::istringstream empty;assert(!read_rig_frames(empty,decoded,ghost_rig_max_frames+1,100));
    r.names.push_back("root");assert(!valid_rig_schema(r));
}
