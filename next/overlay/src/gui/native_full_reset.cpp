#include "gui/native_full_reset.hpp"
#include "features/full_reset_policy.hpp"
#include "features/practice_splits.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/BP_Character_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/BP_Character_parameters.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/Engine_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/UMG_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/GS_Game_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/CustomGI_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/PC_Game_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/PC_Game_parameters.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/BP_RescuePoint_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/BPI_Character_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/BPI_PlayerController_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/GS_Game_parameters.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/PS_Game_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/SteamCorePro_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/W_ConfirmQuit_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/LavaEnd_W_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/W_SettingsMain_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/W_Button_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/W_Lobby_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/BFL_CustomFunctions_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/BP_LobbyCharacter_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/W_LoadingScreen_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/AsyncLoadingScreen_classes.hpp"
#include "hooks/hooking.hpp"
#include <imgui.h>
#include <atomic>
#include <array>
#include <cstring>
#include <string>
#include <algorithm>
#include <mutex>
#include <sstream>
namespace big::native_full_reset {
using namespace SDK;
using wouff::full_reset_behavior;
static std::atomic_bool g_race_dev{false};
void set_race_dev_enabled(bool enabled) noexcept{g_race_dev.store(enabled);}
static std::atomic_int g_behavior{static_cast<int>(full_reset_behavior::character_selection)};
static std::atomic_int g_wait_stage{0};
static std::atomic_int g_phase{0}; // 0 idle, 1 travelling, 2 awaiting lobby
static std::atomic_int g_status{0}; // 0 idle, 1 ready, 2 unsupported hook, 4 completed, 5 failed, 6 mismatch
static std::atomic<DWORD> g_game_thread{0};
static std::atomic_bool g_hook_ready{false};
static std::atomic<UFunction*> g_confirm{nullptr};
static std::atomic<UFunction*> g_lava_click0{nullptr},g_lava_click1{nullptr};
static UFunction* g_nearest_click=nullptr,*g_highest_click=nullptr,*g_checkpoint_click=nullptr,*g_other_teleport_click=nullptr,*g_native_button_click=nullptr;
static UFunction* g_settings_rescue=nullptr,*g_rescue_dispatch=nullptr,*g_rescue_event=nullptr,*g_pc_rescue=nullptr,*g_pc_rescue_owner=nullptr;
static UFunction* g_rescue_teleport=nullptr,*g_teleport_done=nullptr,*g_teleport_rep=nullptr,*g_set_actor_teleport=nullptr,*g_interface_rescue=nullptr,*g_interface_teleport=nullptr;
static std::atomic_uint rescue_function_mask{0};
static wouff::native_rescue_assist g_native_rescue;
static UWorld* current_world=nullptr;
static AGS_Game_C* current_game=nullptr;
static APlayerController* current_pc=nullptr;
static int current_epoch=-1;
static UW_Button_C* race_reset_button=nullptr;
static int race_reset_button_index=-1;
struct player_choice {
    wouff::full_reset_player_key key{};
    E_ChoosenChar character{};E_TeamCodes team{};
    int gender=0,head=0,body=0,hair=0,chain=0;
    std::wstring name;
};
struct reset_job {
    std::array<player_choice,wouff::full_reset_max_players> choices{};
    std::size_t count=0;
    int old_epoch=-1,mode=0,race_seconds=0;
    full_reset_behavior action=full_reset_behavior::character_selection;
    std::string map;
    ULONGLONG start=0;
    int lobby_scan_wait=0,lobby_index=-1;
    bool local_mode=false,restored=false,async_changed=false,choices_valid=true;
    bool selection_observed=false,restore_attempted=false,session_restored=false;
    std::array<wouff::full_reset_selection,wouff::full_reset_max_players> initial_selection{};
    int loading_index=-1;
    UWorld* loading_world=nullptr;
    UUserWidget* loading_widget=nullptr;
};
static reset_job job;
int behavior() noexcept{return g_behavior.load(std::memory_order_relaxed);}
bool busy() noexcept{return g_phase.load(std::memory_order_acquire)!=0;}
void set_behavior(int n) noexcept{if(wouff::valid_full_reset_behavior(n))g_behavior.store(static_cast<int>(wouff::normalize_full_reset_behavior(n)));}
static bool is_host(UWorld* world,AGS_Game_C* game,APlayerController* pc){
    return world&&game&&pc&&world->GameState==game&&world->AuthorityGameMode&&
        game->HasAuthority()&&pc->HasAuthority()&&pc->IsLocalPlayerController()&&
        world->OwningGameInstance&&world->OwningGameInstance->IsA(UCustomGI_C::StaticClass());
}
static bool still_object(UObject* obj,int index){
    if(!obj||index<0)return false;auto& objs=*UObject::GObjects;
    return index<objs.NumElements&&objs.GetByIndex(index)==obj;
}
static wouff::full_reset_player_key player_key(APlayerState* ps,APlayerController* host){
    wouff::full_reset_player_key k{};k.player_id=ps->PlayerId;k.local_host=host&&host->PlayerState==ps;
    const auto sid=USteamUtilities::GetSteamIdFromPlayerState(ps);
    if(USteamUtilities::IsValid(sid)){static_assert(sizeof(sid)==sizeof(k.steam));std::memcpy(&k.steam,&sid,sizeof(k.steam));}
    return k;
}
static void clear_pending_save(UCustomGI_C* gi){
    auto& save=gi->SaveToLoad;
    // Keep UE-owned string allocation intact while clearing the in-memory
    // "load save" request. Never delete or overwrite a save-game file.
    save.BiomeName_2_935F8B42433F85E574BB8D9572F85CBE.Clear();
    save.LevelName_19_BBE5AB8A476F636BC17356AEC4A554C6.Clear();
    save.Date_5_8229F5384EBBA53FC84EEC87A381E211={};
    save.Timer_10_37405F2F41F5C3F51482B688340E0A09=0;
    save.Height_13_1679867A40028181BC84B2910CE0AC14=0;
    save.PlayerLocation_16_FF411C5F4C46B7A3731AD9864C6888C3={0.,0.,0.};
}
static bool button_has_callback(UButton* button,UObject* owner,const UFunction* function){
    if(!button||!button->IsA(UButton::StaticClass())||!owner||!function)return false;
    const auto& bindings=button->OnClicked.InvocationList;
    if(bindings.Num()<1||bindings.Num()>8)return false;
    for(int i=0;i<bindings.Num();++i){
        const auto& binding=bindings[i];
        if(binding.Object.Get()==owner&&binding.FunctionName==function->Name)return true;
    }
    return false;
}
static bool start_reset(UObject* self,UFunction* function,full_reset_behavior action,bool lava_retry){
    if(action==full_reset_behavior::native||!self)return false;
    UW_ConfirmQuit_C* confirm=nullptr;ULavaEnd_W_C* lava=nullptr;
    UUserWidget* widget=nullptr;
    if(lava_retry){
        if(!self->IsA(ULavaEnd_W_C::StaticClass()))return false;
        lava=static_cast<ULavaEnd_W_C*>(self);widget=lava;
        // The generated event names predate the RetryButton rename. Verify
        // the live delegate on the real button, rather than guessing by name.
        if(!button_has_callback(lava->RetryButton,lava,function)||
            !lava->Button_169||!lava->Button_169->IsA(UButton::StaticClass())||lava->RetryButton==lava->Button_169||
            button_has_callback(lava->Button_169,lava,function))return false;
        if(!lava->RetryButton->GetIsEnabled()||!lava->RetryButton->IsVisible())return false;
    }else{
        if(!self->IsA(UW_ConfirmQuit_C::StaticClass()))return false;
        confirm=static_cast<UW_ConfirmQuit_C*>(self);widget=confirm;
        if(confirm->Quit||!confirm->CanCancel)return false;
    }
    auto* world=current_world;auto* game=current_game;auto* pc=current_pc;
    // Before changing CanCancel, loading screens, save requests, mode, or
    // issuing ServerTravel, pass every local-coop click to native ProcessEvent.
    if(world&&world->OwningGameInstance&&world->OwningGameInstance->IsA(UCustomGI_C::StaticClass())&&
        wouff::effective_full_reset_behavior(static_cast<int>(action),
            static_cast<UCustomGI_C*>(world->OwningGameInstance)->LocalMultiplayerMode)==full_reset_behavior::native)return false;
    if(g_phase.load()!=0)return true;
    if(!is_host(world,game,pc)||!widget->IsInViewport()||
        UGameplayStatics::GetGameState(widget)!=game||current_epoch<0)return false;
    const auto* owner=widget->GetOwningPlayer();
    if(owner!=pc&&(!lava_retry||owner||UGameplayStatics::GetPlayerController(widget,0)!=pc))return false;
    const auto map=world->GetName();
    if(!wouff::full_reset_supported_map(map))return false;
    const int mode=static_cast<int>(game->Selected_Game_Mode);
    if(mode==5&&!g_race_dev.load())return false;
    auto* gi=static_cast<UCustomGI_C*>(world->OwningGameInstance);
    const bool local=gi->LocalMultiplayerMode;
    if(local)return false; // fail closed if native session changed during validation
    if(lava_retry&&!wouff::full_reset_lava_retry_allowed(mode,game->LavaDead,true,local,
            static_cast<int>(action),true,map))return false;
    const int count=local?UBFL_CustomFunctions_C::GetNumPlayers(world):game->PlayerArray.Num();
    if(mode<0||mode>5||count<1||count>static_cast<int>(wouff::full_reset_max_players)||(local&&count>4))return false;
    reset_job next;next.action=action;next.old_epoch=current_epoch;next.map=map;next.mode=mode;next.count=static_cast<std::size_t>(count);
    next.local_mode=local;next.race_seconds=game->InitialCountdown;next.start=::GetTickCount64();
    wouff::full_reset_player_keys keys{};
    for(int i=0;i<count;++i){
        auto& c=next.choices[static_cast<std::size_t>(i)];
        if(local){
            auto* raw_pc=UGameplayStatics::GetPlayerController(world,i);
            if(!raw_pc||!raw_pc->IsA(APC_Game_C::StaticClass())||!raw_pc->IsLocalPlayerController()){next.choices_valid=false;break;}
            auto* local_pc=static_cast<APC_Game_C*>(raw_pc);
            c.character=local_pc->LocalMpChosenChar;c.gender=local_pc->LocalMpChosenGender;c.head=local_pc->LocalMpChosenHead;
            c.body=local_pc->LocalMpChosenBody;c.hair=local_pc->LocalMpChosenHair;c.chain=local_pc->LocalMpChosenChain;
            if(static_cast<int>(c.character)==0&&game->LocalMpChosenChars.Num()>i&&game->SumoCharacterGenderArray.Num()>i&&
               game->SumoCharacterHeadArray.Num()>i&&game->SumoCharacterBodyArray.Num()>i&&game->SumoCharacterHairArray.Num()>i){
                c.character=game->LocalMpChosenChars[i];c.gender=game->SumoCharacterGenderArray[i];c.head=game->SumoCharacterHeadArray[i];
                c.body=game->SumoCharacterBodyArray[i];c.hair=game->SumoCharacterHairArray[i];c.chain=game->SumoCharacterChain;
            }
        }else{
            auto* raw=game->PlayerArray[i];if(!raw||!raw->IsA(APS_Game_C::StaticClass())||!raw->HasAuthority()){next.choices_valid=false;break;}
            auto* ps=static_cast<APS_Game_C*>(raw);
            c.key=player_key(raw,pc);keys[static_cast<std::size_t>(i)]=c.key;
            c.character=ps->ChosenChar;c.team=ps->ChosenTeamID;c.gender=ps->Chosen_Gender;c.head=ps->Chosen_Head;
            c.body=ps->Chosen_Body;c.hair=ps->Chosen_Hair;c.chain=ps->ChosenChain;
            if(ps->ChosenCharacterName.Num()>128||ps->ChosenCharacterName.Num()<0){next.choices_valid=false;break;}
            c.name=ps->ChosenCharacterName.ToWString();
        }
        if(static_cast<int>(c.character)<=0||c.character==E_ChoosenChar::E_MAX){next.choices_valid=false;break;}
    }
    wouff::full_reset_matches matched{};
    if(!local&&next.choices_valid&&!wouff::match_full_reset_players(keys,next.count,keys,next.count,matched))next.choices_valid=false;
    job=std::move(next);g_phase.store(1);g_wait_stage.store(1);g_status.store(1);
    if(confirm)confirm->CanCancel=false;
    LOG(INFO)<<"Wouff Full Reset: trigger="<<(lava_retry?"Lava Retry":"Reset Game")<<" action="<<static_cast<int>(action)<<" players="<<count<<" local="<<local<<" map="<<map<<" mode="<<mode;
    // Use the game's existing asynchronous loading screen where available,
    // with its native auto-complete behavior. Never block the engine waiting
    // for a manual stop (which could deadlock the very lobby we await).
    if(UAsyncLoadingScreenLibrary::StaticClass()&&!UAsyncLoadingScreenLibrary::GetIsEnableLoadingScreen()){
        UAsyncLoadingScreenLibrary::SetEnableLoadingScreen(true);job.async_changed=true;
    }
    // Explicitly copy the replicated active mode, not a possibly stale menu
    // choice. Preserve the existing network session and local player count.
    gi->SelectedGameMode=game->Selected_Game_Mode;
    gi->SetPlayersInSession(count);clear_pending_save(gi);
    // The native lobby is the intended destination. Only the human
    // pressing its real Play button starts the next attempt.
    gi->SpawnWithoutLobby=false;
    game->IsResetting=true;
    UGameplayStatics::SetGamePaused(world,false);
    const std::wstring command=map=="L_Game02"?L"ServerTravel L_Game02?WouffDLLReset=1":L"ServerTravel L_ReturnToHell_P?WouffDLLReset=1";
    game->ServerTravel(FString(command.c_str()));
    return true;
}
static bool safe_start(UObject* self,UFunction* function,full_reset_behavior action,bool lava_retry) noexcept{
    try{return start_reset(self,function,action,lava_retry);}catch(...){g_status.store(5);return g_phase.load()!=0;}
}
static bool guarded_start(UObject* self,UFunction* function,full_reset_behavior action,bool lava_retry) noexcept{
    __try{return safe_start(self,function,action,lava_retry);}
    __except(EXCEPTION_EXECUTE_HANDLER){g_status.store(5);return g_phase.load()!=0;}
}
static ABP_Character_C* rescue_local_pawn()noexcept{
    if(!current_pc||!current_game||!current_world||current_epoch<0||static_cast<int>(current_game->Selected_Game_Mode)==5)return nullptr;
    auto* raw=current_pc->Pawn;
    return raw&&raw->IsA(ABP_Character_C::StaticClass())&&raw->IsLocallyControlled()?static_cast<ABP_Character_C*>(raw):nullptr;
}
static wouff::split_point rescue_point(const FVector& p)noexcept{return {p.X,p.Y,p.Z};}
static wouff::native_teleport_sample rescue_sample(ABP_Character_C* pawn){
    const auto target=pawn->RescueTransform.Translation;
    return {rescue_point(pawn->Capsule->K2_GetComponentLocation()),pawn->IsTeleporting,pawn->IsRecentlyTeleported,
        rescue_point(target),rescue_point(pawn->GetCapsuleLocationFromBase(target,0.))};
}
// Bounded, opt-in, local diagnostic. No coordinates, usernames, IDs, or
// network traffic. Only native rescue events and boolean state are captured.
struct rescue_trace_entry{uint64_t elapsed{};const char* event=nullptr;int mode=-1;unsigned flags=0;};
static std::mutex rescue_trace_mutex;
static std::array<rescue_trace_entry,96> rescue_trace_entries{};
static std::atomic_uint64_t rescue_trace_deadline{0};
static uint64_t rescue_trace_begin=0;static unsigned rescue_trace_count=0;
void arm_native_rescue_trace()noexcept{
    try{std::lock_guard lock(rescue_trace_mutex);rescue_trace_begin=::GetTickCount64();rescue_trace_count=0;
        rescue_trace_deadline.store(rescue_trace_begin+45000);}catch(...){}
}
bool native_rescue_trace_running()noexcept{return ::GetTickCount64()<rescue_trace_deadline.load();}
unsigned native_rescue_trace_size()noexcept{
    try{std::lock_guard lock(rescue_trace_mutex);return rescue_trace_count;}catch(...){return 0;}
}
std::string native_rescue_trace_report(){
    std::lock_guard lock(rescue_trace_mutex);
    rescue_trace_deadline.store(0);std::ostringstream out;
    out<<"Wouff native TP trace (local flags only)\n"
       <<"hook ready="<<g_hook_ready.load()<<" function mask="<<rescue_function_mask.load()<<" (1 nearest,2 highest,4 load,8 other,16 outer button,32 PC rescue,64 pawn rescue,128 completion,256 rep)\n"
       <<"flags: 1=GameBegun 2=attached 4=resetting 8=IsTeleporting 16=recentlyTeleported 32=scope 64=pending 128=positiveIGT\n";
    for(unsigned i=0;i<rescue_trace_count;++i){const auto& r=rescue_trace_entries[i];
        out<<r.elapsed<<"ms "<<r.event<<" mode="<<r.mode<<" flags="<<r.flags<<"\n";}
    return out.str();
}
static unsigned rescue_trace_flags(int& mode)noexcept{
    __try{
        unsigned flags=0;
        if(current_game){
            mode=static_cast<int>(current_game->Selected_Game_Mode);
            if(current_game->GameBegun)flags|=1;if(current_game->CharactersAreAttached)flags|=2;
            if(current_game->IsResetting)flags|=4;if(current_game->Timer>0)flags|=128;
        }
        if(auto* p=rescue_local_pawn()){if(p->IsTeleporting)flags|=8;if(p->IsRecentlyTeleported)flags|=16;}
        if(g_native_rescue.in_menu())flags|=32;if(g_native_rescue.pending(::GetTickCount64()))flags|=64;
        return flags;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
static void rescue_trace(const char* event,bool state_only=false)noexcept{
    const auto now=::GetTickCount64();if(now>=rescue_trace_deadline.load())return;
    try{
        int mode=-1;const auto flags=rescue_trace_flags(mode);
        std::lock_guard lock(rescue_trace_mutex);
        if(now<rescue_trace_begin||now>=rescue_trace_deadline.load()||rescue_trace_count>=rescue_trace_entries.size())return;
        if(state_only&&rescue_trace_count&&rescue_trace_entries[rescue_trace_count-1].flags==flags&&rescue_trace_entries[rescue_trace_count-1].mode==mode)return;
        rescue_trace_entries[rescue_trace_count++]={now-rescue_trace_begin,event,mode,flags};
        if(rescue_trace_count==rescue_trace_entries.size())rescue_trace_deadline.store(0);
    }catch(...){}
}
static bool manual_settings_event(const UFunction* callback)noexcept{
    return callback&&(callback==g_nearest_click||callback==g_highest_click||callback==g_checkpoint_click||callback==g_other_teleport_click);
}
static bool valid_settings_button(UW_SettingsMain_C* owner,UW_Button_C* button,const UFunction* callback){
    if(!owner||!button||!button->IsA(UW_Button_C::StaticClass())||!button->Button_0||!manual_settings_event(callback))return false;
    if(button!=owner->NearestSafeLocation_Button&&button!=owner->HighestUnlockedPoint_Button&&
       button!=owner->LoadCheckpointButton&&button!=owner->LoadCheckpointButton_1&&button!=owner->ToFlag_Button)return false;
    const auto& callbacks=button->OnClicked.InvocationList;
    if(callbacks.Num()<1||callbacks.Num()>8)return false;
    for(int i=0;i<callbacks.Num();++i)if(callbacks[i].Object.Get()==owner&&callbacks[i].FunctionName==callback->Name)return true;
    return false;
}
static bool begin_rescue_menu(const UObject* self,const UFunction* function)noexcept{
    __try{
        auto* pawn=rescue_local_pawn();
        // Native pause/menu transitions can transiently unset GameBegun and
        // attachment without ending the IGT attempt. Require positive IGT,
        // same local world, and no reset/finish, not GameBegun alone.
        if(!pawn||!pawn->Capsule||!current_game||current_game->Timer<=0||current_game->IsResetting||
           current_game->bHasPassedEndCinematic||current_game->EndCinematicAlreadyLaunched||
           current_world->GameState!=current_game||!current_pc->IsA(APC_Game_C::StaticClass())){rescue_trace("menu.no_active_local_attempt");return false;}
        auto* active=static_cast<APC_Game_C*>(current_pc)->ActiveSettingsMenu;
        if(!active||!active->IsA(UW_SettingsMain_C::StaticClass())){rescue_trace("menu.no_active_settings");return false;}
        auto* widget=static_cast<UW_SettingsMain_C*>(active);
        if(widget->IsInMainMenu||UGameplayStatics::GetGameState(widget)!=current_game){rescue_trace("menu.wrong_world");return false;}
        auto* owner=widget->GetOwningPlayer();
        if(owner!=current_pc&&(owner||UGameplayStatics::GetPlayerController(widget,0)!=current_pc)){rescue_trace("menu.wrong_owner");return false;}
        UW_Button_C* clicked=nullptr;
        if(self==widget&&manual_settings_event(function)){
            UW_Button_C* buttons[]={widget->NearestSafeLocation_Button,widget->HighestUnlockedPoint_Button,widget->LoadCheckpointButton,widget->LoadCheckpointButton_1,widget->ToFlag_Button};
            for(auto* candidate:buttons)if(valid_settings_button(widget,candidate,function)){clicked=candidate;break;}
        }else if(function==g_native_button_click&&self->IsA(UW_Button_C::StaticClass())){
            auto* candidate=static_cast<UW_Button_C*>(const_cast<UObject*>(self));
            if(button_has_callback(candidate->Button_0,candidate,function)){
                UFunction* callbacks[]={g_nearest_click,g_highest_click,g_checkpoint_click,g_other_teleport_click};
                for(auto* callback:callbacks)if(valid_settings_button(widget,candidate,callback)){clicked=candidate;break;}
            }
        }
        if(!clicked||!clicked->Button_0->GetIsEnabled()||!clicked->Button_0->IsVisible()){rescue_trace("menu.no_matching_click");return false;}
        const bool begun=g_native_rescue.begin_menu(current_epoch,pawn->Index,static_cast<int>(current_game->Selected_Game_Mode),::GetTickCount64(),rescue_sample(pawn));
        if(begun)rescue_trace("menu.accepted");
        return begun;
    }__except(EXCEPTION_EXECUTE_HANDLER){rescue_trace("menu.read_fault");return false;}
}
static bool begin_rescue_target(ABP_Character_C* pawn,const FVector& location,bool refine=false){
    if(!pawn||!pawn->Capsule)return false;
    const auto before=pawn->Capsule->K2_GetComponentLocation();
    const auto alternate=pawn->GetCapsuleLocationFromBase(location,0.);
    return g_native_rescue.begin_teleport(current_epoch,pawn->Index,static_cast<int>(current_game->Selected_Game_Mode),::GetTickCount64(),
        rescue_point(before),rescue_point(location),rescue_point(alternate),refine);
}
static bool begin_rescue_teleport(const UObject* self,void* params)noexcept{
    __try{
        auto* pawn=rescue_local_pawn();if(!pawn||self!=pawn||!params||!g_native_rescue.observing(::GetTickCount64()))return false;
        const auto* p=static_cast<const Params::BP_Character_C_RescueTeleport*>(params);
        return begin_rescue_target(pawn,p->Location,true);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool begin_pc_rescue(const UObject* self,void* params)noexcept{
    __try{
        auto* pawn=rescue_local_pawn();if(!pawn||self!=current_pc||!params||!g_native_rescue.in_menu())return false;
        const auto* p=static_cast<const Params::PC_Game_C_Rescue_Srv_*>(params);
        auto* component=p->RescueComponent;
        if(p->ExitingCar||!component||!component->IsA(USphereComponent::StaticClass()))return false;
        auto* actor=component->GetOwner();
        if(!actor||!actor->IsA(ABP_RescuePoint_C::StaticClass()))return false;
        g_native_rescue.dispatch(::GetTickCount64());rescue_trace("pc.rescue_rpc");
        return begin_rescue_target(pawn,component->K2_GetComponentLocation());
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool begin_direct_teleport(const UObject* self,void* params)noexcept{
    __try{
        // This same method is used by the mod's TP. Only the exact native
        // button call stack may authorize it; never a pending menu token alone.
        auto* pawn=rescue_local_pawn();if(!pawn||self!=pawn||!params||!g_native_rescue.in_menu())return false;
        const auto* p=static_cast<const Params::BP_Character_C_SetActorLocationAndRotation_UpdateTarget_*>(params);
        return p->bTeleport&&begin_rescue_target(pawn,p->NewLocation,true);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void confirm_rescue_arrival(const UObject* self)noexcept{
    __try{
        auto* pawn=rescue_local_pawn();if(!pawn||self!=pawn||!pawn->Capsule)return;
        if(g_native_rescue.confirm_arrival(current_epoch,pawn->Index,static_cast<int>(current_game->Selected_Game_Mode),::GetTickCount64(),rescue_sample(pawn).location))
            rescue_trace("confirmed.exact_target");
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
static void confirm_local_rescue_target()noexcept{
    __try{if(auto* pawn=rescue_local_pawn())confirm_rescue_arrival(pawn);}__except(EXCEPTION_EXECUTE_HANDLER){}
}
static void finish_direct_rescue(const UObject* self,void* params)noexcept{
    __try{
        if(params&&static_cast<const Params::BP_Character_C_SetActorLocationAndRotation_UpdateTarget_*>(params)->ReturnValue)confirm_rescue_arrival(self);
        else g_native_rescue.reject_target();
    }__except(EXCEPTION_EXECUTE_HANDLER){g_native_rescue.reject_target();}
}
static void observe_rescue_native(bool completion=false)noexcept{
    __try{
        if(!g_native_rescue.observing(::GetTickCount64()))return;
        auto* pawn=rescue_local_pawn();if(!pawn||!pawn->Capsule)return;
        if(g_native_rescue.observe_native(current_epoch,pawn->Index,static_cast<int>(current_game->Selected_Game_Mode),::GetTickCount64(),rescue_sample(pawn),completion))
            rescue_trace("confirmed.native_state");
        else rescue_trace("state",true);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
static void confirm_native_menu_return()noexcept{
    __try{
        if(!g_native_rescue.in_menu())return;
        if(!current_world||!current_game||current_world->GameState!=current_game||current_game->Timer<=0||current_game->IsResetting||
            current_game->bHasPassedEndCinematic||current_game->EndCinematicAlreadyLaunched){rescue_trace("menu.return.attempt_changed");return;}
        auto* pawn=rescue_local_pawn();if(!pawn||!pawn->Capsule){rescue_trace("menu.return.no_local_pawn");return;}
        if(g_native_rescue.confirm_menu_return(current_epoch,pawn->Index,static_cast<int>(current_game->Selected_Game_Mode),::GetTickCount64(),rescue_sample(pawn)))
            rescue_trace("confirmed.menu_return_relocated");
        else rescue_trace("menu.return.no_confirmation");
    }__except(EXCEPTION_EXECUTE_HANDLER){rescue_trace("menu.return.read_fault");}
}
static bool local_rescue_completion(const UObject* self)noexcept{
    __try{return self&&self==rescue_local_pawn();}__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void rescue_dispatch_event(const UObject* self,const UFunction* function,void* params)noexcept{
    __try{
        if(!g_native_rescue.in_menu())return;
        if(function==g_settings_rescue&&current_pc&&current_pc->IsA(APC_Game_C::StaticClass())&&self==static_cast<APC_Game_C*>(current_pc)->ActiveSettingsMenu){
            g_native_rescue.dispatch(::GetTickCount64());rescue_trace("settings.Rescue");
        }else if(self==current_game&&function==g_rescue_dispatch&&params){
            const auto* p=static_cast<const Params::GS_Game_C_Rescue*>(params);
            if(!p->ExitingCar&&!p->Teleporter&&p->RescueActor){g_native_rescue.dispatch(::GetTickCount64());rescue_trace("GS.Rescue");}
        }else if(self==current_game&&function==g_rescue_event&&params){
            const auto* p=static_cast<const Params::GS_Game_C_RescueEvent*>(params);
            if(!p->ExitingCar&&!p->UsingTeleporter&&p->RescuePoint){g_native_rescue.dispatch(::GetTickCount64());rescue_trace("GS.RescueEvent");}
        }else if(self==current_pc&&function==g_pc_rescue_owner){
            g_native_rescue.dispatch(::GetTickCount64());rescue_trace("PC.RescueOwner");
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
unsigned consume_native_rescue_teleports()noexcept{
    __try{
        auto* pawn=rescue_local_pawn();
        if(!current_game||current_epoch<0||static_cast<int>(current_game->Selected_Game_Mode)==5){g_native_rescue={};return 0;}
        if(!pawn)return 0; // preserve confirmed result through temporary unpossession
        g_native_rescue.context(current_epoch,pawn->Index,static_cast<int>(current_game->Selected_Game_Mode),::GetTickCount64());
        observe_rescue_native();
        const auto result=g_native_rescue.consume();
        if(result)rescue_trace("consumed");
        return result;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
void clear_native_rescue_observation()noexcept{if(g_native_rescue.observing(::GetTickCount64()))rescue_trace("attempt.cleared");g_native_rescue={};}
bool native_rescue_pending()noexcept{return g_native_rescue.pending(::GetTickCount64());}
static void hook_process_event(const UObject* self,UFunction* function,void* params){
    static auto original=big::g_hooking->get_original<hook_process_event>();
    // ProcessEvent is a very hot path. Unrelated threads/events take one
    // readiness/thread check and the original call, rather than two guards.
    if(!g_hook_ready.load(std::memory_order_relaxed)||!self||!function||
       ::GetCurrentThreadId()!=g_game_thread.load(std::memory_order_relaxed)){
        original(self,function,params);return;
    }
    {
        const bool confirm=function==g_confirm.load(std::memory_order_relaxed);
        const bool lava_retry=function==g_lava_click0.load(std::memory_order_relaxed)||function==g_lava_click1.load(std::memory_order_relaxed);
        if((confirm||lava_retry)&&guarded_start(const_cast<UObject*>(self),function,
                wouff::normalize_full_reset_behavior(behavior()),lava_retry))return;
    }
    bool menu_scope=false,started_teleport=false,pc_started=false,direct_started=false,completion=false,rep=false;
    {
        if(manual_settings_event(function)||function==g_native_button_click){
            rescue_trace(function==g_native_button_click?"click.outer":"click.settings");
            menu_scope=begin_rescue_menu(self,function);
        }
        if(function==g_settings_rescue||function==g_rescue_dispatch||function==g_rescue_event||function==g_pc_rescue_owner)
            rescue_dispatch_event(self,function,params);
        if(function==g_pc_rescue||function==g_interface_rescue)pc_started=begin_pc_rescue(self,params);
        if(function==g_rescue_teleport||function==g_interface_teleport){if(local_rescue_completion(self))rescue_trace("pawn.RescueTeleport");started_teleport=begin_rescue_teleport(self,params);}
        if(function==g_set_actor_teleport)direct_started=begin_direct_teleport(self,params);
        completion=function==g_teleport_done&&local_rescue_completion(self);
        rep=function==g_teleport_rep&&local_rescue_completion(self);
        if(completion)rescue_trace("pawn.TeleportationDone");if(rep)rescue_trace("pawn.OnRep_IsTeleporting");
    }
    original(self,function,params);
    if(started_teleport)confirm_rescue_arrival(self);
    if(direct_started){
        // Native exact setter return value confirms the action succeeded.
        finish_direct_rescue(self,params);
        rescue_trace("pawn.SetActorTeleport");
    }
    if(pc_started){confirm_local_rescue_target();observe_rescue_native();}
    if(completion||rep||menu_scope||started_teleport||direct_started)observe_rescue_native(completion);
    if(menu_scope){confirm_native_menu_return();rescue_trace("click.return");g_native_rescue.end_menu();}
}
static void install_hook(UWorld* world){
    if(g_hook_ready.load()||!world||!world->VTable)return;
    const auto base=reinterpret_cast<std::uintptr_t>(::GetModuleHandleW(nullptr));
    auto* expected=reinterpret_cast<void*>(base+Offsets::ProcessEvent);
    // SDK-pinned build; verify a live UObject's vtable target against the RVA
    // before ever detouring. Unsupported game builds retain native behavior.
    if(!base||reinterpret_cast<void**>(world->VTable)[Offsets::ProcessEventIdx]!=expected){g_status.store(2);return;}
    MEMORY_BASIC_INFORMATION mbi{};
    if(!::VirtualQuery(expected,&mbi,sizeof(mbi))||mbi.State!=MEM_COMMIT||
        !(mbi.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY))){g_status.store(2);return;}
    static auto hook=big::hooking::detour_hook_helper::add<hook_process_event>("Wouff confirmed reset",expected);
    g_hook_ready.store(true);g_status.store(1);
}
static void resolve_functions(){
    if(!g_nearest_click||!g_highest_click||!g_checkpoint_click||!g_other_teleport_click||!g_settings_rescue)if(auto* cls=UW_SettingsMain_C::StaticClass()){
        g_nearest_click=cls->GetFunction("W_SettingsMain_C","BndEvt__W_SettingsMain_NearestSafeLocation_Button_1_K2Node_ComponentBoundEvent_6_OnClicked__DelegateSignature");
        g_highest_click=cls->GetFunction("W_SettingsMain_C","BndEvt__W_SettingsMain_HighestUnlockedPoint_Button_K2Node_ComponentBoundEvent_30_OnClicked__DelegateSignature");
        g_checkpoint_click=cls->GetFunction("W_SettingsMain_C","BndEvt__W_SettingsMain_LoadCheckpointButton_K2Node_ComponentBoundEvent_13_OnClicked__DelegateSignature");
        g_other_teleport_click=cls->GetFunction("W_SettingsMain_C","BndEvt__W_SettingsMain_TeleportButton_K2Node_ComponentBoundEvent_12_OnClicked__DelegateSignature");
        g_settings_rescue=cls->GetFunction("W_SettingsMain_C","Rescue");
    }
    if(!g_native_button_click)if(auto* cls=UW_Button_C::StaticClass())
        g_native_button_click=cls->GetFunction("W_Button_C","BndEvt__W_Buttons_Button_0_K2Node_ComponentBoundEvent_2_OnButtonClickedEvent__DelegateSignature");
    if(!g_rescue_dispatch||!g_rescue_event)if(auto* cls=AGS_Game_C::StaticClass()){
        g_rescue_dispatch=cls->GetFunction("GS_Game_C","Rescue");
        g_rescue_event=cls->GetFunction("GS_Game_C","RescueEvent");
    }
    if(!g_pc_rescue||!g_pc_rescue_owner)if(auto* cls=APC_Game_C::StaticClass()){
        g_pc_rescue=cls->GetFunction("PC_Game_C","Rescue(Srv)");
        g_pc_rescue_owner=cls->GetFunction("PC_Game_C","RescueOwner");
    }
    if(!g_rescue_teleport||!g_teleport_done||!g_teleport_rep||!g_set_actor_teleport)if(auto* cls=ABP_Character_C::StaticClass()){
        g_rescue_teleport=cls->GetFunction("BP_Character_C","RescueTeleport");
        g_teleport_done=cls->GetFunction("BP_Character_C","TeleportationDone");
        g_teleport_rep=cls->GetFunction("BP_Character_C","OnRep_IsTeleporting");
        g_set_actor_teleport=cls->GetFunction("BP_Character_C","SetActorLocationAndRotation(UpdateTarget)");
    }
    if(!g_interface_rescue)if(auto* cls=IBPI_PlayerController_C::StaticClass())g_interface_rescue=cls->GetFunction("BPI_PlayerController_C","Rescue(Srv)");
    if(!g_interface_teleport)if(auto* cls=IBPI_Character_C::StaticClass())g_interface_teleport=cls->GetFunction("BPI_Character_C","RescueTeleport");
    rescue_function_mask.store((g_nearest_click?1u:0u)|(g_highest_click?2u:0u)|(g_checkpoint_click?4u:0u)|(g_other_teleport_click?8u:0u)|
        (g_native_button_click?16u:0u)|(g_pc_rescue?32u:0u)|(g_rescue_teleport?64u:0u)|(g_teleport_done?128u:0u)|(g_teleport_rep?256u:0u));
    if(!g_confirm.load())if(auto* cls=UW_ConfirmQuit_C::StaticClass())
        g_confirm.store(cls->GetFunction("W_ConfirmQuit_C","BndEvt__W_ConfirmQuit_Button_K2Node_ComponentBoundEvent_1_OnButtonClickedEvent__DelegateSignature"));
    if(!g_lava_click0.load()||!g_lava_click1.load())if(auto* cls=ULavaEnd_W_C::StaticClass()){
        g_lava_click0.store(cls->GetFunction("LavaEnd_W_C","BndEvt__LavaEnd_W_Button_K2Node_ComponentBoundEvent_0_OnButtonClickedEvent__DelegateSignature"));
        g_lava_click1.store(cls->GetFunction("LavaEnd_W_C","BndEvt__LavaEnd_W_Button_169_K2Node_ComponentBoundEvent_1_OnButtonClickedEvent__DelegateSignature"));
    }
}
static bool widget_in_world(UUserWidget* w,AGS_Game_C* game,APlayerController* pc){
    if(!w||!game||!pc||!w->IsInViewport()||UGameplayStatics::GetGameState(w)!=game)return false;
    // The stock GS_Game creates W_Lobby with OwningPlayer = None, then
    // explicitly sets UI input for player zero. Accept this exact native case.
    auto* owner=w->GetOwningPlayer();
    return owner==pc||(!owner&&UGameplayStatics::GetPlayerController(w,0)==pc);
}
static UUserWidget* find_native_widget(UClass* cls,AGS_Game_C* game,APlayerController* pc,int& index,int& scan_wait){
    if(!cls)return nullptr;
    auto& objects=*UObject::GObjects;
    auto valid=[&](UObject* o)->UUserWidget*{
        if(!o||o->Class!=cls)return nullptr;
        auto* w=static_cast<UUserWidget*>(o);
        return widget_in_world(w,game,pc)?w:nullptr;
    };
    if(index>=0&&index<objects.NumElements)if(auto* w=valid(objects.GetByIndex(index)))return w;
    if(--scan_wait>0)return nullptr;scan_wait=15;index=-1;
    if(objects.NumElements<=0||objects.NumElements>=3000000)return nullptr;
    for(int i=0;i<objects.NumElements;++i)if(auto* w=valid(objects.GetByIndex(i))){index=i;return w;}
    return nullptr;
}
static UW_Lobby_C* native_lobby(AGS_Game_C* game,APlayerController* pc){
    auto* lobby=static_cast<UW_Lobby_C*>(find_native_widget(UW_Lobby_C::StaticClass(),game,pc,job.lobby_index,job.lobby_scan_wait));
    // A widget can be attached before it becomes visible. Keep our loading
    // indicator until the native character selection is actually revealed.
    return lobby&&lobby->IsVisible()&&lobby->GetRenderOpacity()>0.01f?lobby:nullptr;
}
static void set_wait_stage(int stage){
    const int prior=g_wait_stage.exchange(stage);
    if(prior!=stage)LOG(INFO)<<"Wouff Full Reset: stage "<<stage;
}
static void remove_loading_cover(){
    if(still_object(job.loading_widget,job.loading_index))job.loading_widget->RemoveFromParent();
    job.loading_widget=nullptr;job.loading_index=-1;job.loading_world=nullptr;
}
static void finish_job(int status){
    remove_loading_cover();
    if(job.async_changed&&UAsyncLoadingScreenLibrary::StaticClass())UAsyncLoadingScreenLibrary::SetEnableLoadingScreen(false);
    LOG(INFO)<<"Wouff Full Reset: finished status="<<status<<" stage="<<g_wait_stage.load();
    job={};g_phase.store(0);g_status.store(status);
}
static void bridge_loading_screen(UWorld* world,AGS_Game_C* game,APlayerController* pc,int epoch){
    if(!is_host(world,game,pc)||epoch<0||epoch==job.old_epoch)return;
    if(job.loading_world&&job.loading_world!=world)remove_loading_cover();
    // A native W_LoadingScreen recreated in the fresh world bridges the gap
    // after the old world's viewport is destroyed until the native
    // character lobby takes over.
    if(!still_object(job.loading_widget,job.loading_index)){
        if(auto* cls=UW_LoadingScreen_C::StaticClass()){
            auto* w=UWidgetBlueprintLibrary::Create(world,TSubclassOf<UUserWidget>(cls),pc);
            if(w){job.loading_widget=w;job.loading_index=w->Index;job.loading_world=world;w->SetVisibility(ESlateVisibility::HitTestInvisible);w->AddToViewport(100);}
        }
    }else if(!job.loading_widget->IsInViewport())job.loading_widget->AddToViewport(100);
}
static bool restore_local_choices(AGS_Game_C* game){
    if(game->LobbyChars.Num()<static_cast<int>(job.count)||game->LocalMpChosenChars.Num()<static_cast<int>(job.count)||
       game->SumoCharacterGenderArray.Num()<static_cast<int>(job.count)||game->SumoCharacterHeadArray.Num()<static_cast<int>(job.count)||
       game->SumoCharacterBodyArray.Num()<static_cast<int>(job.count)||game->SumoCharacterHairArray.Num()<static_cast<int>(job.count))return false;
    std::array<ABP_LobbyCharacter_C*,4> actors{};
    for(std::size_t i=0;i<job.count;++i){
        auto* raw=game->LobbyChars[static_cast<int>(i)];
        if(!raw||!raw->IsA(ABP_LobbyCharacter_C::StaticClass()))return false;
        actors[i]=static_cast<ABP_LobbyCharacter_C*>(raw);
        bool inited=false;actors[i]->IsInitiallised(&inited);if(!inited)return false;
    }
    for(std::size_t i=0;i<job.count;++i){
        const auto& c=job.choices[i];auto* a=actors[i];const int n=static_cast<int>(i);
        // Same actor choices and GameState arrays the stock local lobby uses
        // before AddLocalMP_Players builds controllers and their skins.
        a->SetChosenGender(c.gender);a->SetChosenHead(c.head);a->SetChosenBody(c.body);a->SetChosenHair(c.hair);
        a->SetChosenChar(c.character);a->SetChosenChain(c.chain);
        game->SetLocalMP_ChosenChar(c.character,n);
        game->SetLocalMP_ChosenSumoCharacter(c.gender,c.head,c.body,c.hair,n,c.chain);
    }
    for(std::size_t i=0;i<job.count;++i){
        const auto& c=job.choices[i];const int n=static_cast<int>(i);
        if(game->LocalMpChosenChars[n]!=c.character||game->SumoCharacterGenderArray[n]!=c.gender||
           game->SumoCharacterHeadArray[n]!=c.head||game->SumoCharacterBodyArray[n]!=c.body||
           game->SumoCharacterHairArray[n]!=c.hair)return false;
    }
    return game->SumoCharacterChain==job.choices[0].chain;
}
static wouff::full_reset_selection player_selection(const APS_Game_C* ps){
    return {static_cast<int>(ps->ChosenChar),static_cast<int>(ps->ChosenTeamID),ps->Chosen_Gender,ps->Chosen_Head,ps->Chosen_Body,ps->Chosen_Hair,ps->ChosenChain};
}
static bool restore_online_choices(AGS_Game_C* game,APlayerController* pc){
    const auto n=game->PlayerArray.Num();
    if(n!=static_cast<int>(job.count)){set_wait_stage(3);return false;}
    wouff::full_reset_player_keys old_keys{},new_keys{};
    std::array<APS_Game_C*,wouff::full_reset_max_players> states{};
    for(int i=0;i<n;++i){auto* raw=game->PlayerArray[i];if(!raw||!raw->IsA(APS_Game_C::StaticClass())||!raw->HasAuthority()){set_wait_stage(3);return false;}states[i]=static_cast<APS_Game_C*>(raw);new_keys[i]=player_key(raw,pc);old_keys[i]=job.choices[i].key;}
    wouff::full_reset_matches map{};
    if(!wouff::match_full_reset_players(old_keys,job.count,new_keys,job.count,map)){set_wait_stage(4);return false;}
    std::array<ABP_LobbyCharacter_C*,wouff::full_reset_max_players> actors{};
    std::array<wouff::full_reset_choice_action,wouff::full_reset_max_players> actions{};
    bool all_ready=true;
    // Capture prior native selections in stable identity order, then wait
    // for the guest's replicated actor association, not just PlayerArray.
    for(std::size_t i=0;i<job.count;++i){
        auto* ps=states[static_cast<std::size_t>(map[i])];
        const auto current=player_selection(ps);
        if(!job.selection_observed)job.initial_selection[i]=current;
        auto* raw=ps->ChosenCharBP;
        if(raw&&raw->IsA(ABP_LobbyCharacter_C::StaticClass())&&raw->HasAuthority()){
            auto* actor=static_cast<ABP_LobbyCharacter_C*>(raw);
            if(actor->PS==ps)actors[i]=actor;
        }
        actions[i]=wouff::choose_reset_selection(actors[i]!=nullptr,job.initial_selection[i],current);
        all_ready=all_ready&&actions[i]!=wouff::full_reset_choice_action::wait;
    }
    job.selection_observed=true;
    if(!all_ready){set_wait_stage(6);return false;}
    // Never partially restore, then retry over a later human selection.
    job.restore_attempted=true;
    for(std::size_t i=0;i<job.count;++i){
        if(actions[i]==wouff::full_reset_choice_action::preserve)continue;
        auto* ps=states[static_cast<std::size_t>(map[i])];auto* a=actors[i];const auto& c=job.choices[i];
        ps->FlushNetDormancy();a->FlushNetDormancy();
        ps->SetChosenChar(c.character);ps->SetChosenGender(c.gender);ps->SetChosenHead(c.head);
        ps->SetChosenBody(c.body);ps->SetChosenHair(c.hair);ps->SetChosenChain(c.chain);ps->SetChosenTeamID(c.team);
        if(!c.name.empty())ps->SetChosenCharacterName(FString(c.name.c_str()));
        a->SetChosenChar(c.character);a->SetChosenGender(c.gender);a->SetChosenHead(c.head);
        a->SetChosenBody(c.body);a->SetChosenHair(c.hair);a->SetChosenChain(c.chain);a->SetChosenTeamID(c.team);
        if(!c.name.empty())a->SetChosenCharacterName(FString(c.name.c_str()));
        // Loading readiness belongs to the new world's native player. A
        // delayed skin restore must not erase the guest's loaded notification.
        ps->ForceNetUpdate();a->ForceNetUpdate();
    }
    game->UpdateSelectedSkins();
    for(std::size_t i=0;i<job.count;++i){
        if(actions[i]==wouff::full_reset_choice_action::preserve)continue;
        const auto* ps=states[static_cast<std::size_t>(map[i])];const auto* a=actors[i];const auto& c=job.choices[i];
        if(ps->ChosenChar!=c.character||ps->ChosenTeamID!=c.team||ps->Chosen_Gender!=c.gender||
           ps->Chosen_Head!=c.head||ps->Chosen_Body!=c.body||ps->Chosen_Hair!=c.hair||ps->ChosenChain!=c.chain||
           a->Chosen_Char!=c.character||a->ChosenTeamID!=c.team||
           (!c.name.empty()&&ps->ChosenCharacterName.ToWString()!=c.name)){set_wait_stage(5);return false;}
    }
    return true;
}
static void progress_job(UWorld* world,AGS_Game_C* game,APlayerController* pc,int epoch){
    const int phase=g_phase.load();if(!phase)return;
    const auto now=::GetTickCount64();
    if(now-job.start>45000){
        // Never start with partial or guessed selections. Let the host use the
        // actual character lobby if someone disconnected or travel failed.
        if(epoch==job.old_epoch&&is_host(world,game,pc))game->IsResetting=false;
        finish_job(6);return;
    }
    if(!is_host(world,game,pc)||epoch<0||epoch==job.old_epoch)return;
    if(world->GetName()!=job.map){finish_job(6);return;}
    if(game->GameBegun){finish_job(job.restored?4:6);return;}
    g_phase.store(2);
    auto* lobby=native_lobby(game,pc);
    if(!lobby){set_wait_stage(2);bridge_loading_screen(world,game,pc,epoch);return;}
    // The discovered native character lobby is the endpoint. Do not mask
    // it while waiting for cosmetics, and never press Play on the host's behalf.
    remove_loading_cover();
    if(job.async_changed&&UAsyncLoadingScreenLibrary::StaticClass()){
        UAsyncLoadingScreenLibrary::SetEnableLoadingScreen(false);job.async_changed=false;
    }
    auto* gi=static_cast<UCustomGI_C*>(world->OwningGameInstance);
    if(gi->LocalMultiplayerMode!=job.local_mode){finish_job(6);return;}
    if(!job.session_restored){
        gi->SelectedGameMode=static_cast<E_Gamemodes>(job.mode);gi->SetPlayersInSession(static_cast<int>(job.count));
        if(static_cast<int>(game->Selected_Game_Mode)!=job.mode)game->Update_Game_Mode();
        if(job.mode==5&&job.race_seconds>0)game->InitialCountdown=job.race_seconds;
        job.session_restored=true;
    }
    if(!job.choices_valid){set_wait_stage(5);finish_job(6);return;}
    // Wait inside the existing travel deadline. The visible native lobby
    // remains interactive; never auto-start or write after the game begins.
    const bool restored=job.local_mode?restore_local_choices(game):restore_online_choices(game,pc);
    if(restored){job.restored=true;finish_job(4);return;}
    if(job.restore_attempted){set_wait_stage(5);finish_job(6);return;}

}
// The stock Race pause menu collapses RelaunchButton_1 in InitRelaunchButtons.
// Reveal the SAME native button, whose original click creates W_ConfirmQuit
// with Quit=false. Its confirmation goes through the existing full reset hook.
// Do not reveal VerticalBox_1 (the other native Race-restricted controls).
static void update_race_reset_button(UWorld* world,AGS_Game_C* game,APlayerController* pc){
    if(!world||!game||!pc||!pc->IsA(APC_Game_C::StaticClass()))return;
    auto* raw=static_cast<APC_Game_C*>(pc)->ActiveSettingsMenu;
    if(!raw||!raw->IsA(UW_SettingsMain_C::StaticClass()))return;
    auto* menu=static_cast<UW_SettingsMain_C*>(raw);
    if(menu->IsInMainMenu||!menu->IsInViewport()||menu->GetOwningPlayer()!=pc)return;
    auto* button=menu->RelaunchButton_1;
    if(!button||!button->IsA(UW_Button_C::StaticClass())||!button->GetParent())return;
    const bool host=is_host(world,game,pc);
    const bool local=host&&static_cast<UCustomGI_C*>(world->OwningGameInstance)->LocalMultiplayerMode;
    const int mode=static_cast<int>(game->Selected_Game_Mode);
    const bool ours=button==race_reset_button&&still_object(race_reset_button,race_reset_button_index);
    const bool allowed=mode==5&&host&&wouff::full_reset_race_button_allowed(mode,host,
        game->GameBegun&&!game->EndCinematicPassed(),game->IsResetting||g_phase.load()!=0,
        wouff::effective_full_reset_behavior(behavior(),local)!=full_reset_behavior::native,g_confirm.load()!=nullptr,world->GetName());
    if(allowed){
        if(!ours||button->GetVisibility()!=ESlateVisibility::Visible){
            // W_Button::SetText updates the child widget only. Its original
            // localized Text property remains intact for the native modes.
            button->SetText(UKismetTextLibrary::Conv_StringToText(FString(L"Restart Race")));
            button->SetVisibility(ESlateVisibility::Visible);
            race_reset_button=button;race_reset_button_index=button->Index;
        }
        return;
    }
    if(ours){
        button->SetText(button->Text);
        button->SetVisibility(mode!=5&&host&&game->GameBegun&&!game->EndCinematicPassed()?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
        race_reset_button=nullptr;race_reset_button_index=-1;
    }
}
static void safe_tick(UWorld* world,AGS_Game_C* game,APlayerController* pc,int epoch) noexcept{
    try{
        current_world=world;current_game=game;current_pc=pc;current_epoch=epoch;
        g_game_thread.store(::GetCurrentThreadId(),std::memory_order_relaxed);
        // Observation works for local clients too. Destructive reset still
        // independently verifies host authority in start_reset().
        if(world&&game&&pc&&world->GameState==game&&pc->IsLocalPlayerController())install_hook(world);
        if(g_hook_ready.load()){
            static int resolve_wait=0;
            if(--resolve_wait<=0){resolve_wait=30;resolve_functions();}
            progress_job(world,game,pc,epoch);
            if(g_race_dev.load())update_race_reset_button(world,game,pc);
        }
    }catch(...){g_status.store(5);}
}
void tick(UWorld* world,AGS_Game_C* game,APlayerController* controller,int epoch) noexcept{
    __try{safe_tick(world,game,controller,epoch);}
    __except(EXCEPTION_EXECUTE_HANDLER){g_status.store(5);}
}
void draw_settings(){
    int mode=behavior()==static_cast<int>(full_reset_behavior::native)?0:1;
    const char* modes[]={"Original game reset","Full map reload"};
    ImGui::TextUnformatted("Reset Game behavior");
    ImGui::SetNextItemWidth(std::min(350.f,ImGui::GetContentRegionAvail().x));
    if(ImGui::Combo("##reset_behavior",&mode,modes,2))set_behavior(mode?2:0);
    ImGui::TextWrapped("Full map reload resets the official map and returns everyone to character selection. Press Play for a new run.");
    if(g_race_dev.load())ImGui::TextWrapped("Added Restart Race Button To Race Mode With Full map reload");
    ImGui::TextWrapped("Lava: Retry uses Full map reload. Local Co-op always uses the original game reset.");
    const auto status=g_status.load();
    if(status==2)ImGui::TextDisabled("Native reset hook unavailable on this game build; original reset retained.");
    else if(status==5||status==6){
        ImGui::TextDisabled("Full map reload could not restore the expected session; native lobby remains available.");
        const char* stages[]={"Idle","Map travel","Finding character lobby","Waiting for player states","Matching players","Restoring selections","Waiting for lobby actors"};
        const auto stage=g_wait_stage.load();
        if(stage>=0&&stage<7)ImGui::TextDisabled("Last reset stage: %s",stages[stage]);
    }
}
}
