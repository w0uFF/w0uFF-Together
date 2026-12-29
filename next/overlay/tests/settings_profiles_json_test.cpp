#include "features/discord_presence_payload.hpp"
#include "features/settings_profiles_store.hpp"
#include "features/global_preferences_json.hpp"
#include "features/ghost_library_policy.hpp"
#include <cassert>
#include <iostream>

int main(){
    using namespace wouff;
    {global_preferences_json g;g.menu_primary=0x70;g.menu_secondary=0x2d;g.discord_enabled=false;g.menu_open_at_startup=true;g.external_links="browser";g.hud_destination={{"obs_only","both"}};g.hud_background={{"green_screen","transparent"}};
     g.ghost_auto_cleanup=false;g.ghost_retention_days=45;g.ghost_favorites_only=true;g.diagnostic_console_visible=true;g.hud_windows[0]={100,200,500,250};
     const auto j=serialize_global_preferences(g);assert(deserialize_global_preferences(j)==g);
     auto bad=j;bad["discord_rich_presence"]="false";assert(!deserialize_global_preferences(bad));
     bad=j;bad["menu_primary_vk"]=g.menu_secondary;assert(!deserialize_global_preferences(bad));
     bad=j;bad["input_overlay_destination"]="invalid";assert(!deserialize_global_preferences(bad));
     bad=j;bad["menu_secondary_vk"]=-1;assert(!deserialize_global_preferences(bad));
     bad=j;bad["ghost_retention_days"]=0;assert(!deserialize_global_preferences(bad));
     bad=j;bad["timer_window"]={0,0,20,20};assert(!deserialize_global_preferences(bad));}

    {discord_activity activity{"Hell To Heaven","Race \xC2\xB7 4 players | 842m (Peak 910m) | Time left 01:39",0,2000};
     const auto msg=discord_presence_payload(activity,1234,"n1");
     assert(msg["cmd"]=="SET_ACTIVITY"&&msg["args"]["pid"]==1234&&msg["args"]["activity"]["type"]==0&&msg["args"]["activity"]["timestamps"]["end"]==2000);
     const auto serialized=nlohmann::json::parse(msg.dump());
     assert(serialized["args"]["activity"]["details"]=="Hell To Heaven"&&serialized["args"]["activity"]["state"]=="Race \xC2\xB7 4 players | 842m (Peak 910m) | Time left 01:39");
     assert(!msg["args"]["activity"].contains("secrets")&&!msg["args"]["activity"].contains("party")&&!msg["args"]["activity"]["timestamps"].contains("start"));
     assert(discord_presence_payload({},1234,"n2")["args"]["activity"].is_null());
     assert(std::string(discord_presence_app_id)=="1586491945708949536");
     const auto frame=discord_ipc_frame(1,"abc");assert(frame.size()==11&&frame[0]==1&&frame[4]==3&&frame[8]=='a'&&frame[10]=='c');
     assert(discord_ipc_frame(0,std::string(65537,'x')).empty());
    }
    mod_settings s;s.feature_mask=63;s.input=true;s.minimap=true;s.timer=true;s.splits=true;
    s.fly_scroll=false;s.fly_pitch=false;s.fly_hold=true;s.fly_speed=1725.f;s.race_seconds=900;s.ghost_limit=16;
    s.ghost_model=false;s.ghost_height=false;s.ghost_cards=false;s.ghost_cancel_on_assist=true;s.ghost_opacity=.63f;
    s.ghost_auto_record=false;s.ghost_auto_play=true;s.ghost_auto_best=true;s.ghost_compatible_only=false;
    s.ghost_selection.push_back({"Classic","DEV-36-66","test1"});s.telemetry_detailed=false;
    s.action_keys={{'A','B','C','D','E','F','G'}};s.hud.input={true,2,47};s.hud.race={true,98,1};
    s.hud.ghost={true,0,100};s.hud.timer={true,34,73};s.hud.coordinates={true,60,14};s.hud.race_cards={true,81,91};
    s.foot=true;s.hitbox=true;s.nearby=true;s.radius=400.f;s.segments=66;s.color={{.1f,.2f,.3f,.4f}};
    settings_profile entry{"MyCfg1",s};
    auto j=serialize_profile_json(entry);assert(j["[FLY]"]["fly_enabled"].is_boolean()&&j["[FLY]"]["fly_enabled"]==true);
    auto roundtrip=deserialize_profile_json(profile_json::parse(j.dump(2)));assert(roundtrip&&*roundtrip==entry);
    auto old_timing=j;old_timing.erase("timing_rta");old_timing.erase("save_both_timing_methods");assert(deserialize_profile_json(old_timing)==entry);
    auto timing=entry;timing.settings.timing_rta=false;timing.settings.save_both_timing_methods=false;
    auto timing_json=serialize_profile_json(timing);assert(timing_json["timing_rta"]==false&&timing_json["save_both_timing_methods"]==false&&deserialize_profile_json(timing_json)==timing);
    auto invalid_timing=timing_json;invalid_timing["timing_rta"]="false";assert(!deserialize_profile_json(invalid_timing));
    invalid_timing=timing_json;invalid_timing["save_both_timing_methods"]=1;assert(!deserialize_profile_json(invalid_timing));
    {settings_profiles legacy_timing;assert(legacy_timing.upsert(timing.name,timing.settings,false));std::stringstream out;assert(write_settings_profiles(out,legacy_timing)&&out.str().starts_with("WOUFF_SETTINGS_V12"));auto round=read_settings_profiles(out);assert(round&&*round==legacy_timing);}
    auto old_autosplit=j;old_autosplit.erase("splits_auto");assert(deserialize_profile_json(old_autosplit)==entry);
    auto manual=entry;manual.settings.splits_auto=false;
    auto manual_json=serialize_profile_json(manual);assert(manual_json["splits_auto"]==false&&deserialize_profile_json(manual_json)==manual);
    auto malformed=manual_json;malformed["splits_auto"]="false";assert(!deserialize_profile_json(malformed));
    settings_profiles manual_profiles;assert(manual_profiles.upsert(manual.name,manual.settings,false));
    std::stringstream manual_text;assert(write_settings_profiles(manual_text,manual_profiles)&&manual_text.str().starts_with("WOUFF_SETTINGS_V11")&&read_settings_profiles(manual_text)==manual_profiles);
    auto old_reset=j;old_reset.erase("[RESET]");assert(deserialize_profile_json(old_reset)==entry);
    auto old_split_source=j;old_split_source.erase("splits_path");old_split_source.erase("splits_map");old_split_source.erase("splits_match_legacy");old_split_source.erase("splits_match_corporate");old_split_source.erase("splits_auto_save");
    assert(deserialize_profile_json(old_split_source)==entry);
    auto linked=entry;linked.settings.splits_source={R"(C:\Users\runner\Documents\LiveSplits\ChainedTogetherAny.lss)","L_Game02",false};
    assert(valid_split_source(linked.settings.splits_source));
    auto linked_json=serialize_profile_json(linked);assert(linked_json["splits_path"]==linked.settings.splits_source.path);
    assert(deserialize_profile_json(linked_json)==linked);
    auto external=old_split_source;external["splits_path"]=linked.settings.splits_source.path;assert(deserialize_profile_json(external)==linked);
    auto disabled=linked;disabled.settings.splits_auto_save=false;
    assert(deserialize_profile_json(serialize_profile_json(disabled))==disabled);
    auto invalid_auto=linked_json;invalid_auto["splits_auto_save"]="false";assert(!deserialize_profile_json(invalid_auto));
    settings_profiles off_profiles;assert(off_profiles.upsert(disabled.name,disabled.settings,false));
    std::stringstream off_text;assert(write_settings_profiles(off_text,off_profiles));assert(read_settings_profiles(off_text)==off_profiles);
    auto second=linked;second.settings.splits_source.map="L_ReturnToHell_P";assert(deserialize_profile_json(serialize_profile_json(second))==second);
    for(auto invalid:{"https://example.test/a.lss",R"(\\server\file.lss)",R"(C:relative.lss)",R"(C:\file.exe)",R"(C:\file.lss:stream)"}){
        auto bad=linked_json;bad["splits_path"]=invalid;assert(!deserialize_profile_json(bad));
    }
    auto invalid_map=linked_json;invalid_map["splits_map"]="Workshop";assert(!deserialize_profile_json(invalid_map));
    settings_profiles linked_profiles;assert(linked_profiles.upsert(linked.name,linked.settings,false));
    std::stringstream linked_text;assert(write_settings_profiles(linked_text,linked_profiles));assert(linked_text.str().starts_with("WOUFF_SETTINGS_V9"));assert(read_settings_profiles(linked_text)==linked_profiles);

    auto corp=linked;corp.settings.splits_source.map="L_ReturnToHell_P";corp.settings.splits_source.match_corporate=false;
    assert(deserialize_profile_json(serialize_profile_json(corp))==corp);
    auto legacy_corp=serialize_profile_json(corp);legacy_corp.erase("splits_match_corporate");auto corp_default=deserialize_profile_json(legacy_corp);
    assert(corp_default&&corp_default->settings.splits_source.match_corporate);
    settings_profiles corp_profiles;assert(corp_profiles.upsert(corp.name,corp.settings,false));std::stringstream corp_text;
    assert(write_settings_profiles(corp_text,corp_profiles)&&corp_text.str().starts_with("WOUFF_SETTINGS_V10")&&read_settings_profiles(corp_text)==corp_profiles);
    auto old_ghost=j;old_ghost["[GHOSTS]"].erase("playback_limit");assert(deserialize_profile_json(old_ghost)==entry);
    auto high=entry;high.settings.ghost_playback_limit=100;high.settings.ghost_limit=75;high.settings.ghost_selection.clear();
    for(int i=0;i<100;++i)high.settings.ghost_selection.push_back({"L_Game02","SDK_27499314","Run_"+std::to_string(i)});
    auto high_json=serialize_profile_json(high);assert(deserialize_profile_json(high_json)==high);
    auto invalid_limit=high_json;invalid_limit["[GHOSTS]"]["playback_limit"]=101;assert(!deserialize_profile_json(invalid_limit));
    invalid_limit=high_json;invalid_limit["[GHOSTS]"]["playback_limit"]=0;assert(!deserialize_profile_json(invalid_limit));
    invalid_limit=high_json;invalid_limit["[GHOSTS]"]["playback_limit"]=9.5;assert(!deserialize_profile_json(invalid_limit));
    high.settings.ghost_selection.push_back({"L_Game02","SDK_27499314","Run_extra"});assert(!deserialize_profile_json(serialize_profile_json(high)));

    auto reset_selection=entry;reset_selection.settings.reset_behavior=2;
    assert(deserialize_profile_json(serialize_profile_json(reset_selection))==reset_selection);
    auto invalid_reset=j;invalid_reset["[RESET]"]["behavior"]=3;assert(!deserialize_profile_json(invalid_reset));
    auto broken=j;broken["[FLY]"]["fly_enabled"]="true";assert(!deserialize_profile_json(broken));
    broken=j;broken["[RACE]"]["duration_seconds"]=std::uint64_t(1)<<40;assert(!deserialize_profile_json(broken));
    broken=j;broken["[HUD]"]["layout"]["race_cards"]["horizontal"]=101;assert(!deserialize_profile_json(broken));
    broken=j;broken["schema_version"]=2;assert(!deserialize_profile_json(broken));
    broken=j;broken["[GHOSTS]"]["limit"]=1.5;assert(!deserialize_profile_json(broken));
    // Existing JSON and V1-V6 profiles must continue saving every run.
    auto pre_filter=j;pre_filter["[GHOSTS]"].erase("minimum_run_to_save");
    assert(deserialize_profile_json(pre_filter)==entry);
    auto filtered=entry;filtered.settings.ghost_save_minimum={ghost_save_mode::either,150,3};
    auto filtered_json=serialize_profile_json(filtered);
    assert(filtered_json["[GHOSTS]"]["minimum_run_to_save"]["mode"]=="height_or_duration");
    assert(deserialize_profile_json(filtered_json)==filtered);
    broken=filtered_json;broken["[GHOSTS]"]["minimum_run_to_save"]["mode"]="unknown";assert(!deserialize_profile_json(broken));
    broken=filtered_json;broken["[GHOSTS]"]["minimum_run_to_save"]["minimum_height_m"]=0;assert(!deserialize_profile_json(broken));
    broken=filtered_json;broken["[GHOSTS]"]["minimum_run_to_save"]["minimum_duration_minutes"]=121;assert(!deserialize_profile_json(broken));
    for(auto mode:{ghost_save_mode::all,ghost_save_mode::height,ghost_save_mode::duration,ghost_save_mode::either,ghost_save_mode::both}){
        ghost_save_filter f{mode,100000,120};assert(unpack_ghost_save_filter(pack_ghost_save_filter(f))==f);
    }
    const auto f=filtered.settings.ghost_save_minimum;
    assert(ghost_save_threshold_met({},0.,0));
    assert(!ghost_save_threshold_met(f,149.99,179999));
    assert(ghost_save_threshold_met(f,150.,0));
    assert(ghost_save_threshold_met(f,0.,180000));
    assert(ghost_save_threshold_met(f,std::nullopt,180000));
    auto both=f;both.mode=ghost_save_mode::both;
    assert(!ghost_save_threshold_met(both,150.,179999));
    assert(!ghost_save_threshold_met(both,149.99,180000));
    assert(ghost_save_threshold_met(both,150.,180000));
    auto height=f;height.mode=ghost_save_mode::height;
    assert(!ghost_save_threshold_met(height,149.99,999999));
    assert(ghost_save_threshold_met(height,150.,1));
    auto duration=f;duration.mode=ghost_save_mode::duration;
    assert(!ghost_save_threshold_met(duration,99999.,179999));
    assert(ghost_save_threshold_met(duration,0.,180000));
    // Peak is not final altitude: falling after reaching the threshold still qualifies.
    ghost_run peak_run{"Classic","Build","Peak",false,{{0,0,0,1000,0},{500,0,0,16000,0},{1000,0,0,1000,0}}};
    peak_run.floor_cm=1000.;
    const auto stats=summarize_ghost(peak_run);
    assert(ghost_save_threshold_met(height,ghost_height_m(stats.peak_z_cm,stats.floor_cm.value_or(peak_run.poses.front().z)),stats.duration_ms));
    peak_run.floor_cm.reset();
    assert(ghost_save_threshold_met(height,ghost_height_m(stats.peak_z_cm,peak_run.poses.front().z),stats.duration_ms));
    assert(profile_directory_name("MyCfg1")=="MyCfg1");
    assert(profile_directory_name("../test")=="%2E%2E%2Ftest");
    assert(profile_directory_name("CON")!="CON");
    assert(profile_directory_name("a%b")!=profile_directory_name("a/b"));
    assert(profile_directory_name("a.b")!="a.b");
    const auto temp=fs::temp_directory_path()/("wouff-profile-test-"+profile_unique_suffix());
    fs::create_directory(temp);
    const auto flat=temp/"settings_profiles_v6.txt";
    settings_profiles legacy;assert(legacy.upsert("MyCfg1",s,false));assert(legacy.upsert("MyCfg2",mod_settings{},false));
    legacy.startup="MyCfg1";{std::ofstream f(flat);assert(write_settings_profiles(f,legacy));}
    std::ifstream input(flat);const auto loaded_legacy=read_settings_profiles(input);assert(loaded_legacy&&*loaded_legacy==legacy);
    settings_profile_store store(temp/"Profiles");auto migrated=store.migrate(*loaded_legacy);
    assert(migrated&&*migrated==legacy&&fs::exists(flat));
    assert(fs::exists(temp/"Profiles"/"MyCfg1.json"));
    assert(store.marker_exists()&&store.load()==migrated);
    {std::ifstream input_json(store.entry_path("MyCfg1"),std::ios::binary);
     std::string formatted((std::istreambuf_iterator<char>(input_json)),{});
     assert(formatted.find("\n\n  \"[FLY]\"")!=std::string::npos);
     assert(formatted.find("\n\n  \"[GHOSTS]\"")!=std::string::npos);}

    // Current session metadata is a read-only indication of the applied
    // profile, independent of startup. Existing v2 files migrate additively.
    assert(store.write_active_profile(std::string("MYCFG1"),1,std::string("known_override"),std::string("baseline")));
    auto active_meta=read_json_profile_file(store.startup_path());assert(active_meta);
    assert((*active_meta)["active_profile"]=="MyCfg1"&&(*active_meta)["active_profile_id"]=="mycfg1");
    assert((*active_meta)["active_profile_file"]=="MyCfg1.json"&&(*active_meta)["active_profile_kind"]=="saved");
    assert((*active_meta)["startup_profile"]=="MyCfg1"&&(*active_meta)["bhop_patch"]=="gpt"&&(*active_meta)["movement_blueprint_check"]=="known_override"&&(*active_meta)["movement_base_fingerprint"]=="baseline");
    for(const auto& [key,expected]:std::array<std::pair<int,const char*>,4>{{{2,"claude"},{0,"vanilla"},{-1,"unknown"},{1,"gpt"}}}){
        assert(store.write_active_profile(std::string("MyCfg1"),key));
        auto observed=read_json_profile_file(store.startup_path());assert(observed&&(*observed)["bhop_patch"]==expected&&(*observed)["startup_profile"]=="MyCfg1");
    }
    assert(store.write_active_profile(std::string("Speedrun Training")));
    active_meta=read_json_profile_file(store.startup_path());assert(active_meta&&(*active_meta)["active_profile_kind"]=="built_in"&&(*active_meta)["active_profile_file"].is_null());
    assert(!store.write_active_profile(std::string("Nonexistent"))&&read_json_profile_file(store.startup_path())==active_meta);
    assert(store.write_active_profile(std::nullopt));
    active_meta=read_json_profile_file(store.startup_path());assert(active_meta&&(*active_meta)["active_profile"].is_null()&&(*active_meta)["active_profile_kind"]=="unsaved");
    assert(store.write_active_profile(std::string("MyCfg1")));
    assert(store.migrate(legacy)==migrated); // migration idempotent
    const auto pre_update=store.load();assert(pre_update);
    auto filtered_update=*pre_update;
    assert(filtered_update.upsert("MyCfg1",filtered.settings,true));
    assert(store.persist(*pre_update,filtered_update)&&store.load()==filtered_update);
    assert(store.persist(filtered_update,*pre_update)&&store.load()==pre_update);
    const auto before=store.load();assert(before);
    auto changed=*before;s.fly_speed=2000;assert(changed.upsert("MyCfg1",s,true));
    const auto untouched=read_json_profile_file(store.entry_path("MyCfg2"));
    assert(store.persist(*before,changed));assert(store.load()==changed);
    assert(read_json_profile_file(store.entry_path("MyCfg2"))==untouched);
    auto next=changed;next.startup="MyCfg2";assert(store.persist(changed,next));assert(store.load()==next);
    active_meta=read_json_profile_file(store.startup_path());assert(active_meta&&(*active_meta)["startup_profile"]=="MyCfg2"&&(*active_meta)["active_profile"]=="MyCfg1"&&(*active_meta)["bhop_patch"]=="gpt");
    assert(store.write_active_profile(std::string("MyCfg2")));
    assert(read_json_profile_file(store.entry_path("MyCfg2"))==untouched);
    // Rename preserves serialized settings and extension fields, retargets
    // startup, rejects duplicates, built-ins and case-only Windows paths.
    settings_profile_store renames(temp/"RenameProfiles");
    settings_profiles original;
    assert(original.upsert("Original",s,false));assert(original.upsert("Other",s,false));
    original.startup="Original";
    assert(renames.write_entry({"Original",s}));assert(renames.write_entry({"Other",s}));
    assert(renames.write_startup(original));assert(renames.write_active_profile(std::string("Original")));
    auto original_json=read_json_profile_file(renames.entry_path("Original"));
    assert(original_json);(*original_json)["future_field"]="preserved";
    assert(atomic_profile_json_write(renames.entry_path("Original"),*original_json));
    auto invalid_rename=original;
    assert(!invalid_rename.rename("Original","Other"));
    assert(!invalid_rename.rename("Original","Default"));
    assert(!invalid_rename.rename("Default","Custom"));
    assert(!invalid_rename.rename("Original","original"));
    assert(!invalid_rename.rename("Original"," "));
    assert(invalid_rename==original);
    auto renamed=original;assert(renamed.rename("Original","New name"));
    assert(renamed.startup=="New name"&&*renamed.find("New name")==s&&!renamed.find("Original"));
    std::string active_name="ORIGINAL",unrelated_name="Other";
    retarget_profile_reference(active_name,"Original","New name");retarget_profile_reference(unrelated_name,"Original","New name");
    assert(active_name=="New name"&&unrelated_name=="Other");
    assert(renames.rename_entry(original,renamed,"Original","New name"));
    assert(!fs::exists(renames.entry_path("Original"))&&renames.load()->startup=="New name");
    assert(renames.write_active_profile(std::string("New name")));
    auto renamed_meta=read_json_profile_file(renames.startup_path());assert(renamed_meta&&(*renamed_meta)["active_profile_file"]=="New name.json");
    auto renamed_json=read_json_profile_file(renames.entry_path("New name"));assert(renamed_json);
    (*original_json)["name"]="New name";assert(*renamed_json==*original_json);
    assert(!renames.rename_entry(original,renamed,"Original","New name")); // stale source
    auto live=*renames.load();auto blocked=live;assert(blocked.rename("New name","Blocked"));
    assert(renames.write_entry({"Blocked",s}));
    assert(!renames.rename_entry(live,blocked,"New name","Blocked")); // never overwrite
    assert(renames.load()->startup=="New name"&&renames.load()->find("New name"));
    // Copy an independent profile JSON while the game is closed.
    settings_profile_store foreign(temp/"External");assert(foreign.write_entry({"Imported",s}));
    fs::copy_file(foreign.entry_path("Imported"),store.entry_path("Imported"));
    auto imported=store.load();assert(imported&&imported->find("Imported")&&*imported->find("Imported")==s);
    // External edits cannot be overwritten by a stale session.
    auto modified=serialize_profile_json({"MyCfg1",s});modified["[FLY]"]["speed"]=2200;
    assert(atomic_profile_json_write(store.entry_path("MyCfg1"),modified));
    auto stale=*imported;s.fly_speed=3000;assert(stale.upsert("MyCfg1",s,true));assert(!store.persist(*imported,stale));
    assert(read_json_profile_file(store.entry_path("MyCfg1"))==modified);
    auto actual=store.load();assert(actual);
    auto removed=*actual;assert(removed.remove("MyCfg2"));assert(removed.startup=="Default");
    assert(store.persist(*actual,removed));assert(store.load()==removed);assert(!fs::exists(store.entry_path("MyCfg2")));
    active_meta=read_json_profile_file(store.startup_path());assert(active_meta&&(*active_meta)["active_profile"].is_null());
    bool backup=false;for(auto& file:fs::directory_iterator(store.entry_path("MyCfg2").parent_path()))if(file.path().extension()==".bak")backup=true;assert(backup);
    // Migrate the previous private nested JSON layout without losing startup.
    settings_profile_store old_layout(temp/"OldLayout");
    assert(ensure_profile_directory(temp/"OldLayout"));
    for(const auto& e:legacy.entries){
        auto path=temp/"OldLayout"/profile_directory_name(e.name);
        assert(ensure_profile_directory(path));
        assert(atomic_profile_json_write(path/"settings.json",serialize_profile_json(e)));
    }
    assert(atomic_profile_json_write(old_layout.startup_path(),{{"schema_version",1},{"startup_profile","MyCfg1"}}));
    assert(old_layout.upgrade_layout()==legacy);
    assert(fs::exists(old_layout.entry_path("MyCfg1"))&&fs::exists(temp/"OldLayout"/"MyCfg1"/"settings.json"));
    auto old_deleted=*old_layout.load();assert(old_deleted.remove("MyCfg2"));
    assert(old_layout.persist(legacy,old_deleted));assert(old_layout.upgrade_layout()==old_deleted);
    assert(old_layout.write_entry({"startup",s}));
    assert(old_layout.entry_path("startup")!=old_layout.startup_path());
    assert(old_layout.load()->find("startup"));
    // Conflicting migration preserves existing JSON and the original legacy.
    settings_profile_store conflicting(temp/"Conflict");assert(conflicting.write_entry({"MyCfg1",mod_settings{}}));
    assert(!conflicting.migrate(legacy));assert(!conflicting.marker_exists());assert(conflicting.load()->choose("MyCfg1")==mod_settings{});
    // Malformed data remains intact and must not be accepted or overwritten.
    {std::ofstream out(store.entry_path("Imported"));out<<"{invalid";}
    assert(!store.load());assert(!store.write_entry({"Imported",s}));
    const auto policy_path=temp/"GhostLibrary"/"library.json";
    const auto default_policy=load_ghost_library_policy(policy_path);assert(default_policy&&!default_policy->auto_cleanup);
    auto policy=*default_policy;policy.auto_cleanup=true;policy.retention_days=30;
    const ghost_profile_choice favorite{"Classic","SDK_27499314","Favorite"},old{"Classic","SDK_27499314","Old"},saved{"Classic","SDK_27499314","Saved"};
    policy.favorites.push_back(favorite);
    assert(save_ghost_library_policy(policy_path,*default_policy,policy));
    assert(load_ghost_library_policy(policy_path)==policy);
    const auto now=fs::file_time_type::clock::now();
    assert(ghost_cleanup_due(policy,old,now-std::chrono::hours(24*31),now,{}));
    assert(!ghost_cleanup_due(policy,favorite,now-std::chrono::hours(24*31),now,{}));
    assert(!ghost_cleanup_due(policy,saved,now-std::chrono::hours(24*31),now,{saved}));
    assert(!ghost_cleanup_due(policy,old,now-std::chrono::hours(24*29),now,{}));
    assert(!ghost_cleanup_due(*default_policy,old,now-std::chrono::hours(24*300),now,{}));
    assert(!ghost_cleanup_due(policy,old,now+std::chrono::hours(24),now,{}));
    const auto archive=policy_path.parent_path();
    const auto make_ghost=[&](const std::string& label,int age){
        auto path=archive/(label+".wghost");
        ghost_run run{"Classic","SDK_27499314",label,false,{{0,0,0,100,0},{50,10,0,110,0}}};
        {std::ofstream f(path);assert(write_ghost_archive(f,run));}
        fs::last_write_time(path,now-std::chrono::hours(24LL*age));
        return path;
    };
    const auto fpath=make_ghost("Favorite",60),spath=make_ghost("Saved",60),opath=make_ghost("Old",60),recent=make_ghost("Recent",2);
    const auto idle=[](){return true;};
    assert(!expire_ghost_file(archive,fpath,policy,{},now,idle)&&fs::exists(fpath));
    assert(!expire_ghost_file(archive,spath,policy,{saved},now,idle)&&fs::exists(spath));
    assert(!expire_ghost_file(archive,recent,policy,{},now,idle)&&fs::exists(recent));
    assert(!expire_ghost_file(archive,opath,*default_policy,{},now,idle)&&fs::exists(opath));
    assert(!expire_ghost_file(archive,opath,policy,{},now,[]{return false;})&&fs::exists(opath));
    const auto size=fs::file_size(opath);
    assert(expire_ghost_file(archive,opath,policy,{},now,idle)==size&&!fs::exists(opath));
    auto outside=temp/"Outside.wghost";fs::copy_file(fpath,outside);
    assert(!expire_ghost_file(archive,outside,policy,{},now,idle)&&fs::exists(outside));
    const auto invalid=archive/"invalid.wghost";{std::ofstream f(invalid);f<<"unrelated";}
    fs::last_write_time(invalid,now-std::chrono::hours(24*60));
    assert(!expire_ghost_file(archive,invalid,policy,{},now,idle)&&fs::exists(invalid));
    assert(!save_ghost_library_policy(policy_path,*default_policy,policy)); // stale disk state
    auto bad=serialize_ghost_library_policy(policy);bad["retention_days"]=0;
    assert(!deserialize_ghost_library_policy(bad));
    bad=serialize_ghost_library_policy(policy);bad["favorites"].push_back(bad["favorites"][0]);
    assert(!deserialize_ghost_library_policy(bad));
    {std::ofstream out(policy_path);out<<"{invalid";}
    assert(!load_ghost_library_policy(policy_path));
    fs::remove_all(temp);
    std::cout<<"settings profiles JSON tests passed\n";
}
