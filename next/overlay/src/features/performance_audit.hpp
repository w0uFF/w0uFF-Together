#pragma once
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <algorithm>
namespace wouff {
enum class audit_stage : unsigned {
    session, input, reset, training, chain_race, discord, ghost_capture,
    ghost_visuals, timer, actor_debug, publish_snapshot, render_maintenance,
    hud, present_interval, game_total, overlay_total, count
};
inline constexpr std::array<const char*,static_cast<unsigned>(audit_stage::count)> audit_stage_names={
    "World/session","Input overlay","Native reset/rescue","Training/Fly/TP",
    "Chain/Race diagnostics","Discord","Ghost capture","Ghost native visuals",
    "Timer/splits/assists","Actor debug","Snapshot publish","Render maintenance","HUD/ghost draw",
    "Present interval","Total game snapshot","Total overlay CPU"
};
struct audit_stage_sample {std::uint64_t calls=0,total_us=0,peak_us=0;};
class performance_audit {
    struct counters {
        std::atomic_uint64_t calls{0},total_us{0},peak_us{0};
    };
    std::array<std::array<counters,static_cast<unsigned>(audit_stage::count)>,2> rows_{};
    std::atomic_uint64_t generation_{0},start_ms_{0},deadline_ms_{0};
    std::atomic_bool enabled_{false},collecting_{false};
public:
    bool begin(std::uint64_t now_ms,std::uint64_t duration_ms=10000,std::uint64_t delay_ms=2000)noexcept{
        if(enabled_.load(std::memory_order_acquire))return false;
        const auto next=generation_.load(std::memory_order_relaxed)+1;
        for(auto& row:rows_[next%2]){row.calls.store(0);row.total_us.store(0);row.peak_us.store(0);}
        collecting_.store(false,std::memory_order_relaxed);
        start_ms_.store(now_ms+delay_ms,std::memory_order_release);
        deadline_ms_.store(now_ms+delay_ms+duration_ms,std::memory_order_release);
        generation_.store(next,std::memory_order_release);
        enabled_.store(true,std::memory_order_release);
        return true;
    }
    bool running()const noexcept{return enabled_.load(std::memory_order_relaxed);}
    bool collecting()const noexcept{return collecting_.load(std::memory_order_relaxed);}
    std::uint64_t generation()const noexcept{return generation_.load(std::memory_order_acquire);}
    void poll(std::uint64_t now_ms)noexcept{
        if(!running())return;
        if(now_ms>=deadline_ms_.load(std::memory_order_acquire)){
            collecting_.store(false,std::memory_order_release);
            enabled_.store(false,std::memory_order_release);
        }else if(!collecting()&&now_ms>=start_ms_.load(std::memory_order_acquire)){
            collecting_.store(true,std::memory_order_release);
        }
    }
    void record(audit_stage stage,std::uint64_t generation,std::uint64_t elapsed_us)noexcept{
        if(!generation||generation!=generation_.load(std::memory_order_acquire))return;
        auto& row=rows_[generation%2][static_cast<unsigned>(stage)];
        row.calls.fetch_add(1,std::memory_order_relaxed);
        row.total_us.fetch_add(elapsed_us,std::memory_order_relaxed);
        auto peak=row.peak_us.load(std::memory_order_relaxed);
        while(peak<elapsed_us&&!row.peak_us.compare_exchange_weak(peak,elapsed_us,std::memory_order_relaxed)){}
    }
    audit_stage_sample get(audit_stage stage) const noexcept {
        const auto& row=rows_[generation()%2][static_cast<unsigned>(stage)];
        return {row.calls.load(std::memory_order_relaxed),row.total_us.load(std::memory_order_relaxed),row.peak_us.load(std::memory_order_relaxed)};
    }
};
inline performance_audit perf_audit;
class audit_scope {
    using clock=std::chrono::steady_clock;
    audit_stage stage_;
    std::uint64_t generation_=0;
    clock::time_point start_{};
public:
    explicit audit_scope(audit_stage stage)noexcept:stage_(stage){
        if(perf_audit.collecting()){generation_=perf_audit.generation();start_=clock::now();}
    }
    void finish()noexcept {
        if(!generation_)return;
        const auto elapsed=std::chrono::duration_cast<std::chrono::microseconds>(clock::now()-start_).count();
        perf_audit.record(stage_,generation_,elapsed>0?static_cast<std::uint64_t>(elapsed):0);
        generation_=0;
    }
    ~audit_scope(){finish();}
    audit_scope(const audit_scope&)=delete;
};
}
