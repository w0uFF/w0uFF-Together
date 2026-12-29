#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
namespace wouff {
enum class full_reset_behavior : int { native=0, restart=1, character_selection=2 };
inline constexpr std::size_t full_reset_max_players=16;
inline bool valid_full_reset_behavior(int n) noexcept{return n>=0&&n<=2;}
// V7 and earlier beta profiles stored restart=1. It now maps to the
// single full reload action; preserve the original game reset opt-out.
inline full_reset_behavior normalize_full_reset_behavior(int n) noexcept{
    return n==static_cast<int>(full_reset_behavior::native)?full_reset_behavior::native:full_reset_behavior::character_selection;
}
// Local split-screen must always follow the original game confirmation
// handler, independently of the global Full Reset preference.
inline full_reset_behavior effective_full_reset_behavior(int preference,bool local_multiplayer) noexcept{
    return local_multiplayer?full_reset_behavior::native:normalize_full_reset_behavior(preference);
}
inline bool full_reset_supported_map(std::string_view map) noexcept{return map=="L_Game02"||map=="L_ReturnToHell_P";}
// The native Race menu hides Reset Game. Only the authoritative host may
// reveal it when the same full-reset handler can actually perform the action.
inline bool full_reset_race_button_allowed(int mode,bool host,bool active,bool resetting,
    bool reset_enabled,bool confirmed_hook,std::string_view map) noexcept {
    return mode==5&&host&&active&&!resetting&&reset_enabled&&confirmed_hook&&full_reset_supported_map(map);
}
// Only a verified binding on the actual Retry button may start full
// travel; the adjacent Back to menu button and local co-op remain vanilla.
inline bool full_reset_lava_retry_allowed(int mode,bool lava_dead,bool host,bool local_multiplayer,
    int preference,bool verified_retry_binding,std::string_view map) noexcept{
    return mode==2&&lava_dead&&host&&verified_retry_binding&&full_reset_supported_map(map)&&
        effective_full_reset_behavior(preference,local_multiplayer)!=full_reset_behavior::native;
}
// A newly replicated lobby may exist before its guest actors. Keep the
// previous choices until all associations are ready, without overriding a
// different valid character/outfit picked while waiting.
struct full_reset_selection {
    int character{},team{},gender{},head{},body{},hair{},chain{};
    bool operator==(const full_reset_selection&)const noexcept=default;
};
enum class full_reset_choice_action { wait, restore, preserve };
inline full_reset_choice_action choose_reset_selection(bool actor_ready,
        const full_reset_selection& initial,const full_reset_selection& current,
        int invalid_character=0) noexcept{
    if(!actor_ready)return full_reset_choice_action::wait;
    if(current.character>invalid_character&&current!=initial)return full_reset_choice_action::preserve;
    return full_reset_choice_action::restore;
}
struct full_reset_player_key {std::uint64_t steam=0;int player_id=-1;bool local_host=false;};
using full_reset_player_keys=std::array<full_reset_player_key,full_reset_max_players>;
using full_reset_matches=std::array<int,full_reset_max_players>;
// First prefer unique stable Steam identity. Local split-screen may share a
// Steam ID; use the engine's PlayerId for such players, never list position.
// Do not guess if anyone left, joined, or cannot be matched uniquely.
inline bool match_full_reset_players(const full_reset_player_keys& old_keys,std::size_t old_count,
    const full_reset_player_keys& new_keys,std::size_t new_count,full_reset_matches& result)noexcept{
    if(!old_count||old_count!=new_count||old_count>result.size())return false;
    result.fill(-1);std::array<bool,full_reset_max_players> used{};
    for(std::size_t i=0;i<old_count;++i){
        const auto old=old_keys[i];int index=-1,steam_matches=0,old_steam_matches=0;
        if(old.steam){
            for(std::size_t j=0;j<old_count;++j)if(old_keys[j].steam==old.steam)++old_steam_matches;
            for(std::size_t j=0;j<new_count;++j)if(new_keys[j].steam==old.steam){++steam_matches;index=static_cast<int>(j);}
        }
        if(!(old.steam&&steam_matches==1&&old_steam_matches==1)){
            // Only the authoritative local controller has a stable role across
            // an offline/seamless reload even when the transient PlayerId changes.
            // Never match a different valid Steam account by that role.
            if(old.local_host){
                index=-1;int hosts=0;
                for(std::size_t j=0;j<new_count;++j){
                    const auto k=new_keys[j];
                    if(k.local_host&&(!old.steam||!k.steam||old.steam==k.steam)){index=static_cast<int>(j);++hosts;}
                }
                if(hosts==1&&!used[static_cast<std::size_t>(index)]){
                    used[static_cast<std::size_t>(index)]=true;result[i]=index;continue;
                }
            }
            if(old.player_id<0)return false;index=-1;int matches=0;
            for(std::size_t j=0;j<new_count;++j){
                const auto k=new_keys[j];
                if(k.player_id==old.player_id&&(!old.steam||old.steam==k.steam)){index=static_cast<int>(j);++matches;}
            }
            if(matches!=1)return false;
        }
        if(index<0||used[static_cast<std::size_t>(index)])return false;
        used[static_cast<std::size_t>(index)]=true;result[i]=index;
    }
    return true;
}
}
