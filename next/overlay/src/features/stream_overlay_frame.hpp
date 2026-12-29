#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

namespace wouff {
// A snapshot of the actual HUD draw commands, not a second run clock or
// input sampler. Colours and glyph atlas come from the same render frame.
enum class stream_route : unsigned { game, external, both };
enum class stream_background : unsigned { dark, chroma_green, transparent };
constexpr stream_route stream_route_from(int raw) noexcept {
    return raw>=0&&raw<=2?static_cast<stream_route>(raw):stream_route::game;
}
constexpr stream_background stream_background_from(int raw) noexcept {
    return raw>=0&&raw<=2?static_cast<stream_background>(raw):stream_background::dark;
}
constexpr bool stream_game_visible(stream_route route,bool external_ready) noexcept {
    return route!=stream_route::external||!external_ready;
}
constexpr bool stream_external_requested(stream_route route) noexcept {
    return route!=stream_route::game;
}
struct stream_window_rect {int x=0,y=0,width=0,height=0;};
constexpr bool stream_rect_valid(stream_window_rect r) noexcept {
    return r.x>=-32768&&r.x<=32767&&r.y>=-32768&&r.y<=32767&&r.width>=180&&r.width<=4096&&r.height>=125&&r.height<=4096;
}
struct stream_atlas { unsigned width=0,height=0;std::vector<uint8_t> rgba; };
struct stream_vertex { float x=0,y=0,u=0,v=0;uint32_t rgba=0; };
struct stream_triangle {
    std::array<stream_vertex,3> vertices{};
    float x0=0,y0=0,x1=0,y1=0;
};
struct stream_frame {
    unsigned width=0,height=0;
    std::shared_ptr<const stream_atlas> atlas;
    std::vector<stream_triangle> triangles;
};
struct stream_bitmap {
    unsigned width=0,height=0;
    std::vector<uint32_t> bgra;
};
inline constexpr bool stream_frame_size_valid(unsigned w,unsigned h) noexcept {
    return w>=1&&h>=1&&w<=1600&&h<=1600;
}
inline float stream_edge(const stream_vertex& a,const stream_vertex& b,float x,float y) noexcept {
    return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);
}
// A top-left raster edge rule prevents double blending the shared diagonal
// of translucent ImGui rectangles. Texture alpha is bilinearly sampled.
inline bool stream_top_left(const stream_vertex& a,const stream_vertex& b) noexcept {
    return b.y<a.y||(b.y==a.y&&b.x>a.x);
}
inline std::array<float,4> stream_texel(const stream_atlas& atlas,float u,float v) noexcept {
    const float x=std::clamp(u*atlas.width-.5f,0.f,static_cast<float>(atlas.width-1));
    const float y=std::clamp(v*atlas.height-.5f,0.f,static_cast<float>(atlas.height-1));
    const unsigned i=static_cast<unsigned>(x),j=static_cast<unsigned>(y);
    const unsigned i2=std::min(i+1,atlas.width-1),j2=std::min(j+1,atlas.height-1);
    const float fx=x-i,fy=y-j;
    std::array<float,4> out{};
    for(unsigned c=0;c<4;++c){
        const auto tex=[&](unsigned a,unsigned b){return static_cast<float>(atlas.rgba[(static_cast<size_t>(b)*atlas.width+a)*4+c]);};
        out[c]=((tex(i,j)*(1.f-fx)+tex(i2,j)*fx)*(1.f-fy)+(tex(i,j2)*(1.f-fx)+tex(i2,j2)*fx)*fy)/255.f;
    }
    return out;
}
inline uint32_t stream_blend(uint32_t dst,float r,float g,float b,float a) noexcept {
    a=std::clamp(a,0.f,1.f);
    const float inv=1.f-a;
    const auto channel=[&](float src,unsigned shift){return static_cast<uint32_t>(std::clamp(src*a*255.f+static_cast<float>((dst>>shift)&255)*inv,0.f,255.f)+.5f);};
    return channel(b,0)|(channel(g,8)<<8)|(channel(r,16)<<16)|(channel(1.f,24)<<24);
}
inline stream_bitmap stream_rasterize(const stream_frame& frame,stream_background background) {
    stream_bitmap bitmap;
    if(!stream_frame_size_valid(frame.width,frame.height))return bitmap;
    bitmap.width=frame.width;bitmap.height=frame.height;
    const uint32_t clear=background==stream_background::dark?0xff0d141eu:0u;
    bitmap.bgra.assign(static_cast<size_t>(frame.width)*frame.height,clear);
    if(!frame.atlas||!frame.atlas->width||!frame.atlas->height||
       frame.atlas->width>8192||frame.atlas->height>8192||
       frame.atlas->rgba.size()!=static_cast<size_t>(frame.atlas->width)*frame.atlas->height*4){
        if(background==stream_background::chroma_green)std::fill(bitmap.bgra.begin(),bitmap.bgra.end(),0xff00ff00u);
        return bitmap;
    }
    constexpr float epsilon=0.00001f;
    for(const auto& item:frame.triangles){
        auto v=item.vertices;
        if(!std::isfinite(item.x0)||!std::isfinite(item.y0)||!std::isfinite(item.x1)||!std::isfinite(item.y1))continue;
        if(std::any_of(v.begin(),v.end(),[](auto p){return !std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.u)||!std::isfinite(p.v);}))continue;
        float area=stream_edge(v[0],v[1],v[2].x,v[2].y);
        if(std::abs(area)<epsilon)continue;
        if(area<0){std::swap(v[1],v[2]);area=-area;}
        const float left=std::max(item.x0,std::min({v[0].x,v[1].x,v[2].x}));
        const float top=std::max(item.y0,std::min({v[0].y,v[1].y,v[2].y}));
        const float right=std::min(item.x1,std::max({v[0].x,v[1].x,v[2].x}));
        const float bottom=std::min(item.y1,std::max({v[0].y,v[1].y,v[2].y}));
        if(right<=left||bottom<=top)continue;
        const int x0=static_cast<int>(std::clamp(std::floor(left),0.f,static_cast<float>(frame.width)));
        const int x1=static_cast<int>(std::clamp(std::ceil(right),0.f,static_cast<float>(frame.width)));
        const int y0=static_cast<int>(std::clamp(std::floor(top),0.f,static_cast<float>(frame.height)));
        const int y1=static_cast<int>(std::clamp(std::ceil(bottom),0.f,static_cast<float>(frame.height)));
        const bool tl0=stream_top_left(v[1],v[2]),tl1=stream_top_left(v[2],v[0]),tl2=stream_top_left(v[0],v[1]);
        const float inv=1.f/area;
        const bool solid_uv=v[0].u==v[1].u&&v[1].u==v[2].u&&v[0].v==v[1].v&&v[1].v==v[2].v;
        const bool solid_col=v[0].rgba==v[1].rgba&&v[1].rgba==v[2].rgba;
        const auto tex=solid_uv?stream_texel(*frame.atlas,v[0].u,v[0].v):std::array<float,4>{};
        const bool flat=solid_uv&&solid_col;
        const auto byte=[](float val){return static_cast<unsigned>(std::clamp(val,0.f,255.f)+.5f);};
        const float falpha=flat?static_cast<float>((v[0].rgba>>24)&255u)*tex[3]/255.f:0.f;
        const unsigned fa=byte(falpha*255.f),fr=byte(static_cast<float>(v[0].rgba&255u)*tex[0]*falpha),
            fg=byte(static_cast<float>((v[0].rgba>>8)&255u)*tex[1]*falpha),fb=byte(static_cast<float>((v[0].rgba>>16)&255u)*tex[2]*falpha);
        if(flat&&!fa)continue;
        const unsigned flat_pixel=(fa<<24)|(fr<<16)|(fg<<8)|fb;
        for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x){
            const float px=x+.5f,py=y+.5f;
            if(px<item.x0||px>=item.x1||py<item.y0||py>=item.y1)continue;
            const float e0=stream_edge(v[1],v[2],px,py),e1=stream_edge(v[2],v[0],px,py),e2=stream_edge(v[0],v[1],px,py);
            const auto inside=[&](float e,bool inclusive){return e>epsilon||(std::abs(e)<=epsilon&&inclusive);};
            if(!inside(e0,tl0)||!inside(e1,tl1)||!inside(e2,tl2))continue;
            auto& dst=bitmap.bgra[static_cast<size_t>(y)*frame.width+static_cast<unsigned>(x)];
            if(flat){
                if(fa==255){dst=flat_pixel;continue;}
                const unsigned remaining=255u-fa;
                const auto over=[&](unsigned shift,unsigned src){return std::min(255u,src+(((dst>>shift)&255u)*remaining+127u)/255u);};
                dst=(over(24,fa)<<24)|(over(16,fr)<<16)|(over(8,fg)<<8)|over(0,fb);
                continue;
            }
            const float w0=e0*inv,w1=e1*inv,w2=e2*inv;
            const auto sampled=solid_uv?tex:stream_texel(*frame.atlas,v[0].u*w0+v[1].u*w1+v[2].u*w2,v[0].v*w0+v[1].v*w1+v[2].v*w2);
            const auto component=[&](unsigned shift){return solid_col?static_cast<float>((v[0].rgba>>shift)&255)/255.f:
                (static_cast<float>((v[0].rgba>>shift)&255)*w0+static_cast<float>((v[1].rgba>>shift)&255)*w1+static_cast<float>((v[2].rgba>>shift)&255)*w2)/255.f;};
            const float alpha=component(24)*sampled[3];
            if(alpha<=0)continue;
            dst=stream_blend(dst,component(0)*sampled[0],component(8)*sampled[1],component(16)*sampled[2],alpha);
        }
    }
    if(background==stream_background::chroma_green){
        // Keep the actual HUD's semi-transparent dark panel dark instead of
        // tinting it green. Only the space outside the visual is keyed.
        for(auto& pix:bitmap.bgra){
            const auto alpha=(pix>>24)&255u;
            if(!alpha){pix=0xff00ff00u;continue;}
            const auto over=[&](unsigned shift,unsigned backing){return std::min(255u,((pix>>shift)&255u)+(backing*(255u-alpha)+127u)/255u);};
            pix=0xff000000u|(over(16,13)<<16)|(over(8,20)<<8)|over(0,30);
        }
    }
    return bitmap;
}
}
