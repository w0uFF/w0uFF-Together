#include "features/settings_profiles_store.hpp"
#include <cassert>
#include <iostream>

int main(){
    using namespace wouff;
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
    auto broken=j;broken["[FLY]"]["fly_enabled"]="true";assert(!deserialize_profile_json(broken));
    broken=j;broken["[RACE]"]["duration_seconds"]=std::uint64_t(1)<<40;assert(!deserialize_profile_json(broken));
    broken=j;broken["[HUD]"]["layout"]["race_cards"]["horizontal"]=101;assert(!deserialize_profile_json(broken));
    broken=j;broken["schema_version"]=2;assert(!deserialize_profile_json(broken));
    broken=j;broken["[GHOSTS]"]["limit"]=1.5;assert(!deserialize_profile_json(broken));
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
    assert(fs::exists(temp/"Profiles"/"MyCfg1"/"settings.json"));
    assert(store.marker_exists()&&store.load()==migrated);
    {std::ifstream input_json(store.entry_path("MyCfg1"),std::ios::binary);
     std::string formatted((std::istreambuf_iterator<char>(input_json)),{});
     assert(formatted.find("\n\n  \"[FLY]\"")!=std::string::npos);
     assert(formatted.find("\n\n  \"[GHOSTS]\"")!=std::string::npos);}

    assert(store.migrate(legacy)==migrated); // migration idempotent
    const auto before=store.load();assert(before);
    auto changed=*before;s.fly_speed=2000;assert(changed.upsert("MyCfg1",s,true));
    const auto untouched=read_json_profile_file(store.entry_path("MyCfg2"));
    assert(store.persist(*before,changed));assert(store.load()==changed);
    assert(read_json_profile_file(store.entry_path("MyCfg2"))==untouched);
    auto next=changed;next.startup="MyCfg2";assert(store.persist(changed,next));assert(store.load()==next);
    // Copy an independent profile directory while the game is closed.
    settings_profile_store foreign(temp/"External");assert(foreign.write_entry({"Imported",s}));
    fs::copy(foreign.entry_path("Imported").parent_path(),store.entry_path("Imported").parent_path(),fs::copy_options::recursive);
    auto imported=store.load();assert(imported&&imported->find("Imported")&&*imported->find("Imported")==s);
    // External edits cannot be overwritten by a stale session.
    auto modified=serialize_profile_json({"MyCfg1",s});modified["[FLY]"]["speed"]=2200;
    assert(atomic_profile_json_write(store.entry_path("MyCfg1"),modified));
    auto stale=*imported;s.fly_speed=3000;assert(stale.upsert("MyCfg1",s,true));assert(!store.persist(*imported,stale));
    assert(read_json_profile_file(store.entry_path("MyCfg1"))==modified);
    auto actual=store.load();assert(actual);
    auto removed=*actual;assert(removed.remove("MyCfg2"));assert(removed.startup=="Default");
    assert(store.persist(*actual,removed));assert(store.load()==removed);assert(!fs::exists(store.entry_path("MyCfg2")));
    bool backup=false;for(auto& file:fs::directory_iterator(store.entry_path("MyCfg2").parent_path()))if(file.path().extension()==".bak")backup=true;assert(backup);
    // Conflicting migration preserves existing JSON and the original legacy.
    settings_profile_store conflicting(temp/"Conflict");assert(conflicting.write_entry({"MyCfg1",mod_settings{}}));
    assert(!conflicting.migrate(legacy));assert(!conflicting.marker_exists());assert(conflicting.load()->choose("MyCfg1")==mod_settings{});
    // Malformed data remains intact and must not be accepted or overwritten.
    {std::ofstream out(store.entry_path("Imported"));out<<"{invalid";}
    assert(!store.load());assert(!store.write_entry({"Imported",s}));
    fs::remove_all(temp);
    std::cout<<"settings profiles JSON tests passed\n";
}
