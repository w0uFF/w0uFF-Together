#pragma once
#include <cstdint>
#include <optional>
#include <cmath>

namespace wouff {
enum class ghost_save_mode : int { all=0,height=1,duration=2,either=3,both=4 };
struct ghost_save_filter {
    ghost_save_mode mode=ghost_save_mode::all;
    int height_m=100;
    int minutes=2;
    bool operator==(const ghost_save_filter&)const=default;
};
inline constexpr bool valid_ghost_save_filter(const ghost_save_filter& f) noexcept{
    return static_cast<int>(f.mode)>=0&&static_cast<int>(f.mode)<=4&&f.height_m>=1&&f.height_m<=100000&&f.minutes>=1&&f.minutes<=120;
}
// Single atomic word for coherent settings across the render and unload paths.
inline constexpr std::uint32_t pack_ghost_save_filter(const ghost_save_filter& f) noexcept{
    return static_cast<std::uint32_t>(f.mode)|(static_cast<std::uint32_t>(f.height_m)<<3)|(static_cast<std::uint32_t>(f.minutes)<<20);
}
inline constexpr ghost_save_filter unpack_ghost_save_filter(std::uint32_t packed) noexcept{
    return {static_cast<ghost_save_mode>(packed&7u),static_cast<int>((packed>>3)&0x1ffffu),static_cast<int>((packed>>20)&0xffu)};
}
inline bool ghost_save_threshold_met(const ghost_save_filter& filter,std::optional<double> peak_height_m,std::uint64_t elapsed_ms) noexcept{
    // Invalid settings fail open: never silently lose a recording.
    if(!valid_ghost_save_filter(filter))return true;
    const bool height=peak_height_m&&std::isfinite(*peak_height_m)&&*peak_height_m>=filter.height_m;
    const bool duration=elapsed_ms>=static_cast<std::uint64_t>(filter.minutes)*60000u;
    switch(filter.mode){
        case ghost_save_mode::height:return height;
        case ghost_save_mode::duration:return duration;
        case ghost_save_mode::either:return height||duration;
        case ghost_save_mode::both:return height&&duration;
        default:return true;
    }
}
}
