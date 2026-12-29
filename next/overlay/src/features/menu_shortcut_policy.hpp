#pragma once
#include <array>
#include <cstddef>
namespace wouff {
// Windows virtual-key values; keeping this logic independent of Windows permits
// portable tests. The original primary config entry is never migrated away.
inline constexpr unsigned menu_primary_default=0x2d; // Insert
inline constexpr unsigned menu_secondary_default=0x70; // F1
inline constexpr bool menu_key_valid(unsigned key) noexcept {
    return (key>=0x30&&key<=0x39)||(key>=0x41&&key<=0x5a)||
        (key>=0x60&&key<=0x6f)||(key>=0x70&&key<=0x87)||
        (key>=0x21&&key<=0x28)||key==0x2d||key==0x2e||
        key==0x08||key==0x09||key==0x0d||key==0x20||
        (key>=0xba&&key<=0xc0)||(key>=0xdb&&key<=0xdf)||key==0xe2;
}
template<std::size_t N> constexpr bool menu_action_conflict(unsigned key,const std::array<unsigned,N>& actions) noexcept {
    if(!key)return false;
    for(unsigned action:actions)if(action==key)return true;
    return false;
}
template<std::size_t N> constexpr bool menu_shortcut_matches(unsigned key,unsigned primary,unsigned secondary,const std::array<unsigned,N>& actions) noexcept {
    // Primary is the existing saved choice. Do not silently take over another
    // action's key when introducing the new default secondary shortcut.
    if(key==0)return false;
    if(primary&&key==primary)return true;
    if(secondary&&key==secondary&&!menu_action_conflict(secondary,actions))return true;
    // Recovery for an invalid/empty old config; never lock the user out.
    return !primary&&(!secondary||menu_action_conflict(secondary,actions))&&key==menu_primary_default;
}
enum class menu_rebind_result { accepted, cancelled, invalid, duplicate, conflict };
template<std::size_t N> constexpr menu_rebind_result validate_menu_rebind(unsigned key,unsigned other,const std::array<unsigned,N>& actions) noexcept {
    if(key==0x1b)return menu_rebind_result::cancelled;
    if(!menu_key_valid(key))return menu_rebind_result::invalid;
    if(key==other)return menu_rebind_result::duplicate;
    if(menu_action_conflict(key,actions))return menu_rebind_result::conflict;
    return menu_rebind_result::accepted;
}
// Do not swallow a game's key-up when the game owned the earlier key-down.
// This matters when a shortcut dialog opens while a gameplay key is held.
class native_menu_key_input {
    std::array<unsigned char,256> owner_{}; // 0 unknown, 1 game, 2 menu
public:
    constexpr void focus_lost() noexcept {owner_.fill(0);}
    constexpr bool route(unsigned key,bool press,bool requested) noexcept {
        if(key>=owner_.size())return false;
        auto& owner=owner_[key];
        if(press){
            if(!owner)owner=requested?2:1;
            return owner==2;
        }
        const bool consume=owner?owner==2:requested;
        owner=0;
        return consume;
    }
};
} // namespace wouff
