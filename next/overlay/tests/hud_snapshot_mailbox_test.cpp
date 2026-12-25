#include "features/hud_snapshot_mailbox.hpp"
#include <cassert>
#include <atomic>
#include <thread>
#include <iostream>
struct snapshot {int tick=0;int timer=0;int keys=0;int coords=0;};
int main(){
    wouff::hud_snapshot_mailbox<snapshot> channel;
    snapshot out{};bool contended=true;assert(!channel.try_read(out,&contended)&&!contended);assert(!channel.read(out));
    channel.publish({1,1,1,1});assert(channel.try_read(out)&&out.timer==1);
    // While producer simulates a slow expensive UE collection, the last
    // committed snapshot remains readable; partial updates are never exposed.
    std::atomic_bool staging=false,finish=false;
    std::thread producer([&]{snapshot next{2,2,0,0};staging.store(true);while(!finish.load())std::this_thread::yield();next.keys=next.coords=2;channel.publish(next);});
    while(!staging.load())std::this_thread::yield();
    for(int i=0;i<1000;++i){assert(channel.try_read(out,&contended)&&!contended);assert(out.tick==1&&out.timer==1&&out.keys==1&&out.coords==1);}
    finish.store(true);producer.join();assert(channel.read(out)&&out.tick==2&&out.timer==2&&out.keys==2&&out.coords==2);
    std::cout<<"HUD snapshot staging does not starve reader; atomic complete copies PASS\n";
}
