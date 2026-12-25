#pragma once
#include "settings_profiles_json.hpp"
#include <filesystem>
#include <fstream>
#include <chrono>
#include <atomic>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace wouff {
namespace fs=std::filesystem;
enum class profile_path_kind {missing,regular,directory,unsafe};
inline profile_path_kind profile_path_type(const fs::path& p) noexcept{
    std::error_code ec;
    const auto status=fs::symlink_status(p,ec);
    if(status.type()==fs::file_type::not_found)return profile_path_kind::missing;
    if(ec||fs::is_symlink(status))return profile_path_kind::unsafe;
#ifdef _WIN32
    const auto attrs=::GetFileAttributesW(p.c_str());
    if(attrs==INVALID_FILE_ATTRIBUTES||(attrs&FILE_ATTRIBUTE_REPARSE_POINT))return profile_path_kind::unsafe;
#endif
    if(fs::is_regular_file(status))return profile_path_kind::regular;
    if(fs::is_directory(status))return profile_path_kind::directory;
    return profile_path_kind::unsafe;
}
inline bool ensure_profile_directory(const fs::path& p){
    const auto type=profile_path_type(p);
    if(type==profile_path_kind::directory)return true;
    if(type!=profile_path_kind::missing)return false;
    std::error_code ec;return fs::create_directory(p,ec)&&!ec&&profile_path_type(p)==profile_path_kind::directory;
}
inline std::optional<profile_json> read_json_profile_file(const fs::path& p){
    try{
        if(profile_path_type(p)!=profile_path_kind::regular||fs::file_size(p)>2*1024*1024)return {};
        std::ifstream in(p,std::ios::binary);
        if(!in)return {};
        std::string bytes((std::istreambuf_iterator<char>(in)),{});
        if(bytes.size()>2*1024*1024||in.bad())return {};
        auto j=profile_json::parse(bytes,nullptr,false);
        if(j.is_discarded())return {};
        return j;
    }catch(...){return {};}
}
inline std::string profile_unique_suffix(){
    static std::atomic_uint64_t seq{0};
    return std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+"-"+std::to_string(++seq);
}
inline bool atomic_profile_json_write(const fs::path& target,const profile_json& json){
    fs::path tmp;
    try{
        const auto kind=profile_path_type(target);
        if(kind!=profile_path_kind::regular&&kind!=profile_path_kind::missing)return false;
        if(profile_path_type(target.parent_path())!=profile_path_kind::directory)return false;
        tmp=target;tmp+="."+profile_unique_suffix()+".tmp";
        if(profile_path_type(tmp)!=profile_path_kind::missing)return false;
        auto bytes=json.dump(2)+"\n";
        // Blank lines before top-level section titles preserve valid JSON,
        // while producing the clearly separated [CATEGORY] layout.
        const std::string section="\n  \"[";
        for(size_t pos=0;(pos=bytes.find(section,pos))!=std::string::npos;pos+=section.size()+1)
            bytes.insert(pos,1,'\n');
        if(bytes.size()>2*1024*1024)return false;
        {std::ofstream out(tmp,std::ios::binary);if(!out)return false;out.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));out.flush();out.close();}
        const auto check=read_json_profile_file(tmp);
        bool ok=check&&*check==json;
        if(ok){
#ifdef _WIN32
            ok=kind==profile_path_kind::regular?
               ::ReplaceFileW(target.c_str(),tmp.c_str(),nullptr,0,nullptr,nullptr)!=FALSE:
               ::MoveFileExW(tmp.c_str(),target.c_str(),MOVEFILE_WRITE_THROUGH)!=FALSE;
#else
            std::error_code ec;fs::rename(tmp,target,ec);ok=!ec;
#endif
        }
        if(!ok){std::error_code ec;fs::remove(tmp,ec);}
        return ok;
    }catch(...){if(!tmp.empty()){std::error_code ec;fs::remove(tmp,ec);}return false;}
}
class settings_profile_store {
    fs::path root_;
    static profile_json startup_json(const std::string& n){return {{"schema_version",1},{"startup_profile",n}};}
public:
    explicit settings_profile_store(fs::path p):root_(std::move(p)){}
    fs::path startup_path()const{return root_/"startup.json";}
    fs::path entry_path(const std::string& name)const{return root_/profile_directory_name(name)/"settings.json";}
    bool marker_exists()const{return profile_path_type(startup_path())==profile_path_kind::regular;}
    std::optional<settings_profiles> load()const{
        try{
            settings_profiles out;
            const auto root_type=profile_path_type(root_);
            if(root_type==profile_path_kind::missing)return out;
            if(root_type!=profile_path_kind::directory)return {};
            for(const auto& entry:fs::directory_iterator(root_)){
                // Never traverse symlinks, junctions or unrelated directories.
                if(profile_path_type(entry.path())!=profile_path_kind::directory)continue;
                const auto p=entry.path()/"settings.json";
                const auto kind=profile_path_type(p);
                if(kind==profile_path_kind::missing)continue;
                if(kind!=profile_path_kind::regular)return {};
                const auto json=read_json_profile_file(p);
                const auto profile=json?deserialize_profile_json(*json):std::nullopt;
                if(!profile||profile_key(entry.path().filename().string())!=profile_key(profile_directory_name(profile->name))||
                   !out.upsert(profile->name,profile->settings,false))return {};
            }
            std::sort(out.entries.begin(),out.entries.end(),[](const auto& a,const auto& b){return profile_key(a.name)<profile_key(b.name);});
            const auto marker=profile_path_type(startup_path());
            if(marker==profile_path_kind::missing)return out;
            auto meta=read_json_profile_file(startup_path());int version=0;std::string selected;
            if(!meta||!profile_read_value(*meta,"schema_version",version)||version!=1||
                !profile_read_value(*meta,"startup_profile",selected)||!valid_profile_name(selected))return {};
            // A user can remove a copied profile directory manually.
            if(out.contains(selected))out.startup=selected;
            return out;
        }catch(...){return {};}
    }
    bool write_startup(const settings_profiles& value)const{
        return value.contains(value.startup)&&ensure_profile_directory(root_)&&atomic_profile_json_write(startup_path(),startup_json(value.startup));
    }
    bool write_entry(const settings_profile& p,const mod_settings* expected=nullptr)const{
        try{
            settings_profiles builtins;
            if(!valid_profile_name(p.name)||builtins.builtin(p.name)||!valid_mod_settings(p.settings))return false;
            if(!ensure_profile_directory(root_))return false;
            const auto path=entry_path(p.name);
            if(!ensure_profile_directory(path.parent_path()))return false;
            const auto kind=profile_path_type(path);
            if(kind==profile_path_kind::regular){
                auto j=read_json_profile_file(path);auto existing=j?deserialize_profile_json(*j):std::nullopt;
                if(!existing||profile_key(existing->name)!=profile_key(p.name))return false;
                if(existing->settings==p.settings)return true;
                // Refuse to overwrite settings edited externally since load.
                if(!expected||existing->settings!=*expected)return false;
            }else if(kind!=profile_path_kind::missing||expected)return false;
            const auto j=serialize_profile_json(p);
            auto copy=deserialize_profile_json(j);
            return copy&&*copy==p&&atomic_profile_json_write(path,j);
        }catch(...){return false;}
    }
    // Migrating is additive: don't touch old V1-V6 flat files or overwrite
    // an existing conflicting JSON profile. Startup marker is committed last.
    std::optional<settings_profiles> migrate(const settings_profiles& legacy)const{
        if(marker_exists())return load();
        auto merged=load();if(!merged)return {};
        for(const auto& p:legacy.entries){
            const auto* old=merged->find(p.name);
            if(old&&*old!=p.settings)return {};
            if(!old&&!merged->upsert(p.name,p.settings,false))return {};
        }
        for(const auto& p:merged->entries)if(!write_entry(p))return {};
        merged->startup=legacy.startup;
        if(!merged->contains(merged->startup))merged->startup="Default";
        if(!write_startup(*merged))return {};
        return merged;
    }
    // A named profile can be changed, created, or removed by a single UI
    // action. Do not rewrite unrelated settings.json files.
    bool persist(const settings_profiles& before,const settings_profiles& after)const{
        if(!after.contains(after.startup))return false;
        try{
            if(!ensure_profile_directory(root_))return false;
            size_t changes=0;const settings_profile* added=nullptr;const settings_profile* removed=nullptr;
            const mod_settings* expected=nullptr;
            for(const auto& e:after.entries){
                const auto* old=before.find(e.name);
                if(!old||*old!=e.settings){++changes;added=&e;expected=old;}
            }
            for(const auto& e:before.entries)if(!after.find(e.name)){++changes;removed=&e;}
            if(changes>1)return false;
            if(added&&!write_entry(*added,expected))return false;
            // Commit a valid startup profile before hiding a deleted entry.
            const bool startup_changed=!marker_exists()||before.startup!=after.startup;
            if(startup_changed&&!write_startup(after))return false;
            if(removed){
                const auto p=entry_path(removed->name);
                auto j=read_json_profile_file(p);auto existing=j?deserialize_profile_json(*j):std::nullopt;
                if(!existing||existing->settings!=removed->settings||profile_key(existing->name)!=profile_key(removed->name)){
                    if(startup_changed)write_startup(before);return false;
                }
                // Do not remove the folder or other files. Preserve the
                // deleted contents in a uniquely named recoverable backup.
                fs::path backup=p;backup+=".deleted-"+profile_unique_suffix()+".bak";
                std::error_code ec;fs::rename(p,backup,ec);
                if(ec){if(startup_changed)write_startup(before);return false;}
            }
            return true;
        }catch(...){return false;}
    }
};
}
