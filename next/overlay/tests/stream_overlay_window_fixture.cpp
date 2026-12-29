#include "gui/stream_overlay_windows.hpp"
#include <cassert>
#include <cstdlib>
#include <chrono>
#include <iostream>
using namespace wouff;
namespace {
template<class P> bool wait_for(P predicate,DWORD timeout=2500){
    const auto start=GetTickCount64();
    do{if(predicate())return true;Sleep(10);}while(GetTickCount64()-start<timeout);
    return false;
}
void require(bool ok,const char* why){if(!ok){std::cerr<<"FAIL "<<why<<"\n";std::exit(1);}std::cout<<"PASS "<<why<<"\n";}
COLORREF capture_center(HWND hwnd){
    RECT r{};if(!GetClientRect(hwnd,&r)||r.right<=0||r.bottom<=0)return CLR_INVALID;
    HDC dc=CreateCompatibleDC(nullptr);
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=r.right;
    info.bmiHeader.biHeight=-r.bottom;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    void* bits=nullptr;HBITMAP bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!bmp){DeleteDC(dc);return CLR_INVALID;}
    const auto old=SelectObject(dc,bmp);
    DWORD_PTR out=0;
    const bool success=SendMessageTimeoutW(hwnd,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT,SMTO_ABORTIFHUNG,1000,&out)!=0;
    const auto color=success?GetPixel(dc,r.right/2,r.bottom/2):CLR_INVALID;
    SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
    return color;
}
}
int main(){
    const auto foreground=GetForegroundWindow();
    IMGUI_CHECKVERSION();ImGui::CreateContext();
    auto& io=ImGui::GetIO();io.DisplaySize={800,600};io.DeltaTime=.016f;io.IniFilename=nullptr;
    unsigned char* atlas=nullptr;int tex_w=0,tex_h=0;
    io.Fonts->GetTexDataAsRGBA32(&atlas,&tex_w,&tex_h);
    io.Fonts->SetTexID(reinterpret_cast<ImTextureID>(1));
    ImGui::NewFrame();
    ImDrawList draw(ImGui::GetDrawListSharedData());prepare_stream_draw_list(draw,io.Fonts->TexID,{800,600});
    require(draw.CmdBuffer.back().TextureId==io.Fonts->TexID,"detached HUD has the active font atlas texture");
    draw.AddText({350,350},IM_COL32_WHITE,"actual ImGui text");
    draw.AddRectFilled({0,0},{300,300},IM_COL32(0,0,255,255)); // preceding foreign widget, never exported
    const auto first=static_cast<unsigned>(draw.IdxBuffer.Size);
    draw.AddRectFilled({100,100},{196,196},IM_COL32(255,0,0,255));
    stream_overlay_windows windows;
    windows.request(stream_widget::timer,true,stream_background::dark,foreground);
    windows.request(stream_widget::input,true,stream_background::dark,foreground);
    require(wait_for([&]{return windows.ready(stream_widget::timer)&&windows.ready(stream_widget::input);}),"two separate desktop windows created");
    const auto timer=FindWindowW(nullptr,L"Wouff Together - Timer and Splits");
    const auto input=FindWindowW(nullptr,L"Wouff Together - Input Overlay");
    require(timer&&input&&timer!=input,"stable, distinct Window Capture titles");
    require((GetWindowLongPtrW(timer,GWL_EXSTYLE)&WS_EX_NOACTIVATE)&&!(GetWindowLongPtrW(timer,GWL_EXSTYLE)&WS_EX_TOPMOST),"timer is non-activating and non-topmost");
    require((GetWindowLongPtrW(input,GWL_EXSTYLE)&WS_EX_NOACTIVATE)&&!(GetWindowLongPtrW(input,GWL_EXSTYLE)&WS_EX_TOPMOST),"input is non-activating and non-topmost");
    if(foreground)require(GetForegroundWindow()==foreground,"opening windows preserves foreground");
    require(!stream_game_visible(stream_route::external,windows.ready(stream_widget::timer)),"OBS-only suppresses in-game draw after desktop window exists");
    require(wait_for([&]{
        windows.begin_frame();
        windows.capture(stream_widget::timer,draw,first,{100,100},96,96);
        windows.capture(stream_widget::input,draw,first,{100,100},96,96);
        windows.end_frame();
        const auto color=capture_center(timer);
        return color!=CLR_INVALID&&GetRValue(color)>200&&GetBValue(color)<40;
    }),"real Win32 client paints captured HUD indices, excluding earlier draw commands");
    windows.request(stream_widget::timer,true,stream_background::transparent,foreground);
    require(wait_for([&]{return (GetWindowLongPtrW(timer,GWL_EXSTYLE)&WS_EX_LAYERED)!=0;}),"transparent desktop opt-in applies color key");
    windows.request(stream_widget::timer,true,stream_background::dark,foreground);
    require(wait_for([&]{return (GetWindowLongPtrW(timer,GWL_EXSTYLE)&WS_EX_LAYERED)==0;}),"dark mode restores normal desktop window");
    SetWindowPos(input,nullptr,15,20,350,270,SWP_NOACTIVATE|SWP_NOZORDER);
    SendMessageW(input,WM_EXITSIZEMOVE,0,0);
    stream_window_rect geometry;
    require(wait_for([&]{return windows.take_rect(stream_widget::input,geometry);})&&geometry.width==350&&geometry.height==270,"window sizing/position recorded on completed move");
    SendMessageW(input,WM_CLOSE,0,0);
    require(wait_for([&]{return windows.closed(stream_widget::input)&&!windows.ready(stream_widget::input);}),"closing input window does not close timer");
    require(stream_game_visible(stream_route::external,windows.ready(stream_widget::input)),"closed capture falls back to in-game overlay");
    windows.reopen(stream_widget::input);
    require(wait_for([&]{return windows.ready(stream_widget::input);})&&FindWindowW(nullptr,L"Wouff Together - Input Overlay")==input,"reopen retains stable window identity");
    windows.request(stream_widget::timer,false,stream_background::dark,foreground);
    require(wait_for([&]{return !IsWindowVisible(timer);}),"disabling timer hides only timer window");
    windows.request(stream_widget::timer,true,stream_background::dark,foreground);
    require(wait_for([&]{return windows.ready(stream_widget::timer);})&&FindWindowW(nullptr,L"Wouff Together - Timer and Splits")==timer,"enable restores same capture identity");
    windows.stop();
    require(!IsWindow(timer)&&!IsWindow(input),"orderly unload destroys both windows");
    ImGui::EndFrame();ImGui::DestroyContext();
    std::cout<<"STREAM_WINDOW_FIXTURE_OK\n";
}
