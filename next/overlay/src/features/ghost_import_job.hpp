#pragma once
#include <future>
#include <memory>
#include <optional>
#include <utility>
#include <chrono>

namespace wouff {
// UI-thread owned single-flight worker. The worker receives only its own
// shared context, never a reference to GUI/library state. Context::cancel()
// must be thread-safe and nonblocking. Orderly shutdown joins before unload.
template<class Result,class Context>
class ghost_import_job {
    std::future<Result> future_;
    std::shared_ptr<Context> context_;
public:
    ghost_import_job()=default;
    ghost_import_job(const ghost_import_job&)=delete;
    ghost_import_job& operator=(const ghost_import_job&)=delete;
    ~ghost_import_job(){shutdown();}
    bool busy()const noexcept{return future_.valid();}
    const Context* context()const noexcept{return context_.get();}
    template<class Work>
    bool start(std::shared_ptr<Context> context,Work&& work){
        if(busy()||!context)return false;
        auto future=std::async(std::launch::async,
            [context,work=std::forward<Work>(work)]() mutable {return work(*context);});
        context_=std::move(context);
        future_=std::move(future);
        return true;
    }
    std::optional<Result> poll(){
        if(!future_.valid()||future_.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready)return {};
        context_.reset(); // the worker is done, including its COM/dialog cleanup
        return future_.get();
    }
    void shutdown()noexcept{
        if(context_)context_->cancel();
        if(future_.valid()){try{(void)future_.get();}catch(...){}}
        context_.reset();
    }
};
}
