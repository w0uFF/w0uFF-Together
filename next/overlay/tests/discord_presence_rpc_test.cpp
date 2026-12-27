#define NOMINMAX
#include "features/discord_presence_rpc.hpp"
#include <cassert>
#include <iostream>
namespace wouff {
struct discord_presence_fixture {
    using json=nlohmann::json;
    static void run(){
        const auto name=std::wstring(L"\\\\.\\pipe\\wouff-presence-fixture-")+std::to_wstring(GetCurrentProcessId());
        HANDLE server=CreateNamedPipeW(name.c_str(),PIPE_ACCESS_DUPLEX|FILE_FLAG_OVERLAPPED,
            PIPE_TYPE_BYTE|PIPE_READMODE_BYTE|PIPE_WAIT,1,4096,4096,0,nullptr);
        assert(server!=INVALID_HANDLE_VALUE);
        std::thread mock([&]{
            OVERLAPPED ov{};ov.hEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);assert(ov.hEvent);
            if(!ConnectNamedPipe(server,&ov)){
                const auto error=GetLastError();
                if(error==ERROR_IO_PENDING){assert(WaitForSingleObject(ov.hEvent,5000)==WAIT_OBJECT_0);DWORD n=0;assert(GetOverlappedResult(server,&ov,&n,FALSE));}
                else assert(error==ERROR_PIPE_CONNECTED);
            }
            CloseHandle(ov.hEvent);
            uint32_t op=99;std::string data;
            assert(discord_presence_client::receive(server,op,data)&&op==0);
            const auto identify=json::parse(data);assert(identify["v"]==1&&identify["client_id"]==discord_presence_app_id);
            assert(discord_presence_client::send(server,1,json{{"cmd","DISPATCH"},{"evt","READY"}}.dump()));
            assert(discord_presence_client::receive(server,op,data)&&op==1);
            const auto activity=json::parse(data);assert(activity["cmd"]=="SET_ACTIVITY"&&activity["args"]["pid"]==1234);
            assert(activity["args"]["activity"]["details"]=="Hell To Heaven");
            assert(activity["args"]["activity"]["state"]=="Race | 4 players | 842 m | Run peak: 910 m | Time left: 01:39");
            assert(activity["args"]["activity"]["timestamps"]["end"]==2000);
            assert(discord_presence_client::send(server,3,R"({"nonce":"ping"})"));
            assert(discord_presence_client::receive(server,op,data)&&op==4&&data==R"({"nonce":"ping"})");
            assert(discord_presence_client::send(server,1,json{{"cmd","SET_ACTIVITY"},{"nonce","test1"}}.dump()));
            assert(discord_presence_client::receive(server,op,data)&&op==1);
            const auto cleared=json::parse(data);assert(cleared["args"]["activity"].is_null());
            assert(discord_presence_client::send(server,1,json{{"cmd","SET_ACTIVITY"},{"nonce","test2"}}.dump()));
            FlushFileBuffers(server);DisconnectNamedPipe(server);CloseHandle(server);
        });
        HANDLE client=CreateFileW(name.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,nullptr);
        assert(client!=INVALID_HANDLE_VALUE);
        assert(discord_presence_client::send(client,0,json{{"v",1},{"client_id",discord_presence_app_id}}.dump()));
        assert(discord_presence_client::wait_reply(client,true));
        discord_run_tracker tracker;
        discord_run_sample run;run.world=1;run.mode=5;run.players=4;run.map="L_Game02";run.live=true;
        run.height=910.;run.seconds=100;run.unix_seconds=1900;tracker.observe(run);
        run.height=842.;run.seconds=99;run.unix_seconds=1901;
        const auto a=tracker.observe(run);
        assert(discord_presence_client::send(client,1,discord_presence_payload(a,1234,"test1").dump()));
        assert(discord_presence_client::wait_reply(client,false,"test1"));
        assert(discord_presence_client::send(client,1,discord_presence_payload({},1234,"test2").dump()));
        assert(discord_presence_client::wait_reply(client,false,"test2"));
        CloseHandle(client);mock.join();
    }
};
}
int main(){wouff::discord_presence_fixture::run();std::cout<<"DISCORD_LOCAL_IPC_FIXTURE_OK\n";}
