#pragma once
#include "features/ghost_archive.hpp"
#include <atomic>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>
#include <optional>
#include <sstream>
#include <algorithm>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#pragma push_macro("interface")
#undef interface
#define interface struct
#include <commdlg.h>
#include <objbase.h>
#pragma pop_macro("interface")

namespace wouff {
// Windows-only import worker. All inputs are snapshots and all outputs are
// value objects; this file never touches ImGui or the live ghost library.
struct ghost_import_context {
    std::atomic<bool> cancelled{false};
    std::atomic<HWND> dialog{nullptr};
    std::atomic<DWORD> thread_id{0};
    std::atomic<int> phase{0}; // picker, validation, publication
    void cancel()noexcept{
        cancelled.store(true);
        const auto window=dialog.load();
        if(window&&::GetWindowThreadProcessId(window,nullptr)==thread_id.load())
            ::PostMessageW(window,WM_CLOSE,0,0);
    }
};
struct ghost_import_result {
    std::string status,label,profile;
    std::filesystem::path destination;
    struct preview_entry {std::filesystem::path path;wouff::ghost_preview preview;std::filesystem::file_time_type modified;};
    std::optional<preview_entry> candidate;
};

// Explorer-style common dialog's hook receives its child window. Capture
// the actual parent picker so orderly GUI shutdown can dismiss it,
// including the race where shutdown starts before WM_INITDIALOG.
inline UINT_PTR CALLBACK ghost_import_dialog_hook(HWND child,UINT message,WPARAM,LPARAM parameter){
    if(message==WM_INITDIALOG){
        const auto* ofn=reinterpret_cast<const OPENFILENAMEW*>(parameter);
        auto* context=ofn?reinterpret_cast<ghost_import_context*>(ofn->lCustData):nullptr;
        if(context){
            const auto parent=::GetParent(child);
            context->dialog.store(parent?parent:child);
            if(context->cancelled.load())context->cancel();
        }
    }
    return 0;
}
inline std::optional<std::string> read_ghost_transfer_bytes(const std::filesystem::path& path,const ghost_import_context& control){
    // Keep the selected regular file stable for the bounded read. Do not
    // follow a replacement reparse point or share access with a writer.
    const auto file=::CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
    if(file==INVALID_HANDLE_VALUE)return {};
    struct close_file{HANDLE value;~close_file(){::CloseHandle(value);}} close{file};
    BY_HANDLE_FILE_INFORMATION info{};
    if(::GetFileType(file)!=FILE_TYPE_DISK||!::GetFileInformationByHandle(file,&info)||
        (info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return {};
    const auto size=(static_cast<uint64_t>(info.nFileSizeHigh)<<32)|info.nFileSizeLow;
    if(!size||size>wouff::ghost_transfer_max_bytes)return {};
    std::string bytes(static_cast<size_t>(size),'\0');
    size_t offset=0;
    while(offset<bytes.size()){
        if(control.cancelled.load())return {};
        DWORD read=0;const DWORD requested=static_cast<DWORD>(std::min<size_t>(bytes.size()-offset,1024*1024));
        if(!::ReadFile(file,bytes.data()+offset,requested,&read,nullptr)||!read)return {};
        offset+=read;
    }
    char tail=0;DWORD remaining=0;
    if(!::ReadFile(file,&tail,1,&remaining,nullptr)||remaining!=0)return {};
    return bytes;
}
inline bool create_new_ghost_file(const std::filesystem::path& path,std::string_view bytes,const ghost_import_context& control){
    // Exclusive creation and rename without replacement. Existing files
    // are never touched, even if a concurrent save chooses the same name.
    if(control.cancelled.load()||bytes.empty()||bytes.size()>wouff::ghost_transfer_max_bytes)return false;
    const auto parent=path.parent_path();
    const auto folder_attr=::GetFileAttributesW(parent.c_str());
    if(folder_attr==INVALID_FILE_ATTRIBUTES||!(folder_attr&FILE_ATTRIBUTE_DIRECTORY)||(folder_attr&FILE_ATTRIBUTE_REPARSE_POINT)||
        ::GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES)return false;
    auto temporary=path;temporary+=L".tmp-"+std::to_wstring(::GetCurrentProcessId())+L"-"+std::to_wstring(::GetTickCount64());
    const auto file=::CreateFileW(temporary.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    DWORD written=0;bool ok=::WriteFile(file,bytes.data(),static_cast<DWORD>(bytes.size()),&written,nullptr)&&
        written==bytes.size()&&::FlushFileBuffers(file);
    ::CloseHandle(file);
    const auto still_plain=::GetFileAttributesW(parent.c_str());
    if(ok)ok=!control.cancelled.load()&&still_plain!=INVALID_FILE_ATTRIBUTES&&(still_plain&FILE_ATTRIBUTE_DIRECTORY)&&
        !(still_plain&FILE_ATTRIBUTE_REPARSE_POINT)&&::MoveFileExW(temporary.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH)!=FALSE;
    if(!ok){::DeleteFileW(temporary.c_str());return false;}
    return true;
}

inline ghost_import_result run_ghost_import(HWND owner,const std::filesystem::path& directory,
    const std::string& profile,const std::string& token,ghost_import_context& control){
    ghost_import_result result;result.profile=profile;
    const HRESULT init=::CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    if(FAILED(init)){result.status="Could not initialise the Ghost importer.";return result;}
    struct com_scope{~com_scope(){::CoUninitialize();}} scope;
    control.thread_id.store(::GetCurrentThreadId());
    bool published=false;
    try{
        if(control.cancelled.load()){result.status="Ghost import cancelled.";return result;}
        std::vector<wchar_t> filename(32768,L'\0');OPENFILENAMEW dialog{};
        dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=::IsWindow(owner)?owner:nullptr;
        dialog.lpstrFilter=L"Wouff Together ghost (*.wghost)\0*.wghost\0\0";
        dialog.lpstrFile=filename.data();dialog.nMaxFile=static_cast<DWORD>(filename.size());
        dialog.lpstrDefExt=L"wghost";dialog.lpstrTitle=L"Import a ghost file";
        dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_FILEMUSTEXIST|OFN_HIDEREADONLY|OFN_DONTADDTORECENT|OFN_ENABLEHOOK;
        dialog.lpfnHook=ghost_import_dialog_hook;dialog.lCustData=reinterpret_cast<LPARAM>(&control);
        const BOOL accepted=::GetOpenFileNameW(&dialog);
        const auto dialog_error=accepted?0u: ::CommDlgExtendedError();
        control.dialog.store(nullptr);
        if(!accepted||control.cancelled.load()){
            result.status=dialog_error&&!control.cancelled.load()?"Could not open the ghost file picker.":"Ghost import cancelled.";
            return result;
        }
        control.phase.store(1);
        const auto path=std::filesystem::path(filename.data());
        if(_wcsicmp(path.extension().c_str(),L".wghost")!=0){result.status="Choose a .wghost file.";return result;}
        const auto bytes=read_ghost_transfer_bytes(path,control);
        if(!bytes){result.status=control.cancelled.load()?"Ghost import cancelled.":"Ghost file is unreadable or larger than 32 MiB.";return result;}
        auto run=wouff::parse_ghost_transfer(*bytes,"SDK_27499314");
        if(!run){result.status="Invalid ghost data or different SDK. No file imported.";return result;}
        const auto label=wouff::make_imported_ghost_label(run->label,token);
        if(!label){result.status="Invalid imported ghost label.";return result;}
        run->label=*label;result.label=*label;
        std::ostringstream out;
        if(!wouff::write_ghost_archive(out,*run)){result.status="Could not serialize imported ghost.";return result;}
        auto serialized=out.str();
        std::istringstream check(serialized);
        auto preview=wouff::read_ghost_preview(check);
        if(!preview){result.status="Could not verify the imported archive.";return result;}
        if(control.cancelled.load()){result.status="Ghost import cancelled.";return result;}
        control.phase.store(2);
        std::filesystem::create_directories(directory);
        const auto dest=directory/(wouff::ghost_file_basename(*run)+".wghost");
        // Construct result state before publishing: allocation failure
        // after publication must not turn a successful save into a
        // claim that no file was imported.
        result.destination=dest;
        result.status="Imported "+result.label+". Saved to the ghost library.";
        if(!create_new_ghost_file(dest,serialized,control)){
            result.destination.clear();
            result.status=control.cancelled.load()?"Ghost import cancelled.":"Could not save imported ghost. Existing files are unchanged.";return result;
        }
        published=true;
        std::error_code ec;
        const auto modified=std::filesystem::last_write_time(dest,ec);
        if(!ec)result.candidate.emplace(ghost_import_result::preview_entry{dest,std::move(*preview),modified});
        return result;
    }catch(...){
        control.dialog.store(nullptr);
        if(!published)result.destination.clear();
        result.status=published?"Ghost archive saved; refresh the library to review it.":"Import failed. Existing archives are unchanged.";
        return result;
    }
}
}
