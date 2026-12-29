#pragma once
#include <algorithm>
#include <array>
#include <utility>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace wouff {
struct pak_asset_span {
    bool present=false;
    bool readable=false;
    std::uint64_t offset=0,size=0;
    bool stored_readable=false;
    std::uint64_t stored_offset=0,stored_size=0;
};
struct pak_asset_probe {
    std::uint32_t entries=0;
    std::array<pak_asset_span,3> movement{};
    bool contains_movement()const{
        for(auto& a:movement)if(a.present)return true;
        return false;
    }
};
namespace pak_probe_detail {
constexpr std::array<std::string_view,3> targets{
    "chainedtogether/content/blueprint/characters/bp_character.uasset",
    "chainedtogether/content/blueprint/characters/bp_character.uexp",
    "chainedtogether/content/blueprint/characters/bp_character.ubulk"
};
constexpr std::uint64_t max_index_size=64ull*1024*1024;
constexpr std::uint64_t max_asset_size=16ull*1024*1024;
struct cursor {
    const std::vector<std::uint8_t>& b;std::size_t p=0;bool ok=true;
    std::uint64_t read(std::size_t n){
        if(!ok||n>b.size()-p||n>8){ok=false;return 0;}
        std::uint64_t v=0;for(std::size_t i=0;i<n;++i)v|=std::uint64_t(b[p++])<<(i*8);
        return v;
    }
    void skip(std::size_t n){if(!ok||n>b.size()-p){ok=false;return;}p+=n;}
    std::string name(){
        const auto count=static_cast<std::int32_t>(read(4));
        if(!ok||count==0||count==std::numeric_limits<std::int32_t>::min()){ok=false;return {};}
        const bool wide=count<0;
        const auto len=static_cast<std::uint64_t>(wide?-std::int64_t(count):count);
        if(len>32768||len*(wide?2:1)>b.size()-p){ok=false;return {};}
        std::string s;s.reserve(static_cast<std::size_t>(len)-1);
        for(std::uint64_t i=0;i<len;++i){
            const auto v=read(wide?2:1);
            if(i==len-1){if(v!=0)ok=false;}
            else if(v==0)ok=false;
            else s.push_back(v<=0x7f?static_cast<char>(v):'?');
        }
        return s;
    }
};
inline std::string normalize(std::string s){
    for(auto& c:s){if(c=='\\')c='/';else if(c>='A'&&c<='Z')c=static_cast<char>(c-'A'+'a');}
    std::vector<std::string> parts;
    std::size_t at=0;
    while(at<s.size()){
        const auto end=s.find('/',at);
        const auto part=s.substr(at,end==std::string::npos?std::string::npos:end-at);
        if(part==".."){if(!parts.empty())parts.pop_back();}
        else if(!part.empty()&&part!=".")parts.push_back(part);
        if(end==std::string::npos)break;
        at=end+1;
    }
    std::string result;for(const auto& part:parts){if(!result.empty())result+='/';result+=part;}
    if(result=="game")return "chainedtogether/content";
    if(result.starts_with("game/"))return "chainedtogether/content/"+result.substr(5);
    return result;
}
inline std::optional<std::vector<std::uint8_t>> region(std::ifstream& f,std::uint64_t offset,std::uint64_t size,std::uint64_t limit,std::uint64_t maximum){
    if(offset>limit||size>limit-offset||size>maximum||size>std::uint64_t(std::numeric_limits<std::streamsize>::max()))return {};
    std::vector<std::uint8_t> b(static_cast<std::size_t>(size));f.clear();f.seekg(static_cast<std::streamoff>(offset));
    if(!f||(!b.empty()&&!f.read(reinterpret_cast<char*>(b.data()),static_cast<std::streamsize>(b.size()))))return {};
    return b;
}
inline std::uint64_t path_hash(std::string_view p,std::uint64_t seed){
    auto h=0xcbf29ce484222325ull+seed;
    for(unsigned char c:p){
        if(c>='A'&&c<='Z')c=static_cast<unsigned char>(c-'A'+'a');
        h=(h^c)*0x100000001b3ull;h*=0x100000001b3ull;
    }
    return h;
}
inline pak_asset_span asset_span(std::ifstream& file,const std::vector<std::uint8_t>& enc,std::int32_t pos,std::uint64_t index_offset){
    pak_asset_span r;r.present=true;
    if(pos<0||std::size_t(pos)>=enc.size())return r;
    cursor c{enc,static_cast<std::size_t>(pos)};
    const auto flags=c.read(4);
    if((flags&63)==63)c.skip(4);
    const auto offset=c.read((flags&(1ull<<31))?4:8);
    const auto uncompressed=c.read((flags&(1ull<<30))?4:8);
    const auto compression=(flags>>23)&63;
    const bool encrypted=(flags&(1ull<<22))!=0;
    const auto blocks=(flags>>6)&0xffff;
    const auto compressed=compression?c.read((flags&(1ull<<29))?4:8):uncompressed;
    if(!c.ok||uncompressed>max_asset_size||compressed>max_asset_size||(!compression&&blocks))return r;
    auto aligned=[](std::uint64_t n){return (n+15)&~15ull;};
    std::uint64_t stored=compressed;
    if(encrypted){
        if(!compression)stored=aligned(compressed);
        else if(blocks){
            stored=0;std::uint64_t sum=0;
            for(std::uint64_t i=0;i<blocks&&c.ok;++i){
                const auto n=c.read(4);if(n>max_asset_size||sum>max_asset_size-n)return r;
                sum+=n;stored+=aligned(n);if(stored>max_asset_size)return r;
            }
            if(!c.ok||sum!=compressed)return r;
        }
    }
    const auto size_header=53ull+(compression?4ull+16ull*blocks:0ull);
    if(offset>index_offset||size_header>index_offset-offset||stored>index_offset-offset-size_header||stored>max_asset_size)return r;
    auto header=region(file,offset,size_header,index_offset,max_asset_size);if(!header)return r;
    cursor hc{*header};hc.skip(8);
    if(hc.read(8)!=compressed||hc.read(8)!=uncompressed||hc.read(4)!=compression)return r;
    hc.skip(20);
    if(compression){
        if(hc.read(4)!=blocks)return r;
        hc.skip(static_cast<std::size_t>(16*blocks));
    }
    const auto header_flags=hc.read(1);hc.skip(4);
    if(!hc.ok||bool(header_flags&1)!=encrypted)return r;
    r.stored_readable=true;r.stored_offset=offset;r.stored_size=size_header+stored;
    if(!compression&&!encrypted){r.readable=true;r.offset=offset+size_header;r.size=uncompressed;}
    return r;
}
}
inline std::optional<pak_asset_probe> probe_pak_assets(const std::filesystem::path& path){
    using namespace pak_probe_detail;
    try{
        std::ifstream file(path,std::ios::binary|std::ios::ate);if(!file)return {};
        const auto length=file.tellg();if(length<221)return {};
        const auto end=static_cast<std::uint64_t>(length);const auto footer_start=end-221;
        auto raw=region(file,footer_start,221,end,221);if(!raw)return {};
        cursor f{*raw};f.skip(16);if(f.read(1)!=0||f.read(4)!=0x5a6f12e1)return {};
        const auto version=f.read(4);if(version!=10&&version!=11)return {};
        const auto index_offset=f.read(8),index_size=f.read(8);f.skip(20);
        auto index=region(file,index_offset,index_size,footer_start,max_index_size);if(!index)return {};
        cursor c{*index};const auto mount=normalize(c.name());const auto entries=c.read(4);const auto seed=c.read(8);
        if(!c.ok||entries>10000000)return {};
        struct range{bool exists=false;std::uint64_t offset=0,size=0;};
        auto read_range=[&](){range r;const auto exists=c.read(4);if(exists>1)c.ok=false;r.exists=exists!=0;if(r.exists){r.offset=c.read(8);r.size=c.read(8);c.skip(20);}return r;};
        const auto ph=read_range(),fd=read_range();const auto encoded_size=c.read(4);
        if(!c.ok||encoded_size>c.b.size()-c.p)return {};
        std::vector<std::uint8_t> encoded(c.b.begin()+c.p,c.b.begin()+c.p+static_cast<std::size_t>(encoded_size));
        pak_asset_probe result;result.entries=static_cast<std::uint32_t>(entries);
        std::array<std::optional<std::int32_t>,3> locations{};
        auto remember=[&](std::size_t i,std::int32_t pos){if(locations[i]&&*locations[i]!=pos)return false;locations[i]=pos;return true;};
        bool covered=false;
        if(fd.exists){
            auto dir=region(file,fd.offset,fd.size,footer_start,max_index_size);if(!dir)return {};
            cursor r{*dir};const auto dirs=r.read(4);if(dirs>10000000)return {};std::uint64_t seen=0;
            for(std::uint64_t i=0;i<dirs&&r.ok;++i){
                auto d=r.name();const auto files=r.read(4);if(files>entries||seen+files>entries)return {};seen+=files;
                for(std::uint64_t j=0;j<files&&r.ok;++j){
                    auto n=r.name();const auto pos=static_cast<std::int32_t>(r.read(4));
                    const auto full=normalize(mount+"/"+d+"/"+n);
                    for(std::size_t k=0;k<targets.size();++k)if(full==targets[k]&&!remember(k,pos))return {};
                }
            }
            if(!r.ok||r.p!=r.b.size())return {};
            covered=seen==entries;
        }
        if(ph.exists&&version==11){
            auto hash=region(file,ph.offset,ph.size,footer_start,max_index_size);if(!hash)return {};
            cursor r{*hash};const auto count=r.read(4);if(count>entries||count>(r.b.size()-r.p)/12)return {};
            std::array<std::optional<std::uint64_t>,3> hashes{};
            for(std::size_t k=0;k<targets.size();++k){
                std::string_view rel=targets[k];
                if(!mount.empty()){
                    if(!rel.starts_with(mount)||rel.size()<=mount.size()||rel[mount.size()]!='/')continue;
                    rel.remove_prefix(mount.size()+1);
                }
                hashes[k]=path_hash(rel,seed);
            }
            for(std::uint64_t i=0;i<count&&r.ok;++i){
                const auto key=r.read(8);const auto pos=static_cast<std::int32_t>(r.read(4));
                for(std::size_t k=0;k<hashes.size();++k)if(hashes[k]&&*hashes[k]==key&&!remember(k,pos))return {};
            }
            if(!r.ok)return {};
            covered=covered||count==entries;
        }
        if(!covered)return {};
        for(std::size_t i=0;i<locations.size();++i)if(locations[i])result.movement[i]=asset_span(file,encoded,*locations[i],index_offset);
        return result;
    }catch(...){return {};}
}
inline std::optional<std::vector<std::uint8_t>> read_pak_asset(const std::filesystem::path& path,const pak_asset_span& span){
    if(!span.present||!span.readable)return {};
    try{
        std::ifstream file(path,std::ios::binary|std::ios::ate);if(!file)return {};
        const auto n=file.tellg();if(n<0)return {};
        return pak_probe_detail::region(file,span.offset,span.size,static_cast<std::uint64_t>(n),pak_probe_detail::max_asset_size);
    }catch(...){return {};}
}
inline std::optional<std::vector<std::uint8_t>> read_stored_pak_asset(const std::filesystem::path& path,const pak_asset_span& span){
    if(!span.present||!span.stored_readable)return {};
    try{
        std::ifstream file(path,std::ios::binary|std::ios::ate);if(!file)return {};
        const auto n=file.tellg();if(n<0)return {};
        return pak_probe_detail::region(file,span.stored_offset,span.stored_size,static_cast<std::uint64_t>(n),pak_probe_detail::max_asset_size+1024*1024);
    }catch(...){return {};}
}
enum class movement_asset_variant { absent, gpt, claude, mismatch, unavailable };
inline movement_asset_variant identify_movement_assets(bool present,const std::array<std::string,3>& fingerprints){
    if(!present)return movement_asset_variant::absent;
    if(fingerprints[0].empty()||fingerprints[1].empty())return movement_asset_variant::unavailable;
    if(!fingerprints[2].empty())return movement_asset_variant::mismatch;
    if(fingerprints[0]=="b8fdcefa39b5bf91172100597fc2a45657e33719aeb891f0d4e560dc1f9a9e2d"&&
       fingerprints[1]=="ebf648555a42d06ca75081450b1756f4ee645be0bf2f057c12aa585757b6d100")return movement_asset_variant::gpt;
    if(fingerprints[0]=="b780282329087ef5f6bd1437ba75f7fe667059af4ce7c3f027ebdcf4573e7646"&&
       fingerprints[1]=="cd10a7b6a41c724fb2bb56b33f428a46de8b36b3e922a19f1082b7f3c9d04dbd")return movement_asset_variant::claude;
    return movement_asset_variant::mismatch;
}
inline bool likely_base_container(std::string name,std::uint64_t bytes,std::uint32_t entries,bool top_level){
    if(!top_level||bytes<64ull*1024*1024||entries<1000)return false;
    name=pak_probe_detail::normalize(std::move(name));
    if(name=="chainedtogether-windows.pak"||name=="chainedtogether-windowsnoeditor.pak")return true;
    if(!name.starts_with("pakchunk"))return false;
    auto i=std::size_t(8);while(i<name.size()&&name[i]>='0'&&name[i]<='9')++i;
    return i>8&&(name.substr(i)=="-windows.pak"||name.substr(i)=="-windowsnoeditor.pak");
}
}
