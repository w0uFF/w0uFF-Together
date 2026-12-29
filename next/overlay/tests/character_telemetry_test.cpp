#include "features/character_telemetry.hpp"
#include <cassert>
#include <sstream>
#include <string>
#include <unordered_map>
#include <limits>
std::vector<std::string> csv(const std::string& line){
    std::vector<std::string> cells;std::stringstream in(line);std::string cell;
    while(std::getline(in,cell,','))cells.push_back(cell);
    return cells;
}
int main(){
    wouff::character_telemetry r;
    assert(r.start());assert(!r.start());
    auto push=[&](wouff::character_sample row){auto n=r.size();while(r.size()==n){r.push(row);if(r.size()==n)std::this_thread::sleep_for(std::chrono::milliseconds(1));assert(!r.failed());}};
    wouff::character_sample s{};s.valid=true;s.pawn_index=2;s.world_index=4;s.tick=1;s.grounded=true;push(s);
    ++s.tick;s.grounded=false;s.jumping=true;s.velocity.z=300;push(s);
    // Append calibration columns without changing the existing CSV column order.
    ++s.tick;s.native_jump_valid=true;s.native_jump_down=false;s.physics_details_valid=true;
    s.sphere_mass_kg=300;s.capsule_mass_kg=76;s.world_dt_s=.006944;s.sphere_location={1,2,3};s.capsule_location={1,2,67};
    s.gravity_force=2600;s.gravity_error_scale=1.;s.floor_normal.z=1.;
    s.network_details_valid=true;s.local_authority=false;s.in_moving_object=true;s.server_location={10,20,30};s.resync_location={2,3,4};s.client_latency=.06;s.desync_duration=.2;s.hard_snap_xy=150;s.hard_snap_z=250;s.hard_snap_z_velocity=500;s.collision[2]={17,3,262144,4,true,false};push(s);
    ++s.tick;s.bouncing=true;s.native_jump_down=true;s.sphere_mass_kg=std::numeric_limits<double>::quiet_NaN();push(s);
    assert(r.size()==4);assert(!r.write_csv("test.csv"));r.stop();
    auto f=std::filesystem::temp_directory_path()/"wouff_telemetry_test.csv";
    assert(r.write_csv(f));std::ifstream in(f);std::string h,l1,l2,l3,l4;
    std::getline(in,h);std::getline(in,l1);std::getline(in,l2);std::getline(in,l3);std::getline(in,l4);
    auto names=csv(h);std::unordered_map<std::string,size_t> index;
    for(size_t i=0;i<names.size();++i)assert(index.emplace(names[i],i).second);
    auto a=csv(l1),b=csv(l2),c=csv(l3),d=csv(l4);
    assert(a.size()==names.size()&&b.size()==names.size()&&c.size()==names.size()&&d.size()==names.size());
    assert(index.at("event_flags")==45&&index.at("dropped_samples")==46);
    assert(a.at(index.at("event_flags"))=="1"&&b.at(index.at("event_flags"))=="44");
    assert(a.at(index.at("physics_details_valid"))=="0"&&c.at(index.at("physics_details_valid"))=="1");
    assert(c.at(index.at("sphere_mass_kg"))=="300"&&c.at(index.at("capsule_mass_kg"))=="76");
    assert(c.at(index.at("gravity_force"))=="2600"&&c.at(index.at("capsule_location_z"))=="67");
    assert(d.at(index.at("event_flags"))=="384"&&d.at(index.at("physics_details_valid"))=="0");
    assert(d.at(index.at("native_jump_down"))=="1");
    assert(c.at(index.at("network_details_valid"))=="1"&&c.at(index.at("local_authority"))=="0");
    assert(c.at(index.at("in_moving_object"))=="1"&&c.at(index.at("server_location_z"))=="30");
    assert(c.at(index.at("resync_location_x"))=="2"&&c.at(index.at("hard_snap_z_velocity"))=="500");
    assert(c.at(index.at("team_capsule_collision_valid"))=="1"&&c.at(index.at("team_capsule_object_channel"))=="17");
    assert(c.at(index.at("team_capsule_blocked_mask"))=="262144"&&c.at(index.at("team_capsule_overlap_mask"))=="4");
    assert(a.at(index.at("sphere_collision_valid"))=="0");
    std::filesystem::remove(f);
    r.start();assert(r.size()==0);r.stop_and_wait();
    // Exercise beyond the former hard cap, without an unbounded allocation.
    const auto long_path=std::filesystem::temp_directory_path()/"wouff_long_capture_fixture.csv";
    std::filesystem::remove(long_path);
    assert(r.start(long_path));
    for(std::uint64_t i=0;i<120123;++i){
        s.tick=i;
        const auto before=r.size();
        while(r.size()==before){
            r.push(s);
            if(r.size()==before)std::this_thread::sleep_for(std::chrono::milliseconds(1));
            assert(!r.failed());
        }
        if(i%128==0)std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    r.stop_and_wait();
    assert(r.size()==120123&&!r.failed()&&r.completed_path()==long_path);
    std::ifstream long_csv(long_path);std::string row;std::size_t lines=0;
    while(std::getline(long_csv,row))++lines;
    assert(lines==120124);long_csv.close();std::filesystem::remove(long_path);
}
