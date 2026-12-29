#pragma once
#include <chrono>
#include <atomic>
#include <condition_variable>
#include <thread>
#include <optional>
#include <system_error>
#include <stdexcept>
#include <string>
#include <utility>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <mutex>
#include <vector>
#include <cmath>
#include <array>

namespace wouff {
struct telemetry_vec { double x{},y{},z{}; };
struct collision_component_sample {
    int channel{-1},enabled{-1};
    std::uint32_t blocked_mask{},overlap_mask{};
    bool valid{},simulated{};
};
struct character_sample {
    std::uint64_t tick{}, elapsed_us{};
    int pawn_index{-1}, world_index{-1}, ground_component_index{-1};
    int game_mode{-1}, players{-1};
    bool valid{}, grounded{}, grounded_temp{}, server_grounded{}, stopped_grounded{};
    bool jumping{}, jumped{}, wings{}, fly{}, can_fix_ground{}, jump_debug{}, space_down{};
    telemetry_vec location{}, velocity{}, previous_velocity{}, acceleration{}, server_velocity{}, capsule_velocity{}, sphere_velocity{};
    double jump_force{},jump_time{},jump_height{},walkable_slope{},speed{};
    // Optional high-detail calibration observations; zero is meaningful only
    // when the relevant availability flag is true.
    bool input_focused{}, native_jump_down{}, native_jump_valid{}, bouncing{}, sprinting{}, sliding{}, on_ice{}, physics_details_valid{};
    int pawn_movement_mode{-1};
    double move_forward{},move_right{},gravity_force{},gravity_error_scale{},air_control_shuffle{},move_magnitude{};
    double world_dt_s{},sphere_mass_kg{},capsule_mass_kg{};
    telemetry_vec floor_normal{},sphere_location{},capsule_location{},sphere_angular_deg_s{},lerped_movement_force{};
    // Native network observation only. Do not treat a server location's
    // difference from the local prediction as proof of a teleport.
    bool network_details_valid{}, local_authority{}, native_teleporting{}, recently_teleported{}, in_moving_object{};
    telemetry_vec server_location{},resync_location{};
    double client_latency{},desync_duration{},hard_snap_xy{},hard_snap_z{},hard_snap_z_velocity{};
    // main capsule, physical sphere, dedicated team capsule, fake pawn capsule
    std::array<collision_component_sample,4> collision{};
    unsigned events{};
    enum : unsigned { first=1, pawn_changed=2, grounded_changed=4, jumping_changed=8, wings_changed=16, rapid_vertical_change=32, invalid=64, bouncing_changed=128, native_jump_changed=256 };
};
inline bool valid_calibration_details(const character_sample& s) {
    auto finite_vec=[](const telemetry_vec& v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);};
    return s.world_dt_s>=0.&&s.world_dt_s<=1.&&std::isfinite(s.world_dt_s)&&
        s.sphere_mass_kg>0.&&s.sphere_mass_kg<=100000.&&
        s.capsule_mass_kg>0.&&s.capsule_mass_kg<=100000.&&
        finite_vec(s.sphere_location)&&finite_vec(s.capsule_location)&&finite_vec(s.sphere_angular_deg_s);
}
// Disk-backed capture. A bounded producer queue means a long run cannot grow
// process memory indefinitely. No file writes or CSV formatting on the game thread.
class character_telemetry {
    static constexpr std::size_t queue_capacity=8192,batch_threshold=256;
    mutable std::mutex mutex_;
    mutable std::mutex lifecycle_;
    std::condition_variable signal_;
    std::vector<character_sample> pending_;
    std::optional<character_sample> previous_;
    std::atomic_bool running_{false},writing_{false},failed_{false};
    std::atomic_size_t count_{0};
    std::atomic_uint64_t dropped_{0};
    mutable std::thread writer_;
    std::filesystem::path destination_,partial_;
    bool temporary_=false;

