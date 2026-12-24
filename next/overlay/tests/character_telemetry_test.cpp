#include "features/character_telemetry.hpp"
#include <cassert>
#include <sstream>
#include <string>
int main(){
    wouff::character_telemetry r;
    assert(r.start());assert(!r.start());
    wouff::character_sample s{};s.valid=true;s.pawn_index=2;s.world_index=4;s.tick=1;s.grounded=true;r.push(s);
    ++s.tick;s.grounded=false;s.jumping=true;s.velocity.z=300;r.push(s);
    assert(r.size()==2);assert(!r.write_csv("test.csv"));r.stop();
    auto f=std::filesystem::temp_directory_path()/"wouff_telemetry_test.csv";
    assert(r.write_csv(f));std::ifstream in(f);std::string h,l1,l2;std::getline(in,h);std::getline(in,l1);std::getline(in,l2);assert(h.find("capsule_velocity_z")!=std::string::npos);assert(l1.ends_with(",1,0"));assert(l2.ends_with(",44,0"));std::filesystem::remove(f);
    r.start();assert(r.size()==0);r.stop();
}
