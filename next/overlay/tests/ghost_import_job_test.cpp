#include "features/ghost_import_job.hpp"
#include <atomic>
#include <cassert>
#include <future>
#include <stdexcept>
#include <thread>
#include <string>
using namespace wouff;
struct test_context {
    std::atomic<bool> cancelled{false};
    void cancel()noexcept{cancelled.store(true);}
};
int main(){
    ghost_import_job<std::string,test_context> job;
    auto first=std::make_shared<test_context>();
    std::promise<void> release;
    auto gate=release.get_future().share();
    const auto main_id=std::this_thread::get_id();
    assert(job.start(first,[gate,main_id](test_context&){
        assert(std::this_thread::get_id()!=main_id);
        gate.wait();return std::string("imported");
    }));
    assert(job.busy()&&!job.poll());
    assert(!job.start(std::make_shared<test_context>(),[](test_context&){return std::string("duplicate");}));
    release.set_value();
    std::optional<std::string> result;
    while(!(result=job.poll()))std::this_thread::yield();
    assert(*result=="imported"&&!job.busy()&&!job.poll());
    assert(job.start(std::make_shared<test_context>(),[](test_context&){return std::string("cancelled");}));
    while(!(result=job.poll()))std::this_thread::yield();
    assert(*result=="cancelled"&&!job.busy());
    assert(job.start(std::make_shared<test_context>(),[](test_context&)->std::string{throw std::runtime_error("failure");}));
    bool failed=false;
    while(job.busy()){
        try{(void)job.poll();}catch(const std::runtime_error&){failed=true;}
        std::this_thread::yield();
    }
    assert(failed&&!job.busy());
    auto closing=std::make_shared<test_context>();
    std::atomic<bool> worker_stopped{false};
    assert(job.start(closing,[&](test_context& c){
        while(!c.cancelled.load())std::this_thread::yield();
        worker_stopped.store(true);return std::string("cancelled on shutdown");
    }));
    job.shutdown();assert(closing->cancelled&&worker_stopped&&!job.busy());
    job.shutdown(); // idempotent
}
