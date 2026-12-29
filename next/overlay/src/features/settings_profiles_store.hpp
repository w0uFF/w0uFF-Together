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
inline bool atomic_profile_json_write(const fs::path& target,const profile_json& json,bool create_only=false){
    fs::path tmp;
    try{
        const auto kind=profile_path_type(target);
        if(kind!=profile_path_kind::regular&&kind!=profile_path_kind::missing)return false;
        if(create_only&&kind!=profile_path_kind::missing)return false;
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
            std::error_code ec;
            if(create_only){fs::create_hard_link(tmp,target,ec);ok=!ec;if(ok){std::error_code cleanup;fs::remove(tmp,cleanup);}}
            else{fs::rename(tmp,target,ec);ok=!ec;}
#endif
        }
        if(!ok){std::error_code ec;fs::remove(tmp,ec);}
        return ok;
    }catch(...){if(!tmp.empty()){std::error_code ec;fs::remove(tmp,ec);}return false;}
}
class settings_profile_store {
    fs::path root_;
    static profile_json startup_json(const std::string& n){return {{"schema_version",2},{"startup_profile",n}};}
public:
    explicit settings_profile_store(fs::path p):root_(std::move(p)){}
    fs::path startup_path()const{return root_/"startup.json";}
    fs::path entry_path(const std::string& name)const{
        auto stem=profile_directory_name(name);
        // Keep the metadata filename reserved, including case variants.
        if(profile_key(stem)=="startup"){
            constexpr char hex[]="0123456789ABCDEF";
            const auto c=static_cast<unsigned char>(stem[0]);
            stem="%"+std::string{hex[c>>4],hex[c&15]}+stem.substr(1);
        }
        return root_/(stem+".json");
    }
    bool marker_exists()const{return profile_path_type(startup_path())==profile_path_kind::regular;}
    std::optional<settings_profiles> load(bool include_legacy_folders=false)const{
        try{
            settings_profiles out;
            const auto root_type=profile_path_type(root_);
            if(root_type==profile_path_kind::missing)return out;
            if(root_type!=profile_path_kind::directory)return {};
            for(const auto& entry:fs::directory_iterator(root_)){
                const auto kind=profile_path_type(entry.path());
                const bool nested=include_legacy_folders&&kind==profile_path_kind::directory;
                const auto p=nested?entry.path()/"settings.json":entry.path();
                if(!nested&&(profile_key(p.extension().string())!=".json"||
                    profile_key(p.filename().string())=="startup.json"))continue;
                const auto file_kind=profile_path_type(p);
                if(nested&&file_kind==profile_path_kind::missing)continue;
                if(file_kind!=profile_path_kind::regular)return {};
                const auto json=read_json_profile_file(p);
                const auto profile=json?deserialize_profile_json(*json):std::nullopt;
                if(!profile)return {};
                const auto expected=nested?profile_directory_name(profile->name):entry_path(profile->name).filename().string();
                if(profile_key(entry.path().filename().string())!=profile_key(expected))return {};
                const auto* old=out.find(profile->name);
                if(old){if(*old!=profile->settings)return {};}
                else if(!out.upsert(profile->name,profile->settings,false))return {};
            }
            std::sort(out.entries.begin(),out.entries.end(),[](const auto& a,const auto& b){return profile_key(a.name)<profile_key(b.name);});
            if(profile_path_type(startup_path())==profile_path_kind::missing)return out;
            auto meta=read_json_profile_file(startup_path());int version=0;std::string selected;
            if(!meta||!profile_read_value(*meta,"schema_version",version)||(version!=2&&version!=1)||
                !profile_read_value(*meta,"startup_profile",selected)||!valid_profile_name(selected))return {};
            if(out.contains(selected))out.startup=selected;
            return out;
        }catch(...){return {};}
    }
    // Upgrade the unpublished nested JSON layout exactly once. Preserve
    // old directories as backups; the v2 marker prevents deleted profiles
    // from being resurrected on subsequent launches.
    std::optional<settings_profiles> upgrade_layout()const{
        const auto kind=profile_path_type(startup_path());
        if(kind==profile_path_kind::regular){
            auto meta=read_json_profile_file(startup_path());int version=0;
            if(!meta||!profile_read_value(*meta,"schema_version",version))return {};
            if(version==2)return load();
            if(version!=1)return {};
        }else if(kind!=profile_path_kind::missing)return {};
        auto merged=load(true);if(!merged)return {};
        for(const auto& p:merged->entries)if(!write_entry(p))return {};
        if(!write_startup(*merged))return {};
        return merged;
    }
    // Current session selection is informational: startup_profile continues
    // to control the next launch. Named presets have an exact, case-folded
    // key and a relative JSON filename; built-ins need no separate file.
    profile_json active_fields(const settings_profiles& value,const std::optional<std::string>& active)const{
        profile_json fields={{"active_profile",nullptr},{"active_profile_id",nullptr},{"active_profile_file",nullptr},{"active_profile_kind","unsaved"}};
        if(!active||!value.contains(*active))return fields;
        std::string canonical=*active;
        if(value.builtin(canonical)){
            canonical=profile_key(canonical)=="default"?"Default":"Speedrun Training";
            fields["active_profile_kind"]="built_in";
        }else{
            for(const auto& entry:value.entries)if(profile_key(entry.name)==profile_key(canonical)){canonical=entry.name;break;}
            fields["active_profile_kind"]="saved";
            fields["active_profile_file"]=entry_path(canonical).filename().string();
        }
        fields["active_profile"]=canonical;fields["active_profile_id"]=profile_key(canonical);
        return fields;
    }
    // This reports the installed Wouff B-Hop PAK at game startup. It is
    // deliberately not an editable request to mount/unmount a live PAK.
    static const char* installed_bhop_patch_name(int known){
        switch(known){case 0:return "vanilla";case 1:return "gpt";case 2:return "claude";default:return "unknown";}
    }
    bool write_active_profile(const std::optional<std::string>& active,std::optional<int> installed_bhop=std::nullopt,const std::optional<std::string>& movement_check=std::nullopt,const std::optional<std::string>& base_fingerprint=std::nullopt)const{
        try{
            const auto value=load();if(!value||(active&&!value->contains(*active)))return false;
            auto meta=read_json_profile_file(startup_path());if(!meta||!meta->is_object())return false;
            auto result=*meta;result.update(active_fields(*value,active));
            if(installed_bhop)result["bhop_patch"]=installed_bhop_patch_name(*installed_bhop);
            if(movement_check)result["movement_blueprint_check"]=*movement_check;
            if(base_fingerprint)result["movement_base_fingerprint"]=base_fingerprint->empty()?profile_json(nullptr):profile_json(*base_fingerprint);
            if(result==*meta)return true;
            // Do not touch profile settings or write over a changed startup selection.
            if(read_json_profile_file(startup_path())!=meta)return false;
            return atomic_profile_json_write(startup_path(),result);
        }catch(...){return false;}
    }
    bool write_startup(const settings_profiles& value)const{
        if(!value.contains(value.startup)||!ensure_profile_directory(root_))return false;
        auto meta=startup_json(value.startup);
        // Startup edits, migration and rename/delete must not silently erase
        // the current-session marker, unknown metadata or an external edit.
        const auto previous=read_json_profile_file(startup_path());
        if(profile_path_type(startup_path())==profile_path_kind::regular&&(!previous||!previous->is_object()))return false;
        if(previous){meta=*previous;meta.update(startup_json(value.startup));}
        std::string name;std::optional<std::string> active;
        if(previous&&profile_read_value(*previous,"active_profile",name))active=name;
        meta.update(active_fields(value,active));
        return atomic_profile_json_write(startup_path(),meta);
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
        if(marker_exists())return upgrade_layout();
        auto merged=load(true);if(!merged)return {};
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
    // Rename is a recoverable multi-file transaction: publish a new file
    // without replacement, retarget startup, then archive the original.
    // The old JSON remains recoverable even if a process crashes mid-rename.
    bool rename_entry(const settings_profiles& before,const settings_profiles& after,
        const std::string& old_name,const std::string& new_name)const{
        try{
            auto expected=before;
            if(!expected.rename(old_name,new_name)||expected!=after)return false;
            const auto old=std::find_if(before.entries.begin(),before.entries.end(),[&](const auto& p){return profile_key(p.name)==profile_key(old_name);});
            if(old==before.entries.end())return false;
            const auto source=entry_path(old->name),target=entry_path(new_name);
            if(profile_key(source.filename().string())==profile_key(target.filename().string())||
                profile_path_type(target)!=profile_path_kind::missing)return false;
            const auto actual=load();if(!actual||actual->startup!=before.startup||actual->contains(new_name))return false;
            const auto original=read_json_profile_file(source);
            const auto decoded=original?deserialize_profile_json(*original):std::nullopt;
            if(!decoded||*decoded!=*old)return false;
            auto renamed=*original;renamed["name"]=new_name;
            const auto verified=deserialize_profile_json(renamed);
            if(!verified||verified->name!=new_name||verified->settings!=old->settings)return false;
            if(!atomic_profile_json_write(target,renamed,true))return false;
            const auto remove_own_target=[&]{
                // Never delete a replacement edited by another process.
                if(read_json_profile_file(target)==std::optional<profile_json>{renamed}){
                    std::error_code ec;fs::remove(target,ec);return !ec;
                }
                return false;
            };
            const bool startup_changed=before.startup!=after.startup;
            if(startup_changed&&!write_startup(after)){remove_own_target();return false;}
            const auto rollback=[&]{
                // If startup cannot be restored, keep both profile files so
                // the saved startup reference still resolves on restart.
                if(!startup_changed||write_startup(before))remove_own_target();
            };
            if(read_json_profile_file(source)!=original){rollback();return false;}
            fs::path backup=source;backup+=".renamed-"+profile_unique_suffix()+".bak";
            if(profile_path_type(backup)!=profile_path_kind::missing){rollback();return false;}
            std::error_code ec;fs::rename(source,backup,ec);
            if(ec){rollback();return false;}
            return true;
        }catch(...){return false;}
    }
    // A named profile can be changed, created, or removed by a single UI
    // action. Do not rewrite unrelated named JSON files.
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
