#include "gui/native_local_coop_test.hpp"
#if defined(WOUFF_LOCAL_COOP_TEST)
#include "features/local_coop_probe_policy.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/Engine_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/UMG_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/GS_Game_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/CustomGI_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/W_Lobby_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/w_char_setup_in_lobby_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/BP_LobbyCharacter_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/ChainedTogether_classes.hpp"
#include <windows.h>
#include <array>
#include <vector>
#include <memory>
#include <optional>
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/S_CharacterChain_structs.hpp"
#include <filesystem>
#include <fstream>
#include <string>
#include <sstream>
#include <algorithm>
#include <cstdio>
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/S_CharacterHeadBody_structs.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/S_CharacterHair_structs.hpp"
#include <mutex>
#include <atomic>
#include <imgui.h>
#include "hooks/hooking.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/BPF_Sumo_CharacterFunctions_classes.hpp"
namespace big::native_local_coop_test {
using namespace SDK;
using wouff::local_coop_probe::signals;
static std::filesystem::path game_dir(){
 wchar_t path[32768]{};auto n=GetModuleFileNameW(nullptr,path,32768);
 if(!n||n>=32768)return {};
 return std::filesystem::path(path).parent_path();
}
static std::string last_status,last_roster,last_action,last_written,last_catalog;
static std::mutex feedback_mutex;
static std::string feedback="Open Locker to choose individual outfits.";
static std::atomic_bool feedback_visible{false};
static void message(const std::string& value){std::lock_guard<std::mutex> l(feedback_mutex);feedback=value;}
void draw_status(){if(!feedback_visible.load())return;std::string value;{std::lock_guard<std::mutex> l(feedback_mutex);value=feedback;}auto* dl=ImGui::GetForegroundDrawList();if(!dl)return;const auto size=ImGui::CalcTextSize(value.c_str());const auto width=ImGui::GetIO().DisplaySize.x;ImVec2 p(std::max(12.f,(width-size.x)/2.f),22.f);dl->AddRectFilled(ImVec2(p.x-10,p.y-6),ImVec2(p.x+size.x+10,p.y+size.y+6),IM_COL32(18,20,28,220),5.f);dl->AddText(p,IM_COL32(240,240,240,255),value.c_str());}
static bool disabled_by_fault=false;
static void status(const std::string& msg) noexcept {
 try{
  last_status=msg;
  const std::string output=msg+"\n"+(last_catalog.empty()?"":"\nNative catalog counts:\n"+last_catalog)+(last_action.empty()?"":"\nLast selection: "+last_action+"\n")+(last_roster.empty()?"":"\nLast verified local roster:\n"+last_roster);
  if(last_written==output)return;
  last_written=output;
  auto dir=game_dir();if(dir.empty())return;
  auto path=dir/L"WouffLocalCoopTest-status.txt";
  auto attr=GetFileAttributesW(path.c_str());
  if(attr!=INVALID_FILE_ATTRIBUTES&&(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return;
  std::ofstream out(path,std::ios::trunc);if(out)out<<output;
 }catch(...){}
}
bool enabled() noexcept {
 if(disabled_by_fault)return false;
 try{
  auto dir=game_dir();if(dir.empty())return false;
  auto path=dir/L"WouffLocalCoopTest.enabled";
  auto attr=GetFileAttributesW(path.c_str());
  if(attr==INVALID_FILE_ATTRIBUTES||(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return false;
  std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in||in.tellg()!=8)return false;
  in.seekg(0);char value[8]{};return bool(in.read(value,8))&&std::string(value,8)=="27499314";
 }catch(...){return false;}
}
void fault() noexcept {disabled_by_fault=true;feedback_visible.store(false);status("Probe disabled after a native exception. Close the game and remove this test DLL.");}
static bool alive(UObject* obj,int index) {
 if(!obj||index<0||!UObject::GObjects.GetTypedPtr())return false;
 auto& all=*UObject::GObjects;
 return index<all.NumElements&&all.GetByIndex(index)==obj&&UKismetSystemLibrary::IsValid(obj);
}
static bool exact(UObject* obj,UClass* cls) {
 return obj&&cls&&obj->Class==cls&&alive(obj,obj->Index);
}
static bool compatible(UWorld* world) {
 if(!world||!world->VTable)return false;
 const auto base=reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
 const auto expected=reinterpret_cast<void*>(base+Offsets::ProcessEvent);
 if(!base||reinterpret_cast<void**>(world->VTable)[Offsets::ProcessEventIdx]!=expected)return false;
 MEMORY_BASIC_INFORMATION mbi{};
 return VirtualQuery(expected,&mbi,sizeof(mbi))&&mbi.State==MEM_COMMIT&&
  (mbi.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY));
}
static std::array<Uw_char_setup_in_lobby_C*,4> children(UW_Lobby_C* lobby) {
 return {lobby->w_char_setup_in_lobby_1,lobby->w_char_setup_in_lobby_2,lobby->w_char_setup_in_lobby_3,lobby->w_char_setup_in_lobby_4};
}
struct state {
 UWorld* world=nullptr;int world_id=-1;AGS_Game_C* game=nullptr;int game_id=-1;
 UW_Lobby_C* lobby=nullptr;int lobby_id=-1;unsigned players=0;
 APlayerController* pc=nullptr;int pc_id=-1;bool active=false;
 std::array<ABP_LobbyCharacter_C*,4> actors{};std::array<int,4> actor_ids{};
 wouff::local_coop_probe::stability stable{};
};
static state session;
static bool in_viewport(UW_Lobby_C* lobby,AGS_Game_C* game,APlayerController* pc){
 if(!lobby||!game||!pc||!lobby->IsInViewport()||!lobby->IsVisible()||lobby->GetRenderOpacity()<=0.01f||
  UGameplayStatics::GetGameState(lobby)!=game)return false;
 auto* owner=lobby->GetOwningPlayer();
 return owner==pc||(!owner&&UGameplayStatics::GetPlayerController(lobby,0)==pc);
}
static UW_Lobby_C* find_lobby(AGS_Game_C* game,APlayerController* pc) {
 auto* cls=UW_Lobby_C::StaticClass();if(!cls||!UObject::GObjects.GetTypedPtr())return nullptr;
 if(alive(session.lobby,session.lobby_id)&&session.lobby->Class==cls&&in_viewport(session.lobby,game,pc))return session.lobby;
 auto& all=*UObject::GObjects;if(all.NumElements<=0||all.NumElements>3000000)return nullptr;
 for(int i=0;i<all.NumElements;++i){
  auto* o=all.GetByIndex(i);
  if(!o||o->Class!=cls||!alive(o,i))continue;
  auto* lobby=static_cast<UW_Lobby_C*>(o);
  if(in_viewport(lobby,game,pc))return lobby;
 }
 return nullptr;
}
static DWORD game_thread=0;
static bool hook_ready=false;
static UFunction* shared_click=nullptr;
static bool active_session(){
 if(!session.active||!alive(session.world,session.world_id)||!alive(session.game,session.game_id)||!alive(session.pc,session.pc_id)||!alive(session.lobby,session.lobby_id))return false;
 auto* w=session.world;auto* g=session.game;auto* pc=session.pc;
 if(w->GameState!=g||!w->AuthorityGameMode||!g->HasAuthority()||!pc->HasAuthority()||!pc->IsLocalPlayerController()||g->GameBegun||g->IsResetting||static_cast<int>(g->Selected_Game_Mode)==5||!in_viewport(session.lobby,g,pc))return false;
 auto* raw=w->OwningGameInstance;
 if(!raw||!raw->IsA(UCustomGI_C::StaticClass())||!UKismetSystemLibrary::IsStandalone(w))return false;
 auto* gi=static_cast<UCustomGI_C*>(raw);
 return gi->LocalMultiplayerMode&&!gi->HostingOnlineSession&&gi->PlayersInSession==static_cast<int>(session.players);
}
struct outfit {int gender=0,head=0,body=0,hair=0,chain=0;E_ChoosenChar character{};};
static bool same(const outfit& a,const outfit& b){return a.gender==b.gender&&a.head==b.head&&a.body==b.body&&a.hair==b.hair&&a.chain==b.chain&&a.character==b.character;}
static bool arrays_ready(AGS_Game_C* g,int count){
 return count>=2&&count<=4&&g->LobbyChars.Num()>=count&&g->LocalMpChosenChars.Num()>=count&&g->SumoCharacterGenderArray.Num()>=count&&g->SumoCharacterHeadArray.Num()>=count&&g->SumoCharacterBodyArray.Num()>=count&&g->SumoCharacterHairArray.Num()>=count;
}
static outfit actor_outfit(ABP_LobbyCharacter_C* a){return {a->ChosenGender,a->ChosenHead,a->ChosenBody,a->ChosenHair,a->ChosenChain,a->Chosen_Char};}
static bool native_actor_readback(ABP_LobbyCharacter_C* a,const outfit& expected){
 int index=-1,g=-1,h=-1,b=-1,hair=-1,chain=-1;
 a->GetCharacterOutfit(&index,&g,&h,&b,&hair,&chain);
 return index==a->PlayerIndex&&g==expected.gender&&h==expected.head&&b==expected.body&&hair==expected.hair&&chain==expected.chain;
}
static outfit gs_outfit(AGS_Game_C* g,int i){return {g->SumoCharacterGenderArray[i],g->SumoCharacterHeadArray[i],g->SumoCharacterBodyArray[i],g->SumoCharacterHairArray[i],g->SumoCharacterChain,g->LocalMpChosenChars[i]};}
static void apply_values(ABP_LobbyCharacter_C* a,AGS_Game_C* g,int i,const outfit& av,const outfit& gv){
 a->SetChosenGender(av.gender);a->SetChosenBody(av.body);a->SetChosenHead(av.head);a->SetChosenHair(av.hair);a->SetChosenChar(av.character);
 // Chain remains the same shared native value. Never call SetChosenChain.
 g->SetLocalMP_ChosenChar(gv.character,i);
 g->SetLocalMP_ChosenSumoCharacter(gv.gender,gv.head,gv.body,gv.hair,i,gv.chain);
}

using B=UBPF_Sumo_CharacterFunctions_C;
struct item {int index=-1;std::wstring id;std::string name;std::wstring set;};
struct set_item {std::string name;int head=-1,body=-1,hair=-1;};
struct gender_catalog {std::vector<item> heads,bodies,hairs;std::vector<set_item> sets;};
struct catalog {std::array<gender_catalog,2> gender;std::vector<std::wstring> chains;std::vector<item> owned_chains;};
struct view_model {unsigned long long generation=0,revision=0;unsigned players=0;int chain=-1;std::array<outfit,4> actual{};std::shared_ptr<const catalog> items;bool ready=false;std::string result;};
struct apply_request {unsigned long long generation=0;unsigned player=0;int gender=-1,head=-1,body=-1,hair=-1;int shared_chain=-1;};
static std::mutex menu_mutex;
static view_model menu_view;
static std::optional<apply_request> request;
static std::atomic_bool request_open{false};
static std::atomic_bool request_pending{false};
static std::atomic_bool restoring{false};
struct retained_outfits {UCustomGI_C* gi=nullptr;int id=-1;unsigned players=0;bool ran=false;unsigned cursor=0;std::array<std::optional<apply_request>,4> slots{};std::optional<int> chain;};
static retained_outfits retained;
static std::shared_ptr<const catalog> available_catalog;
static unsigned long long generation_counter=0;
static unsigned long long active_generation=0;
static unsigned long long revision_counter=0;
static std::wstring copy_id(const FString& value){
 if(value.Num()<=0)return {};
 if(value.Num()>257||!value.CStr()||value.CStr()[value.Num()-1]!=0)return {};
 return std::wstring(value.CStr(),static_cast<size_t>(value.Num()-1));
}
static std::string copy_name(const FString& value,const std::wstring& fallback){
 if(value.Num()>0&&value.Num()<=257&&value.CStr()&&value.CStr()[value.Num()-1]==0){auto result=value.ToString();if(!result.empty())return result;}
 return FString(fallback.c_str()).ToString();
}
static const item* by_index(const std::vector<item>& values,int index){
 auto x=std::find_if(values.begin(),values.end(),[&](const item& a){return a.index==index;});return x==values.end()?nullptr:&*x;
}
static const item* by_id(const std::vector<item>& values,const std::wstring& id){
 auto x=std::find_if(values.begin(),values.end(),[&](const item& a){return a.id==id;});return x==values.end()?nullptr:&*x;
}
static bool completionist_unlocked(const FString& id,APlayerController* pc){
 if(id.Num()<=1)return true;
 if(id.Num()>257||!id.CStr()||id.CStr()[id.Num()-1]!=0)return false;
 bool locked=true;B::Is_Completionist_Locked(id,pc,&locked);return !locked;
}
static bool lock_check(int index,bool male,int type,APlayerController* pc){
 if(index<0||index>=512)return false;
 bool locked=true;FString why{};
 if(type==0)B::IsHeadItemLocked(index,male,pc,&locked,&why);
 else if(type==1)B::IsOutfitItemLocked(index,male,pc,&locked,&why);
 else if(type==2)B::IsHairItemLocked(index,male,pc,&locked,&why);
 else return false;
 return !locked;
}
// Incremental game-thread catalog construction. Native arrays are retrieved
// once per gender/category, then processed in short bounded batches; never
// run Blueprint calls or transfer UE pointers on the render thread.
struct category_counts {int native=0,shown=0,locked=0,completionist=0,invalid=0;std::string details;};
static UChainedTogetherDLC* ownership_subsystem(){
 auto* cls=UChainedTogetherDLC::StaticClass();if(!cls||!USubsystemBlueprintLibrary::StaticClass())return nullptr;
 auto* sub=USubsystemBlueprintLibrary::GetEngineSubsystem(cls);
 return sub&&exact(sub,cls)?static_cast<UChainedTogetherDLC*>(sub):nullptr;
}
static std::string native_ownership_evidence(const FString& name){
 if(name.Num()<=1)return "no DLC";
 const auto id=copy_id(name);if(id.empty())return "DLC metadata unavailable";
 auto* sub=ownership_subsystem();if(!sub)return "ownership subsystem unavailable";
 return name.ToString()+(sub->IsDLCOwned(name)?" owned by game":" not owned by game");
}
struct catalog_builder {
 std::shared_ptr<catalog> data;
 int stage=0,index=0;bool loaded=false,failed=false;
 TArray<FS_CharacterHeadBody> hb{};
 TArray<FS_CharacterHair> hr{};TArray<FS_CharacterChain> chains{};
 std::vector<std::wstring> seen;
 std::array<category_counts,9> counts{};ULONGLONG ownership_refreshed_at=0;
};
static catalog_builder builder;
static std::atomic_int catalog_progress{0};
static void catalog_fail(){builder.failed=true;catalog_progress.store(-1);message("Native Locker catalog unavailable. No outfits changed.");}
static void catalog_summary(){
 std::ostringstream s;const char* labels[]={"Male heads","Male outfits","Male hair","Male sets","Female heads","Female outfits","Female hair","Female sets","Shared chains"};
 for(int i=0;i<9;++i){const auto& c=builder.counts[i];s<<labels[i]<<": native="<<c.native<<" shown="<<c.shown<<" locked="<<c.locked<<" completionist="<<c.completionist<<" invalid="<<c.invalid<<"\n"<<c.details;}
 last_catalog=s.str();
}
static void catalog_step(APlayerController* pc){
 if(available_catalog||builder.failed||!pc)return;
 if(!builder.data){
  if(!B::StaticClass()){catalog_fail();return;}
  builder.data=std::make_shared<catalog>();
  // Ask the native game subsystem to refresh its own entitlement cache once.
  // Never synthesize ownership or override its category/selection verdict.
  if(auto* sub=ownership_subsystem()){sub->RefreshOwnerships();builder.ownership_refreshed_at=GetTickCount64();}
  return;
 }
 if(builder.ownership_refreshed_at&&GetTickCount64()-builder.ownership_refreshed_at<500)return;
 const auto time=GetTickCount64();int budget=8;
 while(budget-->0&&GetTickCount64()-time<3&&!available_catalog&&!builder.failed){
  if(builder.stage==8){
   if(!builder.loaded){
    FS_CharacterChain chosen{};B::Get_Chain_Data(0,pc,&builder.chains,&chosen);
    if(builder.chains.Num()<1||builder.chains.Num()>512){catalog_fail();break;}
    builder.loaded=true;builder.index=0;builder.counts[8].native=builder.chains.Num();catalog_progress.store(8);break;
   }
   if(builder.index>=builder.chains.Num()){
    catalog_summary();available_catalog=builder.data;catalog_progress.store(9);
    status("Local Co-op Locker catalog ready: native owned options loaded.");message("Open Locker to choose individual outfits.");break;
   }
   const int i=builder.index++;const auto& x=builder.chains[i];
   const auto id=copy_id(x.ID_77_16F8B0974189DB56D57F3B9F3AF98180);
   builder.data->chains.push_back(id); // retain original native indices, even locked ones
   bool locked=true;FString why{};const bool male=session.actors[0]&&session.actors[0]->ChosenGender==0;
   B::IsChainItemLocked(i,male,pc,&locked,&why);
   const auto name=copy_name(x.ChainName_60_7CDEAB514AF9325F734B0D9B50AAC22A,id);
   auto& counts=builder.counts[8];
   const bool completion=completionist_unlocked(x.CompletionistName_80_0A0E50204AF926621531CAA763D72E2E,pc);
   if(wouff::local_coop_probe::catalog_allowed(!id.empty(),i,!locked,completion)){builder.data->owned_chains.push_back({i,id,name,{}});++counts.shown;}
   else if(locked){++counts.locked;counts.details+="  Native locked: "+name+" ("+native_ownership_evidence(x.DLCName_73_5C1191A047DC2F68704A08BD28E60F55)+")\n";}
   else if(!completion){++counts.completionist;counts.details+="  Completionist: "+name+"\n";}else ++counts.invalid;
   continue;
  }
  const int gender=builder.stage/4,type=builder.stage%4;const bool male=gender==0;auto& dst=builder.data->gender[gender];
  if(!builder.loaded){
   builder.index=0;builder.seen.clear();builder.hb={};builder.hr={};
   if(type==0)B::Get_Character_Heads(male,pc,&builder.hb);
   else if(type==1)B::Get_Character_Outfits(male,pc,&builder.hb);
   else if(type==2)B::Get_Character_Hair(male,pc,&builder.hr);
   if(type==3){
    for(const auto* values:{&dst.heads,&dst.bodies,&dst.hairs})for(const auto& item:*values)if(!item.set.empty()&&std::find(builder.seen.begin(),builder.seen.end(),item.set)==builder.seen.end())builder.seen.push_back(item.set);
   }
   const int count=type==2?builder.hr.Num():type==3?static_cast<int>(builder.seen.size()):builder.hb.Num();
   builder.counts[builder.stage].native=count;
   if(type!=3&&(count<1||count>512)){catalog_fail();break;}
   builder.loaded=true;catalog_progress.store(builder.stage);break; // native list call is one frame's step
  }
  const int count=type==2?builder.hr.Num():type==3?static_cast<int>(builder.seen.size()):builder.hb.Num();
  if(builder.index>=count){++builder.stage;builder.loaded=false;continue;}
  const int i=builder.index++;auto& counts=builder.counts[builder.stage];
  if(type==0||type==1){
   const auto& x=builder.hb[i];const auto id=copy_id(x.ID_59_0071305E4DEA9541189AD69BD9A1761D);
   // Original tested Head enumeration, now unchanged and shared with Outfit:
   // native list position + ordinary category lock and completionist verdict.
   // Native ID conversion and whole-selection ownership are checked at apply.
   const bool unlocked=lock_check(i,male,type,pc);
   const bool completion=completionist_unlocked(x.CompletionistName_62_30FC6B364434055787400CB750072E82,pc);
   const auto name=copy_name(x.Name_5_005986E8458D383913198CB4BAAD50AF,id);
   if(wouff::local_coop_probe::catalog_allowed(!id.empty(),i,unlocked,completion)){
    auto& target=type==0?dst.heads:dst.bodies;target.push_back({i,id,name,copy_id(x.OutfitSet_56_12555E13470B8B47670D399ACDE5A1DB)});++counts.shown;
   }else if(!unlocked){++counts.locked;counts.details+="  Native locked: "+name+" ("+native_ownership_evidence(x.DLCName_53_54FA61D5430A532A687985A0CC9FF655)+")\n";}
   else if(!completion){++counts.completionist;counts.details+="  Completionist: "+name+"\n";}else ++counts.invalid;
  }else if(type==2){
   const auto& x=builder.hr[i];const auto id=copy_id(x.ID_54_B80E0C9142E79456AC09BE81E25F6479);
   // A native no-hair item may have an empty ID; accept only a real named
   // catalog entry with native unlocked result, never a missing record.
   const auto name=copy_name(x.Name_32_280E2A2242B521F8426807A5B3F88E39,id);
   const bool unlocked=lock_check(i,male,2,pc);
   const bool completion=completionist_unlocked(x.CompletionistName_64_36B300CD4F08C597E548BBA655B0DE2F,pc);
   if(wouff::local_coop_probe::catalog_allowed(!id.empty()||!name.empty(),i,unlocked,completion)){dst.hairs.push_back({i,id,name.empty()?"No hair":name,copy_id(x.OutfitSet_51_17A5175E44045FFC992987A78C8D6E79)});++counts.shown;}
   else if(!unlocked){++counts.locked;counts.details+="  Native locked: "+name+" ("+native_ownership_evidence(x.DLCName_57_858EB9904B4136FA476652940632AF9B)+")\n";}
   else if(!completion){++counts.completionist;counts.details+="  Completionist: "+name+"\n";}else ++counts.invalid;
  }else{
   const auto& set=builder.seen[i];
   FString h{},b{},hair{},set_name(set.c_str());
   B::GetHeadItemForSet(male,set_name,pc,&h);B::GetOutfitItemForSet(male,set_name,pc,&b);B::GetHairItemForSet(male,set_name,pc,&hair);
   const auto hid=copy_id(h),bid=copy_id(b),haid=copy_id(hair);
   const auto* hi=hid.empty()?nullptr:by_id(dst.heads,hid);
   const auto* bi=bid.empty()?nullptr:by_id(dst.bodies,bid);
   const auto* hai=haid.empty()?nullptr:by_id(dst.hairs,haid);
   if(wouff::local_coop_probe::set_allowed(!hid.empty(),hi!=nullptr,!bid.empty(),bi!=nullptr,!haid.empty(),hai!=nullptr)){
    dst.sets.push_back({hi?hi->name:bi?bi->name:hai->name,hi?hi->index:-1,bi?bi->index:-1,hai?hai->index:-1});++counts.shown;
   }else ++counts.invalid;
  }
 }
}
static void publish_menu(bool ready,const std::string& result={}){
 view_model next{};next.ready=ready;next.generation=active_generation;next.revision=revision_counter;next.players=ready?session.players:0;next.items=ready?available_catalog:nullptr;
 if(ready)next.chain=session.game->SumoCharacterChain;
 if(ready)for(unsigned i=0;i<session.players;++i){if(!alive(session.actors[i],session.actor_ids[i])){next.ready=false;next.players=0;break;}next.actual[i]=actor_outfit(session.actors[i]);}
 std::lock_guard<std::mutex> l(menu_mutex);
 next.result=result.empty()?(menu_view.generation==next.generation?menu_view.result:std::string{}):result;menu_view=std::move(next);
 if(!ready||!menu_view.ready){request.reset();request_pending.store(false);}
}
static void invalidate_menu(){
 session.active=false;feedback_visible.store(false);request_open.store(false);active_generation=0;publish_menu(false);
}
static void finish_request(const std::string& value){
 last_action=value;status(value);message(value);++revision_counter;
 publish_menu(active_session(),value);
 request_pending.store(false);
}
static bool catalog_selection(const apply_request& r,outfit& out,std::string& reason){
 if(!available_catalog||r.gender<0||r.gender>1){reason="Choose a valid gender.";return false;}
 auto* pc=session.pc;bool male=r.gender==0;const auto& cat=available_catalog->gender[r.gender];
 const item* head=by_index(cat.heads,r.head),*body=by_index(cat.bodies,r.body),*hair=by_index(cat.hairs,r.hair);
 if(!head||!body||!hair){reason="Choose owned head, outfit and hair.";return false;}
 const int chain=session.game->SumoCharacterChain;
 if(chain<0||chain>=static_cast<int>(available_catalog->chains.size())){reason="Shared chain is not verified; no outfit changed.";return false;}
 int hi=-1,bi=-1,hai=-1;
 FString head_id(head->id.c_str()),body_id(body->id.c_str()),hair_id(hair->id.c_str());
 B::Head_Item_to_Index(head_id,male,pc,&hi);B::OutfitItemToIndex(body_id,male,pc,&bi);B::HairItemToIndex(hair_id,male,pc,&hai);
 if(hi!=r.head||bi!=r.body||hai!=r.hair){reason="Native catalog changed; reopen the locker.";return false;}
 if(!lock_check(hi,male,0,pc)||!lock_check(bi,male,1,pc)||!lock_check(hai,male,2,pc)){reason="An item is no longer unlocked.";return false;}
 // Borrow immutable ID buffers for native read-only Blueprint parameters only.
 // Never write these strings to a UObject property or persistent locker.
 FS_PlayerCharacterSetup native{};
 native.Gender_13_3D54FC2148D87EE65FEDE7B20A4AAF9D=r.gender;
 native.HeadId_5_59C823BA43743C981F7CFAACB577B568=head_id;
 native.OufitId_8_1EBDE44C48E966F26F928BA3615010BF=body_id;
 native.HairId_10_403BA91041F196A4EA42838468A6A76D=hair_id;
 native.ChainId_12_D026AEED4E4059803035EB953FA2689D=FString(available_catalog->chains[chain].c_str());
 bool dlc=true,completionist=true;
 B::Locker_Selection_Has_Locked_DLCItems(native,pc,&dlc);
 B::Locker_Selection_Has_Locked_Completionist_Items(native,pc,pc,&completionist);
 if(dlc){reason="Native DLC entitlement denied this outfit.";return false;}
 if(completionist){reason="Native completionist entitlement denied this outfit.";return false;}
 out={r.gender,hi,bi,hai,chain,E_ChoosenChar::NewEnumerator1};return true;
}
static void apply_request_on_game_thread(const apply_request& r){
 if(!enabled()||!active_session()||r.generation!=active_generation||r.player>=session.players){finish_request("Lobby changed; selection not applied.");return;}
 const int i=static_cast<int>(r.player),n=static_cast<int>(session.players);auto* g=session.game;
 const std::string prefix="Player "+std::to_string(i+1)+": ";
 if(!arrays_ready(g,n)){finish_request(prefix+"Game state not ready.");return;}
 std::array<outfit,4> old_actor{},old_gs{};
 for(int p=0;p<n;++p){
  auto* a=session.actors[p];
  if(!alive(a,session.actor_ids[p])||g->LobbyChars[p]!=a){finish_request(prefix+"Native roster changed.");return;}
  bool ready=false;a->IsInitiallised(&ready);if(!ready){finish_request(prefix+"Actor not ready.");return;}
  old_actor[p]=actor_outfit(a);old_gs[p]=gs_outfit(g,p);
  if(!native_actor_readback(a,old_actor[p])){finish_request(prefix+"Native actor data changed.");return;}
 }
 if(r.shared_chain>=0){
  const int chain=r.shared_chain;
  const auto* entry=available_catalog?by_index(available_catalog->owned_chains,chain):nullptr;
  if(!entry){finish_request("Shared chain unavailable or locked.");return;}
  auto* pc=session.pc;const bool male=old_actor[0].gender==0;FString id(entry->id.c_str()),why{};
  int native_index=-1;bool locked=true;FS_CharacterChain native{};
  B::ChainItemToIndex(id,male,pc,&native_index);B::IsChainItemLocked(chain,male,pc,&locked,&why);
  B::Get_Chain_From_Id(id,pc,&native);
  if(!wouff::local_coop_probe::chain_allowed(active_session(),arrays_ready(g,n),native_index==chain,copy_id(native.ID_77_16F8B0974189DB56D57F3B9F3AF98180)==entry->id,!locked,completionist_unlocked(native.CompletionistName_80_0A0E50204AF926621531CAA763D72E2E,pc))){finish_request("Shared chain no longer unlocked; unchanged.");return;}
  // Local co-op uses a single game-state chain. Change it with the native
  // shared setter and refresh the native preview for every verified actor.
  g->SetLocalMpChosenChain(chain);
  for(int p=0;p<n;++p)session.actors[p]->SetChosenChain(chain);
  bool ok=arrays_ready(g,n)&&g->SumoCharacterChain==chain;
  for(int p=0;p<n&&ok;++p){
   auto expected_a=old_actor[p],expected_g=old_gs[p];expected_a.chain=expected_g.chain=chain;
   auto* a=session.actors[p];
   ok=alive(a,session.actor_ids[p])&&g->LobbyChars[p]==a&&same(actor_outfit(a),expected_a)&&native_actor_readback(a,expected_a)&&same(gs_outfit(g,p),expected_g);
  }
  if(!ok){
   if(active_session()&&arrays_ready(g,n)){
    g->SetLocalMpChosenChain(old_gs[0].chain);
    for(int p=0;p<n;++p)if(alive(session.actors[p],session.actor_ids[p])&&g->LobbyChars[p]==session.actors[p]){
     apply_values(session.actors[p],g,p,old_actor[p],old_gs[p]);session.actors[p]->SetChosenChain(old_actor[p].chain);
    }
   }
   finish_request("Shared chain verification failed; attempted restore. Close the game.");invalidate_menu();disabled_by_fault=true;return;
  }
  if(retained.gi&&retained.players==session.players)retained.chain=chain;
  finish_request("Shared chain equipped; outfits unchanged.");return;
 }
 outfit candidate{};std::string reason;
 if(!catalog_selection(r,candidate,reason)){finish_request(prefix+reason);return;}
 outfit preview=candidate;preview.chain=old_actor[i].chain;
 if(!wouff::local_coop_probe::selection_allowed(active_session(),g->LobbyChars[i]==session.actors[i],arrays_ready(g,n),true,r.player,session.players)){finish_request(prefix+"Roster changed.");return;}
 apply_values(session.actors[i],g,i,preview,candidate);
 bool ok=arrays_ready(g,n)&&same(actor_outfit(session.actors[i]),preview)&&native_actor_readback(session.actors[i],preview)&&same(gs_outfit(g,i),candidate);
 for(int p=0;p<n&&ok;++p)if(p!=i)ok=same(actor_outfit(session.actors[p]),old_actor[p])&&same(gs_outfit(g,p),old_gs[p]);
 if(!ok){
  if(active_session()&&arrays_ready(g,n))for(int p=0;p<n;++p)if(alive(session.actors[p],session.actor_ids[p])&&g->LobbyChars[p]==session.actors[p]&&(!same(actor_outfit(session.actors[p]),old_actor[p])||!same(gs_outfit(g,p),old_gs[p])))apply_values(session.actors[p],g,p,old_actor[p],old_gs[p]);
  finish_request(prefix+"Native verification failed; attempted restore. Close the game.");invalidate_menu();disabled_by_fault=true;return;
 }
 if(retained.gi&&retained.players==session.players)retained.slots[r.player]=r;
 finish_request(prefix+"Outfit applied; other players unchanged.");
}
static bool safe_click_scope(const UObject* self,UFunction* fn)noexcept{
 __try{return hook_ready&&GetCurrentThreadId()==game_thread&&session.active&&fn==shared_click&&self==session.lobby&&active_session();}
 __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void hook_local_coop_event(const UObject* self,UFunction* fn,void* params){
 static auto original=big::g_hooking->get_original<hook_local_coop_event>();
 if(safe_click_scope(self,fn)){request_open.store(true);return;}
 original(self,fn,params);
}
static bool ensure_click_hook(UWorld* world){
 if(hook_ready)return true;
 auto* lc=UW_Lobby_C::StaticClass();if(!lc||!compatible(world))return false;
 shared_click=lc->GetFunction("W_Lobby_C","BndEvt__W_Lobby_OpenLockButton_K2Node_ComponentBoundEvent_2_OnButtonClickedEvent__DelegateSignature");
 if(!shared_click)return false;
 auto* expected=reinterpret_cast<void*>(reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))+Offsets::ProcessEvent);
 static auto hook=big::hooking::detour_hook_helper::add<hook_local_coop_event>("Wouff Local Co-op custom Locker",expected);
 hook_ready=true;return true;
}

static void run(UWorld* world,AGS_Game_C* game,APlayerController* pc) {
 static DWORD thread=0;static ULONGLONG next=0;
 const auto tid=GetCurrentThreadId();if(!thread){thread=tid;game_thread=tid;}if(thread!=tid){fault();return;}
 if(disabled_by_fault){invalidate_menu();return;}
 if(session.active&&world==session.world&&game==session.game&&pc==session.pc&&!available_catalog&&game&&!game->GameBegun&&!game->IsResetting&&active_session()){
  catalog_step(pc);
 }
 // Render commands are plain copied data, executed only on this game thread.
 std::optional<apply_request> work;
 {std::lock_guard<std::mutex> l(menu_mutex);if(request){work=request;request.reset();}}
 if(work)apply_request_on_game_thread(*work);
 auto now=GetTickCount64();if(now<next)return;next=now+350;
 if(!world||!game||!pc){if(world&&!game){retained={};restoring.store(false);}invalidate_menu();session={};status("Waiting for character lobby.");return;}
 if(!compatible(world)){invalidate_menu();session={};status("Unsupported game executable; no changes made.");return;}
 const bool host=world->GameState==game&&world->AuthorityGameMode&&game->HasAuthority()&&pc->HasAuthority()&&pc->IsLocalPlayerController();
 auto* raw=world->OwningGameInstance;
 const bool local=host&&raw&&raw->IsA(UCustomGI_C::StaticClass())&&static_cast<UCustomGI_C*>(raw)->LocalMultiplayerMode&&!static_cast<UCustomGI_C*>(raw)->HostingOnlineSession&&UKismetSystemLibrary::IsStandalone(world);
 const bool race=static_cast<int>(game->Selected_Game_Mode)==5;
 if(!local||race||!enabled()){retained={};restoring.store(false);invalidate_menu();session={};status("Waiting for an idle Local Co-op lobby (no Race/online changes).");return;}
 auto* gi=static_cast<UCustomGI_C*>(raw);
 int n=gi->PlayersInSession;if(n<2||n>4){retained={};restoring.store(false);invalidate_menu();session={};status("Waiting for 2–4 local players.");return;}
 if(retained.gi!=gi||retained.id!=gi->Index||retained.players!=static_cast<unsigned>(n)){
  retained={};retained.gi=gi;retained.id=gi->Index;retained.players=static_cast<unsigned>(n);restoring.store(false);
 }
 if(game->GameBegun||game->IsResetting){
  if(game->GameBegun)retained.ran=true;
  restoring.store(false);invalidate_menu();session={};status("Local run active; locker closed. Last selection retained.");return;
 }
 if(session.world!=world||session.game!=game||session.world_id!=world->Index||session.game_id!=game->Index){
  invalidate_menu();session={};session.world=world;session.world_id=world->Index;session.game=game;session.game_id=game->Index;
 }
 auto* lobby=find_lobby(game,pc);if(!lobby){invalidate_menu();session.lobby=nullptr;session.lobby_id=-1;session.stable={};status("Waiting for visible native lobby.");next=now+700;return;}
 if(session.lobby!=lobby||session.lobby_id!=lobby->Index||session.players!=static_cast<unsigned>(n)){
  invalidate_menu();session.stable={};session.lobby=lobby;session.lobby_id=lobby->Index;session.players=static_cast<unsigned>(n);
 }
 signals evidence{};evidence.compatible=true;evidence.host=host;evidence.local=local;
 evidence.game_begun=game->GameBegun;evidence.race=race;evidence.resetting=game->IsResetting;
 evidence.lobby_ready=lobby->Ready;evidence.players=static_cast<unsigned>(n);
 auto* selector_cls=Uw_char_setup_in_lobby_C::StaticClass();
 auto* actor_cls=ABP_LobbyCharacter_C::StaticClass();
 auto* panel=lobby->HoizBoxSelectors;
 auto named=std::array<Uw_char_setup_in_lobby_C*,4>{lobby->w_char_setup_in_lobby_1,lobby->w_char_setup_in_lobby_2,lobby->w_char_setup_in_lobby_3,lobby->w_char_setup_in_lobby_4};
 const bool panel_alive=panel&&alive(panel,panel->Index);
 const int child_count=panel_alive?panel->GetChildrenCount():-1;
 if(child_count==4)evidence.children=4;
 std::ostringstream details;
 details<<"Native local lobby: players="<<n<<" ready="<<lobby->Ready<<" all_chars_loaded="<<lobby->AllCharsLoaded
        <<" child_count="<<child_count<<" actor_count="<<game->LobbyChars.Num()<<"\n";
 for(unsigned i=0;i<4;++i){
  auto* raw_child=panel_alive&&child_count>static_cast<int>(i)?panel->GetChildAt(static_cast<int>(i)):nullptr;
  const bool child_alive=raw_child&&alive(raw_child,raw_child->Index);
  std::string name=child_alive&&raw_child->Class?raw_child->Class->GetName():"missing";
  const bool child_class=child_alive&&((selector_cls&&raw_child->IsA(selector_cls))||name=="w_char_setup_in_lobby_C");
  const bool parent_match=child_class&&raw_child->GetParent()==panel;
  const int index=parent_match?panel->GetChildIndex(raw_child):-1;
  evidence.slots[i]=child_count==4&&child_class&&parent_match&&index==static_cast<int>(i);evidence.named_slots[i]=raw_child&&raw_child==named[i];
  if(i<static_cast<unsigned>(n)&&game->LobbyChars.Num()>static_cast<int>(i)){
   auto* actor=game->LobbyChars[static_cast<int>(i)];bool actor_exists=actor&&alive(actor,actor->Index);
   std::string actor_name=actor_exists&&actor->Class?actor->Class->GetName():"missing";
   bool actor_valid=actor_exists&&((actor_cls&&actor->IsA(actor_cls))||actor_name=="BP_LobbyCharacter_C");
   if(actor_valid){auto* a=static_cast<ABP_LobbyCharacter_C*>(actor);bool ready=false;a->IsInitiallised(&ready);evidence.actors[i]=ready;session.actors[i]=a;session.actor_ids[i]=a->Index;details<<"P"<<i+1<<" actor_slot="<<a->PlayerIndex<<" initialized="<<ready<<" gender="<<a->ChosenGender<<" head="<<a->ChosenHead<<" outfit="<<a->ChosenBody<<" hair="<<a->ChosenHair<<"\n";}
  }
  details<<"P"<<i+1<<" selector_verified="<<evidence.slots[i]<<" named_match="<<evidence.named_slots[i]<<"\n";
 }
 details<<"GS arrays: char="<<game->LocalMpChosenChars.Num()<<" gender="<<game->SumoCharacterGenderArray.Num()<<" head="<<game->SumoCharacterHeadArray.Num()<<" body="<<game->SumoCharacterBodyArray.Num()<<" hair="<<game->SumoCharacterHairArray.Num()<<"\n";
 last_roster=details.str();
 if(!wouff::local_coop_probe::eligible(evidence)||!arrays_ready(game,n)){
  invalidate_menu();session.stable={};status("Waiting for actual native actor/GS readiness."+details.str());return;
 }
 for(int i=0;i<n;++i){
  if(!alive(session.actors[i],session.actor_ids[i])||game->LobbyChars[i]!=session.actors[i]){invalidate_menu();status("Native actor identity changed.");return;}
  for(int j=0;j<i;++j)if(session.actors[i]==session.actors[j]){invalidate_menu();status("Duplicate actor identity; no selection accepted.");return;}
 }
 if(!session.stable.observe(true,static_cast<unsigned long long>(world->Index),static_cast<unsigned long long>(lobby->Index),static_cast<unsigned>(n)))return;
 if(!ensure_click_hook(world)){invalidate_menu();status("Native Locker click hook unavailable; no changes made.");return;}
 session.pc=pc;session.pc_id=pc->Index;session.active=true;
 if(!active_generation){active_generation=++generation_counter;++revision_counter;message("Open Locker to choose individual outfits.");
  if(retained.ran){const bool explicit_choice=std::any_of(retained.slots.begin(),retained.slots.end(),[](const auto& x){return x.has_value();});restoring.store(wouff::local_coop_probe::restore_eligible(true,retained.gi==gi,retained.players==static_cast<unsigned>(n),local,race,explicit_choice||retained.chain.has_value()));retained.ran=false;retained.cursor=0;}
 }
 if(restoring.load()&&available_catalog){
  if(retained.cursor==0&&retained.chain.has_value()&&game->SumoCharacterChain!=*retained.chain){
   int saved=*retained.chain;retained.chain.reset();
   apply_request chain_request{};chain_request.generation=active_generation;chain_request.shared_chain=saved;
   apply_request_on_game_thread(chain_request);if(disabled_by_fault)return;
  }
  while(retained.cursor<session.players&&!retained.slots[retained.cursor].has_value())++retained.cursor;
  if(retained.cursor<session.players){auto previous=*retained.slots[retained.cursor++];previous.generation=active_generation;
   const auto a=actor_outfit(session.actors[previous.player]);const auto g=gs_outfit(game,static_cast<int>(previous.player));
   if(a.gender!=previous.gender||a.head!=previous.head||a.body!=previous.body||a.hair!=previous.hair||g.gender!=previous.gender||g.head!=previous.head||g.body!=previous.body||g.hair!=previous.hair)apply_request_on_game_thread(previous);
  }
  if(retained.cursor>=session.players)restoring.store(false);
 }
 if(disabled_by_fault)return;
 feedback_visible.store(true);
 publish_menu(true);
 status("Local Co-op Locker ready. Individual player Locker ready (custom UI; native carousels unchanged).");
}
static void safe_run(UWorld* world,AGS_Game_C* game,APlayerController* pc) noexcept {try{run(world,game,pc);}catch(...){fault();}}
void tick(UWorld* world,AGS_Game_C* game,APlayerController* pc) noexcept {
 __try{safe_run(world,game,pc);}
 __except(EXCEPTION_EXECUTE_HANDLER){fault();}
}
static bool combo_item(const char* label,const std::vector<item>& values,int& selected){
 const auto* current=by_index(values,selected);
 bool changed=false;ImGui::SetNextItemWidth(-1);
 if(ImGui::BeginCombo(label,current?current->name.c_str():"Choose an owned item")){
  for(const auto& opt:values){
   ImGui::PushID(opt.index);bool active=selected==opt.index;
   if(ImGui::Selectable(opt.name.c_str(),active)){selected=opt.index;changed=true;}
   if(active)ImGui::SetItemDefaultFocus();ImGui::PopID();
  }
  ImGui::EndCombo();
 }
 return changed;
}
static void reset_gender_draft(outfit& draft,int gender,const catalog& cat){
 draft.gender=gender;draft.head=draft.body=draft.hair=-1;const auto& g=cat.gender[gender];
 if(!by_index(g.heads,draft.head))draft.head=g.heads.empty()?-1:g.heads.front().index;
 if(!by_index(g.bodies,draft.body))draft.body=g.bodies.empty()?-1:g.bodies.front().index;
 if(!by_index(g.hairs,draft.hair))draft.hair=g.hairs.empty()?-1:g.hairs.front().index;
}
// Keep the field labels aligned at normal widths, stack on small viewports.
// No nested scrolling region: the only scrollbar is the outer window.
static void locker_field(const char* label){
 const float width=ImGui::GetContentRegionAvail().x;
 ImGui::AlignTextToFramePadding();ImGui::TextUnformatted(label);
 if(width>=340.f)ImGui::SameLine(ImGui::GetStyle().WindowPadding.x+130.f);
 ImGui::SetNextItemWidth(-1);
}
bool draw_menu(bool open){
 view_model view;{std::lock_guard<std::mutex> l(menu_mutex);view=menu_view;}
 if(!view.ready){request_open.store(false);return false;}
 bool want=open||request_open.exchange(false);
 if(!want){draw_status();return false;}
 if(ImGui::IsKeyPressed(ImGuiKey_Escape,false))return false;
 static unsigned long long generation=0;static unsigned player=0;
 if(generation!=view.generation){generation=view.generation;player=0;}
 if(player>=view.players)player=0;
 const auto screen=ImGui::GetIO().DisplaySize;
 const float width=std::max(180.f,std::min(530.f,screen.x-30.f));
 ImGui::SetNextWindowPos(ImVec2(18,80),ImGuiCond_FirstUseEver);
 const float max_height=std::max(180.f,screen.y-100.f);
 ImGui::SetNextWindowSizeConstraints(ImVec2(width,std::min(370.f,max_height)),ImVec2(width,max_height));
 bool visible=want;
 // Same panel, accent and button palette as the Wouff Together Studio cards.
 ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(15.f,12.f));
 ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,ImVec2(8.f,5.f));
 ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,ImVec2(8.f,7.f));
 ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,4.f);
 ImGui::PushStyleColor(ImGuiCol_WindowBg,ImVec4(.098f,.110f,.155f,1.f));
 ImGui::PushStyleColor(ImGuiCol_PopupBg,ImVec4(.098f,.110f,.155f,1.f));
 ImGui::PushStyleColor(ImGuiCol_Border,ImVec4(.24f,.26f,.34f,1.f));
 ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(.16f,.18f,.24f,1.f));
 ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,ImVec4(.24f,.25f,.34f,1.f));
 ImGui::PushStyleColor(ImGuiCol_FrameBgActive,ImVec4(.29f,.30f,.39f,1.f));
 ImGui::PushStyleColor(ImGuiCol_Button,ImVec4(.24f,.25f,.31f,1.f));
 ImGui::PushStyleColor(ImGuiCol_ButtonHovered,ImVec4(.34f,.35f,.43f,1.f));
 ImGui::PushStyleColor(ImGuiCol_ButtonActive,ImVec4(.19f,.20f,.26f,1.f));
 ImGui::PushStyleColor(ImGuiCol_Header,ImVec4(.18f,.39f,.31f,1.f));
 ImGui::PushStyleColor(ImGuiCol_HeaderHovered,ImVec4(.24f,.49f,.39f,1.f));
 ImGui::PushStyleColor(ImGuiCol_HeaderActive,ImVec4(.14f,.32f,.25f,1.f));
 if(ImGui::Begin("Local Co-op Locker",&visible,ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoSavedSettings)){
  ImGui::TextDisabled("Select an item to equip it instantly.");
  const float available=ImGui::GetContentRegionAvail().x;
  const unsigned columns=available>=320.f?view.players:std::min(2u,view.players);
  const float tab_width=(available-(columns-1)*ImGui::GetStyle().ItemSpacing.x)/columns;
  for(unsigned i=0;i<view.players;++i){
   ImGui::PushID(static_cast<int>(i));if(i%columns!=0)ImGui::SameLine();
   const bool active=i==player;if(active){
    ImGui::PushStyleColor(ImGuiCol_Button,ImVec4(.18f,.39f,.31f,1.f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,ImVec4(.24f,.49f,.39f,1.f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,ImVec4(.14f,.32f,.25f,1.f));
   }
   char text[24]{};snprintf(text,sizeof(text),"Player %u",i+1);
   if(ImGui::Button(text,ImVec2(tab_width,0)))player=i;
   if(active)ImGui::PopStyleColor(3);
   ImGui::PopID();
  }
  ImGui::Separator();
  if(!view.items){
   auto p=catalog_progress.load();
   if(p<0)ImGui::TextWrapped("Native Locker catalog unavailable. No outfits changed.");
   else{ImGui::TextUnformatted("Loading owned outfits...");ImGui::ProgressBar(std::min(1.f,p/9.f),ImVec2(-1,0));}
  }else{
   const auto& actual=view.actual[player];auto d=actual;
   const bool pending=request_pending.load()||restoring.load();
   char section[32]{};snprintf(section,sizeof(section),"Player %u outfit",player+1);
   ImGui::TextColored(ImVec4(.43f,.88f,.67f,1.f),"%s",section);ImGui::Spacing();
   bool changed=false;ImGui::BeginDisabled(pending);
   int gender=d.gender==1?1:0;
   const char* genders[]={"Male","Female"};
   locker_field("Gender");
   if(ImGui::Combo("##gender",&gender,genders,2)){reset_gender_draft(d,gender,*view.items);changed=true;}
   const auto& cat=view.items->gender[gender];
   locker_field("Character set");
   if(!cat.sets.empty()){ImGui::SetNextItemWidth(-1);
    const set_item* selected=nullptr;for(const auto& set:cat.sets)if((set.head<0||set.head==d.head)&&(set.body<0||set.body==d.body)&&(set.hair<0||set.hair==d.hair)){selected=&set;break;}
    if(ImGui::BeginCombo("##set",selected?selected->name.c_str():"Custom combination")){
     for(size_t i=0;i<cat.sets.size();++i){const auto& set=cat.sets[i];ImGui::PushID(static_cast<int>(i));if(ImGui::Selectable(set.name.c_str(),selected==&set)){if(set.head>=0)d.head=set.head;if(set.body>=0)d.body=set.body;if(set.hair>=0)d.hair=set.hair;changed=true;}ImGui::PopID();}
     ImGui::EndCombo();
    }
   }else{ImGui::BeginDisabled();if(ImGui::BeginCombo("##set","No owned sets"))ImGui::EndCombo();ImGui::EndDisabled();}
   locker_field("Head");changed|=combo_item("##head",cat.heads,d.head);
   locker_field("Outfit");changed|=combo_item("##outfit",cat.bodies,d.body);
   locker_field("Hair");changed|=combo_item("##hair",cat.hairs,d.hair);
   ImGui::Separator();
   ImGui::Spacing();ImGui::TextColored(ImVec4(.72f,.55f,1.f,1.f),"%s","Shared chain");ImGui::TextDisabled("Applies to all local players.");
   locker_field("Chain");
   int chain=view.chain;const bool chain_changed=combo_item("##chain",view.items->owned_chains,chain);
   ImGui::EndDisabled();
   const bool valid=by_index(cat.heads,d.head)&&by_index(cat.bodies,d.body)&&by_index(cat.hairs,d.hair);
   const bool different=d.gender!=actual.gender||d.head!=actual.head||d.body!=actual.body||d.hair!=actual.hair;
   if(wouff::local_coop_probe::live_request(changed,different,valid,pending)||wouff::local_coop_probe::live_request(chain_changed,chain!=view.chain,by_index(view.items->owned_chains,chain)!=nullptr,pending)){
    std::lock_guard<std::mutex> l(menu_mutex);
    if(!request_pending.exchange(true)){
     if(chain_changed&&chain!=view.chain){apply_request q{};q.generation=view.generation;q.player=player;q.shared_chain=chain;request=q;}
     else request=apply_request{view.generation,player,d.gender,d.head,d.body,d.hair};
    }
   }
   ImGui::Separator();
   const float status_y=ImGui::GetCursorPosY();
   ImGui::TextWrapped("%s",restoring.load()?"Restoring earlier local outfits...":request_pending.load()?"Equipping selection...":view.result.empty()?"Select an item to equip it immediately.":view.result.c_str());
   const float remaining=2.f*ImGui::GetTextLineHeightWithSpacing()-(ImGui::GetCursorPosY()-status_y);
   if(remaining>0.f)ImGui::Dummy(ImVec2(0,remaining));
  }
  const float done_width=std::max(80.f,ImGui::CalcTextSize("Done").x+ImGui::GetStyle().FramePadding.x*2.f);
  ImGui::SetCursorPosX(ImGui::GetCursorPosX()+std::max(0.f,ImGui::GetContentRegionAvail().x-done_width));
  if(ImGui::Button("Done",ImVec2(done_width,0)))visible=false;
 }
 ImGui::End();ImGui::PopStyleColor(12);ImGui::PopStyleVar(4);return visible;
}
}
#endif

