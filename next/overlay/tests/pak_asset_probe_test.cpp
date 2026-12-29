#include "features/pak_asset_probe.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
using namespace wouff;
using bytes=std::vector<std::uint8_t>;
void n(bytes& b,std::uint64_t x,std::size_t count){for(std::size_t i=0;i<count;++i)b.push_back((x>>(8*i))&255);}
void string_(bytes& b,std::string_view s){n(b,s.size()+1,4);b.insert(b.end(),s.begin(),s.end());b.push_back(0);}
void add(bytes& b,const bytes& a){b.insert(b.end(),a.begin(),a.end());}
void write(const std::filesystem::path& p,const bytes& b){std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<const char*>(b.data()),b.size());assert(f.good());}
bytes fixture(std::string mount,std::string dir,std::string name,bool directory,bool path_hash,bool encrypted=false,bool wrong=false){
 bytes b;
 n(b,0,8);n(b,4,8);n(b,4,8);n(b,0,4);b.resize(b.size()+20,0);n(b,0,1);n(b,0,4);b.insert(b.end(),{1,2,3,4});
 bytes encoded;n(encoded,0xe0000000,4);n(encoded,0,4);n(encoded,4,4);
 bytes dirbuf;n(dirbuf,1,4);string_(dirbuf,dir);n(dirbuf,1,4);string_(dirbuf,name);n(dirbuf,0,4);
 bytes ph;n(ph,1,4);auto rel=pak_probe_detail::normalize(dir+"/"+name);n(ph,pak_probe_detail::path_hash(rel,0),8);n(ph,wrong?1:0,4);n(ph,0,4);
 const auto idx_offset=b.size();bytes idx;
 string_(idx,mount);n(idx,1,4);n(idx,0,8);
 const auto idxsize=idx.size()+4+(path_hash?36:0)+4+(directory?36:0)+4+encoded.size()+4;
 const auto phoff=idx_offset+idxsize;
 n(idx,path_hash,4);if(path_hash){n(idx,phoff,8);n(idx,ph.size(),8);idx.resize(idx.size()+20,0);}
 n(idx,directory,4);if(directory){n(idx,phoff+(path_hash?ph.size():0),8);n(idx,dirbuf.size(),8);idx.resize(idx.size()+20,0);}
 n(idx,encoded.size(),4);add(idx,encoded);n(idx,0,4);assert(idx.size()==idxsize);
 add(b,idx);if(path_hash)add(b,ph);if(directory)add(b,dirbuf);
 b.resize(b.size()+16,0);n(b,encrypted,1);n(b,0x5a6f12e1,4);n(b,11,4);n(b,idx_offset,8);n(b,idx.size(),8);b.resize(b.size()+20+160,0);return b;
}
int main(){
 const auto tmp=std::filesystem::temp_directory_path()/("wouff-pak-probe-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 std::filesystem::create_directories(tmp);const auto p=tmp/"renamed-other-file.pak";
 const auto root="../../../";const auto dir="ChainedTogether/Content/Blueprint/Characters/";
 auto b=fixture(root,dir,"BP_Character.uasset",true,true);write(p,b);
 auto r=probe_pak_assets(p);assert(r&&r->contains_movement()&&r->movement[0].readable&&!r->movement[1].present);
 auto data=read_pak_asset(p,r->movement[0]);assert(data&&*data==bytes({1,2,3,4}));
 b[r->movement[0].offset]^=1;write(p,b);r=probe_pak_assets(p);assert(r&&r->contains_movement());
 auto modified=read_pak_asset(p,r->movement[0]);assert(modified&&*modified!=*data);
 write(p,fixture("../../../ChainedTogether/Content/","Blueprint/Characters/","BP_Character.uexp",false,true));
 r=probe_pak_assets(p);assert(r&&r->movement[1].present&&r->movement[1].readable);
 write(p,fixture(root,dir,"Map.uasset",true,true));r=probe_pak_assets(p);assert(r&&!r->contains_movement());
 write(p,fixture(root,"Other/","BP_Character.uasset",true,true));r=probe_pak_assets(p);assert(r&&!r->contains_movement());
 write(p,fixture(root,dir,"BP_Character.uasset",true,true,true));assert(!probe_pak_assets(p));
 write(p,fixture(root,dir,"BP_Character.uasset",true,true,false,true));assert(!probe_pak_assets(p));
 b.resize(36);write(p,b);assert(!probe_pak_assets(p));
 std::array<std::string,3> g{"b8fdcefa39b5bf91172100597fc2a45657e33719aeb891f0d4e560dc1f9a9e2d","ebf648555a42d06ca75081450b1756f4ee645be0bf2f057c12aa585757b6d100",""};
 assert(identify_movement_assets(true,g)==movement_asset_variant::gpt);g[1][0]='f';assert(identify_movement_assets(true,g)==movement_asset_variant::mismatch);
 assert(likely_base_container("pakchunk0-Windows.pak",120000000,1000,true));assert(!likely_base_container("pakchunk0-Windows_P.pak",120000000,1000,true));
 assert(!likely_base_container("pakchunk0-Windows.pak",120000000,1000,false));
 std::filesystem::remove_all(tmp);std::cout<<"PAK ASSET INTEGRITY TESTS PASSED\n";
}
