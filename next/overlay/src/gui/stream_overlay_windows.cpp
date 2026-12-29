#include "gui/stream_overlay_windows.hpp"
#include <cstring>
#include <string_view>
#include <iterator>
#pragma comment(lib,"gdi32.lib")
#pragma comment(lib,"user32.lib")

namespace wouff {
namespace {
constexpr wchar_t window_class[]=L"WouffTogether.StreamOverlay.v1";
constexpr const wchar_t* titles[]={L"Wouff Together - Timer and Splits",L"Wouff Together - Input Overlay"};
constexpr unsigned interval_ms=16;
constexpr uint64_t frame_timeout_ms=300;
COLORREF background_colour(stream_background b) noexcept {
    return b==stream_background::dark?RGB(13,20,30):RGB(0,255,0);
}
struct monitor_selection {HMONITOR game; HMONITOR other;};
BOOL CALLBACK choose_other_monitor(HMONITOR monitor,HDC,LPRECT,LPARAM param){
    auto* choice=reinterpret_cast<monitor_selection*>(param);
    if(monitor!=choice->game&&!choice->other)choice->other=monitor;
    return TRUE;
}
}
stream_overlay_windows::stream_overlay_windows() noexcept {
    for(unsigned i=0;i<channels_.size();++i)channels_[i].index=i;
}
stream_overlay_windows::~stream_overlay_windows() noexcept {stop();}
void stream_overlay_windows::ensure_started(HWND game) noexcept {
    if(stopping_.load())return;
    if(started_&&worker_alive_.load())return;
    if(worker_.joinable())worker_.join(); // previously exited worker only
    if(wake_)CloseHandle(wake_);
    started_=false;wake_=nullptr;game_=game;
    wake_=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    if(!wake_){for(auto& c:channels_)c.failed=true;return;}
    worker_alive_=true;
    try {worker_=std::thread([this]{worker_loop();worker_alive_=false;});started_=true;}
    catch(...){worker_alive_=false;CloseHandle(wake_);wake_=nullptr;for(auto& c:channels_)c.failed=true;}
}
void stream_overlay_windows::stop() noexcept {
    stopping_=true;
    if(wake_)SetEvent(wake_);
    if(worker_.joinable())worker_.join();
    if(wake_)CloseHandle(wake_);
    wake_=nullptr;started_=false;atlas_.reset();atlas_pixels_=nullptr;
}
void stream_overlay_windows::request(stream_widget w,bool enabled,stream_background bg,HWND game) noexcept {
    auto& c=channels_[slot(w)];
    const bool old=c.requested.exchange(enabled);
    const auto prior=c.background.exchange(bg);
    if(enabled&&!old){
        c.closed=false;c.failed=false;c.valid_frame=false;
        ensure_started(game);
    }else if(!enabled&&old){
        c.ready=false;c.valid_frame=false;
    }
    if(wake_&&(old!=enabled||prior!=bg))SetEvent(wake_);
}
void stream_overlay_windows::reopen(stream_widget w) noexcept {
    auto& c=channels_[slot(w)];c.closed=false;c.failed=false;
    if(c.requested.load())ensure_started(game_);
    if(wake_)SetEvent(wake_);
}
void stream_overlay_windows::restore_rect(stream_widget w,stream_window_rect rect) noexcept {
    if(!stream_rect_valid(rect))return;
    auto& c=channels_[slot(w)];std::lock_guard lock(c.geometry_mutex);
    c.geometry=rect;c.geometry_dirty=false;
}
bool stream_overlay_windows::take_rect(stream_widget w,stream_window_rect& rect) noexcept {
    auto& c=channels_[slot(w)];std::unique_lock lock(c.geometry_mutex,std::try_to_lock);
    if(!lock.owns_lock()||!c.geometry_dirty)return false;
    rect=c.geometry;c.geometry_dirty=false;return stream_rect_valid(rect);
}
void stream_overlay_windows::end_frame() noexcept {
    for(unsigned i=0;i<channels_.size();++i){
        auto& c=channels_[i];
        if(!sent_[i]&&c.valid_frame.exchange(false)&&wake_)SetEvent(wake_);
    }
}
void stream_overlay_windows::capture(stream_widget w,const ImDrawList& draw,unsigned first,ImVec2 origin,float width,float height) noexcept {
    const unsigned i=slot(w);auto& c=channels_[i];
    if(!c.requested.load()||c.closed.load()||c.failed.load())return;
    sent_[i]=true;
    const auto now=GetTickCount64();
    // Latest frame wins. Input sampling and wheel/raw motion still happen
    // at game rate, even if the desktop renderer is slower than 60 Hz.
    const auto capture_interval=w==stream_widget::timer?33u:interval_ms;
    if(c.valid_frame.load()&&last_capture_[i]&&now-last_capture_[i]<capture_interval)return;
    try {
        if(width<1||height<1||width>1598||height>1598||!std::isfinite(width)||!std::isfinite(height))return;
        auto* fonts=ImGui::GetIO().Fonts;
        if(!fonts)return;
        unsigned char* pixels=nullptr;int tex_w=0,tex_h=0;
        fonts->GetTexDataAsRGBA32(&pixels,&tex_w,&tex_h);
        if(!pixels||tex_w<1||tex_h<1||tex_w>8192||tex_h>8192)return;
        if(!atlas_||pixels!=atlas_pixels_||fonts->TexID!=atlas_texture_||
           atlas_->width!=static_cast<unsigned>(tex_w)||atlas_->height!=static_cast<unsigned>(tex_h)){
            auto copy=std::make_shared<stream_atlas>();
            copy->width=static_cast<unsigned>(tex_w);copy->height=static_cast<unsigned>(tex_h);
            copy->rgba.assign(pixels,pixels+static_cast<size_t>(tex_w)*tex_h*4);
            atlas_=std::move(copy);atlas_pixels_=pixels;atlas_texture_=fonts->TexID;
        }
        auto frame=std::make_shared<stream_frame>();
        // Two pixels preserve rounded outer border and antialiasing.
        frame->width=static_cast<unsigned>(std::ceil(width))+4;
        frame->height=static_cast<unsigned>(std::ceil(height))+4;
        frame->atlas=atlas_;
        origin.x-=2;origin.y-=2;
        const unsigned end=static_cast<unsigned>(draw.IdxBuffer.Size);
        if(end<=first||end-first>120000u)return;
        frame->triangles.reserve((end-first)/3);
        for(const auto& cmd:draw.CmdBuffer){
            if(cmd.UserCallback||cmd.GetTexID()!=fonts->TexID)continue;
            const auto begin=std::max(first,cmd.IdxOffset);
            const auto stop=std::min(end,cmd.IdxOffset+cmd.ElemCount);
            if(begin>=stop)continue;
            for(unsigned n=begin;n+2<stop;n+=3){
                stream_triangle tri;
                tri.x0=cmd.ClipRect.x-origin.x;tri.y0=cmd.ClipRect.y-origin.y;
                tri.x1=cmd.ClipRect.z-origin.x;tri.y1=cmd.ClipRect.w-origin.y;
                bool valid=true;
                for(unsigned j=0;j<3;++j){
                    const size_t k=static_cast<size_t>(draw.IdxBuffer[n+j])+cmd.VtxOffset;
                    if(k>=static_cast<size_t>(draw.VtxBuffer.Size)){valid=false;break;}
                    const auto& v=draw.VtxBuffer[static_cast<int>(k)];
                    const uint32_t rgba=((v.col>>IM_COL32_R_SHIFT)&255u)|(((v.col>>IM_COL32_G_SHIFT)&255u)<<8)|
                        (((v.col>>IM_COL32_B_SHIFT)&255u)<<16)|(((v.col>>IM_COL32_A_SHIFT)&255u)<<24);
                    tri.vertices[j]={v.pos.x-origin.x,v.pos.y-origin.y,v.uv.x,v.uv.y,rgba};
                }
                if(valid)frame->triangles.push_back(tri);
            }
        }
        if(frame->triangles.empty())return;
        std::unique_lock lock(c.mutex,std::try_to_lock);
        if(!lock.owns_lock())return;
        c.pending=std::move(frame);
        c.submitted_ms=now;c.valid_frame=true;last_capture_[i]=now;
        if(wake_)SetEvent(wake_);
    }catch(...){c.valid_frame=false;}
}
LRESULT CALLBACK stream_overlay_windows::wndproc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    auto* c=reinterpret_cast<channel*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
    if(msg==WM_NCCREATE){
        const auto* create=reinterpret_cast<const CREATESTRUCTW*>(lp);
        c=static_cast<channel*>(create->lpCreateParams);
        SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(c));
        // DefWindowProc establishes native title/non-client state on create.
        // Returning TRUE directly leaves some Windows desktops untitled.
        return DefWindowProcW(hwnd,msg,wp,lp);
    }
    if(!c)return DefWindowProcW(hwnd,msg,wp,lp);
    switch(msg){
        case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
        case WM_ERASEBKGND:return 1;
        case WM_PAINT:{
            PAINTSTRUCT ps{};HDC dc=BeginPaint(hwnd,&ps);
            RECT client{};GetClientRect(hwnd,&client);
            paint(*c,dc,client);EndPaint(hwnd,&ps);return 0;
        }
        case WM_PRINTCLIENT:{
            RECT client{};GetClientRect(hwnd,&client);
            paint(*c,reinterpret_cast<HDC>(wp),client);return 0;
        }
        case WM_SIZE:InvalidateRect(hwnd,nullptr,FALSE);return 0;
        case WM_GETMINMAXINFO:{
            auto* p=reinterpret_cast<MINMAXINFO*>(lp);p->ptMinTrackSize={180,125};return 0;
        }
        case WM_EXITSIZEMOVE:{
            RECT bounds{};
            if(GetWindowRect(hwnd,&bounds)){
                stream_window_rect r{static_cast<int>(bounds.left),static_cast<int>(bounds.top),static_cast<int>(bounds.right-bounds.left),static_cast<int>(bounds.bottom-bounds.top)};
                if(stream_rect_valid(r)){
                    std::lock_guard lock(c->geometry_mutex);
                    c->geometry=r;c->geometry_dirty=true;
                }
            }
            return 0;
        }
        case WM_CLOSE:
            c->closed=true;c->ready=false;c->shown=false;c->valid_frame=false;
            ShowWindow(hwnd,SW_HIDE);return 0;
        case WM_NCDESTROY:
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,0);
            c->hwnd=nullptr;c->ready=false;c->shown=false;break;
        default:break;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
