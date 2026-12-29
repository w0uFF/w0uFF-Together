#pragma once
#include "ghost_archive.hpp"
#include <array>
#include <memory>
#include <mutex>
#include <utility>
namespace wouff {
// Only gate visual rendering; never use this to authorize gameplay changes.
inline bool ghost_visual_session_allowed(bool local,bool authority,bool standalone,bool solo_start,bool steam_host) noexcept{
    return local&&(authority||standalone||solo_start||steam_host);
}
// Estimate a readable native text size from horizontal FOV and viewport width.
// Location stays attached to the native mesh, irrespective of snapshot latency.
inline std::optional<double> ghost_label_scale(double distance_cm,double fov_degrees,int width) noexcept {
    if(!std::isfinite(distance_cm)||!std::isfinite(fov_degrees)||distance_cm<10.||fov_degrees<10.||fov_degrees>170.||width<320||width>16384)return {};
    constexpr double pi=3.14159265358979323846;
    const auto world_height=18.*(2.*distance_cm*std::tan(fov_degrees*pi/360.))/width;
    return std::clamp(world_height/26.,.55,20.);
}
enum class ghost_state { idle, armed_record, armed_play, running_record, running_play, saved, saved_prefix, stopped, cancelled, incompatible, invalid };
inline bool ghost_library_edit_allowed(ghost_state state,bool native_live) noexcept {
    return !native_live&&state!=ghost_state::armed_record&&state!=ghost_state::armed_play&&
        state!=ghost_state::running_record&&state!=ghost_state::running_play;
}
struct ghost_context {
    int world=-1,pawn=-1,mode=-1;
    std::string map,build;
    bool allowed=false;
    std::optional<double> floor_cm;
    std::string player;
    bool body_yaw=false,native_teleport=false,body_pitch=false;
    bool assisted_fly=false,assisted_teleport=false,cancel_on_assist=false,has_gameplay_wings=false;
};
struct ghost_marker { ghost_pose pose{}; int slot=0; bool scripted=false,body_yaw=false,body_pitch=false; };
struct ghost_frame {
    ghost_state state=ghost_state::idle;
    std::size_t archived=0,recorded=0,selected=0,visible=0;
    std::uint64_t elapsed_ms=0,completion=0,attempt=0;
    std::array<ghost_marker,ghost_max_active> ghosts{};
};
// A queued request survives the lobby; it cannot start halfway through an
// already running attempt. Require a local pose close to the native start.
class ghost_prearm {
    int command_=0;bool saw_wait_=false,edge_=false,missed_=false;
    std::uint64_t edge_ms_=0;
public:
    void request(int command,bool live) noexcept {
        command_=command==1||command==2?command:0;saw_wait_=!live;edge_=false;missed_=false;
    }
    void cancel()noexcept{command_=0;saw_wait_=edge_=missed_=false;}
    int pending()const noexcept{return command_;}
    bool missed()const noexcept{return missed_;}
    int observe(bool live,bool usable_pose,std::uint64_t now)noexcept{
        if(!command_)return 0;
        if(!live){saw_wait_=true;edge_=false;return 0;}
        if(!saw_wait_)return 0;
        if(!edge_){edge_=true;edge_ms_=now;}
        if(now<edge_ms_||now-edge_ms_>50){command_=0;missed_=true;return 0;}
        if(!usable_pose)return 0;
        return std::exchange(command_,0);
    }
};
// Auto-record is an explicit opt-in, not permission to start midway through
// a run. Offer one arm per idle period; explicit cancel cannot instantly rearm.
class ghost_auto_record {
    bool offered_=false,saw_live_=false;
public:
    bool offer(bool enabled,bool live,bool active,bool pending) noexcept {
        if(live){saw_live_=true;return false;}
        if(saw_live_){offered_=false;saw_live_=false;}
        if(!enabled){offered_=false;return false;}
        if(offered_||active||pending)return false;
        offered_=true;return true;
    }
    void suppress()noexcept{offered_=true;}
};
struct ghost_run_intent {bool record=false,play=false;};
// An automatic session uses two independent preferences, not two competing
// commands. Both can stay enabled across attempts.
inline int automatic_ghost_command(bool record,bool play) noexcept {return record?1:(play?2:0);}
inline ghost_run_intent automatic_ghost_intent(bool record,bool play) noexcept {return {record,play};}
inline ghost_run_intent resolve_ghost_intent(int armed_command,bool auto_record,bool play_during_record) noexcept {
    if(armed_command!=1&&armed_command!=2)return {};
    return {armed_command==1||auto_record,armed_command==2||play_during_record};
}
enum class ghost_selection_policy { none, selected_only, automatic_best };
inline ghost_selection_policy choose_ghost_selection(std::size_t checked,bool allow_automatic_best) noexcept {
    if(checked)return ghost_selection_policy::selected_only;
    return allow_automatic_best?ghost_selection_policy::automatic_best:ghost_selection_policy::none;
}
inline bool include_ghost_candidate(ghost_selection_policy mode,bool checked) noexcept {
    return mode==ghost_selection_policy::automatic_best||(mode==ghost_selection_policy::selected_only&&checked);
}
class ghost_session {
    mutable std::mutex mutex_;
    std::vector<std::shared_ptr<const ghost_run>> bank_,playing_;
    std::shared_ptr<const ghost_run> completed_;
    std::optional<ghost_run> current_;
    ghost_context identity_;
    ghost_state state_=ghost_state::idle;
    std::uint64_t start_ms_=0,completion_=0,last_elapsed_=0,attempt_=0;
    std::string label_;
    bool play_enabled_=true,bank_pinned_=false,pending_cut_=false,pending_fly_=false,rig_cut_=false,rig_disabled_=false;
    static bool valid(const ghost_context& c) {
        return c.allowed&&c.world>=0&&c.pawn>=0&&c.mode>=0&&c.mode<=5&&valid_ghost_token(c.map)&&valid_ghost_token(c.build);
    }
    static bool same(const ghost_context& a,const ghost_context& b) {
        return valid(a)&&valid(b)&&a.world==b.world&&a.pawn==b.pawn&&a.mode==b.mode&&a.map==b.map&&a.build==b.build;
    }
    static bool active(ghost_state s) {
        return s==ghost_state::armed_record||s==ghost_state::armed_play||s==ghost_state::running_record||s==ghost_state::running_play;
    }
    void clear_active(ghost_state next){current_.reset();playing_.clear();pending_cut_=false;pending_fly_=false;rig_cut_=false;rig_disabled_=false;state_=next;last_elapsed_=0;}
    bool remember(std::shared_ptr<const ghost_run> run) {
        if(!run||!valid_ghost_run(*run))return false;
        for(const auto& item:bank_)if(item->label==run->label&&item->map_key==run->map_key&&item->build_key==run->build_key)return false;
        std::size_t group_count=0;auto worst=bank_.end();
        for(auto it=bank_.begin();it!=bank_.end();++it){
            if((*it)->map_key!=run->map_key||(*it)->build_key!=run->build_key)continue;
            ++group_count;
            if(worst==bank_.end()||better_ghost(rank_ghost(**worst),rank_ghost(**it)))worst=it;
        }
        if(group_count>=ghost_max_active){
            // A valid recording is still saved even if it is not in the playback limit.
            if(!better_ghost(rank_ghost(*run),rank_ghost(**worst)))return true;
            bank_.erase(worst);
        }
        if(bank_.size()>=ghost_max_staged)bank_.erase(bank_.begin());
        // Preserve the recording for disk even when the in-memory bank is full.
        const auto bytes=ghost_run_memory_bytes(*run);std::size_t used=0;
        for(const auto& item:bank_)used+=ghost_run_memory_bytes(*item);
        while(!bank_.empty()&&!ghost_staging_fits(used,bytes)){
            used-=ghost_run_memory_bytes(*bank_.front());bank_.erase(bank_.begin());
        }
        if(!ghost_staging_fits(used,bytes))return true;
        bank_.push_back(std::move(run));return true;
    }
    bool finish_recording(ghost_state final_state=ghost_state::saved) {
        if(!current_||current_->poses.size()<2)return false;
        if(current_->rig&&(!current_->body_pitch||current_->rig->frames.size()<2))current_->rig.reset();
        current_->native_motion=current_->body_pitch&&!current_->rig&&std::any_of(current_->poses.begin(),current_->poses.end(),[](const auto& p){return p.motion!=ghost_anim_kind::unknown;});
        // If native visual metadata becomes unavailable, save the valid
        // coordinate history using the older compatible format.
        if(!current_->native_motion)for(auto& pose:current_->poses){
            pose.motion=ghost_anim_kind::unknown;pose.mantle_position_ms=-1;pose.swim={};
        }
        current_->native_swim_visual=current_->native_motion&&std::any_of(current_->poses.begin(),current_->poses.end(),[](const auto& p){return p.swim.state!=0;});
        current_->native_mantle_phase=current_->native_swim_visual||(current_->native_motion&&std::any_of(current_->poses.begin(),current_->poses.end(),[](const auto& p){return p.mantle_position_ms>=0;}));
        auto run=std::make_shared<const ghost_run>(std::move(*current_));
        if(!bank_pinned_&&!assisted_ghost_label(run->label)&&!partial_ghost_label(run->label)&&!remember(run))return false;
        completed_=run;++completion_;clear_active(final_state);return true;
    }
    // A native transition, hitch, or invalid reading can arrive before the
    // normal end-of-run signal. Retain the already valid prefix; never append
    // the suspect sample or resume the same recording across the gap.
    void interrupt_recording() {
        if(state_==ghost_state::running_record&&finish_recording(ghost_state::saved_prefix))return;
        if(active(state_))clear_active(ghost_state::stopped);
    }
    static bool compatible_validated(const ghost_run& r,const ghost_context& identity,const ghost_pose& pose) {
        // Every immutable bank entry was fully validated when inserted.
        if(r.map_key!=identity.map||r.build_key!=identity.build||r.poses.empty())return false;
        const auto& start=r.poses.front();
        return std::hypot(start.x-pose.x,start.y-pose.y,start.z-pose.z)<=200.;
    }
    ghost_frame frame() const {
        ghost_frame f;f.state=state_;f.archived=bank_.size();f.recorded=current_?current_->poses.size():0;
        f.selected=playing_.size();f.elapsed_ms=last_elapsed_;f.completion=completion_;f.attempt=attempt_;
        if(state_==ghost_state::running_play||state_==ghost_state::running_record){
            for(std::size_t i=0;i<playing_.size();++i){
                auto p=ghost_sample(*playing_[i],last_elapsed_);
                if(p&&f.visible<f.ghosts.size())f.ghosts[f.visible++]={*p,static_cast<int>(i),playing_[i]->scripted_tas,playing_[i]->body_yaw,playing_[i]->body_pitch};
            }
        }
        return f;
    }
public:
    bool import_run(ghost_run run) {
        std::lock_guard lock(mutex_);
        if(active(state_))return false;
        return remember(std::make_shared<const ghost_run>(std::move(run)));
    }
    // UI stages complete validated runs before swapping the idle playback bank.
    // Failed or incompatible archive loads cannot erase the previous selection.
    bool replace_bank(std::vector<ghost_run> runs,bool pin=false) {
        std::lock_guard lock(mutex_);
        if(active(state_)||runs.size()>ghost_max_staged)return false;
        std::vector<std::shared_ptr<const ghost_run>> staged;
        staged.reserve(runs.size());std::size_t used=0;
        for(auto& run:runs){
            const auto bytes=ghost_run_memory_bytes(run);
            if(!ghost_staging_fits(used,bytes)||!valid_ghost_run(run))return false;
            used+=bytes;
            for(const auto& item:staged)
                if(item->label==run.label&&item->map_key==run.map_key&&item->build_key==run.build_key)return false;
            staged.push_back(std::make_shared<const ghost_run>(std::move(run)));
        }
        bank_.swap(staged);bank_pinned_=pin;playing_.clear();return true;
    }
    bool arm(const ghost_context& identity,bool record,std::string label,bool play=true) {
        std::lock_guard lock(mutex_);
        if(active(state_)||!valid(identity)||!valid_ghost_token(label)||(!record&&!play))return false;
        identity_=identity;label_=std::move(label);play_enabled_=play;
        if(++attempt_==0)++attempt_;
        clear_active(record?ghost_state::armed_record:ghost_state::armed_play);return true;
    }
    void cancel(){
        std::lock_guard lock(mutex_);
        if(active(state_))clear_active(ghost_state::cancelled);
    }
    // A destructive UI confirmation belongs to one exact recording, never
    // an attempt that started while the confirmation was open.
    bool cancel_recording(std::uint64_t attempt){
        std::lock_guard lock(mutex_);
        if(!attempt||attempt!=attempt_||state_!=ghost_state::running_record)return false;
        clear_active(ghost_state::cancelled);return true;
    }
    void stop(){
        std::lock_guard lock(mutex_);
        if(state_==ghost_state::running_record&&finish_recording())return;
        if(active(state_))clear_active(ghost_state::stopped);
    }
    void interrupt(){
        std::lock_guard lock(mutex_);
        interrupt_recording();
    }
    void stop_partial(){
        std::lock_guard lock(mutex_);
        if(state_==ghost_state::running_record&&current_&&!partial_ghost_label(current_->label)){
            constexpr std::string_view suffix="_Partial";
            if(current_->label.size()>96-suffix.size())current_->label.resize(96-suffix.size());
            current_->label+=suffix;
        }
        interrupt_recording(); // valid prefix only, never a full-run claim
    }
    // The native clock identifies this as the same attempt, despite a
    // short rescue / attachment gap. Retain the playback bank and start time;
    // never synthesize pose samples during the gap. A confirmed assist marks
    // a recording and the next sample is a hard cut, not an interpolation.
    ghost_frame hold_native_gap(int world,int mode,uint64_t now_ms,bool confirmed_teleport,bool cancel_on_assist){
        std::lock_guard lock(mutex_);
        if(!active(state_)||identity_.world!=world||identity_.mode!=mode)return frame();
        if(confirmed_teleport&&cancel_on_assist&&(state_==ghost_state::armed_record||state_==ghost_state::running_record)){
            clear_active(ghost_state::cancelled);return frame();
        }
        if(state_==ghost_state::running_record||state_==ghost_state::running_play){
            if(now_ms>=start_ms_&&now_ms-start_ms_>=last_elapsed_)
                last_elapsed_=std::min<uint64_t>(now_ms-start_ms_,ghost_max_duration_ms);
            if(current_){
                pending_cut_=true;
                if(confirmed_teleport&&!assisted_ghost_label(current_->label))
                    current_->label="Assisted_"+current_->label.substr(0,87);
            }
        }
        return frame();
    }
    bool context_changed(const ghost_context& observed) const {
        std::lock_guard lock(mutex_);return active(state_)&&!same(observed,identity_);
    }
    bool pose_capture_due(std::uint64_t now_ms) const {
        std::lock_guard lock(mutex_);
        if(state_!=ghost_state::running_record||!current_||current_->poses.empty()||now_ms<start_ms_)return true;
        const auto elapsed=now_ms-start_ms_;
        return elapsed<last_elapsed_||elapsed-current_->poses.back().elapsed_ms>=50;
    }
    ghost_frame step(const ghost_context& observed,ghost_pose pose,std::uint64_t now_ms,bool begin,bool discontinuity=false,std::size_t max_ghosts=ghost_default_active) {
        std::lock_guard lock(mutex_);
        if(!active(state_))return frame();
        if(discontinuity||((observed.assisted_fly||observed.assisted_teleport)&&observed.cancel_on_assist&&(state_==ghost_state::armed_record||state_==ghost_state::running_record))){clear_active(ghost_state::cancelled);return frame();}
        if(!same(observed,identity_)||!valid_ghost_pose(pose)){interrupt_recording();return frame();}
        if(state_==ghost_state::armed_record||state_==ghost_state::armed_play){
            if(!begin)return frame();
            pose.elapsed_ms=0;
            const auto count=std::min(max_ghosts,ghost_max_active);
            if(play_enabled_)for(auto it=bank_.rbegin();it!=bank_.rend()&&playing_.size()<count;++it)
                if(compatible_validated(**it,identity_,pose))playing_.push_back(*it);
            const bool record=state_==ghost_state::armed_record;
            if(!record&&playing_.empty()){clear_active(ghost_state::incompatible);return frame();}
            start_ms_=now_ms;last_elapsed_=0;
            state_=record?ghost_state::running_record:ghost_state::running_play;
            if(record){
                current_=ghost_run{identity_.map,identity_.build,label_,false,{},identity_.floor_cm,identity_.player,identity_.body_yaw,identity_.body_pitch&&identity_.body_yaw};
                if(observed.assisted_fly||observed.assisted_teleport)current_->label="Assisted_"+current_->label.substr(0,87);
                if(observed.has_gameplay_wings)current_->label="WINGS_"+current_->label.substr(0,90);
                pending_fly_=observed.assisted_fly;
                current_->poses.push_back(pose);
            }
            return frame();
        }
        if(now_ms<start_ms_||now_ms-start_ms_<last_elapsed_){interrupt_recording();return frame();}
        if(now_ms-start_ms_>ghost_max_duration_ms){
            if(state_==ghost_state::running_record&&finish_recording())return frame();
            clear_active(ghost_state::stopped);return frame();
        }
        last_elapsed_=now_ms-start_ms_;
        if(current_){
            if(!observed.body_yaw)current_->body_yaw=false;
            if(!observed.body_pitch||!current_->body_yaw)current_->body_pitch=false;
            if((observed.assisted_fly||observed.assisted_teleport)&&!assisted_ghost_label(current_->label))
                current_->label="Assisted_"+current_->label.substr(0,87);
            if(observed.has_gameplay_wings&&!wings_ghost_label(current_->label))current_->label="WINGS_"+current_->label.substr(0,90);
            pending_cut_=pending_cut_||observed.assisted_teleport;
            pending_fly_=pending_fly_||observed.assisted_fly;
            if(!current_->floor_cm&&observed.floor_cm&&ghost_height_m(0,*observed.floor_cm))current_->floor_cm=observed.floor_cm;
            const auto& last=current_->poses.back();
            const auto delta=last_elapsed_-last.elapsed_ms;
            if(delta>=50){
                // Preserve known same-world teleports as hard cuts, without interpolating the jump.
                const double distance=std::hypot(pose.x-last.x,pose.y-last.y,pose.z-last.z);
                const bool discontinuous=delta>500||distance>std::max(500.0,15000.0*double(delta)/1000.);
                // Native Race shortcuts teleport players instead of using lifts.
                // Preserve same-world native movement as a hard cut. Mod-initiated
                // assisted movement remains opt-in for cancellation, not for recording.
                if(current_->poses.size()>=ghost_max_poses||(discontinuous&&observed.mode!=5&&!observed.native_teleport&&!pending_cut_&&!pending_fly_)){
                    interrupt_recording();return frame();
                }
                pose.cut=discontinuous||pending_cut_;rig_cut_=rig_cut_||pose.cut;pending_cut_=false;pending_fly_=observed.assisted_fly;
                pose.elapsed_ms=last_elapsed_;
                current_->poses.push_back(pose);
            }
        }
        if(state_==ghost_state::running_play&&!playing_.empty()&&
           std::all_of(playing_.begin(),playing_.end(),[&](const auto& r){return r->poses.back().elapsed_ms<last_elapsed_;}))
            clear_active(ghost_state::stopped);
        return frame();
    }
    // Capture only when a base sample was accepted on this tick, at 10 Hz.
    bool rig_capture_due() const {
        std::lock_guard lock(mutex_);
        if(!current_||rig_disabled_||!current_->body_pitch||current_->poses.empty()||
           current_->poses.back().elapsed_ms!=last_elapsed_)return false;
        if(!current_->rig)return last_elapsed_==0;
        const auto& frames=current_->rig->frames;
        return frames.size()<ghost_rig_max_frames&&!frames.empty()&&last_elapsed_>=frames.back().ms+ghost_rig_interval_ms;
    }
    void disable_rig_capture(){std::lock_guard lock(mutex_);rig_disabled_=true;}
    bool record_rig_frame(const std::string& mesh,const std::vector<std::string>& names,ghost_rig_frame frame){
        std::lock_guard lock(mutex_);
        if(!current_||rig_disabled_||!current_->body_pitch||current_->poses.empty()||
           current_->poses.back().elapsed_ms!=last_elapsed_||!valid_rig_frame(frame,names.size()))return false;
        frame.ms=static_cast<std::uint32_t>(last_elapsed_);frame.cut=rig_cut_;
        if(!current_->rig){
            if(frame.ms!=0)return false;
            ghost_rig initial;initial.mesh=mesh;initial.names=names;
            if(!valid_rig_schema(initial))return false;
            frame.cut=false;initial.frames.push_back(frame);current_->rig=std::move(initial);rig_cut_=false;return true;
        }
        auto& rig=*current_->rig;
        if(rig.mesh!=mesh||rig.names!=names||rig.frames.size()>=ghost_rig_max_frames||
           frame.ms<rig.frames.back().ms+ghost_rig_interval_ms)return false;
        rig.frames.push_back(frame);rig_cut_=false;return true;
    }
    std::shared_ptr<const ghost_run> playback_run(std::size_t slot) const {
        std::lock_guard lock(mutex_);return slot<playing_.size()?playing_[slot]:nullptr;
    }
    ghost_frame status() const {std::lock_guard lock(mutex_);return frame();}
    std::shared_ptr<const ghost_run> completed() const {std::lock_guard lock(mutex_);return completed_;}
};
}
