#pragma once
#include <atomic>
#include <cstdint>
namespace wouff {
enum class session_section : unsigned { training, race, ghosts, speedrun, hud, count };
constexpr unsigned section_bit(session_section s) noexcept {return 1u<<static_cast<unsigned>(s);}
class session_sections {
    inline static std::atomic_uint suspended_{0};
public:
    static bool enabled(session_section s) noexcept{return (suspended_.load(std::memory_order_acquire)&section_bit(s))==0;}
    static void set_enabled(session_section s,bool on) noexcept{
        const auto bit=section_bit(s);
        if(on)suspended_.fetch_and(~bit,std::memory_order_acq_rel);
        else suspended_.fetch_or(bit,std::memory_order_acq_rel);
    }
};
constexpr bool section_can_resume(bool configured,bool paused) noexcept{return configured||paused;}
constexpr bool section_effective(bool configured,bool section_enabled,bool master_enabled) noexcept{return configured&&section_enabled&&master_enabled;}
constexpr bool section_restart_remaining(bool loaded_pak,bool unknown_pak,bool native_residual) noexcept{return loaded_pak||unknown_pak||native_residual;}
}