    static void header(std::ostream& out){
        out<<"tick,elapsed_us,valid,pawn_index,world_index,ground_component_index,game_mode,players,grounded,grounded_temp,server_grounded,stopped_grounded,jumping,jumped,wings,fly,can_fix_ground,jump_debug,space_down,location_x,location_y,location_z,velocity_x,velocity_y,velocity_z,previous_velocity_x,previous_velocity_y,previous_velocity_z,acceleration_x,acceleration_y,acceleration_z,server_velocity_x,server_velocity_y,server_velocity_z,capsule_velocity_x,capsule_velocity_y,capsule_velocity_z,sphere_velocity_x,sphere_velocity_y,sphere_velocity_z,jump_force,jump_time,jump_height,walkable_slope,speed,event_flags,dropped_samples,input_focused,native_jump_valid,native_jump_down,bouncing,sprinting,sliding,on_ice,pawn_movement_mode,move_forward,move_right,gravity_force,gravity_error_scale,air_control_shuffle,move_magnitude,floor_normal_x,floor_normal_y,floor_normal_z,lerped_movement_force_x,lerped_movement_force_y,lerped_movement_force_z,physics_details_valid,world_dt_s,sphere_mass_kg,capsule_mass_kg,sphere_location_x,sphere_location_y,sphere_location_z,capsule_location_x,capsule_location_y,capsule_location_z,sphere_angular_deg_s_x,sphere_angular_deg_s_y,sphere_angular_deg_s_z,network_details_valid,local_authority,native_teleporting,recently_teleported,in_moving_object,server_location_x,server_location_y,server_location_z,resync_location_x,resync_location_y,resync_location_z,client_latency,desync_duration,hard_snap_xy,hard_snap_z,hard_snap_z_velocity";
        for(const auto* name:{"capsule","sphere","team_capsule","fake_pawn"})
            out<<','<<name<<"_collision_valid,"<<name<<"_object_channel,"<<name<<"_collision_enabled,"<<name<<"_simulated,"<<name<<"_blocked_mask,"<<name<<"_overlap_mask";
        out<<'\n';
    }
    static void write_row(std::ostream& out,const character_sample& s,std::uint64_t dropped){
        auto vec=[&](const telemetry_vec& v){out<<','<<v.x<<','<<v.y<<','<<v.z;};
        {
            out<<s.tick<<','<<s.elapsed_us<<','<<s.valid<<','<<s.pawn_index<<','<<s.world_index<<','<<s.ground_component_index<<','<<s.game_mode<<','<<s.players<<','<<s.grounded<<','<<s.grounded_temp<<','<<s.server_grounded<<','<<s.stopped_grounded<<','<<s.jumping<<','<<s.jumped<<','<<s.wings<<','<<s.fly<<','<<s.can_fix_ground<<','<<s.jump_debug<<','<<s.space_down;
            vec(s.location);vec(s.velocity);vec(s.previous_velocity);vec(s.acceleration);vec(s.server_velocity);vec(s.capsule_velocity);vec(s.sphere_velocity);
            out<<','<<s.jump_force<<','<<s.jump_time<<','<<s.jump_height<<','<<s.walkable_slope<<','<<s.speed<<','<<s.events<<','<<dropped
                <<','<<s.input_focused<<','<<s.native_jump_valid<<','<<s.native_jump_down<<','<<s.bouncing
                <<','<<s.sprinting<<','<<s.sliding<<','<<s.on_ice<<','<<s.pawn_movement_mode
                <<','<<s.move_forward<<','<<s.move_right<<','<<s.gravity_force<<','<<s.gravity_error_scale
                <<','<<s.air_control_shuffle<<','<<s.move_magnitude;
            vec(s.floor_normal);vec(s.lerped_movement_force);
            out<<','<<s.physics_details_valid<<','<<s.world_dt_s<<','<<s.sphere_mass_kg<<','<<s.capsule_mass_kg;
            vec(s.sphere_location);vec(s.capsule_location);vec(s.sphere_angular_deg_s);
            out<<','<<s.network_details_valid<<','<<s.local_authority<<','<<s.native_teleporting<<','<<s.recently_teleported<<','<<s.in_moving_object;
            vec(s.server_location);vec(s.resync_location);
            out<<','<<s.client_latency<<','<<s.desync_duration<<','<<s.hard_snap_xy<<','<<s.hard_snap_z<<','<<s.hard_snap_z_velocity;
            for(const auto& part:s.collision)out<<','<<part.valid<<','<<part.channel<<','<<part.enabled<<','<<part.simulated<<','<<part.blocked_mask<<','<<part.overlap_mask;
            out<<'\n';
        }
    }
    void writer_main(std::filesystem::path path,std::filesystem::path partial){
        bool success=false;
        try{
            std::vector<character_sample> batch;batch.reserve(queue_capacity);
            std::ofstream out(partial,std::ios::out|std::ios::binary|std::ios::trunc);
            if(!out)throw std::runtime_error("telemetry output unavailable");
            out.imbue(std::locale::classic());out<<std::setprecision(17);header(out);
            for(;;){
                {
                    std::unique_lock lock(mutex_);
                    signal_.wait_for(lock,std::chrono::milliseconds(200),[&]{
                        return pending_.size()>=batch_threshold||!running_.load();
                    });
                    if(pending_.empty()){if(!running_.load())break;continue;}
                    pending_.swap(batch);
                }
                const auto dropped=dropped_.load();
                for(const auto& row:batch)write_row(out,row,dropped);
                batch.clear();
                out.flush();
                if(!out)throw std::runtime_error("telemetry disk write failed");
            }
            out.flush();out.close();
            if(out.fail())throw std::runtime_error("telemetry close failed");
            if(std::filesystem::exists(path))throw std::runtime_error("telemetry destination already exists");
            std::filesystem::rename(partial,path);
            success=true;
        }catch(...){failed_.store(true);}
        {
            std::lock_guard lock(mutex_);
            if(!success){running_.store(false);dropped_.fetch_add(pending_.size());pending_.clear();}
        }
        writing_.store(false,std::memory_order_release);
    }
    void clear_temporary(){
        if(!temporary_)return;
        std::error_code ec;
        std::filesystem::remove(destination_,ec);ec.clear();std::filesystem::remove(partial_,ec);
    }
public:
    ~character_telemetry(){stop_and_wait();clear_temporary();}
    character_telemetry()=default;
    character_telemetry(const character_telemetry&)=delete;
    character_telemetry& operator=(const character_telemetry&)=delete;
    bool start(std::filesystem::path destination={}) {
        std::lock_guard lifecycle(lifecycle_);
        if(running_.load()||writing_.load())return false;
        if(writer_.joinable())writer_.join();
        clear_temporary();
        temporary_=destination.empty();
        if(temporary_){
            static std::atomic_uint64_t serial{0};
            const auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
            destination=std::filesystem::temp_directory_path()/("wouff_telemetry_"+std::to_string(stamp)+"_"+std::to_string(++serial)+".csv");
        }
        destination_=std::move(destination);partial_=destination_;partial_+=".partial";
        if(std::filesystem::exists(destination_)||std::filesystem::exists(partial_))return false;
        {
            std::lock_guard lock(mutex_);pending_.clear();pending_.reserve(queue_capacity);
            previous_.reset();count_.store(0);dropped_.store(0);failed_.store(false);
            running_.store(true);writing_.store(true);
        }
        try{writer_=std::thread(&character_telemetry::writer_main,this,destination_,partial_);}
        catch(...){running_.store(false);writing_.store(false);failed_.store(true);throw;}
        return true;
    }
    void stop(){
        {std::lock_guard lock(mutex_);running_.store(false);}
        signal_.notify_one();
    }
    void stop_and_wait(){
        std::lock_guard lifecycle(lifecycle_);stop();if(writer_.joinable())writer_.join();
    }
    bool running() const noexcept {return running_.load();}
    bool finalizing() const noexcept {return writing_.load()&&!running_.load();}
    bool failed() const noexcept {return failed_.load();}
    std::size_t size() const noexcept {return count_.load();}
    std::uint64_t dropped() const noexcept {return dropped_.load();}
    std::filesystem::path completed_path()const{
        std::lock_guard lifecycle(lifecycle_);
        if(running_.load()||writing_.load()||failed_.load()||!count_.load())return {};
        return destination_;
    }
    void push(character_sample s) {
        if(!running_.load())return;
        // Never block the simulation on a potentially delayed writer.
        std::unique_lock lock(mutex_,std::try_to_lock);
        if(!lock.owns_lock()){if(running_.load())++dropped_;return;}
        if(!running_.load())return;
        if(pending_.size()==queue_capacity){++dropped_;return;}
        if(!s.valid) s.events|=character_sample::invalid;
        if(!s.valid||!valid_calibration_details(s))s.physics_details_valid=false;
        if(!previous_)s.events|=character_sample::first;
        else {
            const auto& p=*previous_;
            if(s.pawn_index!=p.pawn_index||s.world_index!=p.world_index||s.valid!=p.valid)s.events|=character_sample::pawn_changed;
            if(p.valid&&s.valid&&s.pawn_index==p.pawn_index&&s.world_index==p.world_index){
                if(p.grounded!=s.grounded)s.events|=character_sample::grounded_changed;
                if(p.jumping!=s.jumping)s.events|=character_sample::jumping_changed;
                if(p.wings!=s.wings)s.events|=character_sample::wings_changed;
                if(p.bouncing!=s.bouncing)s.events|=character_sample::bouncing_changed;
                if(p.native_jump_valid&&s.native_jump_valid&&p.native_jump_down!=s.native_jump_down)s.events|=character_sample::native_jump_changed;
                if(std::abs(s.velocity.z-p.velocity.z)>250.)s.events|=character_sample::rapid_vertical_change;
            }
        }
        previous_=s;pending_.push_back(s);++count_;
        const bool notify=pending_.size()>=batch_threshold;
        lock.unlock();if(notify)signal_.notify_one();
    }
    // Compatibility helper for portable tests and explicitly requested copies.
    // The in-game UI already has the exact finalized CSV path, no second export needed.
    bool write_csv(const std::filesystem::path& path) const {
        std::lock_guard lifecycle(lifecycle_);
        if(running_.load())return false;
        if(writer_.joinable())writer_.join();
        if(failed_.load()||!count_.load())return false;
        std::error_code ec;
        if(path==destination_)return std::filesystem::is_regular_file(path,ec);
        return std::filesystem::copy_file(destination_,path,std::filesystem::copy_options::overwrite_existing,ec)&&!ec;
    }
};
}
