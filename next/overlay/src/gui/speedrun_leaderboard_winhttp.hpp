#pragma once
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>
#pragma comment(lib,"winhttp.lib")
#include "features/speedrun_leaderboard_client.hpp"
namespace wouff::speedrun_leaderboard {
class winhttp_handle {
    HINTERNET value_{};
public:
    explicit winhttp_handle(HINTERNET value=nullptr) noexcept:value_(value){}
    ~winhttp_handle(){if(value_)WinHttpCloseHandle(value_);}
    winhttp_handle(const winhttp_handle&)=delete;
    winhttp_handle& operator=(const winhttp_handle&)=delete;
    HINTERNET get()const noexcept{return value_;}
    explicit operator bool()const noexcept{return value_!=nullptr;}
};
inline failure winhttp_failure() noexcept{
    return GetLastError()==ERROR_WINHTTP_TIMEOUT?failure::timeout:failure::offline;
}
inline bool allowed_request_path(std::string_view path) noexcept{
    // Path is constructed from compile-time filter IDs only. Never accept a
    // server-supplied URL, redirect, player identifier, or arbitrary query.
    if(!path.starts_with("/api/v1/leaderboards/46wrw771/category/")||path.size()>512)return false;
    for(char c:path)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='/'||c=='?'||c=='&'||c=='='||c=='-'))return false;
    return true;
}
inline response fetch_winhttp(const std::string& path,const std::atomic_bool& stop) noexcept{
    try{
        if(stop.load())return {failure::cancelled,{}};
        if(!allowed_request_path(path))return {failure::malformed,{}};
        const auto start=std::chrono::steady_clock::now();
        const auto expired=[&]{return std::chrono::steady_clock::now()-start>std::chrono::seconds(15);};
        // Anonymous direct HTTPS; no Windows/Steam credentials, cookies,
        // external proxy authentication or certificate verification bypass.
        winhttp_handle session(WinHttpOpen(L"WouffTogether-Leaderboards/1.0",WINHTTP_ACCESS_TYPE_NO_PROXY,
            WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0));
        if(!session)return {winhttp_failure(),{}};
        if(!WinHttpSetTimeouts(session.get(),3000,3000,3000,4000))return {winhttp_failure(),{}};
        DWORD retries=1;
        if(!WinHttpSetOption(session.get(),WINHTTP_OPTION_CONNECT_RETRIES,&retries,sizeof(retries)))return {winhttp_failure(),{}};
        winhttp_handle connection(WinHttpConnect(session.get(),L"www.speedrun.com",INTERNET_DEFAULT_HTTPS_PORT,0));
        if(!connection)return {winhttp_failure(),{}};
        const std::wstring wide(path.begin(),path.end());
        const wchar_t* accepts[]={L"application/json",nullptr};
        winhttp_handle request(WinHttpOpenRequest(connection.get(),L"GET",wide.c_str(),nullptr,WINHTTP_NO_REFERER,accepts,WINHTTP_FLAG_SECURE));
        if(!request)return {winhttp_failure(),{}};
        DWORD disabled=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;
        if(!WinHttpSetOption(request.get(),WINHTTP_OPTION_DISABLE_FEATURE,&disabled,sizeof(disabled)))return {winhttp_failure(),{}};
        if(stop.load())return {failure::cancelled,{}};
        if(!WinHttpSendRequest(request.get(),WINHTTP_NO_ADDITIONAL_HEADERS,0,WINHTTP_NO_REQUEST_DATA,0,0,0))return {winhttp_failure(),{}};
        if(stop.load())return {failure::cancelled,{}};
        if(expired())return {failure::timeout,{}};
        if(!WinHttpReceiveResponse(request.get(),nullptr))return {winhttp_failure(),{}};
        DWORD status=0,size=sizeof(status);
        if(!WinHttpQueryHeaders(request.get(),WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,WINHTTP_HEADER_NAME_BY_INDEX,&status,&size,WINHTTP_NO_HEADER_INDEX))
            return {winhttp_failure(),{}};
        if(status==420||status==429)return {failure::rate_limited,{}};
        if(status!=200)return {failure::unexpected_http,{}};
        DWORD length=0;size=sizeof(length);
        if(WinHttpQueryHeaders(request.get(),WINHTTP_QUERY_CONTENT_LENGTH|WINHTTP_QUERY_FLAG_NUMBER,WINHTTP_HEADER_NAME_BY_INDEX,&length,&size,WINHTTP_NO_HEADER_INDEX)&&length>response_limit)
            return {failure::oversized,{}};
        std::string body;
        if(length&&length<=response_limit)body.reserve(length);
        char buffer[16384];
        for(;;){
            if(stop.load())return {failure::cancelled,{}};
            if(expired())return {failure::timeout,{}};
            DWORD received=0;
            if(!WinHttpReadData(request.get(),buffer,sizeof(buffer),&received))return {winhttp_failure(),{}};
            if(!received)break;
            if(received>response_limit-body.size())return {failure::oversized,{}};
            body.append(buffer,received);
        }
        if(stop.load())return {failure::cancelled,{}};
        return {failure::none,std::move(body)};
    }catch(...){return {failure::offline,{}};}
}
}
#endif
