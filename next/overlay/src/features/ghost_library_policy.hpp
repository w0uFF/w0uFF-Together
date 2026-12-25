#pragma once
#include "settings_profiles_store.hpp"
#include "ghost_archive.hpp"

namespace wouff {
// Library-wide protection. Loading a profile must never turn on deletion,
// change retention, or remove a favorite.
struct ghost_library_policy {
    bool auto_cleanup=false;
    int retention_days=30;
    std::vector<ghost_profile_choice> favorites;
    bool operator==(const ghost_library_policy&)const=default;
    bool is_favorite(const ghost_profile_choice& id)const{
        return std::find(favorites.begin(),favorites.end(),id)!=favorites.end();
    }
};
inline ghost_profile_choice ghost_identity(const ghost_preview& p){return {p.map_key,p.build_key,p.label};}
inline bool valid_ghost_library_policy(const ghost_library_policy& p){
    if(p.retention_days<1||p.retention_days>365||p.favorites.size()>4096)return false;
    for(size_t i=0;i<p.favorites.size();++i){
        const auto& id=p.favorites[i];
        if(!valid_profile_ghost_token(id.map)||!valid_profile_ghost_token(id.build)||!valid_profile_ghost_token(id.label)||
           std::find(p.favorites.begin(),p.favorites.begin()+i,id)!=p.favorites.begin()+i)return false;
    }
    return true;
}
inline profile_json serialize_ghost_library_policy(const ghost_library_policy& p){
    profile_json favorites=profile_json::array();
    for(const auto& id:p.favorites)favorites.push_back({{"map",id.map},{"build",id.build},{"label",id.label}});
    return {{"schema_version",1},{"auto_cleanup",p.auto_cleanup},{"retention_days",p.retention_days},{"favorites",favorites}};
}
inline std::optional<ghost_library_policy> deserialize_ghost_library_policy(const profile_json& j){
    try{
        ghost_library_policy p;int version=0;
        if(!j.is_object()||!profile_read_value(j,"schema_version",version)||version!=1||
           !profile_read_value(j,"auto_cleanup",p.auto_cleanup)||!profile_read_value(j,"retention_days",p.retention_days))return {};
        const auto& f=j.at("favorites");if(!f.is_array()||f.size()>4096)return {};
        for(const auto& item:f){
            ghost_profile_choice id;
            if(!item.is_object()||!profile_read_value(item,"map",id.map)||!profile_read_value(item,"build",id.build)||
               !profile_read_value(item,"label",id.label))return {};
            p.favorites.push_back(std::move(id));
        }
        if(!valid_ghost_library_policy(p))return {};
        return p;
    }catch(...){return {};}
}
inline bool ghost_cleanup_due(const ghost_library_policy& p,const ghost_profile_choice& id,
    fs::file_time_type modified,fs::file_time_type now,const std::vector<ghost_profile_choice>& protected_ids){
    if(!p.auto_cleanup||p.retention_days<1||p.retention_days>365||p.is_favorite(id)||
       std::find(protected_ids.begin(),protected_ids.end(),id)!=protected_ids.end()||modified>now)return false;
    return now-modified>=std::chrono::hours(24LL*p.retention_days);
}
// A single direct-child archive. Caller provides a fresh idle-state guard.
template<class StillIdle>
inline std::optional<std::uintmax_t> expire_ghost_file(const fs::path& directory,const fs::path& path,
    const ghost_library_policy& policy,const std::vector<ghost_profile_choice>& protected_ids,
    fs::file_time_type now,StillIdle still_idle){
    try{
        if(!policy.auto_cleanup||policy.retention_days<1||policy.retention_days>365||
           path.parent_path()!=directory||path.extension()!=".wghost"||
           profile_path_type(directory)!=profile_path_kind::directory||
           profile_path_type(path)!=profile_path_kind::regular||!still_idle())return {};
        std::error_code ec;
        const auto modified=fs::last_write_time(path,ec);
        if(ec||modified>now||now-modified<std::chrono::hours(24LL*policy.retention_days))return {};
        const auto bytes=fs::file_size(path,ec);
        if(ec||!bytes||bytes>ghost_transfer_max_bytes)return {};
        std::optional<ghost_preview> preview;
        {std::ifstream in(path,std::ios::binary);if(in)preview=read_ghost_preview(in);}
        if(!preview||!ghost_cleanup_due(policy,ghost_identity(*preview),modified,now,protected_ids))return {};
        if(!still_idle()||profile_path_type(directory)!=profile_path_kind::directory||
           profile_path_type(path)!=profile_path_kind::regular||fs::last_write_time(path,ec)!=modified||ec||
           fs::file_size(path,ec)!=bytes||ec)return {};
        if(!fs::remove(path,ec)||ec)return {};
        return bytes;
    }catch(...){return {};}
}
inline std::optional<ghost_library_policy> load_ghost_library_policy(const fs::path& path){
    if(profile_path_type(path.parent_path())==profile_path_kind::missing)return ghost_library_policy{};
    if(profile_path_type(path.parent_path())!=profile_path_kind::directory)return {};
    if(profile_path_type(path)==profile_path_kind::missing)return ghost_library_policy{};
    auto j=read_json_profile_file(path);return j?deserialize_ghost_library_policy(*j):std::nullopt;
}
inline bool save_ghost_library_policy(const fs::path& path,const ghost_library_policy& before,const ghost_library_policy& after){
    const auto existing=load_ghost_library_policy(path);
    return existing&&*existing==before&&valid_ghost_library_policy(after)&&ensure_profile_directory(path.parent_path())&&
        atomic_profile_json_write(path,serialize_ghost_library_policy(after));
}
}