void stream_overlay_windows::apply_background(channel& c,stream_background bg){
    if(!c.hwnd)return;
    const auto style=GetWindowLongPtrW(c.hwnd,GWL_EXSTYLE);
    if(bg==stream_background::transparent){
        SetWindowLongPtrW(c.hwnd,GWL_EXSTYLE,style|WS_EX_LAYERED);
        // Desktop transparency via colour key. OBS WGC alpha behavior
        // depends on capture backend; green-key mode is the reliable fallback.
        SetLayeredWindowAttributes(c.hwnd,RGB(0,255,0),255,LWA_COLORKEY);
    }else if(style&WS_EX_LAYERED)SetWindowLongPtrW(c.hwnd,GWL_EXSTYLE,style&~WS_EX_LAYERED);
    SetWindowPos(c.hwnd,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);
}
void stream_overlay_windows::paint(channel& c,HDC dc,const RECT& client){
    const auto bg=c.background.load();
    HBRUSH brush=CreateSolidBrush(background_colour(bg));
    if(brush){FillRect(dc,&client,brush);DeleteObject(brush);}
    const int w=client.right-client.left,h=client.bottom-client.top;
    if(w<=0||h<=0)return;
    if(c.pixels.bgra.empty()){
        SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(230,235,245));
        RECT text=client;DrawTextW(dc,c.index==0?L"Waiting for run":L"Waiting for game focus",-1,&text,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
        return;
    }
    const double scale=std::min(static_cast<double>(w)/c.pixels.width,static_cast<double>(h)/c.pixels.height);
    const int dw=std::max(1,static_cast<int>(c.pixels.width*scale)),dh=std::max(1,static_cast<int>(c.pixels.height*scale));
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=static_cast<LONG>(c.pixels.width);info.bmiHeader.biHeight=-static_cast<LONG>(c.pixels.height);
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    SetStretchBltMode(dc,COLORONCOLOR);
    StretchDIBits(dc,(w-dw)/2,(h-dh)/2,dw,dh,0,0,c.pixels.width,c.pixels.height,c.pixels.bgra.data(),&info,DIB_RGB_COLORS,SRCCOPY);
}
void stream_overlay_windows::worker_loop() noexcept {
    const HINSTANCE instance=GetModuleHandleW(nullptr);
    WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.lpfnWndProc=&wndproc;wc.hInstance=instance;
    wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));wc.lpszClassName=window_class;
    if(!RegisterClassExW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS){
        for(auto& c:channels_)c.failed=true;return;
    }
    monitor_selection selected{MonitorFromWindow(game_,MONITOR_DEFAULTTOPRIMARY),nullptr};
    EnumDisplayMonitors(nullptr,nullptr,&choose_other_monitor,reinterpret_cast<LPARAM>(&selected));
    MONITORINFO mi{sizeof(MONITORINFO)};
    if(!GetMonitorInfoW(selected.other?selected.other:selected.game,&mi))mi.rcWork={0,0,1280,720};
    try {
        while(!stopping_.load()){
            MsgWaitForMultipleObjectsEx(1,&wake_,interval_ms,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            MSG message{};bool quit=false;
            while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)){
                if(message.message==WM_QUIT){for(auto& c:channels_)c.failed=true;quit=true;break;}
                TranslateMessage(&message);DispatchMessageW(&message);
            }
            if(quit||stopping_.load())break;
            const auto now=GetTickCount64();
            for(auto& c:channels_){
                const bool open=c.requested.load()&&!c.closed.load()&&!c.failed.load();
                if(!open){
                    c.ready=false;c.valid_frame=false;
                    if(c.hwnd&&c.shown){ShowWindow(c.hwnd,SW_HIDE);c.shown=false;}
                    c.painted.reset();c.pixels={};
                    continue;
                }
                const auto bg=c.background.load();
                if(!c.hwnd){
                    RECT rect{0,0,c.index==0?420:296,c.index==0?500:254};
                    const DWORD style=WS_CAPTION|WS_THICKFRAME|WS_SYSMENU;
                    const DWORD ex=WS_EX_NOACTIVATE|WS_EX_APPWINDOW;
                    AdjustWindowRectEx(&rect,style,FALSE,ex);
                    stream_window_rect initial{static_cast<int>(mi.rcWork.left)+15+(c.index?450:0),static_cast<int>(mi.rcWork.top)+30,static_cast<int>(rect.right-rect.left),static_cast<int>(rect.bottom-rect.top)};
                    {std::lock_guard lock(c.geometry_mutex);if(stream_rect_valid(c.geometry))initial=c.geometry;}
                    RECT requested{initial.x,initial.y,initial.x+initial.width,initial.y+initial.height};
                    MONITORINFO work{sizeof(MONITORINFO)};
                    if(!GetMonitorInfoW(MonitorFromRect(&requested,MONITOR_DEFAULTTONEAREST),&work))work.rcWork=mi.rcWork;
                    const int available_w=std::max(180L,work.rcWork.right-work.rcWork.left),available_h=std::max(125L,work.rcWork.bottom-work.rcWork.top);
                    initial.width=std::min(initial.width,available_w);initial.height=std::min(initial.height,available_h);
                    initial.x=std::clamp(initial.x,static_cast<int>(work.rcWork.left),static_cast<int>(work.rcWork.left)+available_w-initial.width);
                    initial.y=std::clamp(initial.y,static_cast<int>(work.rcWork.top),static_cast<int>(work.rcWork.top)+available_h-initial.height);
                    c.hwnd=CreateWindowExW(ex,window_class,titles[c.index],style,initial.x,initial.y,initial.width,initial.height,
                        nullptr,nullptr,instance,&c);
                    if(!c.hwnd){c.failed=true;continue;}
                    wchar_t actual_title[96]{};
                    if(!SetWindowTextW(c.hwnd,titles[c.index])||
                       !GetWindowTextW(c.hwnd,actual_title,static_cast<int>(std::size(actual_title)))||
                       std::wstring_view(actual_title)!=titles[c.index]){
                        DestroyWindow(c.hwnd);c.failed=true;continue;
                    }
                    c.painted_background=bg;apply_background(c,bg);
                }
                if(!c.shown){
                    ShowWindow(c.hwnd,SW_SHOWNOACTIVATE);
                    // Never put this in front of the active game. An
                    // occluded HWND remains selectable via OBS WGC.
                    SetWindowPos(c.hwnd,HWND_BOTTOM,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
                    c.shown=true;c.ready=true;InvalidateRect(c.hwnd,nullptr,FALSE);
                }
                std::shared_ptr<const stream_frame> frame;
                const auto submitted=c.submitted_ms.load();
                if(c.valid_frame.load()&&now>=submitted&&now-submitted<=frame_timeout_ms){
                    std::lock_guard lock(c.mutex);frame=c.pending;
                }
                if(frame!=c.painted||bg!=c.painted_background){
                    if(bg!=c.painted_background)apply_background(c,bg);
                    c.painted_background=bg;
                    // A normal HWND is backed by an opaque DIB. Color-keyed
                    // desktop mode shares the green-key backing.
                    c.pixels=frame?stream_rasterize(*frame,bg==stream_background::transparent?
                        stream_background::chroma_green:bg):stream_bitmap{};
                    c.painted=std::move(frame);
                    InvalidateRect(c.hwnd,nullptr,FALSE);UpdateWindow(c.hwnd);
                }
            }
        }
    }catch(...){for(auto& c:channels_)c.failed=true;}
    for(auto& c:channels_){c.ready=false;if(c.hwnd)DestroyWindow(c.hwnd);}
    UnregisterClassW(window_class,instance);
}
}
