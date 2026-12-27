#pragma once
#include <nlohmann/json.hpp>
#include "wiki_link_policy.hpp"
#include <array>
#include <compare>
#include <cstdint>
#include <cmath>
#include <limits>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
namespace wouff::speedrun_leaderboard {
inline constexpr std::string_view game_id="46wrw771";
inline constexpr std::string_view host="www.speedrun.com";
inline constexpr std::string_view source_label="Source: speedrun.com (CC BY-NC 4.0)";
inline constexpr std::size_t response_limit=1024*1024;
enum class map_id : unsigned { hell, corporate };
enum class category : unsigned { any_restricted,any_no_bumper_buffers,any_no_major_glitches,any_no_major_skips,any_unrestricted,
    wings_restricted,wings_no_bumper_buffers,wings_no_major_glitches,wings_unrestricted };
enum class device : unsigned { main,controller };
enum class major : unsigned { current,v173,v174 };
struct filter {
    map_id map=map_id::hell;
    unsigned players=1;
    category mode=category::any_restricted;
    device input=device::main;
    major version=major::current;
    unsigned top=1; // 3 for dashboard, 50 for detail; 1 supported by fixtures/legacy callers
    auto operator<=>(const filter&)const=default;
};
struct category_info {std::string_view label,id,var,value;};
inline constexpr std::array<category_info,9> categories{{
    {"Any% - Restricted","q2563nyk","r8rrrvw8","q657gknl"},
    {"Any% - No Bumper Buffers","q2563nyk","r8rrrvw8","192rnj4q"},
    {"Any% - No Major Glitches","q2563nyk","r8rrrvw8","12vz762q"},
    {"Any% - No Major Skips","q2563nyk","r8rrrvw8","qj7dey0q"},
    {"Any% - Unrestricted","9kvzozjd","",""},
    {"Wings - Restricted","xk978m4d","2lgejjq8","qke48ydq"},
    {"Wings - No Bumper Buffers","xk978m4d","2lgejjq8","q75445v1"},
    {"Wings - No Major Glitches","xk978m4d","2lgejjq8","q754gmp1"},
    {"Wings - Unrestricted","7kjwg5nd","",""}
}};
inline constexpr std::array<std::string_view,2> map_names{"Hell To Heaven","The Corporate Ladder"};
inline constexpr std::array<std::string_view,2> map_values{"qj7kz5oq","q6564jol"};
inline constexpr std::array<std::string_view,4> team_names{"Solo","Duo","Trio","Squad"};
inline constexpr std::array<std::string_view,4> team_values{"qzn4yekq","lr3764wl","1dkdoggl","q8kzr86q"};
inline constexpr std::array<std::string_view,2> device_names{"Main","Controller"};
inline constexpr std::array<std::string_view,2> device_values{"qzn4y8kq","lr376vwl"};
inline constexpr std::array<std::string_view,3> version_names{"v1.7.3+","v1.7.3","v1.7.4"};
inline constexpr std::array<std::string_view,3> version_values{"qke8609q","q75gzdn1","1gngom6l"};
inline constexpr std::array<filter,4> dashboard_filters{{
    {map_id::hell,1,category::any_restricted,device::main,major::current,3},
    {map_id::hell,2,category::any_restricted,device::main,major::current,3},
    {map_id::corporate,1,category::any_restricted,device::main,major::current,3},
    {map_id::corporate,2,category::any_restricted,device::main,major::current,3}
}};
inline constexpr bool valid(filter f) noexcept{
    return static_cast<unsigned>(f.map)<map_values.size()&&f.players>=1&&f.players<=4&&
        static_cast<unsigned>(f.mode)<categories.size()&&static_cast<unsigned>(f.input)<device_values.size()&&
        static_cast<unsigned>(f.version)<version_values.size()&&(f.top==1||f.top==3||f.top==50);
}
using variable_set=std::map<std::string,std::string,std::less<>>;
inline variable_set variables(filter f){
    if(!valid(f))throw std::invalid_argument("invalid leaderboard filter");
    const auto& c=categories[static_cast<unsigned>(f.mode)];
    variable_set v{{"68k3mr4n",std::string(map_values[static_cast<unsigned>(f.map)])},{"9l7yyj9l",std::string(team_values[f.players-1])},
        {"38d99rxl",std::string(device_values[static_cast<unsigned>(f.input)])},{"jlzpp4xn",std::string(version_values[static_cast<unsigned>(f.version)])}};
    if(!c.var.empty())v.emplace(c.var,c.value);
    return v;
}
inline std::string request_path(filter f){
    if(!valid(f))return {};
    std::string out="/api/v1/leaderboards/"+std::string(game_id)+"/category/"+std::string(categories[static_cast<unsigned>(f.mode)].id)+
        "?top="+std::to_string(f.top)+"&embed=players&timing=ingame";
    for(const auto& [key,value]:variables(f))out+="&var-"+key+"="+value;
    return out;
}
inline bool valid_id(std::string_view s) noexcept{
    if(s.size()!=8)return false;
    for(char ch:s)if(!((ch>='a'&&ch<='z')||(ch>='0'&&ch<='9')))return false;
    return true;
}
inline bool valid_name(std::string_view s) noexcept{
    if(s.empty()||s.size()>128)return false;
    bool visible=false;
    for(unsigned char c:s){if(c<0x20||c==0x7f)return false;if(c!=' ')visible=true;}
    // Bidi control/override characters make names visually impersonate labels.
    if(s.find("\xE2\x80\xAA")!=std::string_view::npos||s.find("\xE2\x80\xAB")!=std::string_view::npos||
       s.find("\xE2\x80\xAC")!=std::string_view::npos||s.find("\xE2\x80\xAD")!=std::string_view::npos||
       s.find("\xE2\x80\xAE")!=std::string_view::npos||s.find("\xE2\x81\xA6")!=std::string_view::npos||
       s.find("\xE2\x81\xA7")!=std::string_view::npos||s.find("\xE2\x81\xA8")!=std::string_view::npos||
       s.find("\xE2\x81\xA9")!=std::string_view::npos)return false;
    return visible;
}
inline bool valid_board_link(std::string_view s) noexcept{
    constexpr std::string_view prefix="https://www.speedrun.com/Chained_Together?";
    if(!s.starts_with(prefix)||s.size()>1024)return false;
    for(unsigned char ch:s)if(ch<0x21||ch>0x7e||ch=='"'||ch=='<'||ch=='>'||ch=='\\'||ch=='#')return false;
    return true;
}
inline std::string run_link(std::string_view id){return valid_id(id)?"https://www.speedrun.com/Chained_Together/runs/"+std::string(id):std::string{};}
// Only canonical video routes on exact provider hosts are launchable. No
// credentials, ports, percent escapes, arbitrary redirect paths or raw shell
// strings. Strip tracking parameters; preserve only validated media position.
inline bool video_token(std::string_view s,std::size_t min,std::size_t max,bool digits=false) noexcept{
    if(s.size()<min||s.size()>max)return false;
    for(char ch:s)if(!((ch>='0'&&ch<='9')||(!digits&&((ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')||ch=='-'||ch=='_'))))return false;
    return true;
}
inline bool video_timestamp(std::string_view s) noexcept{
    if(s.empty()||s.size()>20)return false;
    bool digit=false,any=false;
    for(char ch:s){
        if(ch>='0'&&ch<='9'){digit=true;any=true;}
        else if(ch=='h'||ch=='m'||ch=='s'){if(!digit)return false;digit=false;}
        else return false;
    }
    return any;
}
inline std::optional<std::string_view> video_query(std::string_view query,std::string_view key,bool& ambiguous) noexcept{
    std::optional<std::string_view> result;
    while(!query.empty()){
        const auto sep=query.find('&');const auto item=query.substr(0,sep);
        const auto eq=item.find('=');
        if(item.substr(0,eq)==key){
            if(result||eq==std::string_view::npos){ambiguous=true;return {};}
            result=item.substr(eq+1);
        }
        if(sep==std::string_view::npos)break;
        query.remove_prefix(sep+1);
    }
    return result;
}
inline std::string canonical_video_url(std::string_view uri){
    constexpr std::string_view scheme="https://";
    if(!uri.starts_with(scheme)||uri.size()>2048)return {};
    for(unsigned char ch:uri){
        // No Unicode, whitespace, percent-encoded controls/host delimiters,
        // backslash, quotes or shell metacharacters. URL separators are
        // parsed below; the returned URL is constructed, never copied raw.
        if(!((ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')||(ch>='0'&&ch<='9')||
             ch=='-'||ch=='_'||ch=='.'||ch=='~'||ch==':'||ch=='/'||ch=='?'||ch=='&'||ch=='='||ch=='+'||ch=='#'))return {};
    }
    uri.remove_prefix(scheme.size());const auto slash=uri.find('/');
    if(slash==std::string_view::npos)return {};
    const auto authority=uri.substr(0,slash);uri.remove_prefix(slash);
    // Exact ASCII hosts only (not suffix matches).
    const auto hash=uri.find('#');
    const auto fragment=hash==std::string_view::npos?std::string_view{}:uri.substr(hash+1);
    uri=uri.substr(0,hash);
    const auto q=uri.find('?');const auto query=q==std::string_view::npos?std::string_view{}:uri.substr(q+1);
    const auto path=uri.substr(0,q);
    bool ambiguous=false;
    auto time=video_query(query,"t",ambiguous);
    if(!time)time=video_query(query,"start",ambiguous);
    if(!time&&fragment.starts_with("t="))time=fragment.substr(2);
    if(ambiguous||(time&&!video_timestamp(*time)))return {};
    std::string out;
    const bool yt=authority=="youtube.com"||authority=="www.youtube.com"||authority=="m.youtube.com";
    if(yt||authority=="youtu.be"){
        std::string_view id;
        if(authority=="youtu.be")id=path.substr(1);
        else if(path=="/watch"){
            const auto v=video_query(query,"v",ambiguous);
            if(!v||ambiguous)return {};
            id=*v;
        }else if(path.starts_with("/shorts/"))id=path.substr(8);
        else if(path.starts_with("/live/"))id=path.substr(6);
        else if(path.starts_with("/embed/"))id=path.substr(7);
        else return {};
        if(!video_token(id,11,11))return {};
        out="https://www.youtube.com/watch?v="+std::string(id);
        if(time)out+="&t="+std::string(*time);
    }else if(authority=="twitch.tv"||authority=="www.twitch.tv"){
        if(path.starts_with("/videos/")){
            const auto id=path.substr(8);if(!video_token(id,1,20,true))return {};
            out="https://www.twitch.tv/videos/"+std::string(id);
            if(time)out+="?t="+std::string(*time);
        }else{
            const auto clip=path.find("/clip/",1);
            if(clip==std::string_view::npos||!video_token(path.substr(1,clip-1),1,64)||!video_token(path.substr(clip+6),1,128))return {};
            out="https://clips.twitch.tv/"+std::string(path.substr(clip+6));
        }
    }else if(authority=="clips.twitch.tv"){
        const auto id=path.substr(1);if(!video_token(id,1,128))return {};
        out="https://clips.twitch.tv/"+std::string(id);
    }else if(authority=="vimeo.com"||authority=="www.vimeo.com"||authority=="player.vimeo.com"){
        if(authority=="player.vimeo.com"&&!path.starts_with("/video/"))return {};
        auto tail=authority=="player.vimeo.com"?path.substr(7):path.substr(1);
        const auto split=tail.find('/');const auto id=tail.substr(0,split);
        if(!video_token(id,1,20,true))return {};
        auto private_hash=video_query(query,"h",ambiguous);
        if(split!=std::string_view::npos){if(private_hash)return {};private_hash=tail.substr(split+1);}
        if(ambiguous||(private_hash&&!video_token(*private_hash,6,64)))return {};
        out="https://vimeo.com/"+std::string(id);
        if(private_hash)out+="/"+std::string(*private_hash);
        if(time)out+="#t="+std::string(*time);
    }
    return out;
}
inline std::string first_video_url(const nlohmann::json& run){
    const auto videos=run.find("videos");
    if(videos==run.end()||!videos->is_object())return {};
    const auto links=videos->find("links");
    if(links==videos->end()||!links->is_array())return {};
    // Malformed optional evidence never invalidates a verified ranking.
    std::size_t count=0;
    for(const auto& item:*links){
        if(++count>32)break;
        if(!item.is_object())continue;
        const auto uri=item.find("uri");
        if(uri==item.end()||!uri->is_string())continue;
        auto url=canonical_video_url(uri->get_ref<const std::string&>());
        if(!url.empty())return url;
    }
    return {};
}
struct record {
    unsigned rank{};
    std::string run_id;
    std::vector<std::string> names;
    std::uint64_t igt_ms{};
    std::string date;
    std::string video_url; // canonical, allowlisted evidence URL; empty = official run page.
};
struct run_destination {std::string url;bool video=false;};
inline run_destination destination_for(const record& row){
    if(!valid_id(row.run_id))return {};
    auto video=canonical_video_url(row.video_url);
    if(!video.empty())return {std::move(video),true};
    return {run_link(row.run_id),false};
}
template<class RequestSteam,class RequestBrowser>
inline wouff::wiki_open_result request_run_destination(const record& row,wouff::external_link_preference preference,RequestSteam steam,RequestBrowser browser){
    const auto target=destination_for(row);
    if(target.url.empty())return wouff::wiki_open_result::failed;
    // Canonical destinations are entirely ASCII. Pass URL as a single string,
    // never through a command interpreter or concatenated shell arguments.
    const std::wstring wide(target.url.begin(),target.url.end());
    return wouff::request_external_link(preference,[&]{return steam(target.url.c_str());},[&]{return browser(wide.c_str());});
}
struct board {
    filter selection;
    std::string official_url;
    std::vector<record> records;
};
enum class failure { none, offline, timeout, rate_limited, unexpected_http, oversized, malformed, cancelled };
struct response {failure error=failure::offline;std::string body;};
inline bool json_equals_string(const nlohmann::json& j,std::string_view expected){return j.is_string()&&j.get_ref<const std::string&>()==expected;}
inline bool matches_values(const nlohmann::json& j,const variable_set& expected,bool exact){
    if(!j.is_object()||(exact&&j.size()!=expected.size()))return false;
    for(const auto& [k,v]:expected){const auto it=j.find(k);if(it==j.end()||!it->is_string()||it->get_ref<const std::string&>()!=v)return false;}
    return true;
}
inline bool date_valid(std::string_view d) noexcept{
    if(d.size()!=10||d[4]!='-'||d[7]!='-')return false;
    for(std::size_t i=0;i<d.size();++i)if(i!=4&&i!=7&&(d[i]<'0'||d[i]>'9'))return false;
    return true;
}
inline std::optional<board> parse_board(filter f,std::string_view body) noexcept{
    using json=nlohmann::json;
    try{
        if(!valid(f)||body.empty()||body.size()>response_limit)return {};
        bool excessive_depth=false;
        const auto depth_check=[&](int depth,json::parse_event_t,json&){if(depth>32){excessive_depth=true;throw std::runtime_error("depth");}return true;};
        const auto doc=json::parse(body.begin(),body.end(),depth_check,false);
        if(excessive_depth||doc.is_discarded())return {};
        const auto& d=doc.at("data");const auto expected=variables(f);
        const auto& cat=categories[static_cast<unsigned>(f.mode)];
        if(!json_equals_string(d.at("game"),game_id)||!json_equals_string(d.at("category"),cat.id)||!d.at("level").is_null()||
           d.at("timing")!="ingame"||!matches_values(d.at("values"),expected,true))return {};
        board out{f,d.at("weblink").get<std::string>(),{}};
        if(!valid_board_link(out.official_url))return {};
        const auto& runs=d.at("runs");const auto& players=d.at("players").at("data");
        if(!runs.is_array()||runs.size()>120||!players.is_array()||players.size()>480)return {};
        std::map<std::string,std::string,std::less<>> names;
        for(const auto& user:players){
            if(user.at("rel")!="user")continue; // guest name is supplied directly in a run
            auto id=user.at("id").get<std::string>();auto name=user.at("names").at("international").get<std::string>();
            if(!valid_id(id)||!valid_name(name))return {};
            const auto prior=names.find(id);if(prior!=names.end()&&prior->second!=name)return {};
            names.emplace(std::move(id),std::move(name));
        }
        unsigned previous=0;std::uint64_t prior_ms=0;
        for(const auto& item:runs){
            const auto& place=item.at("place");if(!place.is_number_unsigned()&&!place.is_number_integer())return {};
            const auto rank=place.get<std::int64_t>();if(rank<1||rank>f.top||rank<previous||(!previous&&rank!=1))return {};
            const auto& r=item.at("run");
            if(!json_equals_string(r.at("game"),game_id)||!json_equals_string(r.at("category"),cat.id)||!r.at("level").is_null()||
               r.at("status").at("status")!="verified"||!matches_values(r.at("values"),expected,false))return {};
            record row;row.rank=static_cast<unsigned>(rank);row.run_id=r.at("id").get<std::string>();
            if(!valid_id(row.run_id))return {};
            row.video_url=first_video_url(r);
            if(!r.at("times").at("ingame").is_string()||!r.at("times").at("ingame_t").is_number())return {};
            const double seconds=r.at("times").at("ingame_t").get<double>();
            if(!std::isfinite(seconds)||seconds<=0||seconds>31536000.)return {};
            row.igt_ms=static_cast<std::uint64_t>(std::llround(seconds*1000.));
            if(!row.igt_ms||row.igt_ms<prior_ms||(rank==previous&&row.igt_ms!=prior_ms))return {};
            if(r.at("date").is_string()){row.date=r.at("date").get<std::string>();if(!date_valid(row.date))return {};}
            else if(!r.at("date").is_null())return {};
            const auto& participants=r.at("players");if(!participants.is_array()||participants.size()!=f.players)return {};
            for(const auto& player:participants){
                auto rel=player.at("rel").get<std::string>();
                if(rel=="user"){
                    const auto id=player.at("id").get<std::string>();const auto found=names.find(id);
                    if(found==names.end())return {};
                    row.names.push_back(found->second);
                }else if(rel=="guest"){
                    auto name=player.at("name").get<std::string>();if(!valid_name(name))return {};row.names.push_back(std::move(name));
                }else return {};
            }
            previous=row.rank;prior_ms=row.igt_ms;out.records.push_back(std::move(row));
        }
        return out; // exact successful empty board is distinct from failure
    }catch(...){return {};}
}
}
