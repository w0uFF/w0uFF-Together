#pragma once
// Local Discord IPC, documented at discord.com/developers/docs/topics/rpc.
// No authentication, HTTP request, token, Discord account/profile inspection,
// Discord settings access or remote service is required for SET_ACTIVITY.
#include "discord_presence_payload.hpp"
#include <Windows.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>
#include <cstring>
#include <cwchar>

namespace wouff {
class discord_presence_client {
    friend struct discord_presence_fixture; // local fake-pipe test, never a production bypass
    using json=nlohmann::json;
    std::mutex mutex_;
    std::condition_variable cv_;
    std::thread worker_;
    bool stopping_=false,enabled_=false;
    std::optional<discord_activity> latest_;
    uint64_t latest_ms_=0;
    std::atomic_int status_{0}; // off, waiting, connected/acknowledged, error
    struct pipe_handle {
        HANDLE h=INVALID_HANDLE_VALUE;
        ~pipe_handle(){close();}
        void close(){if(h!=INVALID_HANDLE_VALUE){CloseHandle(h);h=INVALID_HANDLE_VALUE;}}
    };
    static bool is_discord_server(HANDLE pipe){
        ULONG pid=0;if(!GetNamedPipeServerProcessId(pipe,&pid)||!pid)return false;
        HANDLE proc=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);if(!proc)return false;
        wchar_t path[1024]{};DWORD len=1024;
        const bool ok=QueryFullProcessImageNameW(proc,0,path,&len)!=FALSE;CloseHandle(proc);
        if(!ok||len==0||len>=1024)return false;
        const wchar_t* name=wcsrchr(path,L'\\');name=name?name+1:path;
        return _wcsicmp(name,L"Discord.exe")==0||_wcsicmp(name,L"DiscordCanary.exe")==0||_wcsicmp(name,L"DiscordPTB.exe")==0;
    }
    static bool connect(pipe_handle& pipe){
        for(int i=0;i<10;++i){
            const auto name=std::wstring(L"\\\\.\\pipe\\discord-ipc-")+std::to_wstring(i);
            pipe.h=CreateFileW(name.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,
                FILE_FLAG_OVERLAPPED|SECURITY_SQOS_PRESENT|SECURITY_IDENTIFICATION,nullptr);
            if(pipe.h==INVALID_HANDLE_VALUE)continue;
            if(!is_discord_server(pipe.h)){pipe.close();continue;}
            DWORD mode=PIPE_READMODE_BYTE;
            if(SetNamedPipeHandleState(pipe.h,&mode,nullptr,nullptr))return true;
            pipe.close();
        }
        return false;
    }
    // A worker-only bounded operation. Cancel pending overlapped I/O before
    // freeing its buffer or event, including on an unresponsive Discord client.
    static bool transfer(HANDLE pipe,void* data,DWORD size,bool write){
        auto* p=static_cast<unsigned char*>(data);
        const auto deadline=GetTickCount64()+600;
        while(size){
            const auto time=GetTickCount64();if(time>=deadline)return false;
            OVERLAPPED ov{};ov.hEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);
            if(!ov.hEvent)return false;
            DWORD done=0;
            const BOOL immediate=write?WriteFile(pipe,p,size,&done,&ov):ReadFile(pipe,p,size,&done,&ov);
            bool ok=immediate!=FALSE;
            if(!ok&&GetLastError()==ERROR_IO_PENDING){
                if(WaitForSingleObject(ov.hEvent,static_cast<DWORD>(deadline-time))==WAIT_OBJECT_0)ok=GetOverlappedResult(pipe,&ov,&done,FALSE)!=FALSE;
                else {CancelIoEx(pipe,&ov);GetOverlappedResult(pipe,&ov,&done,TRUE);}
            }
            CloseHandle(ov.hEvent);
            if(!ok||done==0||done>size)return false;
            size-=done;p+=done;
        }
        return true;
    }
    static bool send(HANDLE pipe,uint32_t op,std::string_view payload){
        auto bytes=discord_ipc_frame(op,payload);
        return !bytes.empty()&&transfer(pipe,bytes.data(),static_cast<DWORD>(bytes.size()),true);
    }
    static bool receive(HANDLE pipe,uint32_t& op,std::string& payload){
        uint32_t header[2]{};
        if(!transfer(pipe,header,8,false)||header[1]>discord_ipc_max_payload)return false;
        op=header[0];payload.resize(header[1]);
        return payload.empty()||transfer(pipe,payload.data(),header[1],false);
    }
    static bool wait_reply(HANDLE pipe,bool handshake,std::string_view nonce={}){
        const auto end=GetTickCount64()+2200;
        while(GetTickCount64()<end){
            DWORD avail=0;if(!PeekNamedPipe(pipe,nullptr,0,nullptr,&avail,nullptr))return false;
            if(avail<8){Sleep(25);continue;}
            uint32_t op=0;std::string payload;if(!receive(pipe,op,payload))return false;
            if(op==3){if(!send(pipe,4,payload))return false;continue;}
            if(op==2)return false;
            if(op!=1)continue;
            auto msg=json::parse(payload,nullptr,false);if(msg.is_discarded()||!msg.is_object())continue;
            if(msg.value("evt",json{})=="ERROR")return false;
            if(handshake&&msg.value("evt",json{})=="READY")return true;
            if(!handshake&&msg.value("cmd",json{})=="SET_ACTIVITY"&&msg.value("nonce",json{})==std::string(nonce))return true;
        }
        return false;
    }
    static bool drain(HANDLE pipe){
        for(int i=0;i<8;++i){
            DWORD avail=0;if(!PeekNamedPipe(pipe,nullptr,0,nullptr,&avail,nullptr))return false;
            if(avail<8)return true;
            uint32_t op=0;std::string payload;if(!receive(pipe,op,payload))return false;
            if(op==2)return false;
            if(op==3&&!send(pipe,4,payload))return false;
        }
        return true;
    }
    void run() noexcept{
        try{
            pipe_handle pipe;
            std::optional<discord_activity> sent;
            uint64_t next_attempt=0,last_write=0,counter=0;
            bool published=false,connected=false;
            const auto send_activity=[&](const std::optional<discord_activity>& a){
                const auto nonce=std::to_string(GetCurrentProcessId())+"-"+std::to_string(++counter);
                return send(pipe.h,1,discord_presence_payload(a,GetCurrentProcessId(),nonce).dump())&&wait_reply(pipe.h,false,nonce);
            };
            const auto disconnect=[&]{
                pipe.close();connected=false;published=false;sent.reset();
            };
            for(;;){
                bool enabled=false,stop=false;std::optional<discord_activity> activity;
                {
                    std::unique_lock lock(mutex_);
                    cv_.wait_for(lock,std::chrono::milliseconds(200));
                    stop=stopping_;enabled=enabled_;
                    if(latest_&&GetTickCount64()-latest_ms_<=5000)activity=latest_;
                }
                const auto now=GetTickCount64();
                if(stop||!enabled||!activity){
                    if(connected&&published){send_activity({});last_write=GetTickCount64();}
                    disconnect();status_.store(enabled?1:0);
                    if(stop)break;
                    continue;
                }
                if(!connected){
                    status_.store(1);
                    if(now<next_attempt)continue;
                    next_attempt=now+10000;
                    if(!connect(pipe))continue;
                    const auto handshake=json{{"v",1},{"client_id",discord_presence_app_id}}.dump();
                    if(!send(pipe.h,0,handshake)||!wait_reply(pipe.h,true)){disconnect();status_.store(3);continue;}
                    connected=true;status_.store(1);
                    {std::lock_guard lock(mutex_);if(stopping_||!enabled_||!latest_||GetTickCount64()-latest_ms_>5000){disconnect();continue;}activity=latest_;}
                }
                // Do not backlog states: publish the newest observation only,
                // at most once per 5 seconds (< Discord's 5 in 20s limit).
                if((!published||sent!=activity)&&(!last_write||now-last_write>=5000)){
                    {std::lock_guard lock(mutex_);if(stopping_||!enabled_||!latest_||GetTickCount64()-latest_ms_>5000)continue;activity=latest_;}
                    last_write=GetTickCount64();
                    if(!send_activity(activity)){disconnect();status_.store(3);next_attempt=GetTickCount64()+15000;continue;}
                    sent=activity;published=true;status_.store(2);
                }else if(!drain(pipe.h)){
                    disconnect();status_.store(1);next_attempt=GetTickCount64()+5000;
                }
            }
        }catch(...){status_.store(3);}
    }
public:
    ~discord_presence_client(){stop();}
    void start(){
        std::lock_guard lock(mutex_);if(worker_.joinable())return;stopping_=false;
        try{worker_=std::thread([this]{run();});}catch(...){status_.store(3);}
    }
    void stop(){
        {std::lock_guard lock(mutex_);stopping_=true;enabled_=false;latest_.reset();}
        cv_.notify_all();if(worker_.joinable())worker_.join();status_.store(0);
    }
    void publish(bool enabled,std::optional<discord_activity> activity){
        std::lock_guard lock(mutex_);
        const bool changed=enabled_!=enabled||latest_!=activity;
        enabled_=enabled;latest_=std::move(activity);latest_ms_=GetTickCount64();
        if(changed)cv_.notify_one();
    }
    int status()const{return status_.load();}
};
}
