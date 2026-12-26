#pragma once
#include <cstddef>
#include <algorithm>
namespace wouff {
// Playback capacity is not the library selection limit. Keep the existing
// default, and bound the experimental opt-in capacity and staging memory.
inline constexpr std::size_t ghost_default_active=16;
inline constexpr std::size_t ghost_max_active=100;
inline constexpr std::size_t ghost_max_staged=128;
inline constexpr std::size_t ghost_max_cards=16;
inline constexpr std::size_t ghost_staging_memory_budget=512ull*1024*1024;
inline constexpr bool valid_ghost_playback_limit(int value) noexcept {
    return value>=1&&value<=static_cast<int>(ghost_max_active);
}
inline constexpr std::size_t ghost_playback_limit(int value) noexcept {
    return static_cast<std::size_t>(std::clamp(value,1,static_cast<int>(ghost_max_active)));
}
// Legacy profile compatibility only; the live UI now uses one playback cap.
inline constexpr std::size_t ghost_automatic_limit(int automatic,int playback) noexcept {
    return std::min(ghost_playback_limit(automatic),ghost_playback_limit(playback));
}
// A drag can modify the preview dozens of times. Coalesce expensive archive
// staging to one idle frame after interaction ends, even if the tab closes.
class ghost_limit_restage {
    bool pending_=false;
public:
    void edited() noexcept {pending_=true;}
    void clear() noexcept {pending_=false;}
    bool pending() const noexcept {return pending_;}
    bool take(bool interacting,bool ready) noexcept {
        if(!pending_||interacting||!ready)return false;
        pending_=false;return true;
    }
};
}
