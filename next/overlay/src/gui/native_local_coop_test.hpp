#pragma once
namespace SDK {class UWorld; class AGS_Game_C; class APlayerController;}
namespace big::native_local_coop_test {
void tick(SDK::UWorld*,SDK::AGS_Game_C*,SDK::APlayerController*) noexcept;
bool enabled() noexcept;
void fault() noexcept;
void draw_status();
bool draw_menu(bool open);
}
