#include "features/speedrun_leaderboard_client.hpp"
#include "features/speedrun_leaderboard_ui_model.hpp"
#ifdef _WIN32
#include "gui/speedrun_leaderboard_winhttp.hpp"
#endif
#include <cassert>
#include <iostream>
using namespace wouff::speedrun_leaderboard;
using nlohmann::json;
using namespace std::chrono_literals;
json fixture(filter f,bool empty=false){
    const auto& c=categories[static_cast<unsigned>(f.mode)];
    json vals=variables(f);
    json d={{"game",game_id},{"category",c.id},{"level",nullptr},{"timing","ingame"},{"values",vals},
        {"weblink","https://www.speedrun.com/Chained_Together?h=fixture"},{"runs",json::array()},{"players",{{"data",json::array()}}}};
    if(!empty){
        json players=json::array();
        for(unsigned i=0;i<f.players;++i){
            const auto id=std::string("user000")+std::to_string(i);
            players.push_back({{"rel","user"},{"id",id}});
            d["players"]["data"].push_back({{"rel","user"},{"id",id},{"names",{{"international","Fixture Player "+std::to_string(i+1)}}}});
        }
        auto run_vals=vals;run_vals["5lyvvkjl"]="1dkdo9gl";
        json run={{"id","run00001"},{"game",game_id},{"category",c.id},{"level",nullptr},{"values",run_vals},
            {"status",{{"status","verified"}}},{"times",{{"ingame","PT42M1.25S"},{"ingame_t",2521.25}}},
            {"players",players},{"date","2026-01-01"}};
        d["runs"].push_back({{"place",1},{"run",run}});
    }
    return {{"data",d}};
}
template<class Pred> cached_view wait_view(cache_client& c,filter f,Pred pred){
    const auto deadline=std::chrono::steady_clock::now()+3s;
    do{
        auto v=c.view(f);if(pred(v))return v;
        std::this_thread::sleep_for(2ms);
    }while(std::chrono::steady_clock::now()<deadline);
    assert(false&&"cache state did not arrive");return {};
}
int main(int argc,char** argv){
    {
        const auto solo=dashboard_filters[0],duo=dashboard_filters[1];
        assert(dashboard_filters[2].map==map_id::corporate&&dashboard_filters[2].players==1);
        assert(dashboard_filters[3].map==map_id::corporate&&dashboard_filters[3].players==2);
        cached_view loading;auto sum=summarize_wr(loading,duo);
        assert(sum.state==ui_board_state::loading&&sum.names[0]=="Loading..."&&sum.names[1]=="-");
        cached_view error{view_state::unavailable,{},failure::timeout};
        assert(summarize_wr(error,duo).names[0]=="Unavailable");
        auto empty=std::make_shared<const board>(board{duo,"https://www.speedrun.com/Chained_Together?h=fixture",{}});
        cached_view v{view_state::fresh,empty};
        assert(summarize_wr(v,duo).names[0]=="No verified run yet");
        v.state=view_state::stale;assert(summarize_wr(v,duo).names[0]=="Cached: no verified runs");
        assert(presentation_state(v,solo)==ui_board_state::unavailable);
        auto records=std::make_shared<const board>(board{duo,"https://www.speedrun.com/Chained_Together?h=fixture",
            {{1,"run00001",{"Runner A","Runner B"},2521250,"2026-01-01"},
             {1,"run00002",{"Other A","Other B"},2521250,"2026-01-02"}}});
        v={view_state::fresh,records};
        sum=summarize_wr(v,duo);
        assert(sum.names[0]=="Runner A"&&sum.names[1]=="Runner B"&&sum.time=="42:01.250"&&sum.ties==1);
        assert(igt_text(3661001)=="1:01:01.001");
        v.state=view_state::stale;v.age_seconds=900;v.refreshing=true;
        assert(board_status(v,duo)=="Cached (15 min old) - refreshing");
        assert(summarize_wr(v,duo).names[0]=="Runner A");
        const auto bytes=[](std::string_view input){return static_cast<float>(input.size());};
        const std::string utf8="ABC\xC3\xA9XYZ";
        assert(fit_compact_text(utf8,8,bytes)==utf8);
        assert(fit_compact_text(utf8,7,bytes)=="ABC...");
        assert(fit_compact_text("Long runner name",7,bytes)=="Long...");
    }
#ifdef _WIN32
    if(argc==2&&std::string_view(argv[1])=="--live"){
        std::atomic_bool stop{false};
        const auto f=dashboard_filters[0];
        auto response=fetch_winhttp(request_path(f),stop);
        if(response.error!=failure::none){std::cerr<<"LIVE_TRANSPORT_UNAVAILABLE "<<static_cast<int>(response.error)<<"\n";return 2;}
        const auto b=parse_board(f,response.body);
        if(!b){std::cerr<<"LIVE_PARSE_REJECTED\n";return 3;}
        std::cout<<"LIVE_TRANSPORT_PASS "<<b->records.size()<<" verified ranks\n";return 0;
    }
    std::atomic_bool cancel{true};
    assert(fetch_winhttp(request_path(dashboard_filters[0]),cancel).error==failure::cancelled);
    cancel.store(false);
    assert(fetch_winhttp("https://example.com/",cancel).error==failure::malformed);
#else
    (void)argc;(void)argv;
#endif
    const auto f=dashboard_filters[1];
    const auto path=request_path(f);
    assert(path.starts_with("/api/v1/leaderboards/46wrw771/category/q2563nyk?"));
    for(auto fragment:{"top=1","embed=players","timing=ingame","var-68k3mr4n=qj7kz5oq","var-9l7yyj9l=lr3764wl","var-r8rrrvw8=q657gknl","var-38d99rxl=qzn4y8kq","var-jlzpp4xn=qke8609q"})assert(path.find(fragment)!=std::string::npos);
    filter invalid=f;invalid.players=0;assert(request_path(invalid).empty());
    auto good=fixture(f);auto parsed=parse_board(f,good.dump());assert(parsed&&parsed->records.size()==1);
    assert(parsed->records[0].names.size()==2&&parsed->records[0].names[1]=="Fixture Player 2"&&parsed->records[0].igt_ms==2521250);
    assert(run_link("run00001")=="https://www.speedrun.com/Chained_Together/runs/run00001");
    assert(run_link("../bad").empty());
    auto empty=fixture(f,true);parsed=parse_board(f,empty.dump());assert(parsed&&parsed->records.empty());
    auto reject=[&](json j){assert(!parse_board(f,j.dump()));};
    auto bad=good;bad["data"]["values"]["68k3mr4n"]="q6564jol";reject(bad);
    bad=good;bad["data"]["values"]["unexpected"]="invalid";reject(bad);
    bad=good;bad["data"]["game"]="other";reject(bad);
    bad=good;bad["data"]["timing"]="realtime";reject(bad);
    bad=good;bad["data"]["runs"][0]["run"]["status"]["status"]="new";reject(bad);
    bad=good;bad["data"]["runs"][0]["run"]["values"]["9l7yyj9l"]="qzn4yekq";reject(bad);
    bad=good;bad["data"]["runs"][0]["run"]["players"].erase(1);reject(bad);
    bad=good;bad["data"]["players"]["data"].erase(1);reject(bad);
    bad=good;bad["data"]["players"]["data"][0]["names"]["international"]="bad\nname";reject(bad);
    bad=good;bad["data"]["runs"][0]["run"]["times"]["ingame_t"]=-1;reject(bad);
    bad=good;bad["data"]["weblink"]="https://example.com/Chained_Together";reject(bad);
    bad=good;bad["data"]["runs"][0]["place"]=2;reject(bad);
    assert(!parse_board(f,"{invalid json"));
    assert(!parse_board(f,std::string(response_limit+1,' ')));
    assert(!parse_board(f,std::string(40,'[')+std::string(40,']')));
    filter other=f;other.mode=category::wings_unrestricted;
    assert(request_path(other).find("category/7kjwg5nd")!=std::string::npos);
    assert(variables(other).size()==4);
    assert(parse_board(other,fixture(other).dump()));
    std::cout<<"PARSE_FIXTURE_PASS\n";
    std::atomic<unsigned> calls{0};std::atomic<int> stage{0};
    const auto caller=std::this_thread::get_id();
    cache_timing timing;timing.refresh=1s;timing.manual_cooldown=30ms;timing.spacing=5ms;timing.rate_pause=100ms;timing.wake=2ms;
    cache_client cache([&](const std::string& p,const std::atomic_bool& stop){
        assert(std::this_thread::get_id()!=caller&&p==path);
        ++calls;std::this_thread::sleep_for(12ms);
        if(stop.load())return response{failure::cancelled,{}};
        if(stage.load()==1)return response{failure::rate_limited,{}};
        if(stage.load()==2)return response{failure::none,empty.dump()};
        return response{failure::none,good.dump()};
    },timing);
    auto first=cache.view(f);assert(!first.data&&first.refreshing);
    for(int i=0;i<20;++i)cache.view(f);
    auto fresh=wait_view(cache,f,[](const cached_view& v){return v.state==view_state::fresh;});
    assert(calls==1&&fresh.data&&fresh.last_success_unix>0&&!fresh.manual_allowed);
    stage.store(1);
    std::this_thread::sleep_for(35ms);
    cache.view(f,true);
    auto stale=wait_view(cache,f,[](const cached_view& v){return v.last_error==failure::rate_limited;});
    assert(stale.state==view_state::stale&&stale.data&&stale.data->records.size()==1&&calls==2);
    stage.store(2);
    std::this_thread::sleep_for(50ms);cache.view(f,true);assert(calls==2);
    auto recovered=wait_view(cache,f,[](const cached_view& v){return v.state==view_state::fresh&&v.data&&v.data->records.empty();});
    assert(calls==3&&recovered.last_error==failure::none);
    cache.shutdown();
    cache_client offline([](const std::string&,const std::atomic_bool&){return response{failure::offline,{}};},timing);
    auto absent=wait_view(offline,f,[](const cached_view& v){return v.state==view_state::unavailable;});
    assert(!absent.data&&absent.last_error==failure::offline);
    offline.shutdown();
    // Default dashboard keys refresh in the background without any more views.
    cache_timing rapid=timing;rapid.refresh=50ms;rapid.manual_cooldown=10ms;
    std::atomic<unsigned> periodic{0};
    cache_client automatic([&](const std::string&,const std::atomic_bool&){++periodic;return response{failure::none,good.dump()};},rapid);
    automatic.view(f);
    const auto refresh_deadline=std::chrono::steady_clock::now()+2s;
    while(periodic.load()<2&&std::chrono::steady_clock::now()<refresh_deadline)std::this_thread::sleep_for(2ms);
    assert(periodic.load()>=2);automatic.shutdown();
    // Twenty entries maximum even if the user rapidly changes filters while
    // a request is stalled. Shutdown must wake and join the stopped worker.
    std::atomic_bool entered{false};
    cache_client bounded([&](const std::string&,const std::atomic_bool& stop){
        entered.store(true);
        while(!stop.load())std::this_thread::sleep_for(2ms);
        return response{failure::cancelled,{}};
    },timing);
    unsigned busy=0;
    for(unsigned mode=0;mode<9;++mode)for(unsigned team=1;team<=4;++team){
        filter q;q.mode=static_cast<category>(mode);q.players=team;q.top=50;
        if(bounded.view(q).state==view_state::busy)++busy;
    }
    assert(busy==0&&bounded.cached_entries()==20); // old queued filters evicted, newest never waits for space
    const auto entered_deadline=std::chrono::steady_clock::now()+1s;
    while(!entered.load()&&std::chrono::steady_clock::now()<entered_deadline)std::this_thread::sleep_for(2ms);
    assert(entered.load());
    const auto shutdown_start=std::chrono::steady_clock::now();bounded.shutdown();
    assert(std::chrono::steady_clock::now()-shutdown_start<250ms);
    std::mutex path_mutex;std::vector<std::string> requested_paths;std::atomic_bool unblock{false};
    cache_client priority([&](const std::string& p,const std::atomic_bool& stop){
        bool first=false;{std::lock_guard lock(path_mutex);first=requested_paths.empty();requested_paths.push_back(p);}
        if(first)while(!unblock.load()&&!stop.load())std::this_thread::sleep_for(2ms);
        return response{failure::offline,{}};
    },timing);
    filter a=f;a.top=50;filter b=a;b.map=map_id::corporate;filter newest=b;newest.players=3;
    priority.view(a);
    const auto first_deadline=std::chrono::steady_clock::now()+1s;
    for(;;){bool started;{std::lock_guard lock(path_mutex);started=!requested_paths.empty();}if(started)break;assert(std::chrono::steady_clock::now()<first_deadline);std::this_thread::sleep_for(2ms);}
    priority.view(b);priority.view(newest);unblock.store(true);
    const auto priority_deadline=std::chrono::steady_clock::now()+1s;
    for(;;){bool second;{std::lock_guard lock(path_mutex);second=requested_paths.size()>=2;if(second)assert(requested_paths[1]==request_path(newest));}if(second)break;assert(std::chrono::steady_clock::now()<priority_deadline);std::this_thread::sleep_for(2ms);}
    priority.shutdown();
    std::cout<<"CACHE_FIXTURE_PASS\n";
}
