#pragma once
#include "ghost_rig.hpp"
#include "ghost_limits.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <istream>
#include <locale>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>
#include <utility>

namespace wouff {
// Local practice-only pose archives. Not input automation or an official run.
inline constexpr std::size_t ghost_max_poses=144001; // 20 Hz, two hours
inline constexpr std::uint64_t ghost_max_duration_ms=7200000;
// Stable archive IDs: append new states, never reorder the serialized values.
enum class ghost_anim_kind : unsigned char {idle=0,run=1,rise=2,fall=3,climb=4,swim=5,pull=6,swing=7,bounce=8,slide=9,look=10,zipline=11,sprint=12,walk=13,mantle_low=14,mantle_high=15,unknown=255};
inline constexpr std::size_t ghost_anim_count=16;
inline bool valid_ghost_motion(ghost_anim_kind motion) noexcept{
    return static_cast<unsigned>(motion)<ghost_anim_count||motion==ghost_anim_kind::unknown;
}
struct ghost_native_motion {
    bool climbing=false,swimming=false,pulling=false,swinging=false,bouncing=false,sliding=false,looking=false,zipline=false;
    bool grounded=false,moving=false,jumping=false,sprinting=false;
    double speed=0.;
    ghost_anim_kind mantle=ghost_anim_kind::unknown;
};
inline ghost_anim_kind ghost_mantle_kind(std::string_view montage) noexcept {
    if(montage=="ALS_N_Mantle_1m_Montage_LH")return ghost_anim_kind::mantle_low;
    if(montage=="ALS_N_Mantle_2m_Montage_Default")return ghost_anim_kind::mantle_high;
    return ghost_anim_kind::unknown;
}
inline bool ghost_is_mantle(ghost_anim_kind kind) noexcept {
    return kind==ghost_anim_kind::mantle_low||kind==ghost_anim_kind::mantle_high;
}
// Water can obscure translucent world-space glyphs even when a collision
// trace sees no obstacle. Keep the 3D model, use only the screen label.
inline bool ghost_needs_screen_label(ghost_anim_kind motion,bool viewer_swimming) noexcept {
    return motion==ghost_anim_kind::swim||viewer_swimming;
}
inline bool ghost_is_locomotion(ghost_anim_kind kind) noexcept {
    return kind==ghost_anim_kind::run||kind==ghost_anim_kind::walk||kind==ghost_anim_kind::sprint;
}
inline ghost_anim_kind classify_native_motion(const ghost_native_motion& m,double vertical) noexcept{
    using A=ghost_anim_kind;
    if(ghost_is_mantle(m.mantle))return m.mantle;
    if(m.climbing)return A::climb;
    if(m.swimming)return A::swim;
    if(m.pulling)return A::pull;
    if(m.swinging)return A::swing;
    if(m.zipline)return A::zipline;
    if(m.bouncing&&!m.grounded)return A::bounce;
    if(m.sliding&&(!m.grounded||(!m.moving&&(!std::isfinite(m.speed)||m.speed<180.))))return A::slide;
    if(!m.grounded)return vertical>0.||m.jumping&&vertical>-50.?A::rise:A::fall;
    // The native IsMoving flag can briefly clear in transition frames.
    const bool moving=m.moving||(std::isfinite(m.speed)&&m.speed>=180.);
    if(m.looking&&!moving)return A::look;
    return !moving?A::idle:m.sprinting?A::sprint:m.speed>0.&&m.speed<180.?A::walk:A::run;
}
// Exact native clips from the current SDK. Surface and underwater are
// separate blend spaces; generic substring matching picks the wrong clip.
enum class ghost_swim_clip : unsigned char { surface_forward, surface_idle, underwater_forward, underwater_up, underwater_down, count };
inline constexpr std::size_t ghost_swim_clip_count=static_cast<std::size_t>(ghost_swim_clip::count);
inline constexpr std::string_view ghost_swim_clip_names[]={
    "Swim_Surface_Forward","Swim_Surface_Idle","Swim_Underwater_Forward","Swim_Underwater_Forward_Up","Swim_Underwater_Forward_Down"};
static_assert(std::size(ghost_swim_clip_names)==ghost_swim_clip_count);
inline ghost_swim_clip select_ghost_swim_clip(int state,double horizontal,double vertical,double body_pitch) noexcept {
    // Older files only record Swim; favor surface unless movement clearly
    // indicates a dive. Native surface/dive state always has priority.
    const bool submerged=state==2||(state==0&&std::isfinite(body_pitch)&&std::abs(std::remainder(body_pitch,360.))>25.);
    if(!submerged)return horizontal<35.?ghost_swim_clip::surface_idle:ghost_swim_clip::surface_forward;
    if(vertical>80.)return ghost_swim_clip::underwater_up;
    if(vertical<-80.)return ghost_swim_clip::underwater_down;
    return ghost_swim_clip::underwater_forward;
}
struct ghost_swim_visual {
    int state=0; // 0 unknown/legacy, 1 surface, 2 submerged
    bool offset_valid=false;
    int x=0,y=0,z=0; // quantized world-space mesh origin relative to pawn, cm
};
inline bool valid_ghost_swim_visual(const ghost_swim_visual& swim) noexcept {
    return swim.state>=0&&swim.state<=2&&
        (!swim.offset_valid?(swim.x==0&&swim.y==0&&swim.z==0):
            swim.state!=0&&std::hypot(double(swim.x),double(swim.y),double(swim.z))<=400.);
}
inline ghost_swim_visual capture_ghost_swim_visual(bool surface,double dx,double dy,double dz) noexcept {
    ghost_swim_visual result{surface?1:2};
    if(std::isfinite(dx)&&std::isfinite(dy)&&std::isfinite(dz)&&std::hypot(dx,dy,dz)<=398.){
        result.offset_valid=true;result.x=static_cast<int>(std::lround(dx));result.y=static_cast<int>(std::lround(dy));result.z=static_cast<int>(std::lround(dz));
    }
    return result;
}
struct ghost_pose {
    std::uint64_t elapsed_ms{};
    double x{},y{},z{},yaw{};
    bool cut=false; // native game teleport / unobserved gap; never interpolate across it
    double pitch=0.; // visual mesh pitch, not camera pitch
    ghost_anim_kind motion=ghost_anim_kind::unknown;
    int mantle_position_ms=-1; // actual native montage playback time, V6
    float inferred_mantle_progress=-1.f; // playback-only; never serialized
    ghost_swim_visual swim{}; // V7, only affects swimming visuals
};
struct ghost_run {
    std::string map_key, build_key, label;
    bool scripted_tas=false;
    std::vector<ghost_pose> poses;
    std::optional<double> floor_cm;
    std::string player;
    bool body_yaw=false,body_pitch=false;
    std::optional<ghost_rig> rig;
    bool native_motion=false;
    bool native_mantle_phase=false;
    bool native_swim_visual=false;
};
// Account for retained vector capacities, including legacy rigs. Labels and
// allocator overhead are covered by a conservative per-run allowance.
inline std::size_t ghost_run_memory_bytes(const ghost_run& r) noexcept {
    return 1024+r.poses.capacity()*sizeof(ghost_pose)+(r.rig?r.rig->frames.capacity()*sizeof(ghost_rig_frame)+4096:0);
}
inline bool ghost_staging_fits(std::size_t used,std::size_t added) noexcept {
    return used<=ghost_staging_memory_budget&&added<=ghost_staging_memory_budget-used;
}
// GameState CalculateTeamHeight uses (pawn Z - MapLowestHeight Z) / 100.
// Keep fractional metres for local analysis; never invent a baseline.
inline std::optional<double> ghost_height_m(double world_z_cm,double native_floor_cm) noexcept {
    if(!std::isfinite(world_z_cm)||!std::isfinite(native_floor_cm)||std::abs(world_z_cm)>1e8||std::abs(native_floor_cm)>1e8)return {};
    return (world_z_cm-native_floor_cm)/100.;
}
// Positive means the local player is above the ghost. The map floor cancels
// out, so relative altitude remains available even without a native baseline.
inline std::optional<double> ghost_player_lead_m(double player_z_cm,double ghost_z_cm) noexcept {
    const auto gap=ghost_height_m(player_z_cm,ghost_z_cm);
    if(!gap)return {};
    // Round to the displayed precision before assigning a sign/colour.
    const double rounded=std::round(*gap*10.)/10.;
    return rounded==0.?0.:rounded;
}
// Stabilize visual yaw using the shortest arc, never accumulate full turns
// from wrapped angle samples. Legacy pose archives can use direction of motion.
inline double smooth_ghost_yaw(double current,double target,double dt_seconds) noexcept {
    if(!std::isfinite(current))current=0.;
    if(!std::isfinite(target)||!std::isfinite(dt_seconds)||dt_seconds<=0.)return std::remainder(current,360.);
    const double delta=std::remainder(target-current,360.);
    const double limit=300.*std::min(dt_seconds,.2);
    return std::remainder(current+std::clamp(delta,-limit,limit),360.);
}
inline double legacy_ghost_heading(double current,double dx,double dy,double dt,double mesh_offset) noexcept {
    if(!std::isfinite(dx)||!std::isfinite(dy)||!std::isfinite(dt)||dt<=0.||std::hypot(dx,dy)/dt<75.)return current;
    const auto target=std::atan2(dy,dx)*(180./3.14159265358979323846)+mesh_offset;
    return smooth_ghost_yaw(current,target,dt);
}
// Local mesh playback classification. Repeated snapshots with the same
// clock value retain the last motion state instead of flickering back to idle.
struct ghost_motion_state {
    double horizontal=0.,vertical=0.,legacy_climb_seconds=0.;
    ghost_anim_kind kind=ghost_anim_kind::idle;
    void observe(double dx,double dy,double dz,double dt,bool cut,bool near_ladder=false) noexcept {
        if(cut){horizontal=vertical=legacy_climb_seconds=0.;kind=ghost_anim_kind::idle;return;}
        if(!std::isfinite(dt)||dt<=0.||!std::isfinite(dx)||!std::isfinite(dy)||!std::isfinite(dz))return;
        horizontal=std::hypot(dx,dy)/dt;vertical=dz/dt;
        if(near_ladder&&horizontal<120.&&std::abs(vertical)>75.&&std::abs(vertical)<550.&&dt<=.2)
            legacy_climb_seconds=std::min(.8,legacy_climb_seconds+dt);
        else legacy_climb_seconds=0.;
        if(legacy_climb_seconds>=.4){kind=ghost_anim_kind::climb;return;}
        if(vertical>260.)kind=ghost_anim_kind::rise;
        else if(vertical< -260.)kind=ghost_anim_kind::fall;
        else if(horizontal>(kind==ghost_anim_kind::run?65.:110.))kind=ghost_anim_kind::run;
        else kind=ghost_anim_kind::idle;
    }
};
// Only bridge brief recorded idle gaps during established horizontal locomotion.
// A stationary/transported idle pose remains idle; cuts never inherit a run.
struct ghost_animation_continuity {
    ghost_anim_kind last=ghost_anim_kind::idle;
    std::uint64_t last_locomotion_ms=0;
    ghost_anim_kind resolve(ghost_anim_kind recorded,double horizontal,double vertical,std::uint64_t ms,bool cut) noexcept {
        if(cut||ms<last_locomotion_ms){last=ghost_anim_kind::idle;last_locomotion_ms=0;}
        if(ghost_is_locomotion(recorded)){last=recorded;last_locomotion_ms=ms;return recorded;}
        if(!cut&&recorded==ghost_anim_kind::idle&&ghost_is_locomotion(last)&&ms-last_locomotion_ms<=190&&
            std::isfinite(horizontal)&&std::isfinite(vertical)&&horizontal>=180.&&std::abs(vertical)<260.)return last;
        last=recorded;return recorded;
    }
};
inline int ghost_animation_score(std::string name,ghost_anim_kind kind){
    for(auto& c:name)if(c>='A'&&c<='Z')c=static_cast<char>(c+32);
    const auto has=[&](std::string_view word){return name.find(word)!=std::string::npos;};
    if(has("additive")||has("upperbody")||has("upper_body")||has("arms_")||has("arm_pose")||has("overlay")||has("aim")||has("montage")||has("transition")||has("ragdoll")||has("death")||has("hurt")||has("knock")||
       has("turn")||has("pivot")||has("stop")||has("land")||has("rootmotion"))return 0;
    const bool loop=has("loop"),forward=has("_f")||has("forward");
    const bool mantle=has("mantle")||has("vault")||has("climb_up")||has("climbup")||has("pullup")||has("pull_up");
    if(ghost_is_mantle(kind)){
        if(!mantle||has("ladder")||loop||has("idle"))return 0;
        if(kind==ghost_anim_kind::mantle_low&&has("1m"))return 500;
        if(kind==ghost_anim_kind::mantle_high&&has("2m"))return 500;
        return 0;
    }
    // Restore the ladder-selection rules from V5 before the mantle feature.
    // A name like Ladder_Climb_Up_Loop is an ordinary ladder animation.
    if(mantle&&kind!=ghost_anim_kind::climb)return 0;
    if(kind==ghost_anim_kind::climb&&(has("mantle")||has("vault")))return 0;
    if(static_cast<unsigned>(kind)>=4){
        switch(kind){
            case ghost_anim_kind::climb:
                if(has("climb")||has("ladder"))return loop?300:has("idle")?60:180;break;
            case ghost_anim_kind::swim:
                if(name=="swim_surface_forward")return 1000;if(name=="swim_underwater_forward")return 900;break;
            case ghost_anim_kind::pull:
                if(has("pull")&&!has("pullup"))return loop?300:150;break;
            case ghost_anim_kind::swing:
                if(has("balancier")||has("swing")||has("hang"))return loop?300:150;break;
            case ghost_anim_kind::bounce:
                if(has("bounce")||has("trampoline"))return loop?300:150;break;
            case ghost_anim_kind::slide:
                // Do not play arbitrary partial-body clips merely named slide.
                if(name=="als_n_slide_loop"||name=="a_m_slide_loop"||name=="a_m_slide")return 1000;break;
            case ghost_anim_kind::look:
                if(has("lookaround")||has("look_around"))return 180;break;
            case ghost_anim_kind::zipline:
                if(has("zipline")||has("tyrolienne"))return loop?300:150;break;
            case ghost_anim_kind::sprint:
                if(name=="als_n_sprint_f"||name=="a_m_sprint_f"||name=="a_m_sprint")return 1000;break;
            case ghost_anim_kind::walk:
                if(name=="als_n_walk_f"||name=="a_m_walk_f"||name=="a_m_walk")return 1000;break;
            default:break;
        }
        return 0;
    }
    if(has("climb")||has("ladder")||has("swim")||has("pull")||has("swing")||has("zipline")||has("tyrolienne")||has("slide")||has("bounce"))return 0;
    if(kind==ghost_anim_kind::idle){
        if(name=="a_m_idle")return 1000;
        return has("idle")&&!has("walk")&&!has("run")&&!has("jump")?(loop?100:70):0;
    }
    if(kind==ghost_anim_kind::run){
        if(name=="als_n_run_f"||name=="a_m_run"||name=="a_m_run_f")return 1000;
        if(has("start")||has("back")||has("left")||has("right")||has("_b_")||has("_l_")||has("_r_"))return 0;
        if(has("run")||has("jog")||has("sprint"))return 200+(forward?40:0)+(loop?20:0);
        if(has("walk")&&!has("idle"))return 50+(forward?20:0);
        return 0;
    }
    if(kind==ghost_anim_kind::rise){
        if(name=="als_n_jumploop"||name=="a_m_jump_loop")return 1000;
        if(has("jump")&&!has("fall"))return loop?240:65;
        if(has("air")&&loop)return 80;
        return 0;
    }
    if(name=="als_n_fallloop"||name=="a_m_fall_loop")return 1000;
    if(has("fall"))return loop?240:65;
    if(has("air")&&loop)return 80;
    if(has("jump")&&loop)return 40;
    return 0;
}
inline bool valid_ghost_token(std::string_view s,std::size_t max=96) {
    if(s.empty()||s.size()>max)return false;
    return std::all_of(s.begin(),s.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_'||c=='-';});
}
inline bool valid_ghost_pose(const ghost_pose& p) {
    return valid_ghost_motion(p.motion)&&valid_ghost_swim_visual(p.swim)&&(p.swim.state==0||p.motion==ghost_anim_kind::swim)&&p.mantle_position_ms>=-1&&p.mantle_position_ms<=60000&&
        (p.mantle_position_ms<0||ghost_is_mantle(p.motion))&&p.elapsed_ms<=ghost_max_duration_ms&&std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z)&&std::isfinite(p.yaw)&&std::isfinite(p.pitch)&&
           std::abs(p.x)<=1e8&&std::abs(p.y)<=1e8&&std::abs(p.z)<=1e8&&std::abs(p.yaw)<=360.&&std::abs(p.pitch)<=360.;
}
// A nickname is inert display metadata, not a path or identity credential.
inline bool valid_ghost_player(std::string_view text) noexcept {
    if(text.size()>96)return false;
    for(std::size_t i=0;i<text.size();){
        unsigned c=static_cast<unsigned char>(text[i++]);unsigned value=0,more=0,min=0;
        if(c<128){if(c<32||c==127)return false;continue;}
        if(c>=0xc2&&c<=0xdf){value=c&31;more=1;min=0x80;}
        else if(c>=0xe0&&c<=0xef){value=c&15;more=2;min=0x800;}
        else if(c>=0xf0&&c<=0xf4){value=c&7;more=3;min=0x10000;}
        else return false;
        if(i+more>text.size())return false;
        for(unsigned j=0;j<more;++j){c=static_cast<unsigned char>(text[i++]);if((c&0xc0)!=0x80)return false;value=(value<<6)|(c&63);}
        if(value<min||value>0x10ffff||(value>=0xd800&&value<=0xdfff)||(value>=0x80&&value<=0x9f))return false;
    }
    return true;
}
inline std::string encode_ghost_player(std::string_view player){
    static constexpr char hex[]="0123456789abcdef";
    if(player.empty())return "-";
    std::string result;result.reserve(player.size()*2);
    for(const unsigned char c:player){result+=hex[c>>4];result+=hex[c&15];}return result;
}
inline std::optional<std::string> decode_ghost_player(std::string_view encoded){
    if(encoded=="-")return std::string{};
    if(encoded.empty()||encoded.size()>192||encoded.size()%2)return {};
    const auto nibble=[](char c)->int{if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;return -1;};
    std::string value;value.reserve(encoded.size()/2);
    for(std::size_t i=0;i<encoded.size();i+=2){auto a=nibble(encoded[i]),b=nibble(encoded[i+1]);if(a<0||b<0)return {};value+=static_cast<char>(a*16+b);}
    if(!valid_ghost_player(value))return {};return value;
}
struct ghost_summary {std::uint64_t duration_ms=0,peak_time_ms=0;double peak_z_cm=0;std::optional<double> floor_cm;std::string player;bool body_yaw=false,body_pitch=false;};
inline ghost_summary summarize_ghost(const ghost_run& r){
    ghost_summary result;result.floor_cm=r.floor_cm;result.player=r.player;result.body_yaw=r.body_yaw;result.body_pitch=r.body_pitch;
    if(r.poses.empty())return result;
    result.duration_ms=r.poses.back().elapsed_ms;
    result.peak_z_cm=r.poses.front().z;
    for(const auto& pose:r.poses)if(pose.z>result.peak_z_cm){result.peak_z_cm=pose.z;result.peak_time_ms=pose.elapsed_ms;}
    return result;
}
inline bool valid_ghost_run(const ghost_run& r) {
    if(!valid_ghost_token(r.map_key)||!valid_ghost_token(r.build_key)||!valid_ghost_token(r.label)||r.poses.empty()||r.poses.size()>ghost_max_poses)return false;
    if((r.body_pitch&&!r.body_yaw)||r.poses.front().elapsed_ms!=0||r.poses.front().cut||!valid_ghost_player(r.player)||(r.floor_cm&&!ghost_height_m(0,*r.floor_cm)))return false;
    if(r.native_motion&&(!r.body_pitch||r.rig))return false;
    if(r.native_mantle_phase&&!r.native_motion)return false;
    if(r.native_swim_visual&&!r.native_mantle_phase)return false;
    if(r.rig&&(!r.body_pitch||!valid_rig(*r.rig,r.poses.back().elapsed_ms)))return false;
    for(std::size_t i=0;i<r.poses.size();++i){
        if(!valid_ghost_pose(r.poses[i])||(!r.native_mantle_phase&&r.poses[i].mantle_position_ms>=0)||(!r.native_swim_visual&&r.poses[i].swim.state!=0))return false;
        // A sample must have at least 40ms separation; reject duplicate/flooded rows.
        if(i&&(r.poses[i].elapsed_ms<=r.poses[i-1].elapsed_ms||r.poses[i].elapsed_ms-r.poses[i-1].elapsed_ms<40))return false;
    }
    return true;
}
// Race ranks vertical progress in whole metres. Equal heights prefer the
// attempt that reached that metre first, not the most recently saved file.
struct ghost_rank { double height_m{}; std::uint64_t time_ms{}; };
inline ghost_rank rank_ghost(const ghost_run& r) noexcept {
    ghost_rank result{-1e9,0};
    for(const auto& pose:r.poses){const double height=std::floor(pose.z/100.0);if(height>result.height_m)result={height,pose.elapsed_ms};}
    return result;
}
inline bool better_ghost(ghost_rank a,ghost_rank b) noexcept {
    return a.height_m!=b.height_m?a.height_m>b.height_m:a.time_ms<b.time_ms;
}
inline bool write_ghost_archive(std::ostream& out,const ghost_run& r){
    if(!valid_ghost_run(r))return false;
    out.imbue(std::locale::classic());
    out<<(r.native_swim_visual?"WOUFF_GHOST_V7\n":r.native_mantle_phase?"WOUFF_GHOST_V6\n":r.native_motion?"WOUFF_GHOST_V5\n":r.rig?"WOUFF_GHOST_V4\n":r.body_pitch?"WOUFF_GHOST_V3\n":"WOUFF_GHOST_V2\n")<<r.map_key<<' '<<r.build_key<<' '<<r.label<<' '<<(r.scripted_tas?1:0)<<' '<<r.poses.size()<<'\n'<<std::setprecision(17);
    const auto summary=summarize_ghost(r);
    out<<summary.duration_ms<<' '<<summary.peak_time_ms<<' '<<summary.peak_z_cm<<' '<<(summary.floor_cm?1:0)<<' '<<summary.floor_cm.value_or(0.)<<' '<<(summary.body_yaw?1:0)<<' '<<encode_ghost_player(summary.player)<<'\n';
    for(const auto& p:r.poses){out<<p.elapsed_ms<<' '<<p.x<<' '<<p.y<<' '<<p.z<<' '<<p.yaw<<' '<<(p.cut?1:0);if(r.body_pitch)out<<' '<<p.pitch;if(r.native_motion)out<<' '<<static_cast<unsigned>(p.motion);if(r.native_mantle_phase)out<<' '<<p.mantle_position_ms;if(r.native_swim_visual)out<<' '<<p.swim.state<<' '<<(p.swim.offset_valid?1:0)<<' '<<p.swim.x<<' '<<p.swim.y<<' '<<p.swim.z;out<<'\n';}
    if(r.rig){
        out<<"RIG "<<r.rig->mesh<<' '<<r.rig->names.size()<<' '<<r.rig->frames.size()<<'\n';
        for(const auto& name:r.rig->names)out<<name<<'\n';
        if(!write_rig_frames(out,*r.rig))return false;
    }
    return out.good();
}
// Bounded line reader stops on oversized records before unbounded allocation.
inline bool ghost_read_line(std::istream& in,std::string& line,std::size_t limit){
    line.clear();
    char c{};
    while(in.get(c)){
        if(c=='\n')return true;
        if(c=='\r')return in.get(c)&&c=='\n';
        if(line.size()>=limit)return false;
        line.push_back(c);
    }
    return !line.empty()&&in.eof();
}
// Header/first pose preview is intentionally not full validation. It lets the
// UI choose compatible local files without loading every long pose history.
struct ghost_preview {
    std::string map_key,build_key,label;
    bool scripted_tas=false;
    std::size_t pose_count=0;
    ghost_pose start{};
    std::optional<ghost_summary> summary;
    bool has_rig=false,native_motion=false,native_mantle_phase=false,native_swim_visual=false;
};
inline bool read_ghost_meta(std::istream& in,ghost_preview& p){
    std::string line,extra;
    if(!ghost_read_line(in,line,32)||(line!="WOUFF_GHOST_V1"&&line!="WOUFF_GHOST_V2"&&line!="WOUFF_GHOST_V3"&&line!="WOUFF_GHOST_V4"&&line!="WOUFF_GHOST_V5"&&line!="WOUFF_GHOST_V6"&&line!="WOUFF_GHOST_V7"))return false;
    p.has_rig=line=="WOUFF_GHOST_V4";p.native_swim_visual=line=="WOUFF_GHOST_V7";p.native_mantle_phase=line=="WOUFF_GHOST_V6"||p.native_swim_visual;p.native_motion=line=="WOUFF_GHOST_V5"||p.native_mantle_phase;
    const bool version3=line=="WOUFF_GHOST_V3"||p.has_rig||p.native_motion;
    const bool version2=line=="WOUFF_GHOST_V2"||version3;
    if(!ghost_read_line(in,line,350))return false;
    std::istringstream meta(line);meta.imbue(std::locale::classic());
    unsigned scripted=0;
    if(!(meta>>p.map_key>>p.build_key>>p.label>>scripted>>p.pose_count)||meta>>extra||scripted>1||
       p.pose_count==0||p.pose_count>ghost_max_poses||!valid_ghost_token(p.map_key)||
       !valid_ghost_token(p.build_key)||!valid_ghost_token(p.label))return false;
    p.scripted_tas=scripted!=0;
    if(version2){
        if(!ghost_read_line(in,line,350))return false;
        std::istringstream stats(line);stats.imbue(std::locale::classic());
        ghost_summary value;int has_floor=0,body_yaw=0;double floor=0;std::string player;
        if(!(stats>>value.duration_ms>>value.peak_time_ms>>value.peak_z_cm>>has_floor>>floor>>body_yaw>>player)||stats>>extra||
           value.duration_ms>ghost_max_duration_ms||value.peak_time_ms>value.duration_ms||!ghost_height_m(value.peak_z_cm,0)||
           (has_floor!=0&&has_floor!=1)||(body_yaw!=0&&body_yaw!=1)||!ghost_height_m(0,floor)||(!has_floor&&floor!=0.0))return false;
        auto name=decode_ghost_player(player);if(!name)return false;
        if(has_floor)value.floor_cm=floor;
        value.player=std::move(*name);value.body_yaw=body_yaw!=0;value.body_pitch=version3;if(version3&&!value.body_yaw)return false;p.summary=std::move(value);
    }
    return true;
}
inline bool read_ghost_pose(std::istream& in,ghost_pose& p,bool version2=false,bool version3=false,bool native_motion=false,bool native_mantle_phase=false,bool native_swim_visual=false){
    std::string line,extra;
    if(!ghost_read_line(in,line,256))return false;
    std::istringstream row(line);row.imbue(std::locale::classic());
    if(!(row>>p.elapsed_ms>>p.x>>p.y>>p.z>>p.yaw))return false;
    int cut=0;if(version2&&(!(row>>cut)||(cut!=0&&cut!=1)))return false;
    p.cut=cut!=0;if(version3&&!(row>>p.pitch))return false;
    if(native_motion){unsigned code=0;if(!(row>>code)||(code>=ghost_anim_count&&code!=255))return false;p.motion=static_cast<ghost_anim_kind>(code);}
    if(native_mantle_phase&&!(row>>p.mantle_position_ms))return false;
    if(native_swim_visual){int valid=0;if(!(row>>p.swim.state>>valid>>p.swim.x>>p.swim.y>>p.swim.z)||(valid!=0&&valid!=1))return false;p.swim.offset_valid=valid==1;}
    return !(row>>extra)&&valid_ghost_pose(p);
}
inline std::optional<ghost_preview> read_ghost_preview(std::istream& in){
    ghost_preview p;
    if(!read_ghost_meta(in,p)||!read_ghost_pose(in,p.start,p.summary.has_value(),p.summary&&p.summary->body_pitch,p.native_motion,p.native_mantle_phase,p.native_swim_visual)||p.start.elapsed_ms!=0||p.start.cut)return {};
    return p;
}
inline bool ghost_preview_compatible(const ghost_preview& p,std::string_view map,std::string_view build,
                                     const ghost_pose& start,double tolerance_cm=200.){
    return valid_ghost_token(p.map_key)&&valid_ghost_token(p.build_key)&&valid_ghost_token(p.label)&&
        p.pose_count>0&&p.pose_count<=ghost_max_poses&&valid_ghost_pose(p.start)&&p.start.elapsed_ms==0&&
        valid_ghost_pose(start)&&p.map_key==map&&p.build_key==build&&std::isfinite(tolerance_cm)&&tolerance_cm>=0.&&
        std::hypot(p.start.x-start.x,p.start.y-start.y,p.start.z-start.z)<=tolerance_cm;
}
inline std::optional<ghost_run> read_ghost_archive(std::istream& in){
    ghost_preview preview;
    if(!read_ghost_meta(in,preview))return {};
    ghost_run r{std::move(preview.map_key),std::move(preview.build_key),std::move(preview.label),preview.scripted_tas,{}};
    if(preview.summary){r.floor_cm=preview.summary->floor_cm;r.player=preview.summary->player;r.body_yaw=preview.summary->body_yaw;r.body_pitch=preview.summary->body_pitch;}
    r.native_motion=preview.native_motion;r.native_mantle_phase=preview.native_mantle_phase;r.native_swim_visual=preview.native_swim_visual;
    r.poses.reserve(preview.pose_count);
    for(std::size_t i=0;i<preview.pose_count;++i){
        ghost_pose p;
        if(!read_ghost_pose(in,p,preview.summary.has_value(),r.body_pitch,r.native_motion,r.native_mantle_phase,r.native_swim_visual))return {};
        if(i&&(p.elapsed_ms<=r.poses.back().elapsed_ms||p.elapsed_ms-r.poses.back().elapsed_ms<40))return {};
        r.poses.push_back(p);
    }
    if(preview.has_rig){
        std::string line,tag,extra;std::size_t bones=0,frames=0;
        ghost_rig rig;
        if(!ghost_read_line(in,line,160))return {};
        std::istringstream meta(line);meta.imbue(std::locale::classic());
        if(!(meta>>tag>>rig.mesh>>bones>>frames)||meta>>extra||tag!="RIG"||bones==0||bones>ghost_rig_max_bones||
           frames<2||frames>ghost_rig_max_frames)return {};
        for(std::size_t i=0;i<bones;++i){if(!ghost_read_line(in,line,96)||!rig_token(line))return {};rig.names.push_back(line);}
        if(!read_rig_frames(in,rig,frames,r.poses.back().elapsed_ms))return {};
        r.rig=std::move(rig);
    }
    // Permit only ordinary trailing newline (legacy) or exact V4 rig bytes.
    if(in.peek()!=std::char_traits<char>::eof()||!valid_ghost_run(r))return {};
    if(preview.summary){const auto exact=summarize_ghost(r);
        if(exact.duration_ms!=preview.summary->duration_ms||exact.peak_time_ms!=preview.summary->peak_time_ms||exact.peak_z_cm!=preview.summary->peak_z_cm)return {};
    }
    return r;
}
// Transfer files remain inert pose data. Imported attempts get a unique label
// to avoid collisions with personal runs; they are selectable explicitly.
inline constexpr std::size_t ghost_transfer_max_bytes=32ull*1024*1024;
// An assisted recording is intentionally still an ordinary pose archive.
inline bool partial_ghost_label(std::string_view label) noexcept {
    const auto at=label.find("_Partial");
    return at!=std::string_view::npos&&(at+8==label.size()||label[at+8]=='_');
}
inline bool assisted_ghost_label(std::string_view label) noexcept {
    while(label.starts_with("Imported_")||label.starts_with("WINGS_"))
        label.remove_prefix(label.starts_with("Imported_")?9:6);
    return label.starts_with("Assisted_");
}
inline bool wings_ghost_label(std::string_view label) noexcept {
    while(label.starts_with("Imported_")||label.starts_with("Assisted_"))label.remove_prefix(9);
    return label.starts_with("WINGS_");
}
inline bool official_ghost_map(std::string_view world) noexcept {
    return world=="L_Game02"||world=="L_ReturnToHell_P"||world=="L_ReturnToHell";
}
inline std::optional<std::uint64_t> ghost_workshop_id(std::string_view text) noexcept {
    if(text.empty()||text.size()>20)return {};
    std::uint64_t id=0;
    const auto parsed=std::from_chars(text.data(),text.data()+text.size(),id);
    if(parsed.ec!=std::errc{}||parsed.ptr!=text.data()+text.size()||!id)return {};
    return id;
}
inline bool ghost_absent_workshop_id(std::string_view text) noexcept {
    return text.empty()||text=="0"||text=="None";
}
// Workshop levels can use a common persistent world. Key the archive by its
// actual published-file identifier, never the wrapper or a display title.
// Do not guess if the replicated game-state and local GI disagree.
inline std::string ghost_map_identity(std::string_view world,bool gs_mod,std::string_view gs_id,
                                      bool gi_mod,std::string_view gi_id) {
    if(gs_mod||gi_mod||!ghost_absent_workshop_id(gs_id)||!ghost_absent_workshop_id(gi_id)){
        const auto game=ghost_workshop_id(gs_id),local=ghost_workshop_id(gi_id);
        if((!game&&!ghost_absent_workshop_id(gs_id))||(!local&&!ghost_absent_workshop_id(gi_id))||
           (game&&local&&*game!=*local)||(!game&&!local))return {};
        // Preserve zero-padded numeric IDs canonically. Never reuse an official key.
        return "Workshop_"+std::to_string(game?*game:*local);
    }
    // A mod/local custom world with no confirmed ID is not a safe playback context.
    return official_ghost_map(world)?std::string(world):std::string{};
}
inline std::string ghost_map_display(std::string_view map) {
    if(map=="L_Game02")return "1st Map";
    if(map=="L_ReturnToHell_P"||map=="L_ReturnToHell")return "2nd Map";
    if(map.starts_with("Workshop_"))return "Workshop "+std::string(map.substr(9));
    return std::string(map);
}
inline std::string ghost_map_filename(std::string_view map) {
    if(map=="L_Game02")return "1st_map";
    if(map=="L_ReturnToHell_P"||map=="L_ReturnToHell")return "2nd_map";
    if(map.starts_with("Workshop_")&&ghost_workshop_id(map.substr(9)))return std::string(map);
    return valid_ghost_token(map)?std::string(map.substr(0,24)):"Unknown_map";
}
// Mode is written by the recorder at GO. Older archives have no mode data:
// never infer Race from map, height, timing or an imported nickname.
inline bool race_ghost_label(std::string_view label) noexcept {
    while(label.starts_with("Imported_")||label.starts_with("Assisted_")||label.starts_with("WINGS_"))
        label.remove_prefix(label.starts_with("WINGS_")?6:9);
    return label.starts_with("RACE_Run_");
}
// Friendly filenames have safe ASCII characters and a unique stable archive ID.
// The original UTF-8 nickname remains in the archive and in the UI.
inline std::string ghost_file_basename(const ghost_run& r) {
    std::string player;
    for(unsigned char c:r.player){
        if(player.size()>=24)break;
        const bool alpha=(c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9');
        if(alpha||c=='-'||c=='_')player+=static_cast<char>(c);
        else if(player.empty()||player.back()!='_')player+='_';
    }
    if(player.empty()||player.find_first_not_of('_')==std::string::npos)player="Player";
    const auto stats=summarize_ghost(r);
    const auto height=ghost_height_m(stats.peak_z_cm,r.floor_cm.value_or(r.poses.empty()?0.:r.poses.front().z));
    const auto rounded=static_cast<long long>(std::llround(height.value_or(0.)));
    const auto ms=stats.duration_ms;const auto sec=ms/1000;
    std::ostringstream name;name.imbue(std::locale::classic());
    name<<player<<'_'<<ghost_map_filename(r.map_key)<<'_'<<rounded<<(r.floor_cm?"m":"m_gain")<<'_'<<std::setfill('0')<<std::setw(2)<<sec/60<<"m"<<std::setw(2)<<sec%60<<"s"<<std::setw(3)<<ms%1000<<"ms";
    name<<'_'<<r.label;
    return name.str();
}
inline bool imported_ghost_label(std::string_view label) noexcept {return label.starts_with("Imported_");}
inline std::optional<std::string> make_imported_ghost_label(std::string_view label,std::string_view suffix){
    if(!valid_ghost_token(label)||!valid_ghost_token(suffix,30))return {};
    constexpr std::string_view prefix="Imported_";
    const std::size_t available=96-prefix.size()-1-suffix.size();
    return std::string(prefix)+std::string(label.substr(0,available))+"_"+std::string(suffix);
}
inline std::optional<ghost_run> parse_ghost_transfer(std::string_view bytes,std::string_view expected_build){
    if(bytes.empty()||bytes.size()>ghost_transfer_max_bytes)return {};
    std::istringstream input{std::string(bytes)};
    auto run=read_ghost_archive(input);
    if(!run||run->poses.size()<2||run->build_key!=expected_build)return {};
    return run;
}
// Estimate phase for older V5 mantle archives, bounded to a single short
// contiguous state. A cut or long gap must never bridge another animation.
inline ghost_pose ghost_mantle_phase(const ghost_run& r,ghost_pose pose,std::size_t sample_index){
    if(!ghost_is_mantle(pose.motion)||pose.mantle_position_ms>=0||sample_index>=r.poses.size())return pose;
    std::size_t first=sample_index,last=sample_index;
    while(first>0&&sample_index-first<100&&!r.poses[first].cut&&r.poses[first-1].motion==pose.motion&&r.poses[first].elapsed_ms-r.poses[first-1].elapsed_ms<=500)--first;
    while(last+1<r.poses.size()&&last-sample_index<100&&!r.poses[last+1].cut&&r.poses[last+1].motion==pose.motion&&r.poses[last+1].elapsed_ms-r.poses[last].elapsed_ms<=500)++last;
    const auto start=r.poses[first].elapsed_ms,end=r.poses[last].elapsed_ms;
    if(end>start&&end-start<=6000&&pose.elapsed_ms>=start)
        pose.inferred_mantle_progress=static_cast<float>(std::clamp(double(pose.elapsed_ms-start)/double(end-start),0.,1.));
    return pose;
}
inline std::optional<ghost_pose> ghost_sample(const ghost_run& r,std::uint64_t elapsed_ms){
    if(r.poses.empty()||elapsed_ms<r.poses.front().elapsed_ms||elapsed_ms>r.poses.back().elapsed_ms)return {};
    const auto it=std::lower_bound(r.poses.begin(),r.poses.end(),elapsed_ms,[](const auto& p,auto t){return p.elapsed_ms<t;});
    if(it==r.poses.end())return {};
    const auto index=static_cast<std::size_t>(it-r.poses.begin());
    if(it==r.poses.begin()||it->elapsed_ms==elapsed_ms)return ghost_mantle_phase(r,*it,index);
    const auto& a=*(it-1);const auto& b=*it;
    if(b.elapsed_ms-a.elapsed_ms>500)return {};
    if(b.cut){auto held=a;held.elapsed_ms=elapsed_ms;held.cut=false;return ghost_mantle_phase(r,held,index-1);}
    const double t=double(elapsed_ms-a.elapsed_ms)/double(b.elapsed_ms-a.elapsed_ms);
    const auto delta=std::remainder(b.yaw-a.yaw,360.);
    ghost_pose pose{elapsed_ms,a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t,std::remainder(a.yaw+delta*t,360.),false,std::remainder(a.pitch+std::remainder(b.pitch-a.pitch,360.)*t,360.),a.motion};
    if(ghost_is_mantle(a.motion)&&a.mantle_position_ms>=0){
        pose.mantle_position_ms=a.mantle_position_ms;
        if(a.motion==b.motion&&b.mantle_position_ms>=a.mantle_position_ms)pose.mantle_position_ms=static_cast<int>(std::lround(a.mantle_position_ms+(b.mantle_position_ms-a.mantle_position_ms)*t));
    }
    if(a.motion==ghost_anim_kind::swim){
        pose.swim=a.swim;
        if(b.motion==a.motion&&a.swim.offset_valid&&b.swim.offset_valid){
            pose.swim.x=static_cast<int>(std::lround(a.swim.x+(b.swim.x-a.swim.x)*t));
            pose.swim.y=static_cast<int>(std::lround(a.swim.y+(b.swim.y-a.swim.y)*t));
            pose.swim.z=static_cast<int>(std::lround(a.swim.z+(b.swim.z-a.swim.z)*t));
        }
    }
    return ghost_mantle_phase(r,pose,index-1);
}
inline bool ghost_compatible(const ghost_run& r,std::string_view map,std::string_view build,const ghost_pose& start,double start_tolerance_cm=200.){
    if(!valid_ghost_run(r)||!valid_ghost_pose(start)||r.map_key!=map||r.build_key!=build||!std::isfinite(start_tolerance_cm)||start_tolerance_cm<0)return false;
    const auto& a=r.poses.front();
    return std::hypot(a.x-start.x,a.y-start.y,a.z-start.z)<=start_tolerance_cm;
}
}
