#include "features/wiki_link_policy.hpp"
#include <cassert>
#include <string>
using namespace wouff;
namespace {
int user=1,pipe=1,activated=0,released=0,mode=-1;uint32_t app=2567870;bool enabled=true,have_utils=true,have_friends=true;std::string url;
int32_t get_user(){return user;}int32_t get_pipe(){return pipe;}
void* get_utils(){return have_utils?&app:nullptr;}void* get_friends(){return have_friends?&mode:nullptr;}
uint32_t get_app(void*){return app;}bool get_enabled(void*){return enabled;}
void activate(void*,const char* value,int m){++activated;url=value;mode=m;}
void release(){++released;}
}
int main(){
    steam_wiki_api api{get_user,get_pipe,get_utils,get_friends,get_app,get_enabled,activate,release};
    assert(request_steam_wiki(api,wiki_page::player_guide));assert(url=="https://github.com/w0uFF/w0uFF-Together/wiki"&&mode==0);
    assert(request_steam_wiki(api,wiki_page::troubleshooting));assert(url=="https://github.com/w0uFF/w0uFF-Together/wiki/Troubleshooting");
    assert(request_steam_wiki(api,wiki_page::speedrun));assert(url=="https://www.speedrun.com/Chained_Together"&&mode==0);
    assert(activated==3&&released==3);
    enabled=false;assert(!request_steam_wiki(api,wiki_page::player_guide));enabled=true;
    app=1;assert(!request_steam_wiki(api,wiki_page::player_guide));app=2567870;
    user=0;assert(!request_steam_wiki(api,wiki_page::player_guide));user=1;
    pipe=0;assert(!request_steam_wiki(api,wiki_page::player_guide));pipe=1;
    have_utils=false;assert(!request_steam_wiki(api,wiki_page::player_guide));have_utils=true;
    have_friends=false;assert(!request_steam_wiki(api,wiki_page::player_guide));have_friends=true;
    assert(activated==3&&released==9);
    auto missing=api;missing.activate=nullptr;assert(!request_steam_wiki(missing,wiki_page::player_guide));
    assert(!request_steam_wiki(api,static_cast<wiki_page>(99)));assert(activated==3&&released==9);
    using result=wiki_open_result;
    int browser_requests=0;std::wstring browser_url;
    auto steam=[&](wiki_page target){return request_steam_wiki(api,target);};
    auto browser=[&](const wchar_t* target){++browser_requests;browser_url=target;return true;};
    assert(request_wiki_link(wiki_page::speedrun,steam,browser)==result::steam_requested);
    assert(browser_requests==0&&url=="https://www.speedrun.com/Chained_Together");
    enabled=false;
    assert(request_wiki_link(wiki_page::speedrun,steam,browser)==result::browser_requested);
    assert(browser_requests==1&&browser_url==L"https://www.speedrun.com/Chained_Together");
    assert(request_wiki_link(wiki_page::player_guide,steam,browser)==result::browser_requested);
    assert(browser_url==L"https://github.com/w0uFF/w0uFF-Together/wiki");
    assert(request_wiki_link(wiki_page::troubleshooting,steam,browser)==result::browser_requested);
    assert(browser_url==L"https://github.com/w0uFF/w0uFF-Together/wiki/Troubleshooting");
    auto unavailable=[](const wchar_t*){return false;};
    assert(request_wiki_link(wiki_page::speedrun,steam,unavailable)==result::failed);
    assert(request_wiki_link(static_cast<wiki_page>(99),steam,browser)==result::failed&&browser_requests==3);

}
