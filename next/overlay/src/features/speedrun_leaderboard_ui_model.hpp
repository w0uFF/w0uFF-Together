#pragma once
#include "speedrun_leaderboard_client.hpp"
#include <cstdio>

namespace wouff::speedrun_leaderboard {
enum class ui_board_state { loading, fresh, fresh_empty, stale, stale_empty, unavailable, busy };
inline ui_board_state presentation_state(const cached_view& view,filter expected) noexcept {
    if(view.data&&view.data->selection==expected){
        const bool stale=view.state!=view_state::fresh;
        return view.data->records.empty()?(stale?ui_board_state::stale_empty:ui_board_state::fresh_empty):
            (stale?ui_board_state::stale:ui_board_state::fresh);
    }
    if(view.state==view_state::busy)return ui_board_state::busy;
    if(view.state==view_state::unavailable||view.data)return ui_board_state::unavailable;
    return ui_board_state::loading;
}
inline const char* failure_label(failure error) noexcept {
    switch(error){
        case failure::offline:return "Offline or connection unavailable";
        case failure::timeout:return "Request timed out";
        case failure::rate_limited:return "Speedrun.com rate limit; retry scheduled";
        case failure::unexpected_http:return "Speedrun.com returned an unexpected response";
        case failure::oversized:return "Response exceeded the safe limit";
        case failure::malformed:return "Could not verify the official response";
        case failure::cancelled:return "Request cancelled";
        default:return "Awaiting official results";
    }
}
inline std::string igt_text(uint64_t ms){
    const auto h=ms/3600000,m=(ms/60000)%60,s=(ms/1000)%60;
    char buf[64]{};
    if(h)std::snprintf(buf,sizeof(buf),"%llu:%02llu:%02llu.%03llu",
        static_cast<unsigned long long>(h),static_cast<unsigned long long>(m),static_cast<unsigned long long>(s),static_cast<unsigned long long>(ms%1000));
    else std::snprintf(buf,sizeof(buf),"%llu:%02llu.%03llu",static_cast<unsigned long long>(m),static_cast<unsigned long long>(s),static_cast<unsigned long long>(ms%1000));
    return buf;
}
inline std::string age_text(uint64_t seconds){
    if(seconds<60)return "<1 min";
    if(seconds<3600)return std::to_string(seconds/60)+" min";
    if(seconds<86400)return std::to_string(seconds/3600)+" h";
    return std::to_string(seconds/86400)+" d";
}
inline std::string board_status(const cached_view& v,filter f){
    switch(presentation_state(v,f)){
        case ui_board_state::fresh:case ui_board_state::fresh_empty:
            return v.refreshing?"Refreshing official results...":"Updated "+age_text(v.age_seconds)+" ago";
        case ui_board_state::stale:case ui_board_state::stale_empty:
            return "Cached ("+age_text(v.age_seconds)+" old)"+(v.refreshing?" - refreshing":"");
        case ui_board_state::busy:return "Busy - waiting for a request slot";
        case ui_board_state::unavailable:return v.refreshing?"Retrying official request...":"Official results unavailable";
        default:return "Loading official results...";
    }
}
struct wr_summary {
    ui_board_state state=ui_board_state::loading;
    std::array<std::string,2> names{"-","-"};
    std::string time="-";
    size_t ties=0;
};
inline wr_summary summarize_wr(const cached_view& view,filter expected){
    wr_summary out;out.state=presentation_state(view,expected);
    switch(out.state){
        case ui_board_state::fresh:case ui_board_state::stale:{
            const auto& r=view.data->records.front();
            for(size_t n=0;n<out.names.size()&&n<r.names.size();++n)out.names[n]=r.names[n];
            out.time=igt_text(r.igt_ms);
            for(std::size_t n=1;n<view.data->records.size()&&view.data->records[n].rank==r.rank;++n)++out.ties;
            break;
        }
        case ui_board_state::fresh_empty:out.names[0]="No verified run yet";break;
        case ui_board_state::stale_empty:out.names[0]="Cached: no verified runs";break;
        case ui_board_state::unavailable:out.names[0]="Unavailable";break;
        case ui_board_state::busy:out.names[0]="Waiting...";break;
        default:out.names[0]="Loading...";break;
    }
    return out;
}
// Ellipsis preserves a complete UTF-8 prefix. The full official name is
// shown on hover and in the detail page; no invisible clipping or byte split.
template<class Measure>
std::string fit_compact_text(std::string_view text,float width,Measure measure){
    if(measure(text)<=width)return std::string(text);
    constexpr std::string_view dots="...";
    if(measure(dots)>width)return {};
    size_t n=text.size();
    while(n){
        --n;while(n&&((static_cast<unsigned char>(text[n])&0xc0)==0x80))--n;
        auto candidate=std::string(text.substr(0,n))+std::string(dots);
        if(measure(candidate)<=width)return candidate;
    }
    return std::string(dots);
}
}
