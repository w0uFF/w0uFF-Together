#pragma once
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <mutex>
#include <vector>
#include <cmath>

namespace wouff {
struct telemetry_vec { double x{},y{},z{}; };
struct character_sample {
    std::uint64_t tick{}, elapsed_us{};
    int pawn_index{-1}, world_index{-1}, ground_component_index{-1};
    int game_mode{-1}, players{-1};
    bool valid{}, grounded{}, grounded_temp{}, server_grounded{}, stopped_grounded{};
    bool jumping{}, jumped{}, wings{}, fly{}, can_fix_ground{}, jump_debug{}, space_down{};
    telemetry_vec location{}, velocity{}, previous_velocity{}, acceleration{}, server_velocity{}, capsule_velocity{}, sphere_velocity{};
    double jump_force{},jump_time{},jump_height{},walkable_slope{},speed{};
    unsigned events{};
    enum : unsigned { first=1, pawn_changed=2, grounded_changed=4, jumping_changed=8, wings_changed=16, rapid_vertical_change=32, invalid=64 };
};
class character_telemetry {
    static constexpr std::size_t capacity=120000;
    mutable std::mutex mutex_;
    std::vector<character_sample> samples_;
    bool running_=false;
    std::uint64_t dropped_=0;
public:
    bool start() {
        std::lock_guard lock(mutex_);
        if(running_) return false;
        samples_.clear(); samples_.reserve(capacity);
        dropped_=0;running_=true;return true;
    }
    void stop(){std::lock_guard lock(mutex_);running_=false;}
    bool running() const {std::lock_guard lock(mutex_);return running_;}
    std::size_t size() const {std::lock_guard lock(mutex_);return samples_.size();}
    std::uint64_t dropped() const {std::lock_guard lock(mutex_);return dropped_;}
    void push(character_sample s) {
        std::lock_guard lock(mutex_);
        if(!running_) return;
        if(samples_.size()==capacity){++dropped_;running_=false;return;}
        if(!s.valid) s.events|=character_sample::invalid;
        if(samples_.empty()) s.events|=character_sample::first;
        else {
            const auto& p=samples_.back();
            if(s.pawn_index!=p.pawn_index||s.world_index!=p.world_index||s.valid!=p.valid)s.events|=character_sample::pawn_changed;
            if(p.valid&&s.valid&&s.pawn_index==p.pawn_index&&s.world_index==p.world_index){
                if(p.grounded!=s.grounded)s.events|=character_sample::grounded_changed;
                if(p.jumping!=s.jumping)s.events|=character_sample::jumping_changed;
                if(p.wings!=s.wings)s.events|=character_sample::wings_changed;
                // Annotation only, never infer a causal pad impulse from a sample.
                if(std::abs(s.velocity.z-p.velocity.z)>250.)s.events|=character_sample::rapid_vertical_change;
            }
        }
        samples_.push_back(s);
    }
    bool write_csv(const std::filesystem::path& path) const {
        std::vector<character_sample> rows;
        std::uint64_t dropped;
        {std::lock_guard lock(mutex_);if(running_||samples_.empty())return false;rows=samples_;dropped=dropped_;}
        std::ofstream out(path,std::ios::out|std::ios::trunc);
        if(!out)return false;out.imbue(std::locale::classic());out<<std::setprecision(17);
        out<<"tick,elapsed_us,valid,pawn_index,world_index,ground_component_index,game_mode,players,grounded,grounded_temp,server_grounded,stopped_grounded,jumping,jumped,wings,fly,can_fix_ground,jump_debug,space_down,location_x,location_y,location_z,velocity_x,velocity_y,velocity_z,previous_velocity_x,previous_velocity_y,previous_velocity_z,acceleration_x,acceleration_y,acceleration_z,server_velocity_x,server_velocity_y,server_velocity_z,capsule_velocity_x,capsule_velocity_y,capsule_velocity_z,sphere_velocity_x,sphere_velocity_y,sphere_velocity_z,jump_force,jump_time,jump_height,walkable_slope,speed,event_flags,dropped_samples\n";
        auto vec=[&](const telemetry_vec& v){out<<','<<v.x<<','<<v.y<<','<<v.z;};
        for(const auto& s:rows){
            out<<s.tick<<','<<s.elapsed_us<<','<<s.valid<<','<<s.pawn_index<<','<<s.world_index<<','<<s.ground_component_index<<','<<s.game_mode<<','<<s.players<<','<<s.grounded<<','<<s.grounded_temp<<','<<s.server_grounded<<','<<s.stopped_grounded<<','<<s.jumping<<','<<s.jumped<<','<<s.wings<<','<<s.fly<<','<<s.can_fix_ground<<','<<s.jump_debug<<','<<s.space_down;
            vec(s.location);vec(s.velocity);vec(s.previous_velocity);vec(s.acceleration);vec(s.server_velocity);vec(s.capsule_velocity);vec(s.sphere_velocity);
            out<<','<<s.jump_force<<','<<s.jump_time<<','<<s.jump_height<<','<<s.walkable_slope<<','<<s.speed<<','<<s.events<<','<<dropped<<'\n';
        }
        out.flush();return out.good();
    }
};
}
