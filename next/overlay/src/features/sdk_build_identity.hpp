#pragma once
#ifndef WOUFF_STEAM_BUILD_ID
#define WOUFF_STEAM_BUILD_ID "27499314"
#endif
namespace wouff {
inline constexpr char steam_build_id[]=WOUFF_STEAM_BUILD_ID;
inline constexpr char sdk_build_key[]="SDK_" WOUFF_STEAM_BUILD_ID;
}
