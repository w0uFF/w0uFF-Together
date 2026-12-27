#pragma once
// w0uFF Together: move teleport requests between the UI and game threads.
// No UE objects or player references cross this boundary.
#include "practice_checkpoints.hpp"
#include <mutex>
#include <optional>

namespace wouff
{
    class teleport_mailbox final
    {
    public:
        bool submit(cut_position position)
        {
            if (!position.valid()) return false;
            std::lock_guard<std::mutex> lock(mutex_);
            pending_ = position; // the latest request replaces an older, unhandled request
            return true;
        }

        bool has_pending()
        {
            std::lock_guard<std::mutex> lock(mutex_);
            return pending_.has_value();
        }

        std::optional<cut_position> consume()
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto result = pending_;
            pending_.reset();
            return result;
        }

    private:
        std::mutex mutex_;
        std::optional<cut_position> pending_;
    };
} // namespace wouff
