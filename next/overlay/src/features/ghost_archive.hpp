#pragma once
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
inline constexpr std::size_t ghost_max_active=10;
struct ghost_pose {
    std::uint64_t elapsed_ms{};
    double x{},y{},z{},yaw{};
};
struct ghost_run {
    std::string map_key, build_key, label;
    bool scripted_tas=false;
    std::vector<ghost_pose> poses;
};
// GameState CalculateTeamHeight uses (pawn Z - MapLowestHeight Z) / 100.
// Keep fractional metres for local analysis; never invent a baseline.
inline std::optional<double> ghost_height_m(double world_z_cm,double native_floor_cm) noexcept {
    if(!std::isfinite(world_z_cm)||!std::isfinite(native_floor_cm)||std::abs(world_z_cm)>1e8||std::abs(native_floor_cm)>1e8)return {};
    return (world_z_cm-native_floor_cm)/100.;
}
inline bool valid_ghost_token(std::string_view s,std::size_t max=96) {
    if(s.empty()||s.size()>max)return false;
    return std::all_of(s.begin(),s.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_'||c=='-';});
}
inline bool valid_ghost_pose(const ghost_pose& p) {
    return p.elapsed_ms<=ghost_max_duration_ms&&std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z)&&std::isfinite(p.yaw)&&
           std::abs(p.x)<=1e8&&std::abs(p.y)<=1e8&&std::abs(p.z)<=1e8&&std::abs(p.yaw)<=360.;
}
inline bool valid_ghost_run(const ghost_run& r) {
    if(!valid_ghost_token(r.map_key)||!valid_ghost_token(r.build_key)||!valid_ghost_token(r.label)||r.poses.empty()||r.poses.size()>ghost_max_poses)return false;
    if(r.poses.front().elapsed_ms!=0)return false;
    for(std::size_t i=0;i<r.poses.size();++i){
        if(!valid_ghost_pose(r.poses[i]))return false;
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
    out<<"WOUFF_GHOST_V1\n"<<r.map_key<<' '<<r.build_key<<' '<<r.label<<' '<<(r.scripted_tas?1:0)<<' '<<r.poses.size()<<'\n'<<std::setprecision(17);
    for(const auto& p:r.poses)out<<p.elapsed_ms<<' '<<p.x<<' '<<p.y<<' '<<p.z<<' '<<p.yaw<<'\n';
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
};
inline bool read_ghost_meta(std::istream& in,ghost_preview& p){
    std::string line,extra;
    if(!ghost_read_line(in,line,32)||line!="WOUFF_GHOST_V1")return false;
    if(!ghost_read_line(in,line,350))return false;
    std::istringstream meta(line);meta.imbue(std::locale::classic());
    unsigned scripted=0;
    if(!(meta>>p.map_key>>p.build_key>>p.label>>scripted>>p.pose_count)||meta>>extra||scripted>1||
       p.pose_count==0||p.pose_count>ghost_max_poses||!valid_ghost_token(p.map_key)||
       !valid_ghost_token(p.build_key)||!valid_ghost_token(p.label))return false;
    p.scripted_tas=scripted!=0;return true;
}
inline bool read_ghost_pose(std::istream& in,ghost_pose& p){
    std::string line,extra;
    if(!ghost_read_line(in,line,256))return false;
    std::istringstream row(line);row.imbue(std::locale::classic());
    return bool(row>>p.elapsed_ms>>p.x>>p.y>>p.z>>p.yaw)&&!(row>>extra)&&valid_ghost_pose(p);
}
inline std::optional<ghost_preview> read_ghost_preview(std::istream& in){
    ghost_preview p;
    if(!read_ghost_meta(in,p)||!read_ghost_pose(in,p.start)||p.start.elapsed_ms!=0)return {};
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
    r.poses.reserve(preview.pose_count);
    for(std::size_t i=0;i<preview.pose_count;++i){
        ghost_pose p;
        if(!read_ghost_pose(in,p))return {};
        if(i&&(p.elapsed_ms<=r.poses.back().elapsed_ms||p.elapsed_ms-r.poses.back().elapsed_ms<40))return {};
        r.poses.push_back(p);
    }
    // Permit only an ordinary trailing newline, not additional data/rows.
    if(in.peek()!=std::char_traits<char>::eof()||!valid_ghost_run(r))return {};
    return r;
}
// Transfer files remain inert pose data. Imported attempts get a unique label
// to avoid collisions with personal runs; they are selectable explicitly.
inline constexpr std::size_t ghost_transfer_max_bytes=32ull*1024*1024;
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
inline std::optional<ghost_pose> ghost_sample(const ghost_run& r,std::uint64_t elapsed_ms){
    if(r.poses.empty()||elapsed_ms<r.poses.front().elapsed_ms||elapsed_ms>r.poses.back().elapsed_ms)return {};
    const auto it=std::lower_bound(r.poses.begin(),r.poses.end(),elapsed_ms,[](const auto& p,auto t){return p.elapsed_ms<t;});
    if(it==r.poses.end())return {};
    if(it==r.poses.begin()||it->elapsed_ms==elapsed_ms)return *it;
    const auto& a=*(it-1);const auto& b=*it;
    // Do not interpolate a loading gap or missing sequence as if it were movement.
    if(b.elapsed_ms-a.elapsed_ms>500)return {};
    const double t=double(elapsed_ms-a.elapsed_ms)/double(b.elapsed_ms-a.elapsed_ms);
    const auto delta=std::remainder(b.yaw-a.yaw,360.);
    return ghost_pose{elapsed_ms,a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t,std::remainder(a.yaw+delta*t,360.)};
}
inline bool ghost_compatible(const ghost_run& r,std::string_view map,std::string_view build,const ghost_pose& start,double start_tolerance_cm=200.){
    if(!valid_ghost_run(r)||!valid_ghost_pose(start)||r.map_key!=map||r.build_key!=build||!std::isfinite(start_tolerance_cm)||start_tolerance_cm<0)return false;
    const auto& a=r.poses.front();
    return std::hypot(a.x-start.x,a.y-start.y,a.z-start.z)<=start_tolerance_cm;
}
}
