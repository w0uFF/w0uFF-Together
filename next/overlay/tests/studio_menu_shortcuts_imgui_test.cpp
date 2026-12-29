#include "gui/studio_menu_shortcuts.hpp"
#include "fonts/fonts.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <fstream>
#include <vector>
#include <filesystem>
#include <algorithm>
#include <cstring>

using namespace wouff;
struct frame_metrics {
    studio_menu_shortcut_geometry geometry;
    studio_card_visual card;
    studio_menu_shortcut_action action;
    float content=0.f;
};
static unsigned char* atlas=nullptr;
static int atlas_width=0,atlas_height=0;
static void setup_theme(){
    auto& style=ImGui::GetStyle();
    // Exact 20px Storopia + production Practice Studio theme.
    style.WindowPadding={17,15};style.FramePadding={10,7};style.ItemSpacing={10,10};
    style.WindowRounding=12;style.ChildRounding=9;style.FrameRounding=7;style.WindowBorderSize=1;
    auto& colors=style.Colors;
    colors[ImGuiCol_WindowBg]={.054f,.059f,.094f,.97f};
    colors[ImGuiCol_ChildBg]={.073f,.078f,.120f,1};
    colors[ImGuiCol_Text]={.94f,.94f,.99f,1};
    colors[ImGuiCol_TextDisabled]={.54f,.57f,.68f,1};
    colors[ImGuiCol_Border]={.22f,.19f,.34f,1};
    colors[ImGuiCol_FrameBg]={.12f,.12f,.19f,1};
    colors[ImGuiCol_Button]={.27f,.18f,.44f,1};
    colors[ImGuiCol_ButtonHovered]={.39f,.24f,.63f,1};
    colors[ImGuiCol_ButtonActive]={.53f,.32f,.79f,1};
    colors[ImGuiCol_Separator]={.23f,.19f,.37f,1};
}
static frame_metrics draw(float screen_w,float screen_h,float card_w,const studio_menu_shortcut_view& view,ImVec2 mouse={-100,-100},bool down=false){
    auto& io=ImGui::GetIO();io.DisplaySize={screen_w,screen_h};
    io.DeltaTime=1.f/60;io.AddMousePosEvent(mouse.x,mouse.y);io.AddMouseButtonEvent(ImGuiMouseButton_Left,down);
    ImGui::NewFrame();
    ImGui::SetNextWindowPos({12,12},ImGuiCond_Always);
    ImGui::SetNextWindowSize({card_w+34,card_w<400.f?310.f:230.f},ImGuiCond_Always);
    frame_metrics metrics{};
    ImGui::Begin("##fixture",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoMove);
    metrics.card=studio_card("Menu shortcuts","Menu shortcuts",{.96f,.75f,.39f,1},card_w,[&]{
        metrics.content=ImGui::GetContentRegionAvail().x;
        metrics.action=draw_studio_menu_shortcuts(view,&metrics.geometry);
        if(view.capture)ImGui::TextUnformatted("Press a key. Esc cancels.");
        else if(view.secondary_conflict)ImGui::TextUnformatted("Secondary key is already assigned. Choose an unused key.");
    });
    ImGui::End();ImGui::Render();return metrics;
}
static float width(const studio_shortcut_rect& r){return r.max.x-r.min.x;}
static float height(const studio_shortcut_rect& r){return r.max.y-r.min.y;}
static ImVec2 center(const studio_shortcut_rect& r){return {(r.min.x+r.max.x)*.5f,(r.min.y+r.max.y)*.5f};}
static void check(const frame_metrics& m,bool startup=true){
    assert(m.card.valid);
    const auto count=startup?4:3;
    for(int i=0;i<count;++i){
        auto r=m.geometry.controls[i];assert(width(r)>0&&height(r)>0);
        assert(r.min.x>=m.card.min.x&&r.max.x<=m.card.max.x+.5f);
        assert(r.min.y>=m.card.min.y&&r.max.y<=m.card.max.y+.5f);
        for(int j=0;j<i;++j){
            auto a=m.geometry.controls[j];
            assert(r.min.x>=a.max.x-.5f||r.max.x<=a.min.x+.5f||r.min.y>=a.max.y-.5f||r.max.y<=a.min.y+.5f);
        }
    }
    assert(width(m.geometry.controls[0])<170.f&&width(m.geometry.controls[1])<170.f);
    assert(width(m.geometry.controls[2])<185.f);
}
// Minimal offline rasterizer of the actual ImGui draw lists; no recreated
// widget artwork. It consumes the exact production font texture and vertices.
static float edge(ImVec2 a,ImVec2 b,float x,float y){return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);}
static void render_ppm(const char* out,int w,int h){
    std::vector<unsigned char> image(static_cast<size_t>(w)*h*3,20);
    const auto* draw=ImGui::GetDrawData();assert(draw&&draw->Valid);
    for(int l=0;l<draw->CmdListsCount;++l){
        const auto* list=draw->CmdLists[l];
        for(const auto& cmd:list->CmdBuffer){
            if(cmd.UserCallback)continue;
            for(unsigned k=0;k+2<cmd.ElemCount;k+=3){
                const auto& a=list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset+k]+cmd.VtxOffset];
                const auto& b=list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset+k+1]+cmd.VtxOffset];
                const auto& c=list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset+k+2]+cmd.VtxOffset];
                const float area=edge(a.pos,b.pos,c.pos.x,c.pos.y);if(std::abs(area)<1e-6f)continue;
                const int xmin=std::max({0,int(std::floor(cmd.ClipRect.x)),int(std::floor(std::min({a.pos.x,b.pos.x,c.pos.x})))});
                const int ymin=std::max({0,int(std::floor(cmd.ClipRect.y)),int(std::floor(std::min({a.pos.y,b.pos.y,c.pos.y})))});
                const int xmax=std::min({w,int(std::ceil(cmd.ClipRect.z)),int(std::ceil(std::max({a.pos.x,b.pos.x,c.pos.x})))});
                const int ymax=std::min({h,int(std::ceil(cmd.ClipRect.w)),int(std::ceil(std::max({a.pos.y,b.pos.y,c.pos.y})))});
                for(int y=ymin;y<ymax;++y)for(int x=xmin;x<xmax;++x){
                    const float u=edge(b.pos,c.pos,x+.5f,y+.5f)/area;
                    const float v=edge(c.pos,a.pos,x+.5f,y+.5f)/area;
                    const float q=1.f-u-v;if(u<0||v<0||q<0)continue;
                    const int tx=std::clamp(int((a.uv.x*u+b.uv.x*v+c.uv.x*q)*atlas_width),0,atlas_width-1);
                    const int ty=std::clamp(int((a.uv.y*u+b.uv.y*v+c.uv.y*q)*atlas_height),0,atlas_height-1);
                    const auto* tex=atlas+(static_cast<size_t>(ty)*atlas_width+tx)*4;
                    const auto color=[&](unsigned shift){return float((a.col>>shift)&255)*u+float((b.col>>shift)&255)*v+float((c.col>>shift)&255)*q;};
                    const float alpha=color(IM_COL32_A_SHIFT)*tex[3]/(255.f*255.f);
                    auto* dest=image.data()+(static_cast<size_t>(y)*w+x)*3;
                    for(unsigned channel=0;channel<3;++channel){
                        const unsigned shift=channel==0?IM_COL32_R_SHIFT:channel==1?IM_COL32_G_SHIFT:IM_COL32_B_SHIFT;
                        dest[channel]=static_cast<unsigned char>(std::clamp(color(shift)*tex[channel]/255.f*alpha+dest[channel]*(1.f-alpha),0.f,255.f));
                    }
                }
            }
        }
    }
    std::ofstream file(out,std::ios::binary);assert(file);
    file<<"P6\n"<<w<<" "<<h<<"\n255\n";file.write(reinterpret_cast<const char*>(image.data()),image.size());
}
int main(int argc,char** argv){
    IMGUI_CHECKVERSION();ImGui::CreateContext();
    auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.LogFilename=nullptr;
    ImFontConfig cfg{};cfg.FontDataOwnedByAtlas=false;
    io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(font_storopia),sizeof(font_storopia),20.f,&cfg,io.Fonts->GetGlyphRangesDefault());
    io.Fonts->GetTexDataAsRGBA32(&atlas,&atlas_width,&atlas_height);setup_theme();
    const studio_menu_shortcut_view normal{"Insert","F1",0,true,false,false};
    // Default 1180px game menu; actual owner card width 1616px; maximized ultrawide.
    struct sample{float sw,sh,card;const char* label;};
    const sample cases[]={{1280,720,1108,"720p"},{2560,1440,1616,"2K"},{3440,1440,2600,"ultrawide"},{1280,720,340,"minimum"}};
    float first_key_width=0;
    for(auto c:cases){
        draw(c.sw,c.sh,c.card,normal);
        const auto m=draw(c.sw,c.sh,c.card,normal);check(m);
        if(!first_key_width)first_key_width=width(m.geometry.controls[0]);
        assert(std::abs(first_key_width-width(m.geometry.controls[0]))<.01f);
        if(c.card>1000)assert(m.geometry.rows[3]==0);
        else assert(m.geometry.rows[0]==m.geometry.rows[1]&&m.geometry.rows[3]<4);
        std::cout<<c.label<<" card="<<c.card<<" content="<<m.content<<" rows="<<m.geometry.rows[3]+1<<" keycaps="<<width(m.geometry.controls[0])<<"/"<<width(m.geometry.controls[1])<<" reset="<<width(m.geometry.controls[2])<<" startup="<<width(m.geometry.controls[3])<<" total_h="<<m.card.max.y-m.card.min.y<<"\n";
        if(argc>1){
            auto path=std::filesystem::path(argv[1])/(std::string(c.label)+".ppm");
            render_ppm(path.string().c_str(),static_cast<int>(c.card+60),c.card<400.f?300:200);
        }
        // Real ImGui input path: issue actual mouse press and release for both
        // keycaps, then reset, cancellation and startup toggle.
        if(c.card>1000){
            for(unsigned i=0;i<4;++i){
                auto p=center(m.geometry.controls[i]);
                if(i==3)p.x=m.geometry.controls[i].max.x-33;
                draw(c.sw,c.sh,c.card,normal,p,false);
                draw(c.sw,c.sh,c.card,normal,p,true);
                const auto released=draw(c.sw,c.sh,c.card,normal,p,false);
                const auto expected=i==0?studio_menu_shortcut_action::primary:i==1?studio_menu_shortcut_action::secondary:
                    i==2?studio_menu_shortcut_action::restore:studio_menu_shortcut_action::toggle_startup;
                assert(released.action==expected);
            }
        }
        const studio_menu_shortcut_view capture{"Page Down","Backspace",1,true,true,true};
        const auto waiting=draw(c.sw,c.sh,c.card,capture);check(waiting);
        if(argc>1&&c.card==1616){
            auto path=std::filesystem::path(argv[1])/"capture.ppm";
            render_ppm(path.string().c_str(),static_cast<int>(c.card+60),c.card<400.f?300:200);
        }
        const auto cancel=center(waiting.geometry.controls[2]);
        draw(c.sw,c.sh,c.card,capture,cancel,false);
        draw(c.sw,c.sh,c.card,capture,cancel,true);
        assert(draw(c.sw,c.sh,c.card,capture,cancel,false).action==studio_menu_shortcut_action::cancel);
    }
    ImGui::DestroyContext();
    std::cout<<"STUDIO_MENU_SHORTCUTS_IMGUI_FIXTURE_OK\n";
}
