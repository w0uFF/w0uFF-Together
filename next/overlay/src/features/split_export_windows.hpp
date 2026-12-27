#pragma once
#include "features/practice_splits.hpp"
#include "features/split_source.hpp"
#include <windows.h>
#include <atomic>
#include <filesystem>
#include <sstream>
#include <string>

namespace wouff {
// The caller owns the native Save As dialog and explicit overwrite consent.
// All work is local to the selected destination; a failed write never
// truncates the previous destination or touches the practice plan.
inline bool export_split_lss_atomic(const std::filesystem::path& destination,const split_plan& plan,bool allow_overwrite,bool game_time=false){
    try{
        const auto text=destination.u8string();
        if(text.empty()||!valid_split_source_path(std::string_view(reinterpret_cast<const char*>(text.data()),text.size())))return false;
        std::ostringstream stream;if(!export_practice_lss(stream,plan,game_time))return false;
        const auto bytes=stream.str();if(bytes.empty()||bytes.size()>4*1024*1024)return false;
        const auto attr=::GetFileAttributesW(destination.c_str());
        const bool exists=attr!=INVALID_FILE_ATTRIBUTES;
        if(exists&&(!allow_overwrite||(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))))return false;
        if(!exists){const auto error=::GetLastError();if(error!=ERROR_FILE_NOT_FOUND&&error!=ERROR_PATH_NOT_FOUND)return false;}
        static std::atomic_uint64_t seq{0};
        std::filesystem::path temporary;
        HANDLE handle=INVALID_HANDLE_VALUE;
        for(unsigned tries=0;tries<8;++tries){
            temporary=destination.parent_path()/(L".wouff_export_"+std::to_wstring(::GetCurrentProcessId())+L"_"+std::to_wstring(::GetTickCount64())+L"_"+std::to_wstring(++seq)+L".tmp");
            handle=::CreateFileW(temporary.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(handle!=INVALID_HANDLE_VALUE)break;
            if(::GetLastError()!=ERROR_FILE_EXISTS&&::GetLastError()!=ERROR_ALREADY_EXISTS)return false;
        }
        if(handle==INVALID_HANDLE_VALUE)return false;
        DWORD written=0;
        bool ok=::WriteFile(handle,bytes.data(),static_cast<DWORD>(bytes.size()),&written,nullptr)!=FALSE&&written==bytes.size();
        if(ok)ok=::FlushFileBuffers(handle)!=FALSE;
        if(!::CloseHandle(handle))ok=false;
        // Only use replacement when the consented target existed before
        // writing. Never replace a file that appears at an empty destination.
        if(ok&&exists){
            const auto latest=::GetFileAttributesW(destination.c_str());
            if(latest==INVALID_FILE_ATTRIBUTES||(latest&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))ok=false;
        }
        if(ok)ok=::MoveFileExW(temporary.c_str(),destination.c_str(),MOVEFILE_WRITE_THROUGH|(exists?MOVEFILE_REPLACE_EXISTING:0))!=FALSE;
        if(!ok)::DeleteFileW(temporary.c_str());
        return ok;
    }catch(...){return false;}
}
}
