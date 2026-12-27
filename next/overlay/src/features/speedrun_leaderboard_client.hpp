#pragma once
#include "speedrun_leaderboard.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
namespace wouff::speedrun_leaderboard {
enum class view_state { loading, fresh, stale, unavailable, busy };
struct cached_view {
    view_state state=view_state::loading;
    std::shared_ptr<const board> data;
    failure last_error=failure::none;
    bool refreshing=false,manual_allowed=false;
    std::uint64_t age_seconds=0,last_success_unix=0;
};
struct cache_timing {
    std::chrono::milliseconds refresh=std::chrono::minutes(15);
    std::chrono::milliseconds manual_cooldown=std::chrono::minutes(1);
    std::chrono::milliseconds spacing=std::chrono::seconds(2);
    std::chrono::milliseconds rate_pause=std::chrono::minutes(1);
    std::chrono::milliseconds active_lifetime=std::chrono::seconds(10);
    std::chrono::milliseconds wake=std::chrono::seconds(1);
};
class cache_client {
    using clock=std::chrono::steady_clock;
    using time_point=clock::time_point;
public:
    using fetch_function=std::function<response(const std::string&,const std::atomic_bool&)>;
private:
    struct entry {
        std::shared_ptr<const board> data;
        time_point success{},access{},next_attempt{};
        std::uint64_t success_unix=0,sequence=0;
        failure error=failure::none;
        unsigned failures=0;
        bool queued=false,running=false,pinned=false;
    };
    static constexpr std::size_t cache_limit=20;
    fetch_function fetch_;
    cache_timing timing_;
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::map<filter,entry> entries_;
    std::atomic_bool stop_{false};
    std::thread worker_;
    std::uint64_t sequence_=0;
    time_point global_next_{};
    bool worker_failed_=false;
    bool outdated(const entry& e,time_point now)const noexcept{return !e.data||e.error!=failure::none||now-e.success>=timing_.refresh;}
    static bool is_default(filter f) noexcept{
        for(auto item:dashboard_filters)if(item==f)return true;
        return false;
    }
    void queue(entry& e,time_point now){
        if(!e.queued&&!e.running&&now>=e.next_attempt){e.queued=true;e.sequence=++sequence_;}
    }
    void run() noexcept{
        try{
            std::unique_lock lock(mutex_);
            while(!stop_.load(std::memory_order_acquire)){
                const auto now=clock::now();
                for(auto& [key,e]:entries_){
                    if(!e.pinned&&now-e.access>=timing_.active_lifetime){if(!e.running)e.queued=false;continue;}
                    if(outdated(e,now))queue(e,now);
                }
                auto selected=entries_.end();
                if(now>=global_next_){
                    for(auto it=entries_.begin();it!=entries_.end();++it){
                        const auto& candidate=it->second;if(!candidate.queued)continue;
                        if(selected==entries_.end()){selected=it;continue;}
                        const auto& current=selected->second;
                        // The latest selected detailed filter takes precedence over
                        // obsolete requests. Pinned WR rows use stable FIFO order.
                        if((!candidate.pinned&&current.pinned)||
                           (!candidate.pinned&&!current.pinned&&(candidate.access>current.access||(candidate.access==current.access&&candidate.sequence>current.sequence)))||
                           (candidate.pinned&&current.pinned&&candidate.sequence<current.sequence))selected=it;
                    }
                }
                if(selected==entries_.end()){
                    cv_.wait_for(lock,timing_.wake);continue;
                }
                const filter key=selected->first;
                selected->second.queued=false;selected->second.running=true;
                global_next_=now+timing_.spacing;
                lock.unlock();
                response reply;
                try{reply=fetch_(request_path(key),stop_);}catch(...){reply.error=failure::offline;}
                std::shared_ptr<const board> result;
                if(reply.error==failure::none){
                    auto parsed=parse_board(key,reply.body);
                    if(parsed)result=std::make_shared<const board>(std::move(*parsed));
                    else reply.error=reply.body.size()>response_limit?failure::oversized:failure::malformed;
                }
                // Never retain raw user profile metadata or response bodies.
                reply.body.clear();
                lock.lock();
                const auto done=clock::now();
                global_next_=std::max(global_next_,done+timing_.spacing);
                if(reply.error==failure::rate_limited)global_next_=std::max(global_next_,done+timing_.rate_pause);
                auto& e=entries_.at(key);e.running=false;
                if(result){
                    e.data=std::move(result);e.success=done;
                    const auto epoch=std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
                    e.success_unix=epoch>0?static_cast<std::uint64_t>(epoch):0;
                    e.error=failure::none;e.failures=0;e.next_attempt=done+timing_.manual_cooldown;
                }else{
                    e.error=reply.error==failure::none?failure::malformed:reply.error;
                    e.failures=std::min(e.failures+1,5u);
                    const auto backoff=std::min(timing_.refresh,timing_.manual_cooldown*(1u<<(e.failures-1)));
                    e.next_attempt=done+backoff;
                }
            }
        }catch(...){
            std::lock_guard lock(mutex_);worker_failed_=true;
            for(auto& [key,e]:entries_){e.queued=e.running=false;e.error=failure::offline;}
        }
    }
public:
    explicit cache_client(fetch_function fetch,cache_timing timing={}):fetch_(std::move(fetch)),timing_(timing){
        try{worker_=std::thread([this]{run();});}catch(...){worker_failed_=true;}
    }
    cache_client(const cache_client&)=delete;
    cache_client& operator=(const cache_client&)=delete;
    ~cache_client(){shutdown();}
    // Safe to call once per visible UI frame. Short lock and immutable shared
    // snapshot only; no HTTP, parse, file reads, waits, or joins on this path.
    cached_view view(filter f,bool manual=false) noexcept{
        try{
        if(!valid(f))return {view_state::unavailable,{},failure::malformed};
        std::lock_guard lock(mutex_);const auto now=clock::now();
        auto it=entries_.find(f);
        if(it==entries_.end()){
            if(entries_.size()>=cache_limit){
                auto victim=entries_.end();
                for(auto i=entries_.begin();i!=entries_.end();++i)
                    if(!i->second.pinned&&!i->second.running&&
                       (victim==entries_.end()||i->second.access<victim->second.access))victim=i;
                if(victim==entries_.end())return {view_state::busy,{},failure::none};
                entries_.erase(victim);
            }
            it=entries_.try_emplace(f).first;it->second.pinned=is_default(f);
        }
        auto& e=it->second;e.access=now;
        if(!worker_failed_&&!stop_.load()&&(manual||outdated(e,now))){
            const auto prior=e.queued;queue(e,now);if(!prior&&e.queued)cv_.notify_one();
        }
        cached_view out;out.data=e.data;out.last_error=worker_failed_?failure::offline:e.error;
        out.refreshing=e.queued||e.running;
        out.manual_allowed=!worker_failed_&&!stop_.load()&&!out.refreshing&&now>=e.next_attempt;
        if(e.data){
            const auto age=std::chrono::duration_cast<std::chrono::seconds>(now-e.success).count();
            out.age_seconds=age>0?static_cast<std::uint64_t>(age):0;out.last_success_unix=e.success_unix;
            out.state=outdated(e,now)||out.last_error!=failure::none?view_state::stale:view_state::fresh;
        }else out.state=out.last_error==failure::none?view_state::loading:view_state::unavailable;
        return out;
        }catch(...){return {view_state::unavailable,{},failure::offline};}
    }
    std::size_t cached_entries()const noexcept{try{std::lock_guard lock(mutex_);return entries_.size();}catch(...){return 0;}}
    void shutdown() noexcept{
        stop_.store(true,std::memory_order_release);cv_.notify_all();
        if(worker_.joinable())worker_.join();
    }
};
}
