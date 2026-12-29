#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
#include <optional>
#include <string_view>
#include <limits>
namespace wouff {
// The map can contain developer-only teleporter actors. Suppress only their
// local client presentation in Race; never infer debug from position, colour,
// an unreplicated destination pointer, or lack of overlap response.
inline constexpr bool hide_race_debug_marker(int mode,bool guest,bool enabled,bool explicit_debug) noexcept {
    return mode==5&&guest&&enabled&&explicit_debug;
}
enum class bhop_variant { vanilla, gpt_strict, jnkprod };
enum class peer_support { unknown, incompatible, wouff, standalone_pak };
struct player_capability {
    std::uint64_t lobby_id{}, steam_id{}, nonce{}, seen_ms{};
    bhop_variant variant{bhop_variant::vanilla};
    peer_support support{peer_support::unknown};
    std::string name, digest;
    bool authenticated{}, local_loaded{};
};
struct roster_member { std::uint64_t steam_id{}; std::string name; };
struct race_start_result { bool allowed{}; std::vector<std::string> missing; };
inline race_start_result evaluate_race_start(bool host, bool private_confirmed, std::uint64_t lobby_id, std::uint64_t nonce,
    const std::vector<roster_member>& roster, bhop_variant requested, const std::string& required_digest,
    const std::vector<player_capability>& peers, std::uint64_t now_ms, bool host_has_race, std::size_t selected_count) {
    race_start_result result;
    if(!host||!private_confirmed||!host_has_race||!lobby_id||roster.empty()||roster.size()>4||selected_count!=roster.size())return result;
    std::vector<std::uint64_t> ids;
    for(const auto& r:roster){if(!r.steam_id||std::find(ids.begin(),ids.end(),r.steam_id)!=ids.end())return result;ids.push_back(r.steam_id);}
    if(requested==bhop_variant::vanilla){result.allowed=true;return result;}
    if(required_digest.empty()||!nonce)return result;
    for(const auto& r:roster){
        bool verified=false;
        for(const auto& p:peers)if(p.steam_id==r.steam_id&&p.lobby_id==lobby_id&&p.nonce==nonce&&p.authenticated&&p.local_loaded&&
            p.variant==requested&&p.digest==required_digest&&
            (p.support==peer_support::wouff||p.support==peer_support::standalone_pak)&&now_ms>=p.seen_ms&&now_ms-p.seen_ms<=5000){verified=true;break;}
        if(!verified)result.missing.push_back(r.name);
    }
    result.allowed=result.missing.empty();return result;
}

// Native authority is mandatory in gameplay. A local Training world may
// have an empty NetDriver or missing/stale CustomGI lobby metadata.
// An authoritative local controller and exactly one player with no remote
// connection suffice during initial spawn / pawn replacement. The pawn role
// is diagnostic only; remote clients still fail the native authority gate.
struct race_countdown_access {
    bool permitted=false, training_solo=false;
};
inline race_countdown_access resolve_race_countdown_access(bool game_authority,
    bool local_controller_authority,bool /*local_pawn_authority*/,int active_players,
    bool no_remote_connections,bool standalone,bool spawn_without_lobby,
    bool valid_gi,bool hosting_online) noexcept {
    if(!game_authority)return {};
    const bool host=valid_gi&&hosting_online;
    const bool local_training=!host&&no_remote_connections&&
        ((local_controller_authority&&active_players==1)||
         standalone||(valid_gi&&spawn_without_lobby));
    return {host||local_training,local_training};
}
inline bool race_countdown_lobby_editable(bool standalone,bool valid_gi,
    bool spawn_without_lobby,bool hosting_online) noexcept {
    return standalone||(valid_gi&&(spawn_without_lobby||hosting_online));
}
inline constexpr int race_duration_max_seconds=std::numeric_limits<int>::max();
inline std::optional<int> race_minutes_to_seconds(std::string_view value)noexcept{
    if(value.empty())return {};
    const bool negative=value.front()=='-';
    const size_t start=(negative||value.front()=='+')?1:0;
    if(start==value.size())return {};
    constexpr int max_minutes=race_duration_max_seconds/60;
    int minutes=0;bool saturated=false;
    for(size_t i=start;i<value.size();++i){
        const auto digit=value[i];
        if(digit<'0'||digit>'9')return {};
        const int d=digit-'0';
        if(!saturated){
            if(minutes>(max_minutes-d)/10)saturated=true;
            else minutes=minutes*10+d;
        }
    }
    if(negative||(minutes==0&&!saturated))return 60;
    return saturated?race_duration_max_seconds:minutes*60;
}
struct race_countdown_update { int initial=0, remaining=0; bool set_initial=false,set_remaining=false; int status=0; };
class race_countdown_session {
    int world_=-1,state_=-1;
    bool started_=false,overridden_=false;
    int desired_at_start_=0,original_initial_=0;
public:
    race_countdown_update observe(int world,int state,bool authority,bool race,bool permitted,bool attached,bool finished,int initial,int remaining,int requested,bool training_solo=false,bool begun=false) noexcept {
        if(world_!=world||state_!=state){world_=world;state_=state;started_=false;overridden_=false;desired_at_start_=0;original_initial_=0;}
        if(!authority||!race||!permitted||initial<0)return {};
        if(finished)return {initial,remaining,false,false,2};
        const bool running=attached||(training_solo&&begun&&remaining>0);
        if(!running){
            if(started_&&remaining>0)return {initial,remaining,false,false,2};
            if(started_)started_=false;
            desired_at_start_=requested;
            if(requested>=60){if(!overridden_){original_initial_=initial;overridden_=true;}return {requested,0,initial!=requested,false,1};}
            if(overridden_){overridden_=false;return {original_initial_,0,initial!=original_initial_,false,0};}
            return {};
        }
        if(started_)return {initial,remaining,false,false,2};
        const int chosen=desired_at_start_>=60?desired_at_start_:requested;
        // The solo route can expose the attachment flag before the native
        // timer has been initialized. Keep waiting for its first positive
        // sample; do not irrevocably mark the run as started on zero.
        if(remaining<=0)return {initial,remaining,false,false,0};
        started_=true;
        if(chosen<60)return {initial,remaining,false,false,2};
        // Training can initialize Remaining from the old duration, even
        // after we have written InitialCountdown. Match the original or
        // current initial close to native GO, preserving elapsed seconds.
        // Never rebase an established run, nor change an online client's timer.
        const int grace=training_solo?10:2;
        const auto elapsed=[remaining,grace](int base) noexcept -> int {
            if(base<remaining||base-remaining>grace)return -1;
            return base-remaining;
        };
        int e=elapsed(initial);
        if(training_solo&&overridden_){
            const int original_elapsed=elapsed(original_initial_);
            if(e<0||(original_elapsed>=0&&original_elapsed<e))e=original_elapsed;
        }
        if(e<0||chosen<=e)return {initial,remaining,false,false,2};
        const int target=chosen-e;
        if(initial!=chosen&&!overridden_){original_initial_=initial;overridden_=true;}
        return {chosen,target,initial!=chosen,remaining!=target,1};
    }
};

// Only the authoritative gameplay mode, never the lobby selection, enables this HUD.
inline constexpr bool race_height_mode_allowed(int active_mode) noexcept { return active_mode == 5; }

struct race_height_sample { int key{}; double height_cm{}; bool local{}; };
struct race_height_point { int key{}; double gap_cm{}, fraction{}; bool local{}; };
struct race_height_view { bool valid{}; double low_cm{}, high_cm{}; std::vector<race_height_point> points; };
// Map relative, replicated vertical positions to a readable lane. A height
// difference is not a native race score/rank. Missing/invalid samples fail closed.
inline race_height_view make_race_height_view(std::vector<race_height_sample> samples) {
    race_height_view view;
    if(samples.empty()||samples.size()>4)return view;
    const auto local_count=std::count_if(samples.begin(),samples.end(),[](auto& p){return p.local;});
    if(local_count!=1)return view;
    std::vector<int> keys;
    double baseline=0;
    for(const auto& p:samples){
        if(!std::isfinite(p.height_cm)||std::abs(p.height_cm)>1e8||
           std::find(keys.begin(),keys.end(),p.key)!=keys.end())return view;
        keys.push_back(p.key);
        if(p.local)baseline=p.height_cm;
    }
    view.low_cm=-2500;view.high_cm=2500;
    for(const auto& p:samples){
        const auto gap=p.height_cm-baseline;
        view.low_cm=std::min(view.low_cm,gap-500);
        view.high_cm=std::max(view.high_cm,gap+500);
    }
    std::sort(samples.begin(),samples.end(),[](const auto& a,const auto& b){if(a.local!=b.local)return a.local;return a.key<b.key;});
    for(const auto& p:samples){
        const auto gap=p.height_cm-baseline;
        view.points.push_back({p.key,gap,(gap-view.low_cm)/(view.high_cm-view.low_cm),p.local});
    }
    view.valid=true;return view;
}
}
