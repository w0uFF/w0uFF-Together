#include "gui/native_full_reset.hpp"
#include "features/full_reset_policy.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/Engine_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/UMG_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/GS_Game_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/CustomGI_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/PC_Game_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/PS_Game_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/SteamCorePro_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/W_SettingsMain_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/W_ConfirmQuit_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/W_Button_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/W_Lobby_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/BFL_CustomFunctions_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/BP_LobbyCharacter_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/W_LoadingScreen_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/W_LoadingWorld_classes.hpp"
#include "Dumper-7_5.3.2-29314046+++UE5+Release-5.3-ChainedTogether/CppSDK/SDK/AsyncLoadingScreen_classes.hpp"
#include "hooks/hooking.hpp"
#include <imgui.h>
#include <atomic>
#include <array>
#include <cstring>
#include <string>
#include <algorithm>
namespace big::native_full_reset {
using namespace SDK;
using wouff::full_reset_behavior;
static std::atomic_int g_behavior{static_cast<int>(full_reset_behavior::restart)};
static std::atomic_int g_wait_stage{0};
static std::atomic_int g_phase{0}; // 0 idle, 1 travelling, 2 restoring, 3 starting
static std::atomic_int g_status{0}; // 0 idle, 1 ready, 2 unsupported hook, 3 unsupported button layout, 4 completed, 5 failed, 6 mismatch
static std::atomic<DWORD> g_game_thread{0};
static std::atomic_bool g_hook_ready{false};
static std::atomic<UFunction*> g_confirm{nullptr},g_cancel{nullptr},g_relaunch{nullptr},g_button_click{nullptr};
static UWorld* current_world=nullptr;
static AGS_Game_C* current_game=nullptr;
static APlayerController* current_pc=nullptr;
static int current_epoch=-1;
static UW_SettingsMain_C* settings_menu=nullptr;
static UW_Button_C* extra_button=nullptr;
static int settings_index=-1,extra_index=-1,pending_mode=-1;
static bool opening_custom=false;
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
    full_reset_behavior action=full_reset_behavior::restart;
    std::string map;
    ULONGLONG start=0,ready_since=0;
    int lobby_scan_wait=0,lobby_index=-1;
    bool local_mode=false,restored=false,async_changed=false;
    int loading_index=-1,loading_scan_wait=0,preload_index=-1;
    UWorld* loading_world=nullptr;
    UUserWidget* loading_widget=nullptr;
    bool native_preload_seen=false;
};
static reset_job job;
int behavior() noexcept{return g_behavior.load(std::memory_order_relaxed);}
void set_behavior(int n) noexcept{if(wouff::valid_full_reset_behavior(n))g_behavior.store(n);}
static bool is_host(UWorld* world,AGS_Game_C* game,APlayerController* pc){
    return world&&game&&pc&&world->GameState==game&&world->AuthorityGameMode&&
        game->HasAuthority()&&pc->HasAuthority()&&pc->IsLocalPlayerController()&&
        world->OwningGameInstance&&world->OwningGameInstance->IsA(UCustomGI_C::StaticClass());
}
static bool visible_widget(UWidget* widget){
    if(!widget)return false;const auto v=widget->GetVisibility();
    return v!=ESlateVisibility::Collapsed&&v!=ESlateVisibility::Hidden;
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
static bool start_reset(UW_ConfirmQuit_C* widget,full_reset_behavior action){
    if(action==full_reset_behavior::native||!widget||!widget->IsA(UW_ConfirmQuit_C::StaticClass())||widget->Quit||!widget->CanCancel)return false;
    if(g_phase.load()!=0)return true;
    auto* world=current_world;auto* game=current_game;auto* pc=current_pc;
    if(!is_host(world,game,pc)||widget->GetOwningPlayer()!=pc||!widget->IsInViewport()||
        UGameplayStatics::GetGameState(widget)!=game||current_epoch<0)return false;
    const auto map=world->GetName();
    if(!wouff::full_reset_supported_map(map))return false;
    const int mode=static_cast<int>(game->Selected_Game_Mode);
    auto* gi=static_cast<UCustomGI_C*>(world->OwningGameInstance);
    const bool local=gi->LocalMultiplayerMode;
    const int count=local?UBFL_CustomFunctions_C::GetNumPlayers(world):game->PlayerArray.Num();
    if(mode<0||mode>5||count<1||count>static_cast<int>(wouff::full_reset_max_players)||(local&&count>4))return false;
    reset_job next;next.action=action;next.old_epoch=current_epoch;next.map=map;next.mode=mode;next.count=static_cast<std::size_t>(count);
    next.local_mode=local;next.race_seconds=game->InitialCountdown;next.start=::GetTickCount64();
    wouff::full_reset_player_keys keys{};
    for(int i=0;i<count;++i){
        auto& c=next.choices[static_cast<std::size_t>(i)];
        if(local){
            auto* raw_pc=UGameplayStatics::GetPlayerController(world,i);
            if(!raw_pc||!raw_pc->IsA(APC_Game_C::StaticClass())||!raw_pc->IsLocalPlayerController())return false;
            auto* local_pc=static_cast<APC_Game_C*>(raw_pc);
            c.character=local_pc->LocalMpChosenChar;c.gender=local_pc->LocalMpChosenGender;c.head=local_pc->LocalMpChosenHead;
            c.body=local_pc->LocalMpChosenBody;c.hair=local_pc->LocalMpChosenHair;c.chain=local_pc->LocalMpChosenChain;
            if(static_cast<int>(c.character)==0&&game->LocalMpChosenChars.Num()>i&&game->SumoCharacterGenderArray.Num()>i&&
               game->SumoCharacterHeadArray.Num()>i&&game->SumoCharacterBodyArray.Num()>i&&game->SumoCharacterHairArray.Num()>i){
                c.character=game->LocalMpChosenChars[i];c.gender=game->SumoCharacterGenderArray[i];c.head=game->SumoCharacterHeadArray[i];
                c.body=game->SumoCharacterBodyArray[i];c.hair=game->SumoCharacterHairArray[i];c.chain=game->SumoCharacterChain;
            }
        }else{
            auto* raw=game->PlayerArray[i];if(!raw||!raw->IsA(APS_Game_C::StaticClass())||!raw->HasAuthority())return false;
            auto* ps=static_cast<APS_Game_C*>(raw);
            c.key=player_key(raw,pc);keys[static_cast<std::size_t>(i)]=c.key;
            c.character=ps->ChosenChar;c.team=ps->ChosenTeamID;c.gender=ps->Chosen_Gender;c.head=ps->Chosen_Head;
            c.body=ps->Chosen_Body;c.hair=ps->Chosen_Hair;c.chain=ps->ChosenChain;
            if(ps->ChosenCharacterName.Num()>128||ps->ChosenCharacterName.Num()<0)return false;
            c.name=ps->ChosenCharacterName.ToWString();
        }
        if(static_cast<int>(c.character)<=0||c.character==E_ChoosenChar::E_MAX)return false;
    }
    wouff::full_reset_matches matched{};
    if(!local&&!wouff::match_full_reset_players(keys,next.count,keys,next.count,matched))return false;
    job=std::move(next);g_phase.store(1);g_wait_stage.store(1);g_status.store(1);widget->CanCancel=false;
    LOG(INFO)<<"Wouff Full Reset: action="<<static_cast<int>(action)<<" players="<<count<<" local="<<local<<" map="<<map<<" mode="<<mode;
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
    // Let the new native lobby initialize its player state. The DLL presses
    // Play using the original GameBegun path only once all choices are restored.
    gi->SpawnWithoutLobby=false;
    game->IsResetting=true;
    UGameplayStatics::SetGamePaused(world,false);
    const std::wstring command=map=="L_Game02"?L"ServerTravel L_Game02?WouffDLLReset=1":L"ServerTravel L_ReturnToHell_P?WouffDLLReset=1";
    game->ServerTravel(FString(command.c_str()));
    return true;
}
static bool safe_start(UW_ConfirmQuit_C* w,full_reset_behavior action) noexcept{
    try{return start_reset(w,action);}catch(...){g_status.store(5);return g_phase.load()!=0;}
}
static bool guarded_start(UW_ConfirmQuit_C* w,full_reset_behavior action) noexcept{
    __try{return safe_start(w,action);}
    __except(EXCEPTION_EXECUTE_HANDLER){g_status.store(5);return g_phase.load()!=0;}
}
static bool safe_open_custom(UObject* button) noexcept{
    try{
        if(button!=extra_button||!still_object(extra_button,extra_index)||!still_object(settings_menu,settings_index)||
            !settings_menu->IsInViewport()||!extra_button->GetIsEnabled()||!is_host(current_world,current_game,current_pc))return false;
        pending_mode=static_cast<int>(full_reset_behavior::character_selection);opening_custom=true;
        settings_menu->BndEvt__W_SettingsMain_RelaunchButton_1_K2Node_ComponentBoundEvent_17_OnClicked__DelegateSignature();
        opening_custom=false;return true;
    } catch(...){opening_custom=false;pending_mode=-1;return false;}
}
static bool guarded_open_custom(UObject* button) noexcept{
    __try{return safe_open_custom(button);}
    __except(EXCEPTION_EXECUTE_HANDLER){opening_custom=false;pending_mode=-1;return false;}
}
static void hook_process_event(const UObject* self,UFunction* function,void* params){
    static auto original=big::g_hooking->get_original<hook_process_event>();
    // Hot path: no string scanning, allocations, or Unreal reads for ordinary
    // ProcessEvent traffic. Only exact cached UFunction pointers on game thread.
    if(g_hook_ready.load(std::memory_order_relaxed)&&self&&function&&
       (function==g_relaunch.load(std::memory_order_relaxed)||function==g_cancel.load(std::memory_order_relaxed)||
        function==g_confirm.load(std::memory_order_relaxed)||function==g_button_click.load(std::memory_order_relaxed))&&
        ::GetCurrentThreadId()==g_game_thread.load(std::memory_order_relaxed)){
        auto* object=const_cast<UObject*>(self);
        if(function==g_relaunch.load(std::memory_order_relaxed)&&!opening_custom)pending_mode=behavior();
        if(function==g_cancel.load(std::memory_order_relaxed))pending_mode=-1;
        if(function==g_confirm.load(std::memory_order_relaxed)){
            const auto mode=static_cast<full_reset_behavior>(pending_mode<0?behavior():pending_mode);pending_mode=-1;
            if(guarded_start(static_cast<UW_ConfirmQuit_C*>(object),mode))return;
        }
        if(function==g_button_click.load(std::memory_order_relaxed)&&settings_menu&&still_object(settings_menu,settings_index)&&
            object==settings_menu->RelaunchButton_1&&!opening_custom)pending_mode=behavior();
        if(function==g_button_click.load(std::memory_order_relaxed)&&object==extra_button){
            original(self,function,params);guarded_open_custom(object);return;
        }
    }
    original(self,function,params);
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
    if(!g_confirm.load()||!g_cancel.load()){
        if(auto* cls=UW_ConfirmQuit_C::StaticClass()){
            g_confirm.store(cls->GetFunction("W_ConfirmQuit_C","BndEvt__W_ConfirmQuit_Button_K2Node_ComponentBoundEvent_1_OnButtonClickedEvent__DelegateSignature"));
            g_cancel.store(cls->GetFunction("W_ConfirmQuit_C","BndEvt__W_ConfirmQuit_Button_103_K2Node_ComponentBoundEvent_0_OnButtonClickedEvent__DelegateSignature"));
        }
    }
    if(!g_relaunch.load())if(auto* cls=UW_SettingsMain_C::StaticClass())
        g_relaunch.store(cls->GetFunction("W_SettingsMain_C","BndEvt__W_SettingsMain_RelaunchButton_1_K2Node_ComponentBoundEvent_17_OnClicked__DelegateSignature"));
    if(!g_button_click.load())if(auto* cls=UW_Button_C::StaticClass())
        g_button_click.store(cls->GetFunction("W_Button_C","BndEvt__W_Buttons_Button_0_K2Node_ComponentBoundEvent_2_OnButtonClickedEvent__DelegateSignature"));
}
struct slot_layout {UWidget* child=nullptr;FSlateChildSize size{};FMargin padding{};EHorizontalAlignment horizontal{};EVerticalAlignment vertical{};};
static slot_layout read_layout(UWidget* w){
    auto* s=static_cast<UVerticalBoxSlot*>(w->Slot);return {w,s->Size,s->Padding,s->HorizontalAlignment,s->VerticalAlignment};
}
static bool add_layout(UVerticalBox* box,const slot_layout& layout){
    auto* slot=box->AddChildToVerticalBox(layout.child);if(!slot)return false;
    slot->SetSize(layout.size);slot->SetPadding(layout.padding);slot->SetHorizontalAlignment(layout.horizontal);slot->SetVerticalAlignment(layout.vertical);return true;
}
static void update_native_button(UWorld* world,AGS_Game_C* game,APlayerController* pc){
    if(!is_host(world,game,pc)||!pc->IsA(APC_Game_C::StaticClass())||!g_confirm.load()||!g_button_click.load()||!g_relaunch.load())return;
    auto* raw=static_cast<APC_Game_C*>(pc)->ActiveSettingsMenu;
    auto* menu=raw&&raw->IsA(UW_SettingsMain_C::StaticClass())?static_cast<UW_SettingsMain_C*>(raw):nullptr;
    if(!menu||menu->IsInMainMenu||!menu->IsInViewport()||menu->GetOwningPlayer()!=pc||!visible_widget(menu->RelaunchButton_1)){
        if(menu!=settings_menu){settings_menu=nullptr;extra_button=nullptr;settings_index=extra_index=-1;}
        return;
    }
    if(!wouff::full_reset_supported_map(world->GetName()))return;
    if(menu==settings_menu&&still_object(extra_button,extra_index)){
        extra_button->SetIsEnabled(menu->RelaunchButton_1->GetIsEnabled()&&g_phase.load()==0);return;
    }
    auto* reset=menu->RelaunchButton_1;
    auto* parent=reset->GetParent();
    // Never guess or restructure an unfamiliar layout. Native Reset remains
    // available via the optional setting if this SDK's parent is not vertical.
    if(!parent||!parent->IsA(UVerticalBox::StaticClass())||!reset->Slot||!reset->Slot->IsA(UVerticalBoxSlot::StaticClass())){
        g_status.store(3);return;
    }
    auto* box=static_cast<UVerticalBox*>(parent);const int n=box->GetChildrenCount(),at=box->GetChildIndex(reset);
    if(n<1||n>16||at<0||at>=n){g_status.store(3);return;}
    std::array<slot_layout,16> tail{};int length=0;
    for(int j=at+1;j<n;++j){auto* child=box->GetChildAt(j);if(!child||!child->Slot||!child->Slot->IsA(UVerticalBoxSlot::StaticClass())){g_status.store(3);return;}tail[length++]=read_layout(child);}
    auto* raw_button=UWidgetBlueprintLibrary::Create(world,TSubclassOf<UUserWidget>(reset->Class),pc);
    if(!raw_button||!raw_button->IsA(UW_Button_C::StaticClass())){g_status.store(3);return;}
    auto* button=static_cast<UW_Button_C*>(raw_button);
    button->UnhoveredBorderColor=reset->UnhoveredBorderColor;button->UnhoveredTextColor=reset->UnhoveredTextColor;
    button->HoveredBorderColor=reset->HoveredBorderColor;button->HoveredTextColor=reset->HoveredTextColor;
    button->RoundBorders=reset->RoundBorders;button->FontSize=reset->FontSize;
    // Preserve the existing siblings' exact native padding/alignment/order.
    for(int j=0;j<length;++j)box->RemoveChildAt(at+1);
    auto layout=read_layout(reset);layout.child=button;
    const bool added=add_layout(box,layout);
    for(int j=0;j<length;++j)add_layout(box,tail[j]);
    if(!added){g_status.store(3);return;}
    button->SetText(UKismetTextLibrary::Conv_StringToText(FString(L"Return to character selection")));
    settings_menu=menu;settings_index=menu->Index;extra_button=button;extra_index=button->Index;g_status.store(1);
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
    return static_cast<UW_Lobby_C*>(find_native_widget(UW_Lobby_C::StaticClass(),game,pc,job.lobby_index,job.lobby_scan_wait));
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
    if(job.action==full_reset_behavior::restart){
        if(find_native_widget(UW_LoadingWorld_C::StaticClass(),game,pc,job.preload_index,job.loading_scan_wait)){
            job.native_preload_seen=true;remove_loading_cover();return;
        }
        if(job.native_preload_seen||game->CharactersAreAttached){remove_loading_cover();return;}
    }
    // A native W_LoadingScreen recreated in the fresh world bridges the gap
    // after the old world's viewport is destroyed until the native
    // W_LoadingWorld or the restored character lobby takes over.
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
static bool restore_online_choices(AGS_Game_C* game,APlayerController* pc){
    const auto n=game->PlayerArray.Num();
    if(n!=static_cast<int>(job.count)){set_wait_stage(3);return false;}
    wouff::full_reset_player_keys old_keys{},new_keys{};
    std::array<APS_Game_C*,wouff::full_reset_max_players> states{};
    for(int i=0;i<n;++i){auto* raw=game->PlayerArray[i];if(!raw||!raw->IsA(APS_Game_C::StaticClass())||!raw->HasAuthority()){set_wait_stage(3);return false;}states[i]=static_cast<APS_Game_C*>(raw);new_keys[i]=player_key(raw,pc);old_keys[i]=job.choices[i].key;}
    wouff::full_reset_matches map{};
    if(!wouff::match_full_reset_players(old_keys,job.count,new_keys,job.count,map)){set_wait_stage(4);return false;}
    for(std::size_t i=0;i<job.count;++i){
        auto* ps=states[static_cast<std::size_t>(map[i])];const auto& c=job.choices[i];
        // Restore replicated choices first; the stock lobby's chosen
        // character actor is also refreshed if native association is valid.
        ps->SetChosenChar(c.character);ps->SetChosenGender(c.gender);ps->SetChosenHead(c.head);
        ps->SetChosenBody(c.body);ps->SetChosenHair(c.hair);ps->SetChosenChain(c.chain);ps->SetChosenTeamID(c.team);
        if(!c.name.empty())ps->SetChosenCharacterName(FString(c.name.c_str()));
        if(ps->ChosenCharBP&&ps->ChosenCharBP->IsA(ABP_LobbyCharacter_C::StaticClass())){
            auto* a=static_cast<ABP_LobbyCharacter_C*>(ps->ChosenCharBP);
            if(a->PS==ps){a->SetChosenChar(c.character);a->SetChosenGender(c.gender);a->SetChosenHead(c.head);
                a->SetChosenBody(c.body);a->SetChosenHair(c.hair);a->SetChosenChain(c.chain);a->SetChosenTeamID(c.team);}
        }
        if(ps->BeginLevelsLoaded){
            ps->FlushNetDormancy();ps->BeginLevelsLoaded=false;
            UNetPushModelHelpers::MarkPropertyDirty(ps,UKismetStringLibrary::Conv_StringToName(FString(L"BeginLevelsLoaded")));
        }
    }
    game->UpdateSelectedSkins();
    for(std::size_t i=0;i<job.count;++i){
        const auto* ps=states[static_cast<std::size_t>(map[i])];const auto& c=job.choices[i];
        if(ps->ChosenChar!=c.character||ps->ChosenTeamID!=c.team||ps->Chosen_Gender!=c.gender||
           ps->Chosen_Head!=c.head||ps->Chosen_Body!=c.body||ps->Chosen_Hair!=c.hair||ps->ChosenChain!=c.chain||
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
    bridge_loading_screen(world,game,pc,epoch);
    if(phase==3){
        if(game->CharactersAreAttached&&game->Timer>0)finish_job(4);
        return;
    }
    if(game->GameBegun){finish_job(6);return;}
    g_phase.store(2);
    auto* lobby=native_lobby(game,pc);if(!lobby){set_wait_stage(2);return;}
    // Native AllInitialised requires four lobby actors, not the actual
    // participant count. It must not gate a solo/1v1 restart.
    if(!job.ready_since){job.ready_since=now;return;}
    if(now-job.ready_since<650)return;
    auto* gi=static_cast<UCustomGI_C*>(world->OwningGameInstance);
    if(gi->LocalMultiplayerMode!=job.local_mode){finish_job(6);return;}
    gi->SelectedGameMode=static_cast<E_Gamemodes>(job.mode);gi->SetPlayersInSession(static_cast<int>(job.count));
    if(static_cast<int>(game->Selected_Game_Mode)!=job.mode)game->Update_Game_Mode();
    if(static_cast<int>(game->Selected_Game_Mode)!=job.mode){set_wait_stage(5);return;}
    if(job.local_mode){if(!restore_local_choices(game)){set_wait_stage(5);return;}}
    else if(!restore_online_choices(game,pc))return;
    int selected=0;lobby->CountSelectedChars(&selected);
    if(selected<static_cast<int>(job.count)){set_wait_stage(5);return;}
    job.restored=true;
    if(job.action==full_reset_behavior::character_selection){finish_job(4);return;}
    if(job.mode==5&&job.race_seconds>0)game->InitialCountdown=job.race_seconds;
    // Exact W_Lobby Play sequence: game state flag, replicated property, OnRep.
    set_wait_stage(6);g_phase.store(3);game->FlushNetDormancy();game->GameBegun=true;
    UNetPushModelHelpers::MarkPropertyDirtyFromRepIndex(game,16,UKismetStringLibrary::Conv_StringToName(FString(L"GameBegun")));
    game->OnRep_GameBegun();
}
static void safe_tick(UWorld* world,AGS_Game_C* game,APlayerController* pc,int epoch) noexcept{
    try{
        current_world=world;current_game=game;current_pc=pc;current_epoch=epoch;
        g_game_thread.store(::GetCurrentThreadId(),std::memory_order_relaxed);
        if(world&&game&&pc&&is_host(world,game,pc))install_hook(world);
        if(g_hook_ready.load()){
            static int resolve_wait=0;
            if(--resolve_wait<=0){resolve_wait=30;resolve_functions();}
            if(!g_phase.load())update_native_button(world,game,pc);
            progress_job(world,game,pc,epoch);
        }
    }catch(...){g_status.store(5);}
}
void tick(UWorld* world,AGS_Game_C* game,APlayerController* controller,int epoch) noexcept{
    __try{safe_tick(world,game,controller,epoch);}
    __except(EXCEPTION_EXECUTE_HANDLER){g_status.store(5);}
}
void draw_settings(){
    ImGui::SeparatorText("Full reset");
    int mode=behavior();
    const char* modes[]={"Original game reset","Restart run (keep character selection)","Return to character selection"};
    if(ImGui::Combo("Reset Game behavior",&mode,modes,3))set_behavior(mode);
    ImGui::TextWrapped("The host can restart the whole map without leaving the session. A second native menu button returns to character selection.");
    const auto status=g_status.load();
    if(status==2)ImGui::TextDisabled("Native reset hook unavailable on this game build; original reset retained.");
    else if(status==3)ImGui::TextDisabled("Native menu layout not yet supported; use Reset Game behavior to select the action.");
    else if(status==5||status==6){
        ImGui::TextDisabled("Full reset could not restore the expected session; native lobby remains available.");
        const char* stages[]={"Idle","Map travel","Finding character lobby","Waiting for player states","Matching players","Restoring selections","Starting run"};
        const auto stage=g_wait_stage.load();
        if(stage>=0&&stage<7)ImGui::TextDisabled("Last reset stage: %s",stages[stage]);
    }
}
void draw_loading_status(){
    const int phase=g_phase.load();if(!phase)return;
    const char* text=phase==1?"Reloading map...":phase==2?"Restoring players and character selections...":"Starting your new run...";
    const auto display=ImGui::GetIO().DisplaySize;auto* d=ImGui::GetForegroundDrawList();
    const auto size=ImGui::CalcTextSize(text);const float margin=14.f;
    const ImVec2 min{(display.x-size.x)*.5f-margin,display.y*.82f},max{(display.x+size.x)*.5f+margin,display.y*.82f+size.y+margin*2.f};
    d->AddRectFilled(min,max,IM_COL32(13,15,22,225),8.f);
    d->AddText(ImVec2(min.x+margin,min.y+margin),IM_COL32(232,232,245,255),text);
}
}
