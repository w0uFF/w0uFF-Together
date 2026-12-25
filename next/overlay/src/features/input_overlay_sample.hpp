#pragma once
#include <cstdint>
#include <mutex>

namespace wouff {
// Small independent channel: no game objects, no button history, no allocations.
// Keys/wheel are observed separately in the foreground render frame.
struct input_overlay_sample {
    bool input_overlay_valid=false, input_native_jump=false,input_grounded=false;
    double input_forward=0,input_right=0,input_yaw=0,input_pitch=0,input_speed=0;
    uint64_t captured_ms=0;
};
inline constexpr uint64_t input_overlay_max_age_ms=250;
inline bool input_sample_fresh(const input_overlay_sample& s,uint64_t now) noexcept {
    return s.input_overlay_valid && now>=s.captured_ms &&
           now-s.captured_ms<=input_overlay_max_age_ms;
}
class input_overlay_mailbox {
    std::mutex mutex_;
    input_overlay_sample sample_{};
public:
    void publish(const input_overlay_sample& sample) noexcept {
        const std::lock_guard<std::mutex> guard(mutex_);
        sample_=sample;
    }
    bool try_read(input_overlay_sample& out) noexcept {
        const std::unique_lock<std::mutex> guard(mutex_,std::try_to_lock);
        if(!guard.owns_lock())return false;
        out=sample_;
        return true;
    }
};
}
