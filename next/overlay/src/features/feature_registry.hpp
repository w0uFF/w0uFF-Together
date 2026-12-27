#pragma once

// w0uFF Together: intentionally independent from Unreal, ImGui and Windows APIs.
// To add a feature, define its ID + metadata here, implement its UI/game-thread
// behaviour in its own module, then gate all entry points with enabled(id).
#include "session_section_policy.hpp"
#include <array>
#include <atomic>
#include <cstddef>

namespace wouff
{
    enum class feature_id : std::size_t
    {
        fly_mode,
        free_camera,
        teleport,
        hitbox_debug,
        coordinates_hud,
        native_race_unlock,
        count
    };

    struct feature_definition
    {
        feature_id id;
        const char* key;
        const char* title;
        const char* description;
        bool enabled_by_default;
    };

    inline constexpr std::array<feature_definition, static_cast<std::size_t>(feature_id::count)> features{{
        {feature_id::fly_mode,      "fly_mode",       "Fly mode",         "Toggle flying mode with F7, when enabled.", false},
        {feature_id::free_camera,   "free_camera",    "Free camera",      "Developer camera controls (opt-in).", false},
        {feature_id::teleport,      "teleport",       "Teleport",         "Practice cuts with saved checkpoints and F8.", false},
        {feature_id::hitbox_debug,  "hitbox_debug",   "Hitbox debug",     "Optional game-world overlays and diagnostics.", false},
        {feature_id::coordinates_hud,"coordinates_hud","Coordinates HUD", "New: on-screen position readout outside the menu.", false},
        {feature_id::native_race_unlock, "native_race_unlock", "Native race unlock", "Enable Start in native Race lobbies with fewer than 4 players (solo / 1v1).", false}
    }};

    // Temporarily unavailable while its game-world rendering is repaired.
    // Keep the ID and profile schema stable for existing configurations.
    inline constexpr bool feature_available(feature_id id) noexcept {
        return id!=feature_id::hitbox_debug;
    }

    class feature_registry final
    {
    public:
        feature_registry(const feature_registry&) = delete;
        feature_registry& operator=(const feature_registry&) = delete;

        static feature_registry& instance() noexcept
        {
            static feature_registry registry;
            return registry;
        }

        static bool configured(feature_id id) noexcept
        {
            return feature_available(id)&&instance().m_enabled[static_cast<std::size_t>(id)].load(std::memory_order_relaxed);
        }
        static bool enabled(feature_id id) noexcept
        {
            if(id==feature_id::native_race_unlock)return configured(id)&&session_sections::enabled(session_section::race);
            if(id==feature_id::fly_mode||id==feature_id::free_camera||id==feature_id::teleport)
                return configured(id)&&session_sections::enabled(session_section::training);
            return configured(id);
        }

        static void set(feature_id id, bool enabled) noexcept
        {
            instance().m_enabled[static_cast<std::size_t>(id)].store(enabled&&feature_available(id), std::memory_order_relaxed);
        }

    private:
        feature_registry() noexcept
        {
            for (const auto& feature : features)
                m_enabled[static_cast<std::size_t>(feature.id)].store(feature.enabled_by_default, std::memory_order_relaxed);
        }

        std::array<std::atomic_bool, features.size()> m_enabled{};
    };
} // namespace wouff
