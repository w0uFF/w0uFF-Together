#pragma once
#include <cstdint>

namespace wouff {
enum class wiki_page { player_guide, troubleshooting, speedrun };
enum class wiki_open_result { failed, browser_requested, steam_requested };
inline constexpr const char* wiki_url(wiki_page page) noexcept {
    switch(page){
        case wiki_page::player_guide:return "https://github.com/w0uFF/w0uFF-Together/wiki";
        case wiki_page::troubleshooting:return "https://github.com/w0uFF/w0uFF-Together/wiki/Troubleshooting";
        case wiki_page::speedrun:return "https://www.speedrun.com/Chained_Together";
        default:return nullptr;
    }
}
inline constexpr const wchar_t* wiki_url_wide(wiki_page page) noexcept {
    switch(page){
        case wiki_page::player_guide:return L"https://github.com/w0uFF/w0uFF-Together/wiki";
        case wiki_page::troubleshooting:return L"https://github.com/w0uFF/w0uFF-Together/wiki/Troubleshooting";
        case wiki_page::speedrun:return L"https://www.speedrun.com/Chained_Together";
        default:return nullptr;
    }
}
// The caller owns platform-specific Steam and browser operations.
template<class RequestSteam,class RequestBrowser>
inline wiki_open_result request_wiki_link(wiki_page page,RequestSteam steam,RequestBrowser browser){
    const auto* url=wiki_url_wide(page);
    if(!url)return wiki_open_result::failed;
    if(steam(page))return wiki_open_result::steam_requested;
    return browser(url)?wiki_open_result::browser_requested:wiki_open_result::failed;
}
// Flat ABI documented by Valve: steam_api_flat.h (Friends017, Utils010).
// Only an existing, initialized game session is used.
struct steam_wiki_api {
    int32_t (*user)()=nullptr;
    int32_t (*pipe)()=nullptr;
    void* (*utils)()=nullptr;
    void* (*friends)()=nullptr;
    uint32_t (*app_id)(void*)=nullptr;
    bool (*overlay_enabled)(void*)=nullptr;
    void (*activate)(void*,const char*,int)=nullptr;
    void (*release_thread_memory)()=nullptr;
};
inline bool request_steam_wiki(const steam_wiki_api& api,wiki_page page){
    const auto* url=wiki_url(page);
    if(!url||!api.user||!api.pipe||!api.utils||!api.friends||!api.app_id||!api.overlay_enabled||!api.activate||!api.release_thread_memory)return false;
    bool requested=false;
    if(api.user()>0&&api.pipe()>0){
        auto* utils=api.utils();
        if(utils&&api.app_id(utils)==2567870u&&api.overlay_enabled(utils)){
            auto* friends=api.friends();
            if(friends){
                api.activate(friends,url,0); // Default overlay browser, not modal.
                requested=true;
            }
        }
    }
    api.release_thread_memory(); // This dedicated worker's thread-local memory only.
    return requested;
}
}
