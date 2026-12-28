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
namespace big::native_local_coop_test {
using namespace SDK;
using wouff::local_coop_probe::signals;
static std::filesystem::path game_dir(){
 wchar_t path[32768]{};auto n=GetModuleFileNameW(nullptr,path,32768);
 if(!n||n>=32768)return {};
 return std::filesystem::path(path).parent_path();
}
static const char* last_status=nullptr;
static bool disabled_by_fault=false;
static void status(const char* msg) noexcept {
 if(last_status==msg)return;
 last_status=msg;
 try{
  auto dir=game_dir();if(dir.empty())return;
  auto path=dir/L"WouffLocalCoopTest-status.txt";
  auto attr=GetFileAttributesW(path.c_str());
  if(attr!=INVALID_FILE_ATTRIBUTES&&(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return;
  std::ofstream out(path,std::ios::trunc);if(out)out<<msg<<"\n";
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
void fault() noexcept {disabled_by_fault=true;status("Probe disabled after a native exception. Close the game and remove this test DLL.");}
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
struct saved_slot {Uw_char_setup_in_lobby_C* widget=nullptr; int index=-1,player_index=-1; ESlateVisibility before=ESlateVisibility::Collapsed; bool changed=false;};
struct state {
 UWorld* world=nullptr;int world_id=-1;AGS_Game_C* game=nullptr;int game_id=-1;
 UW_Lobby_C* lobby=nullptr;int lobby_id=-1;unsigned players=0;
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
 auto current=children(session.lobby);
 for(unsigned i=0;i<session.old.size();++i){
  auto& slot=session.old[i];
  if(!slot.changed||current[i]!=slot.widget||!alive(slot.widget,slot.index))continue;
  if(slot.widget->GetParent()!=session.lobby->HoizBoxSelectors)continue;
  // Do not change a value subsequently owned by native lobby logic.
  if(slot.widget->PlayerIndex==static_cast<int>(i))slot.widget->PlayerIndex=slot.player_index;
  if(slot.widget->GetVisibility()==ESlateVisibility::Visible)slot.widget->SetVisibility(slot.before);
 }
}
static void run(UWorld* world,AGS_Game_C* game,APlayerController* pc) {
 static DWORD thread=0;static ULONGLONG next=0;
 const auto tid=GetCurrentThreadId();if(!thread)thread=tid;if(thread!=tid){fault();return;}
 auto now=GetTickCount64();if(now<next)return;next=now+350;
 if(disabled_by_fault)return;
 if(!world||!game||!pc){session={};status("Waiting for character lobby.");return;}
 if(!compatible(world)){session={};status("Unsupported game executable; no changes made.");return;}
 const bool host=world->GameState==game&&world->AuthorityGameMode&&game->HasAuthority()&&pc->HasAuthority()&&pc->IsLocalPlayerController();
 auto* raw=world->OwningGameInstance;
 const bool local=host&&raw&&raw->IsA(UCustomGI_C::StaticClass())&&static_cast<UCustomGI_C*>(raw)->LocalMultiplayerMode&&!static_cast<UCustomGI_C*>(raw)->HostingOnlineSession&&UKismetSystemLibrary::IsStandalone(world);
 const bool race=static_cast<int>(game->Selected_Game_Mode)==5;
 if(!local||race||game->GameBegun||game->IsResetting){session={};status("Waiting for an idle Local Co-op lobby (no Race/online changes).");return;}
 if(!enabled()){
  restore_same_local(world,game,pc);session={};status("Test off. Explicit enable marker required.");return;
 }
 auto* gi=static_cast<UCustomGI_C*>(raw);
 int n=gi->PlayersInSession;if(n<2||n>4){session={};status("Waiting for 2–4 local players.");return;}
 if(session.world!=world||session.game!=game||session.world_id!=world->Index||session.game_id!=game->Index){
  session={};session.world=world;session.world_id=world->Index;session.game=game;session.game_id=game->Index;
 }
 auto* lobby=find_lobby(game,pc);if(!lobby){session.lobby=nullptr;session.lobby_id=-1;session.old={};session.stable={};status("Waiting for visible native lobby.");next=now+700;return;}
 if(session.lobby!=lobby||session.lobby_id!=lobby->Index||session.players!=static_cast<unsigned>(n)){
  // Old widget state isn't applied across world or lobby generations.
  restore_same_local(world,game,pc);session.old={};session.stable={};
  session.lobby=lobby;session.lobby_id=lobby->Index;session.players=static_cast<unsigned>(n);
 }
 signals evidence{};evidence.compatible=true;evidence.host=host;evidence.local=local;
 evidence.game_begun=game->GameBegun;evidence.race=race;evidence.resetting=game->IsResetting;
 evidence.lobby_ready=lobby->AllCharsLoaded;evidence.players=static_cast<unsigned>(n);
 auto* selector_cls=Uw_char_setup_in_lobby_C::StaticClass();
 auto* actor_cls=ABP_LobbyCharacter_C::StaticClass();
 auto* panel=lobby->HoizBoxSelectors;
 auto slots=children(lobby);
 if(panel&&alive(panel,panel->Index)&&panel->GetChildrenCount()==4)evidence.children=4;
 for(unsigned i=0;i<4;++i){
  auto* w=slots[i];
  evidence.slots[i]=evidence.children==4&&exact(w,selector_cls)&&w->GetParent()==panel&&panel->GetChildAt(static_cast<int>(i))==w&&panel->GetChildIndex(w)==static_cast<int>(i);
  if(i<static_cast<unsigned>(n)&&game->LobbyChars.Num()>static_cast<int>(i)){
   auto* actor=game->LobbyChars[static_cast<int>(i)];
   if(exact(actor,actor_cls)){bool ready=false;static_cast<ABP_LobbyCharacter_C*>(actor)->IsInitiallised(&ready);evidence.actors[i]=ready;}
  }
 }
 if(!wouff::local_coop_probe::eligible(evidence)){
  session.stable={};status("Waiting for verified native actors/selector slots.");return;
 }
 if(!session.stable.observe(true,static_cast<unsigned long long>(world->Index),static_cast<unsigned long long>(lobby->Index),static_cast<unsigned>(n)))return;
 // Phase 1: expose existing stock UI only. Never invoke ItemNext, alter skins,
 // call ownership APIs, write game state, or modify save data.
 for(unsigned i=0;i<static_cast<unsigned>(n);++i){
  auto* w=slots[i];auto& old=session.old[i];
  if(!old.changed){
   old={w,w->Index,w->PlayerIndex,w->GetVisibility(),true};
  }
  if(old.widget!=w||old.index!=w->Index){fault();return;}
  if(w->PlayerIndex!=static_cast<int>(i))w->PlayerIndex=static_cast<int>(i);
  if(w->GetVisibility()!=ESlateVisibility::Visible)w->SetVisibility(ESlateVisibility::Visible);
 }
 for(unsigned i=0;i<static_cast<unsigned>(n);++i)
  if(slots[i]->GetVisibility()!=ESlateVisibility::Visible||slots[i]->PlayerIndex!=static_cast<int>(i)){
   status("Native selector visibility did not persist.");return;
  }
 status("Local Co-op native selector probe: slots visible and verified. Screenshot only; do not change skins in this phase.");
}
static void safe_run(UWorld* world,AGS_Game_C* game,APlayerController* pc) noexcept {try{run(world,game,pc);}catch(...){fault();}}
void tick(UWorld* world,AGS_Game_C* game,APlayerController* pc) noexcept {
 __try{safe_run(world,game,pc);}
 __except(EXCEPTION_EXECUTE_HANDLER){fault();}
}
}
#endif
