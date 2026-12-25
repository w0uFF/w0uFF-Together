#pragma once
#include <mutex>
namespace wouff {
// Single producer stages the expensive game-thread snapshot outside this
// mailbox. The lock protects only the short, complete copy to/from the UI.
// A render frame can still read the last completed snapshot while the game
// thread is preparing the next one; no pointer from the game is dereferenced.
template<class Snapshot> class hud_snapshot_mailbox {
    mutable std::mutex mutex_;
    Snapshot published_{};
    bool valid_=false;
public:
    void publish(const Snapshot& complete) {
        std::lock_guard lock(mutex_);published_=complete;valid_=true;
    }
    bool read(Snapshot& out) const {
        std::lock_guard lock(mutex_);if(!valid_)return false;out=published_;return true;
    }
    bool try_read(Snapshot& out,bool* contended=nullptr) const {
        std::unique_lock lock(mutex_,std::try_to_lock);
        if(contended)*contended=!lock.owns_lock();
        if(!lock.owns_lock()||!valid_)return false;out=published_;return true;
    }
};
}
