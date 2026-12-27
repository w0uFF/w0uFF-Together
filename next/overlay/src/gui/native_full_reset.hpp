#pragma once
namespace SDK {class UWorld;class AGS_Game_C;class APlayerController;}
namespace big::native_full_reset {
int behavior() noexcept;
bool busy() noexcept;
void set_behavior(int mode) noexcept;
void tick(SDK::UWorld* world,SDK::AGS_Game_C* game,SDK::APlayerController* controller,int attempt_identity) noexcept;
void draw_settings();
}
