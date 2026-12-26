#pragma once
#include "discord_presence.hpp"
#include <nlohmann/json.hpp>
#include <vector>
namespace wouff {
inline constexpr char discord_presence_app_id[]="1586491945708949536";
inline constexpr std::size_t discord_ipc_max_payload=65536;
inline std::vector<unsigned char> discord_ipc_frame(uint32_t opcode,std::string_view payload){
    if(payload.size()>discord_ipc_max_payload)return {};
    std::vector<unsigned char> bytes(8+payload.size());
    const uint32_t length=static_cast<uint32_t>(payload.size());
    for(unsigned i=0;i<4;++i){bytes[i]=static_cast<unsigned char>(opcode>>(8*i));bytes[i+4]=static_cast<unsigned char>(length>>(8*i));}
    std::copy(payload.begin(),payload.end(),bytes.begin()+8);return bytes;
}
inline nlohmann::json discord_presence_payload(const std::optional<discord_activity>& activity,unsigned pid,const std::string& nonce){
    nlohmann::json data=nullptr;
    if(activity){
        data={{"type",0},{"details",activity->details}};
        if(!activity->state.empty())data["state"]=activity->state;
        if(activity->start>0)data["timestamps"]["start"]=activity->start;
        if(activity->end>0)data["timestamps"]["end"]=activity->end;
    }
    return {{"cmd","SET_ACTIVITY"},{"nonce",nonce},{"args",{{"pid",pid},{"activity",data}}}};
}
}
