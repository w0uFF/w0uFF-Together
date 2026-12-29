#include "features/stream_overlay_frame.hpp"
#include <cassert>
#include <iostream>
using namespace wouff;
int main(){
 assert(stream_route_from(-1)==stream_route::game&&stream_route_from(99)==stream_route::game);
 assert(stream_external_requested(stream_route::external)&&stream_external_requested(stream_route::both));
 assert(!stream_game_visible(stream_route::external,true)&&stream_game_visible(stream_route::external,false));
 assert(stream_game_visible(stream_route::game,true)&&stream_game_visible(stream_route::both,true));
 assert(stream_rect_valid({-1920,40,420,500})&&!stream_rect_valid({0,0,20,20}));
 auto atlas=std::make_shared<stream_atlas>();atlas->width=atlas->height=1;atlas->rgba={255,255,255,255};
 stream_frame f;f.width=f.height=8;f.atlas=atlas;
 const uint32_t half_red=0x800000ffu;
 const auto pt=[&](float x,float y){return stream_vertex{x,y,.5f,.5f,half_red};};
 f.triangles.push_back({{pt(1,1),pt(7,1),pt(7,7)},0,0,8,8});
 f.triangles.push_back({{pt(1,1),pt(7,7),pt(1,7)},0,0,8,8});
 auto b=stream_rasterize(f,stream_background::transparent);
 for(unsigned y=1;y<7;++y)for(unsigned x=1;x<7;++x)assert(b.bgra[y*8+x]==0x80800000u); // no shared-diagonal darkening/overdraw
 assert(b.bgra[0]==0&&b.bgra[7*8+7]==0);
 auto green=stream_rasterize(f,stream_background::chroma_green);
 assert(green.bgra[0]==0xff00ff00u&&green.bgra[2*8+2]==0xff860a0fu);
 f.triangles[0].x1=2;f.triangles[1].x1=2;
 auto clipped=stream_rasterize(f,stream_background::dark);
 assert(clipped.bgra[2*8+3]==0xff0d141eu&&clipped.bgra[2*8+1]!=0xff0d141eu);
 f.width=2000;assert(stream_rasterize(f,stream_background::dark).bgra.empty());
 std::cout<<"stream overlay routing and raster tests passed\n";
}
