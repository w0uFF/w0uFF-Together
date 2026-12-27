#pragma once
#include <optional>
#include <string_view>

namespace wouff {
// The native UI and launcher share one byte in Win64/WouffSkipIntro.txt.
// Missing -> ON; malformed or inaccessible -> unavailable (launcher leaves
// native startup alone). Explicit OFF is never confused with a missing file.
inline constexpr bool default_skip_game_intro=true;
inline constexpr std::optional<bool> decode_startup_intro(std::string_view bytes){
    if(bytes=="1")return true;
    if(bytes=="0")return false;
    return std::nullopt;
}
inline constexpr char encode_startup_intro(bool enabled){return enabled?'1':'0';}
}
