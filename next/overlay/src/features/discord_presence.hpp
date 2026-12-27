#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace wouff {
// Legacy -1 was an unanswered first-launch prompt. Explicit Off (0)
// remains disabled; missing/unanswered settings adopt the new default.
inline constexpr int discord_choice_default(int saved) noexcept{return saved==-1||saved==1?1:0;}

// Only game state is exported. Do not include names, account IDs, lobby
// secrets, paths, player positions or other users' individual telemetry.
struct discord_run_sample {
    int world=-1,mode=-1,players=-1,seconds=-1;
    std::string_view map;
    bool live=false,resetting=false,finished=false,flying=false,teleported=false;
    std::optional<double> height;
    int64_t unix_seconds=0;
    std::optional<bool> gameplay_wings; // locally controlled pawn's actual HasWings; absent if unavailable
};
struct discord_activity {
    std::string details,state;
    int64_t start=0,end=0;
    bool operator==(const discord_activity&)const=default;
};
inline std::string discord_map_name(std::string_view map){
    if(map=="L_Game02")return "Hell To Heaven";
    if(map=="L_ReturnToHell_P")return "The Corporate Ladder";
    if(map=="Workshop")return "Workshop map";
    return "Current map";
}
// Original SoloPlay_W / Update Game Mode bytecode: normal=0, beginner=1,
// lava=2, workshop=4. Native Race enum=5. Unknown values stay unlabeled.
inline std::string discord_mode_name(int mode){
    switch(mode){case 0:return "Normal";case 1:return "Beginner";case 2:return "Lava";case 4:return "Workshop";case 5:return "Race";default:return "Game";}
}
inline std::string discord_group_name(int mode,int players){
    if(players<1||players>16)return {};
    if(mode!=5){
        if(players==1)return "Solo";if(players==2)return "Duo";if(players==3)return "Trio";if(players==4)return "Squad";
    }
    return std::to_string(players)+(players==1?" player":" players");
}
// Discord clients may omit the separate timestamp on compact activity cards.
inline std::string discord_clock_text(int seconds,bool race){
    if(seconds<0||seconds>86400)return {};
    auto two=[](int n){return (n<10?std::string("0"):std::string{})+std::to_string(n);};
    const int hours=seconds/3600;
    std::string value=hours?std::to_string(hours)+":"+two((seconds/60)%60):two(seconds/60);
    value+=":"+two(seconds%60);
    return std::string(race?"Time left ":"IGT ")+value;
}
class discord_run_tracker {
    int world_=-1,mode_=-1,previous_seconds_=-1;
    std::string map_;
    bool running_=false,assisted_=false,have_peak_=false,wings_=false;
    double peak_=0;
    int64_t timestamp_=0;
    void reset_run(){running_=false;assisted_=false;have_peak_=false;wings_=false;peak_=0;timestamp_=0;previous_seconds_=-1;}
public:
    void update(const discord_run_sample& x){
        if(x.world<0){world_=-1;mode_=-1;map_.clear();reset_run();return;}
        if(x.world!=world_||x.mode!=mode_||x.map!=map_){world_=x.world;mode_=x.mode;map_=x.map;reset_run();}
        if(x.resetting)reset_run();
        const bool race=x.mode==5;
        const bool live=x.live&&!x.resetting&&!x.finished;
        if(live&&(!running_||(!race&&previous_seconds_>=0&&x.seconds>=0&&x.seconds<previous_seconds_-2)))reset_run();
        if(live){
            running_=true;assisted_|=x.flying||x.teleported;
            if(x.height&&std::isfinite(*x.height)&&std::abs(*x.height)<=1000000.){
                if(!have_peak_||*x.height>peak_)peak_=*x.height;
                have_peak_=true;
            }
            if(x.seconds>=0&&x.seconds<=86400&&x.unix_seconds>0){
                const auto t=race?x.unix_seconds+x.seconds:x.unix_seconds-x.seconds;
                // Native seconds are quantized. Don't shift Discord's timer
                // for normal one-second scheduling jitter.
                if(!timestamp_||std::abs(t-timestamp_)>1)timestamp_=t;
                previous_seconds_=x.seconds;
            }
        }else running_=false;
        if(x.gameplay_wings.has_value())wings_=*x.gameplay_wings;
    }
    discord_activity format(const discord_run_sample& x)const{
        if(x.world<0)return {"Main menu","",0,0};
        const bool race=x.mode==5,live=x.live&&!x.resetting&&!x.finished;
        // Discord exposes two text fields. Keep the map uncontaminated in
        // details so both official names fit the compact card. The state
        // begins with any confirmed training/flying status, then mode/party;
        // the complete run context remains available
        // in expanded activity views, with the native timer also supplied
        // as a separate timestamp. Never embed line breaks in either field.
        discord_activity a{discord_map_name(x.map),{},0,0};
        // Explicit UTF-8 bytes keep this source safe under MSVC code pages.
        const auto group=[&](std::string value){if(!value.empty()){if(!a.state.empty())a.state+=" \xC2\xB7 ";a.state+=value;}};
        const auto append=[&](std::string value){if(!value.empty())a.state+=" | "+value;};
        if(x.flying)group("[FLYING]");
        else if(assisted_)group("[Training]");
        if(wings_)group("[Wings]");
        group(discord_mode_name(x.mode));
        group(discord_group_name(x.mode,x.players));
        if(x.resetting){append("Resetting run");return a;}
        if(x.finished){append("Run finished");return a;}
        if(!live){
            append("Waiting to start");
            return a;
        }
        if(x.height&&std::isfinite(*x.height)&&std::abs(*x.height)<=1000000.&&have_peak_){
            append(std::to_string(std::llround(*x.height))+"m (Peak "+std::to_string(std::llround(peak_))+"m)");
        }else append("Height unavailable");
        // Normal runs already expose the green elapsed timestamp; avoid a
        // duplicate IGT string. Race keeps its existing remaining-time text.
        if(race)append(discord_clock_text(x.seconds,true));
        if(race)a.end=timestamp_;else a.start=timestamp_;
        return a;
    }
    discord_activity observe(const discord_run_sample& x){update(x);return format(x);}
};
}
