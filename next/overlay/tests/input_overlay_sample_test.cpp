#include "../src/features/input_overlay_sample.hpp"
#include <cassert>
#include <atomic>
#include <thread>
#include <iostream>

int main(){
    using namespace wouff;
    input_overlay_mailbox box;
    input_overlay_sample view{};
    assert(box.try_read(view)&&!input_sample_fresh(view,100));
    input_overlay_sample first{};
    first.input_overlay_valid=true;
    first.captured_ms=100;
    first.input_speed=1234.;
    first.input_yaw=42.;
    box.publish(first);
    assert(box.try_read(view)&&view.input_speed==1234.&&view.input_yaw==42.);
    assert(input_sample_fresh(view,100));
    assert(input_sample_fresh(view,350));
    assert(!input_sample_fresh(view,351));
    assert(!input_sample_fresh(view,99));
    // Simulate the game owning the heavy world snapshot for the remainder
    // of its tick after the independent sample has already been published.
    std::mutex world_snapshot;
    std::atomic<bool> published{false},render_read{false};
    std::thread game([&]{
        std::lock_guard<std::mutex> heavy(world_snapshot);
        auto next=first;next.input_speed=5678.;next.captured_ms=200;
        box.publish(next);
        published.store(true,std::memory_order_release);
        while(!render_read.load(std::memory_order_acquire))std::this_thread::yield();
    });
    while(!published.load(std::memory_order_acquire))std::this_thread::yield();
    assert(!world_snapshot.try_lock());
    assert(box.try_read(view)&&view.input_speed==5678.&&input_sample_fresh(view,201));
    render_read.store(true,std::memory_order_release);
    game.join();
    // Invalidation or age expiry must not surface an old value as live.
    box.publish({});
    assert(box.try_read(view)&&!input_sample_fresh(view,202));
    std::cout<<"Input overlay freshness and independent publication PASS\n";
}
