#pragma once
#include <cstdint>
#include <filesystem>
#include <limits>
#include <optional>
#include <string>
#include <string_view>

namespace wouff {
// The timestamp records removal into Trash, not the age of the run itself.
// Unmarked existing files get a fresh grace period when adopted.
inline constexpr std::wstring_view ghost_trash_prefix=L"WouffTrash-v1_";
inline constexpr uint64_t ghost_trash_retention_seconds=24ull*60ull*60ull;
inline std::wstring ghost_trash_name(std::wstring_view original,uint64_t removed_at,uint64_t serial){
    return std::wstring(ghost_trash_prefix)+std::to_wstring(removed_at)+L"_"+std::to_wstring(serial)+L"_"+std::wstring(original);
}
inline std::optional<uint64_t> ghost_trash_removed_at(std::wstring_view name) noexcept {
    if(!name.starts_with(ghost_trash_prefix)||!name.ends_with(L".wghost"))return {};
    name.remove_prefix(ghost_trash_prefix.size());
    const auto sep=name.find(L'_');
    if(sep==std::wstring_view::npos||sep==0||sep>20)return {};
    uint64_t stamp=0;
    for(const auto ch:name.substr(0,sep)){
        if(ch<L'0'||ch>L'9')return {};
        const auto digit=static_cast<uint64_t>(ch-L'0');
        if(stamp>(std::numeric_limits<uint64_t>::max()-digit)/10)return {};
        stamp=stamp*10+digit;
    }
    name.remove_prefix(sep+1);
    const auto serial_end=name.find(L'_');
    if(!stamp||serial_end==std::wstring_view::npos||serial_end==0||serial_end+1==name.size())return {};
    for(const auto ch:name.substr(0,serial_end))if(ch<L'0'||ch>L'9')return {};
    if(name.substr(serial_end+1).find_first_of(L"/\\")!=std::wstring_view::npos)return {};
    return stamp;
}
inline bool ghost_trash_direct_archive(const std::filesystem::path& trash,const std::filesystem::path& path){
    return path.parent_path()==trash&&path.extension()==L".wghost";
}
inline bool ghost_trash_expired(std::wstring_view name,uint64_t now) noexcept {
    const auto stamp=ghost_trash_removed_at(name);
    return stamp&&now>=*stamp&&now-*stamp>=ghost_trash_retention_seconds;
}
}
