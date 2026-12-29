#pragma once
#include "performance_audit.hpp"
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <limits>
#include <algorithm>
namespace wouff {
struct perf_metrics {
    std::atomic_uint count{0};
    std::atomic_uint64_t mean_us{0},p95_us{0},p99_us{0},max_us{0};
};
inline perf_metrics present_perf,overlay_perf,snapshot_perf;
inline std::atomic_uint64_t stale_snapshot_reads{0},busy_overlay_frames{0},empty_overlay_frames{0},nested_present_calls{0};
class perf_window {
    // 0.1 ms buckets, overflow retained in the maximum. No allocations or sorting.
    std::array<unsigned,1024> histogram_{};
    uint64_t sum_=0,peak_=0;
    unsigned count_=0;
public:
    bool record(uint64_t us,perf_metrics& out,unsigned window=144) noexcept {
        sum_+=us;peak_=std::max(peak_,us);
        const auto bucket=static_cast<size_t>(std::min<uint64_t>(histogram_.size()-1,us/100));
        ++histogram_[bucket];++count_;
        if(count_<window)return false;
        const auto percentile=[&](unsigned percent){
            const unsigned rank=(count_*percent+99)/100;unsigned seen=0;
            for(size_t i=0;i<histogram_.size();++i){seen+=histogram_[i];if(seen>=rank)return static_cast<uint64_t>(i==histogram_.size()-1?peak_:(i+1)*100);}
            return peak_;
        };
        out.mean_us.store(sum_/count_,std::memory_order_relaxed);
        out.p95_us.store(percentile(95),std::memory_order_relaxed);
        out.p99_us.store(percentile(99),std::memory_order_relaxed);
        out.max_us.store(peak_,std::memory_order_relaxed);
        out.count.store(count_,std::memory_order_release);
        histogram_.fill(0);count_=0;sum_=peak_=0;return true;
    }
};
using perf_clock=std::chrono::steady_clock;
inline uint64_t perf_elapsed(perf_clock::time_point start,perf_clock::time_point end)noexcept{
    if(end<start)return 0;
    return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(end-start).count());
}
inline void record_present_interval()noexcept{
    static thread_local perf_window w;static thread_local perf_clock::time_point previous{};
    const auto now=perf_clock::now();
    if(previous.time_since_epoch().count()!=0){
        const auto us=perf_elapsed(previous,now);w.record(us,present_perf);
        if(perf_audit.collecting())perf_audit.record(audit_stage::present_interval,perf_audit.generation(),us);
    }
    previous=now;
}
inline void record_overlay_cpu(perf_clock::time_point start)noexcept{
    static thread_local perf_window w;const auto us=perf_elapsed(start,perf_clock::now());w.record(us,overlay_perf);
    if(perf_audit.collecting())perf_audit.record(audit_stage::overlay_total,perf_audit.generation(),us);
}
inline void record_snapshot_cpu(perf_clock::time_point start)noexcept{
    static thread_local perf_window w;const auto us=perf_elapsed(start,perf_clock::now());w.record(us,snapshot_perf);
    if(perf_audit.collecting())perf_audit.record(audit_stage::game_total,perf_audit.generation(),us);
}
inline bool overlay_slot_ready(uint64_t completed,uint64_t last_submission)noexcept{
    return completed!=std::numeric_limits<uint64_t>::max()&&completed>=last_submission;
}
class present_scope {
    bool& state_;bool owner_;
public:
    explicit present_scope(bool& state)noexcept:state_(state),owner_(!state){if(owner_)state_=true;}
    ~present_scope(){if(owner_)state_=false;}
    bool owner()const noexcept{return owner_;}
    present_scope(const present_scope&)=delete;
};
}
