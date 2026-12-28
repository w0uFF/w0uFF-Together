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
#include <windows.h>
#include <array>
#include <filesystem>
#include <fstream>
#include <string>
#include <sstream>
#include <algorithm>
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
static std::string last_status,last_roster,last_action,last_written;
static std::mutex feedback_mutex;
static std::string feedback="Choose an outfit using each player's arrows.";
static std::atomic_bool feedback_visible{false};
static void message(const std::string& value){std::lock_guard<std::mutex> l(feedback_mutex);feedback=value;}
void draw_status(){if(!feedback_visible.load())return;std::string value;{std::lock_guard<std::mutex> l(feedback_mutex);value=feedback;}auto* dl=ImGui::GetForegroundDrawList();if(!dl)return;const auto size=ImGui::CalcTextSize(value.c_str());const auto width=ImGui::GetIO().DisplaySize.x;ImVec2 p(std::max(12.f,(width-size.x)/2.f),22.f);dl->AddRectFilled(ImVec2(p.x-10,p.y-6),ImVec2(p.x+size.x+10,p.y+size.y+6),IM_COL32(18,20,28,220),5.f);dl->AddText(p,IM_COL32(240,240,240,255),value.c_str());}
static bool disabled_by_fault=false;
static void status(const std::string& msg) noexcept {
 try{
  last_status=msg;
  const std::string output=msg+"\n"+(last_action.empty()?"":"\nLast selection: "+last_action+"\n")+(last_roster.empty()?"":"\nLast verified local roster:\n"+last_roster);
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
struct saved_slot {Uw_char_setup_in_lobby_C* widget=nullptr; int index=-1,previous_player_index=0; ESlateVisibility before=ESlateVisibility::Collapsed,locker_before=ESlateVisibility::Collapsed; bool enabled_before=true,changed=false;};
struct state {
 UWorld* world=nullptr;int world_id=-1;AGS_Game_C* game=nullptr;int game_id=-1;
 UW_Lobby_C* lobby=nullptr;int lobby_id=-1;unsigned players=0;
 APlayerController* pc=nullptr;int pc_id=-1;bool active=false,shared_before=true,shared_changed=false;
 std::array<ABP_LobbyCharacter_C*,4> actors{};std::array<int,4> actor_ids{};
 std::array<saved_slot,4> old{};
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
static void restore_same_local(UWorld* world,AGS_Game_C* game,APlayerController* pc) {
 if(world!=session.world||game!=session.game||!alive(session.lobby,session.lobby_id)||
  !in_viewport(session.lobby,game,pc))return;
 auto* panel=session.lobby->HoizBoxSelectors;
 if(!panel||!alive(panel,panel->Index))return;
 for(unsigned i=0;i<session.old.size();++i){
  auto& slot=session.old[i];
  if(!slot.changed||panel->GetChildrenCount()!=4||panel->GetChildAt(static_cast<int>(i))!=slot.widget||!alive(slot.widget,slot.index))continue;
  if(slot.widget->GetParent()!=panel)continue;
  // Do not change a value subsequently owned by native lobby logic.
  if(slot.widget->GetIsEnabled())slot.widget->SetIsEnabled(slot.enabled_before);
  if(slot.widget->PlayerIndex==static_cast<int>(i))slot.widget->PlayerIndex=slot.previous_player_index;
  if(auto* button=slot.widget->OpenLockerButton;button&&alive(button,button->Index)&&button->GetVisibility()==ESlateVisibility::Collapsed)button->SetVisibility(slot.locker_before);
  if(slot.widget->GetVisibility()==ESlateVisibility::Visible)slot.widget->SetVisibility(slot.before);
 }
 if(session.shared_changed){auto* button=session.lobby->OpenLockButton;if(button&&alive(button,button->Index)&&!button->GetIsEnabled())button->SetIsEnabled(session.shared_before);}
 feedback_visible.store(false);
}

static DWORD game_thread=0;
static bool hook_ready=false;
static UFunction* back_click=nullptr,*next_click=nullptr,*open_click=nullptr,*shared_click=nullptr;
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
static bool valid_id(const FString& id){return id.Num()>=0&&id.Num()<=256;}
static bool same_id(const FString& a,const FString& b){return valid_id(a)&&valid_id(b)&&a.ToString()==b.ToString();}
static bool resolve_selection(Uw_char_setup_in_lobby_C* widget,APlayerController* pc,outfit& out){
 if(!UBPF_Sumo_CharacterFunctions_C::StaticClass())return false;
 using B=UBPF_Sumo_CharacterFunctions_C;
 const auto& selection=widget->CurrentSelection;
 const int gender=selection.SelectedGender_12_9113F0EF4DC618E53B0922A04A794CD4;
 if(gender!=0&&gender!=1)return false;
 const bool male=gender==0;
 const auto& parts=male?selection.Male_15_C61D11904314EF60B4F2AD9BD5181034:selection.Female_17_3878A7D2462D14435D75EEB9DAA6C41B;
 const auto& head=parts.HeadId_5_59C823BA43743C981F7CFAACB577B568;
 const auto& body=parts.OufitId_8_1EBDE44C48E966F26F928BA3615010BF;
 const auto& hair=parts.HairId_10_403BA91041F196A4EA42838468A6A76D;
 if(!valid_id(head)||!valid_id(body)||!valid_id(hair))return false;
 // Exact native entitlement checks used by stock locker, fail closed.
 bool dlc=true,completionist=true;
 B::Locker_Selection_Has_Locked_DLCItems(parts,widget,&dlc);
 B::Locker_Selection_Has_Locked_Completionist_Items(parts,pc,widget,&completionist);
 if(dlc||completionist)return false;
 FS_CharacterHeadBody hd{},bd{};FS_CharacterHair hr{};
 int hi=-1,bi=-1,hai=-1;
 B::GetHeadItemFromId(head,male,widget,&hd,&hi);
 B::Get_Outfit_from_Id(body,male,widget,&bd);B::OutfitItemToIndex(body,male,widget,&bi);
 B::Get_Hair_From_Id(hair,male,widget,&hr);B::HairItemToIndex(hair,male,widget,&hai);
 if(hi<0||bi<0||hai<0||hi>4096||bi>4096||hai>4096)return false;
 if(!same_id(head,hd.ID_59_0071305E4DEA9541189AD69BD9A1761D)||!same_id(body,bd.ID_59_0071305E4DEA9541189AD69BD9A1761D)||!same_id(hair,hr.ID_54_B80E0C9142E79456AC09BE81E25F6479))return false;
 if(!hd.Available_47_0FE74C9942AFAA9867A754BA43C12475||!bd.Available_47_0FE74C9942AFAA9867A754BA43C12475||!hr.Available_59_34ADF259404AE056781D09AD4401C24E)return false;
 bool locked=true;FString why{};
 B::IsHeadItemLocked(hi,male,widget,&locked,&why);if(locked)return false;
 locked=true;FString why2{};B::IsOutfitItemLocked(bi,male,widget,&locked,&why2);if(locked)return false;
 locked=true;FString why3{};B::IsHairItemLocked(hai,male,widget,&locked,&why3);if(locked)return false;
 out.gender=gender;out.head=hi;out.body=bi;out.hair=hai;out.character=E_ChoosenChar::NewEnumerator1;
 return true;
}
static int slot_of(const UObject* self){
 for(unsigned i=0;i<session.players&&i<4;++i)if(session.old[i].widget==self&&alive(session.old[i].widget,session.old[i].index))return static_cast<int>(i);
 return -1;
}
static void apply_selection(const UObject* self){
 const int i=slot_of(self);if(i<0||!enabled()||!active_session())return;
 auto* g=session.game;auto* widget=session.old[i].widget;const int n=static_cast<int>(session.players);
 if(!arrays_ready(g,n)||widget->PlayerIndex!=i||session.lobby->HoizBoxSelectors->GetChildAt(i)!=widget)return;
 std::array<outfit,4> old_actor{},old_gs{};
 for(int p=0;p<n;++p){
  auto* a=session.actors[p];
  if(!alive(a,session.actor_ids[p])||g->LobbyChars[p]!=a)return;
  bool ready=false;a->IsInitiallised(&ready);if(!ready)return;
  old_actor[p]=actor_outfit(a);old_gs[p]=gs_outfit(g,p);
  if(!native_actor_readback(a,old_actor[p])){message("Native actor data changed; outfit unchanged.");status("Actor native readback mismatch before applying.");return;}
 }
 outfit candidate{};
 const std::string prefix="Player "+std::to_string(i+1)+": ";
 if(!resolve_selection(widget,session.pc,candidate)){message(prefix+"unavailable or locked outfit - unchanged.");last_action=prefix+"native ownership/catalog validation refused; unchanged.";status(last_action);return;}
 candidate.chain=g->SumoCharacterChain;
 outfit preview=candidate;preview.chain=old_actor[i].chain;
 if(!wouff::local_coop_probe::selection_allowed(active_session(),widget->PlayerIndex==i,arrays_ready(g,n),true,static_cast<unsigned>(i),static_cast<unsigned>(n)))return;
 apply_values(session.actors[i],g,i,preview,candidate);
 bool ok=arrays_ready(g,n)&&same(actor_outfit(session.actors[i]),preview)&&native_actor_readback(session.actors[i],preview)&&same(gs_outfit(g,i),candidate);
 for(int p=0;p<n&&ok;++p)if(p!=i)ok=same(actor_outfit(session.actors[p]),old_actor[p])&&same(gs_outfit(g,p),old_gs[p]);
 if(!ok){
  // Best-effort restore every changed slot exactly once using the same stock
  // setters; disable if native readback does not preserve independent slots.
  if(active_session()&&arrays_ready(g,n)){
   for(int p=0;p<n;++p)if(alive(session.actors[p],session.actor_ids[p])&&g->LobbyChars[p]==session.actors[p]&&(!same(actor_outfit(session.actors[p]),old_actor[p])||!same(gs_outfit(g,p),old_gs[p])))apply_values(session.actors[p],g,p,old_actor[p],old_gs[p]);
  }
  message(prefix+"native verification failed; test stopped.");last_action=prefix+"native verification failed; attempted restore; close game.";
  status(last_action);restore_same_local(session.world,session.game,session.pc);session.active=false;disabled_by_fault=true;return;
 }
 message(prefix+"outfit applied.");
 last_action=prefix+"outfit applied; selected actor and GS verified, other players unchanged.";status(last_action);
}
static void safe_apply(const UObject* self)noexcept{try{apply_selection(self);}catch(...){fault();}}
static void guarded_apply(const UObject* self)noexcept{__try{safe_apply(self);}__except(EXCEPTION_EXECUTE_HANDLER){fault();}}
static bool safe_click_scope(const UObject* self,UFunction* fn)noexcept{
 __try{return hook_ready&&GetCurrentThreadId()==game_thread&&session.active&&
  ((fn==shared_click&&self==session.lobby)||(fn==open_click&&slot_of(self)>=0)||( (fn==back_click||fn==next_click)&&slot_of(self)>=0))&&active_session();}
 __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void hook_local_coop_event(const UObject* self,UFunction* fn,void* params){
 static auto original=big::g_hooking->get_original<hook_local_coop_event>();
 const bool ours=safe_click_scope(self,fn);
 if(ours&&(fn==shared_click||fn==open_click)){message("Use the individual player arrows.");return;}
 original(self,fn,params);
 if(ours&&(fn==back_click||fn==next_click))guarded_apply(self);
}
static bool ensure_click_hook(UWorld* world){
 if(hook_ready)return true;
 auto* cls=Uw_char_setup_in_lobby_C::StaticClass();auto* lc=UW_Lobby_C::StaticClass();
 if(!cls||!lc||!compatible(world))return false;
 back_click=cls->GetFunction("w_char_setup_in_lobby_C","BndEvt__w_char_setup_in_lobby_ButtonItemBack_K2Node_ComponentBoundEvent_2_OnButtonClickedEvent__DelegateSignature");
 next_click=cls->GetFunction("w_char_setup_in_lobby_C","BndEvt__w_char_setup_in_lobby_ButtonItemNext_K2Node_ComponentBoundEvent_3_OnButtonClickedEvent__DelegateSignature");
 open_click=cls->GetFunction("w_char_setup_in_lobby_C","BndEvt__w_char_setup_in_lobby_OpenLockerButton_K2Node_ComponentBoundEvent_4_OnButtonClickedEvent__DelegateSignature");
 shared_click=lc->GetFunction("W_Lobby_C","BndEvt__W_Lobby_OpenLockButton_K2Node_ComponentBoundEvent_2_OnButtonClickedEvent__DelegateSignature");
 if(!back_click||!next_click||!open_click||!shared_click)return false;
 auto* expected=reinterpret_cast<void*>(reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))+Offsets::ProcessEvent);
 static auto hook=big::hooking::detour_hook_helper::add<hook_local_coop_event>("Wouff Local Co-op selector clicks",expected);
 hook_ready=true;return true;
}
static void run(UWorld* world,AGS_Game_C* game,APlayerController* pc) {
 static DWORD thread=0;static ULONGLONG next=0;
 const auto tid=GetCurrentThreadId();if(!thread){thread=tid;game_thread=tid;}if(thread!=tid){fault();return;}
 auto now=GetTickCount64();if(now<next)return;next=now+350;
 if(disabled_by_fault){if(world&&game&&pc&&world==session.world&&game==session.game&&!game->GameBegun&&!game->IsResetting)restore_same_local(world,game,pc);session={};feedback_visible.store(false);return;}
 if(!world||!game||!pc){session={};feedback_visible.store(false);status("Waiting for character lobby.");return;}
 if(!compatible(world)){session={};feedback_visible.store(false);status("Unsupported game executable; no changes made.");return;}
 const bool host=world->GameState==game&&world->AuthorityGameMode&&game->HasAuthority()&&pc->HasAuthority()&&pc->IsLocalPlayerController();
 auto* raw=world->OwningGameInstance;
 const bool local=host&&raw&&raw->IsA(UCustomGI_C::StaticClass())&&static_cast<UCustomGI_C*>(raw)->LocalMultiplayerMode&&!static_cast<UCustomGI_C*>(raw)->HostingOnlineSession&&UKismetSystemLibrary::IsStandalone(world);
 const bool race=static_cast<int>(game->Selected_Game_Mode)==5;
 if(!local||race||game->GameBegun||game->IsResetting){session={};feedback_visible.store(false);status("Waiting for an idle Local Co-op lobby (no Race/online changes).");return;}
 if(!enabled()){
  restore_same_local(world,game,pc);session={};status("Test off. Explicit enable marker required.");return;
 }
 auto* gi=static_cast<UCustomGI_C*>(raw);
 int n=gi->PlayersInSession;if(n<2||n>4){session={};feedback_visible.store(false);status("Waiting for 2–4 local players.");return;}
 if(session.world!=world||session.game!=game||session.world_id!=world->Index||session.game_id!=game->Index){
  session={};session.world=world;session.world_id=world->Index;session.game=game;session.game_id=game->Index;
 }
 auto* lobby=find_lobby(game,pc);if(!lobby){session.active=false;feedback_visible.store(false);session.lobby=nullptr;session.lobby_id=-1;session.old={};session.stable={};status("Waiting for visible native lobby.");next=now+700;return;}
 if(session.lobby!=lobby||session.lobby_id!=lobby->Index||session.players!=static_cast<unsigned>(n)){
  // Old widget state isn't applied across world or lobby generations.
  restore_same_local(world,game,pc);session.old={};session.stable={};
  session.lobby=lobby;session.lobby_id=lobby->Index;session.players=static_cast<unsigned>(n);
 }
 signals evidence{};evidence.compatible=true;evidence.host=host;evidence.local=local;
 evidence.game_begun=game->GameBegun;evidence.race=race;evidence.resetting=game->IsResetting;
 evidence.lobby_ready=lobby->Ready;evidence.players=static_cast<unsigned>(n);
 auto* selector_cls=Uw_char_setup_in_lobby_C::StaticClass();
 auto* actor_cls=ABP_LobbyCharacter_C::StaticClass();
 auto* panel=lobby->HoizBoxSelectors;
 auto named=children(lobby);
 std::array<Uw_char_setup_in_lobby_C*,4> slots{};
 const bool panel_alive=panel&&alive(panel,panel->Index);
 const int child_count=panel_alive?panel->GetChildrenCount():-1;
 if(child_count==4)evidence.children=4;
 std::ostringstream details;
 details<<"\nNative signals: local=1 host=1 standalone=1 race=0 begun=0 reset=0 players="<<n
        <<" ready="<<lobby->Ready<<" all_chars_loaded="<<lobby->AllCharsLoaded
        <<" panel_alive="<<panel_alive<<" child_count="<<child_count
        <<" lobby_actor_count="<<game->LobbyChars.Num()
        <<" selector_class_resolved="<<(selector_cls!=nullptr)<<" actor_class_resolved="<<(actor_cls!=nullptr)<<"\n";
 for(unsigned i=0;i<4;++i){
  auto* raw_child=panel_alive&&child_count>static_cast<int>(i)?panel->GetChildAt(static_cast<int>(i)):nullptr;
  const bool child_alive=raw_child&&alive(raw_child,raw_child->Index);
  std::string name=child_alive&&raw_child->Class?raw_child->Class->GetName():"missing";
  // A static class lookup may resolve late; the exact SDK class name is
  // an independent guard. No unrelated widget type may be cast or modified.
  const bool child_class=child_alive&&((selector_cls&&raw_child->IsA(selector_cls))||name=="w_char_setup_in_lobby_C");
  const bool parent_match=child_class&&raw_child->GetParent()==panel;
  const int index=parent_match?panel->GetChildIndex(raw_child):-1;
  evidence.slots[i]=child_count==4&&child_class&&parent_match&&index==static_cast<int>(i);
  evidence.named_slots[i]=raw_child&&raw_child==named[i];
  if(evidence.slots[i])slots[i]=static_cast<Uw_char_setup_in_lobby_C*>(raw_child);
  bool actor_exists=false,actor_valid=false;
  std::string actor_name="missing";
  if(i<static_cast<unsigned>(n)&&game->LobbyChars.Num()>static_cast<int>(i)){
   auto* actor=game->LobbyChars[static_cast<int>(i)];actor_exists=actor&&alive(actor,actor->Index);
   if(actor_exists&&actor->Class)actor_name=actor->Class->GetName();
   actor_valid=actor_exists&&((actor_cls&&actor->IsA(actor_cls))||actor_name=="BP_LobbyCharacter_C");
   if(actor_valid){auto* a=static_cast<ABP_LobbyCharacter_C*>(actor);bool ready=false;a->IsInitiallised(&ready);evidence.actors[i]=ready;session.actors[i]=a;session.actor_ids[i]=a->Index;details<<"actor_slot="<<a->PlayerIndex<<" ";}
  }
  details<<"P"<<i+1<<" child_alive="<<child_alive<<" class="<<name<<" class_ok="<<child_class
         <<" parent="<<parent_match<<" index="<<index<<" named_match="<<(raw_child&&raw_child==named[i])
         <<" visibility="<<(child_alive?static_cast<int>(raw_child->GetVisibility()):-1)
         <<" initial_player_index="<<(slots[i]?slots[i]->PlayerIndex:-1)
         <<" actor_exists="<<actor_exists<<" actor_class="<<actor_name<<" actor_ok="<<actor_valid
         <<" actor_initialized="<<evidence.actors[i]<<"\n";
 }
 details<<"GS arrays: char="<<game->LocalMpChosenChars.Num()<<" gender="<<game->SumoCharacterGenderArray.Num()<<" head="<<game->SumoCharacterHeadArray.Num()<<" body="<<game->SumoCharacterBodyArray.Num()<<" hair="<<game->SumoCharacterHairArray.Num()<<"\n";
 details<<"Passive UI eligible="<<wouff::local_coop_probe::passive_eligible(evidence)
        <<" cosmetic readiness prerequisites="<<wouff::local_coop_probe::eligible(evidence)<<"\n";
 last_roster=details.str();
 if(!wouff::local_coop_probe::eligible(evidence)||!arrays_ready(game,n)){
  if(session.active){restore_same_local(world,game,pc);session.old={};session.shared_changed=false;}
  session.active=false;feedback_visible.store(false);session.stable={};status("Waiting for actual native actor/GS readiness."+details.str());return;
 }
 // Native stock RefreshLobbyCharacterLocalMP indexes GS_Game.LobbyChars directly.
 // Require distinct live actors in that ordered array and exact named widget mapping.
 for(int i=0;i<n;++i){
  if(!alive(session.actors[i],session.actor_ids[i])||game->LobbyChars[i]!=session.actors[i]){session.active=false;feedback_visible.store(false);status("Native actor identity changed; no selection accepted.");return;}
  for(int j=0;j<i;++j)if(session.actors[i]==session.actors[j]){session.active=false;feedback_visible.store(false);status("Native actor identity duplicate; no selection accepted.");return;}
 }
 if(!session.stable.observe(true,static_cast<unsigned long long>(world->Index),static_cast<unsigned long long>(lobby->Index),static_cast<unsigned>(n)))return;
 if(!ensure_click_hook(world)){status("Native click hook unavailable; no selector controls enabled.");return;}
 session.pc=pc;session.pc_id=pc->Index;session.active=true;
 // Real native controls. The stock Locker button calls the global player-zero
 // locker, not an individual selector. Hide per-slot copies and disable shared
 // button only while this verified local independent feature is active.
 if(auto* shared=lobby->OpenLockButton;shared&&alive(shared,shared->Index)){
  if(!session.shared_changed){session.shared_before=shared->GetIsEnabled();session.shared_changed=true;}
  if(shared->GetIsEnabled())shared->SetIsEnabled(false);
 }
 for(unsigned i=0;i<static_cast<unsigned>(n);++i){
  auto* w=slots[i];auto& old=session.old[i];
  auto* locker=w->OpenLockerButton;
  if(!old.changed)old={w,w->Index,w->PlayerIndex,w->GetVisibility(),locker&&alive(locker,locker->Index)?locker->GetVisibility():ESlateVisibility::Collapsed,w->GetIsEnabled(),true};
  if(old.widget!=w||old.index!=w->Index){fault();return;}
  w->PlayerIndex=static_cast<int>(i);
  if(locker&&alive(locker,locker->Index)&&locker->GetVisibility()!=ESlateVisibility::Collapsed)locker->SetVisibility(ESlateVisibility::Collapsed);
  if(!w->GetIsEnabled())w->SetIsEnabled(true);
  if(w->GetVisibility()!=ESlateVisibility::Visible)w->SetVisibility(ESlateVisibility::Visible);
 }
 for(unsigned i=0;i<static_cast<unsigned>(n);++i)
  if(slots[i]->GetVisibility()!=ESlateVisibility::Visible||!slots[i]->GetIsEnabled()||slots[i]->PlayerIndex!=static_cast<int>(i)){
   status("Native independent controls did not remain visible/active.");restore_same_local(world,game,pc);session.active=false;feedback_visible.store(false);return;
  }
 feedback_visible.store(true);
 status("Local Co-op native selector probe: slots visible and verified. Individual player controls active.");
}
static void safe_run(UWorld* world,AGS_Game_C* game,APlayerController* pc) noexcept {try{run(world,game,pc);}catch(...){fault();}}
void tick(UWorld* world,AGS_Game_C* game,APlayerController* pc) noexcept {
 __try{safe_run(world,game,pc);}
 __except(EXCEPTION_EXECUTE_HANDLER){fault();}
}
}
#endif
