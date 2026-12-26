#pragma once
#include <cstddef>
#include <string>
#include <string_view>
#include <algorithm>
namespace wouff {
// External tools can write these plain metadata fields in profile JSON.
// A source points to a local LiveSplit file, never a command or URL.
struct split_source {
    std::string path;
    std::string map="L_Game02";
    bool match_legacy=false;
    bool match_corporate=true; // newly supported Corporate map defaults to recognized automatic gates
    bool operator==(const split_source&)const=default;
};
inline bool valid_split_source_map(std::string_view map) noexcept {
    return map=="L_Game02"||map=="L_ReturnToHell_P";
}
inline bool valid_split_source_path(std::string_view path) noexcept {
    if(path.empty())return true;
    if(path.size()<7||path.size()>4096)return false;
    const char drive=path[0];
    if(!((drive>='A'&&drive<='Z')||(drive>='a'&&drive<='z'))||path[1]!=':'||(path[2]!='\\'&&path[2]!='/'))return false;
    for(std::size_t i=3;i<path.size();++i){const unsigned char c=path[i];if(c<32||c==127||c==':'||c=='<'||c=='>'||c=='|'||c=='?'||c=='*'||c=='"')return false;}
    auto suffix=path.substr(path.size()-4);
    return suffix[0]=='.'&&(suffix[1]=='l'||suffix[1]=='L')&&(suffix[2]=='s'||suffix[2]=='S')&&(suffix[3]=='s'||suffix[3]=='S');
}
inline bool valid_split_source(const split_source& source) noexcept {
    return valid_split_source_path(source.path)&&valid_split_source_map(source.map);
}
}
