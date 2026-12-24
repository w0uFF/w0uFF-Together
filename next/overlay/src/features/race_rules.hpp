#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>
namespace wouff {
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
}
