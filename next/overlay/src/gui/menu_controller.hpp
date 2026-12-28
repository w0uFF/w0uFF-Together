#pragma once
#include "features/menu_controller_policy.hpp"
#include <Xinput.h>
#include <intrin.h>

// Implemented in renderer.cpp, which owns the XInput detours and render backend.
namespace big {
void menu_controller_set_open(bool open) noexcept;
void menu_controller_set_shortcut_context(bool allowed) noexcept;
bool menu_controller_native_direction() noexcept; // fresh press from verified game poll; never a click
bool menu_controller_supported() noexcept;
bool menu_controller_back_requested() noexcept;
}
