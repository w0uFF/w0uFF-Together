#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <istream>
#include <ostream>

namespace wouff {
// Optional visual-only pose track. Parent-relative transforms, fixed 0.1 cm
// translation, unit quaternion, and scale /1000. No physics or object paths.
inline constexpr std::size_t ghost_rig_max_bones=24;
inline constexpr std::size_t ghost_rig_max_frames=20000;
inline constexpr std::uint32_t ghost_rig_interval_ms=100;
struct ghost_rig_bone {
    std::array<std::int16_t,10> value{};
    bool operator==(const ghost_rig_bone&) const=default;
};
struct ghost_rig_frame {
    std::uint32_t ms=0;
    bool cut=false;
    std::array<ghost_rig_bone,ghost_rig_max_bones> bones{};
};
struct ghost_rig {
    std::string mesh;
    std::vector<std::string> names;
    std::vector<ghost_rig_frame> frames;
};
struct ghost_rig_transform {
    std::array<double,3> translation{},scale{1.,1.,1.};
    std::array<double,4> rotation{0.,0.,0.,1.};
};
inline bool rig_token(std::string_view s) noexcept {
    return !s.empty()&&s.size()<=96&&std::all_of(s.begin(),s.end(),[](char c){
        return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-';
    });
}
// Prefer the actual locomotion skeleton over IK helpers and finger detail.
inline int rig_bone_priority(std::string name){
    for(auto& c:name)if(c>='A'&&c<='Z')c=static_cast<char>(c+32);
    if(name.starts_with("ik_")||name.starts_with("ik-"))return 0;
    name.erase(std::remove_if(name.begin(),name.end(),[](char c){return c=='_'||c=='-';}),name.end());
    auto has=[&](std::string_view key){return name.find(key)!=std::string::npos;};
    if(has("twist")||has("finger")||has("thumb")||has("index")||has("middle")||has("pinky")||has("ring")||has("socket")||has("weapon"))return 0;
    if(name=="root"||has("pelvis")||name=="hips"||name=="hip")return 100;
    if(has("thigh")||has("calf")||has("shin")||has("foot")||has("ankle")||has("leg"))return 95;
    if(has("spine")||has("neck")||has("head")||has("chest"))return 90;
    if(has("upperarm")||has("lowerarm")||has("forearm")||has("clavicle")||has("shoulder")||has("hand")||has("wrist")||has("arm"))return 85;
    if(has("toe"))return 70;
    return 0;
}
inline std::optional<ghost_rig_bone> encode_rig_bone(const ghost_rig_transform& t) noexcept {
    ghost_rig_bone b;
    double norm=0.;
    for(double q:t.rotation){if(!std::isfinite(q)||std::abs(q)>1.01)return {};norm+=q*q;}
    if(norm<.98||norm>1.02)return {};
    const double inv=1./std::sqrt(norm);
    for(std::size_t i=0;i<3;++i){
        if(!std::isfinite(t.translation[i])||std::abs(t.translation[i])>3000.||
           !std::isfinite(t.scale[i])||t.scale[i]<.01||t.scale[i]>10.)return {};
        b.value[i]=static_cast<std::int16_t>(std::lround(t.translation[i]*10.));
        b.value[7+i]=static_cast<std::int16_t>(std::lround(t.scale[i]*1000.));
    }
    for(std::size_t i=0;i<4;++i)b.value[3+i]=static_cast<std::int16_t>(std::lround(t.rotation[i]*inv*32767.));
    return b;
}
inline std::optional<ghost_rig_transform> decode_rig_bone(const ghost_rig_bone& b) noexcept {
    ghost_rig_transform t;
    double norm=0.;
    for(std::size_t i=0;i<3;++i){
        if(std::abs(int(b.value[i]))>30000||b.value[7+i]<10||b.value[7+i]>10000)return {};
        t.translation[i]=b.value[i]/10.;t.scale[i]=b.value[7+i]/1000.;
    }
    for(std::size_t i=0;i<4;++i){if(b.value[3+i]==-32768)return {};t.rotation[i]=b.value[3+i]/32767.;norm+=t.rotation[i]*t.rotation[i];}
    if(norm<.995||norm>1.005)return {};
    const auto inv=1./std::sqrt(norm);for(auto& x:t.rotation)x*=inv;
    return t;
}
inline ghost_rig_transform blend_rig_bone(ghost_rig_transform a,ghost_rig_transform b,double t) noexcept {
    t=std::clamp(t,0.,1.);
    for(std::size_t i=0;i<3;++i){a.translation[i]+=(b.translation[i]-a.translation[i])*t;a.scale[i]+=(b.scale[i]-a.scale[i])*t;}
    double dot=0.;for(std::size_t i=0;i<4;++i)dot+=a.rotation[i]*b.rotation[i];
    if(dot<0.)for(auto& v:b.rotation)v=-v;
    double norm=0.;for(std::size_t i=0;i<4;++i){a.rotation[i]+=(b.rotation[i]-a.rotation[i])*t;norm+=a.rotation[i]*a.rotation[i];}
    const auto inv=1./std::sqrt(norm);for(auto& x:a.rotation)x*=inv;
    return a;
}
inline bool valid_rig_schema(const ghost_rig& r) {
    if(!rig_token(r.mesh)||r.names.empty()||r.names.size()>ghost_rig_max_bones)return false;
    for(std::size_t i=0;i<r.names.size();++i)
        if(!rig_token(r.names[i])||std::find(r.names.begin(),r.names.begin()+i,r.names[i])!=r.names.begin()+i)return false;
    return true;
}
inline bool valid_rig_frame(const ghost_rig_frame& f,std::size_t count) noexcept {
    if(count==0||count>ghost_rig_max_bones)return false;
    for(std::size_t i=0;i<count;++i)if(!decode_rig_bone(f.bones[i]))return false;
    return true;
}
inline bool valid_rig(const ghost_rig& r,std::uint64_t duration) {
    if(!valid_rig_schema(r)||r.frames.size()<2||r.frames.size()>ghost_rig_max_frames||r.frames.front().ms!=0||r.frames.front().cut)return false;
    for(std::size_t i=0;i<r.frames.size();++i){
        const auto& f=r.frames[i];
        if(f.ms>duration||!valid_rig_frame(f,r.names.size())||(i&&(f.ms<=r.frames[i-1].ms||f.ms-r.frames[i-1].ms<ghost_rig_interval_ms)))return false;
    }
    return true;
}
struct ghost_rig_sample {
    std::array<ghost_rig_transform,ghost_rig_max_bones> bones{};
    std::size_t count=0;
};
inline std::optional<ghost_rig_sample> sample_rig(const ghost_rig& r,std::uint64_t ms) noexcept {
    if(r.frames.empty()||ms>r.frames.back().ms||ms<r.frames.front().ms||r.names.empty()||r.names.size()>ghost_rig_max_bones)return {};
    const auto it=std::lower_bound(r.frames.begin(),r.frames.end(),ms,[](const auto& f,auto t){return f.ms<t;});
    if(it==r.frames.end())return {};
    const auto& b=*it;
    const auto& a=it==r.frames.begin()||b.ms==ms?b:*(it-1);
    if(b.ms-a.ms>300)return {};
    const double t=(&a==&b||b.cut)?0.:double(ms-a.ms)/double(b.ms-a.ms);
    ghost_rig_sample result;result.count=r.names.size();
    for(std::size_t i=0;i<result.count;++i){
        auto x=decode_rig_bone(a.bones[i]),y=decode_rig_bone(b.bones[i]);if(!x||!y)return {};
        result.bones[i]=blend_rig_bone(*x,*y,t);
    }
    return result;
}
// Little endian, independently bounded; no padding or native struct layout on disk.
inline bool rig_put_u16(std::ostream& out,std::uint16_t v){out.put(static_cast<char>(v&255));out.put(static_cast<char>(v>>8));return out.good();}
inline bool rig_get_u16(std::istream& in,std::uint16_t& v){int a=in.get(),b=in.get();if(a<0||b<0)return false;v=std::uint16_t(a|(b<<8));return true;}
inline bool write_rig_frames(std::ostream& out,const ghost_rig& r) {
    for(const auto& f:r.frames){
        if(!rig_put_u16(out,std::uint16_t(f.ms))||!rig_put_u16(out,std::uint16_t(f.ms>>16)))return false;
        out.put(f.cut?1:0);
        for(std::size_t i=0;i<r.names.size();++i)for(auto v:f.bones[i].value)if(!rig_put_u16(out,static_cast<std::uint16_t>(v)))return false;
    }
    return out.good();
}
inline bool read_rig_frames(std::istream& in,ghost_rig& r,std::size_t count,std::uint64_t duration) {
    if(!valid_rig_schema(r)||count<2||count>ghost_rig_max_frames)return false;
    r.frames.clear();r.frames.reserve(std::min(count,std::size_t(1024)));
    for(std::size_t i=0;i<count;++i){
        std::uint16_t a=0,b=0;
        if(!rig_get_u16(in,a)||!rig_get_u16(in,b))return false;
        ghost_rig_frame f;f.ms=std::uint32_t(a)|(std::uint32_t(b)<<16);
        const int cut=in.get();
        if((cut!=0&&cut!=1)||f.ms>duration||(i==0&&(f.ms!=0||cut))||
           (i&&(f.ms<=r.frames.back().ms||f.ms-r.frames.back().ms<ghost_rig_interval_ms)))return false;
        f.cut=cut!=0;
        for(std::size_t j=0;j<r.names.size();++j)for(auto& v:f.bones[j].value){
            std::uint16_t u=0;if(!rig_get_u16(in,u))return false;v=static_cast<int16_t>(u<=32767?int(u):int(u)-65536);
        }
        if(!valid_rig_frame(f,r.names.size()))return false;
        r.frames.push_back(f);
    }
    return true;
}
}
