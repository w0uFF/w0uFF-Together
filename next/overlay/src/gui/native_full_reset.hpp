#pragma once
#include <string>
namespace SDK {class UWorld;class AGS_Game_C;class APlayerController;}
namespace big::native_full_reset {
int behavior() noexcept;
bool busy() noexcept;
void set_race_dev_enabled(bool enabled) noexcept;
void set_behavior(int mode) noexcept;
void tick(SDK::UWorld* world,SDK::AGS_Game_C* game,SDK::APlayerController* controller,int attempt_identity) noexcept;
unsigned consume_native_rescue_teleports() noexcept;
bool native_rescue_pending() noexcept;
void clear_native_rescue_observation() noexcept;
void arm_native_rescue_trace() noexcept;
bool native_rescue_trace_running() noexcept;
unsigned native_rescue_trace_size() noexcept;
std::string native_rescue_trace_report();
void draw_settings();
}
