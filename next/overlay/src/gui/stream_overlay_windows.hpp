#pragma once
#include "features/stream_overlay_frame.hpp"
#include <atomic>
#include <mutex>
#include <thread>
#include <windows.h>
#include <imgui.h>

namespace wouff {
// These are ordinary independent desktop HWNDs. Only this worker owns the
// native windows and rasterizes copied HUD triangles; it never reads game
// state, ImGui context or raw input. The game's render thread never waits for
// a Windows message or a capture frame.
enum class stream_widget : unsigned { timer, input, count };
// The production shared ImGui and fixture headers use different exported
// PushTextureID signatures (pointer vs 64-bit ID). Initialize the fresh
// detached draw list's font texture in its existing command and stack instead;
// all subsequent drawing uses the same pinned header representation.
inline void prepare_stream_draw_list(ImDrawList& draw,ImTextureID texture,ImVec2 bounds) {
    draw._ResetForNewFrame();
    draw._TextureIdStack.push_back(texture);
    draw._CmdHeader.TextureId=texture;
    draw.CmdBuffer.back().TextureId=texture;
    draw.PushClipRect({0.f,0.f},bounds);
}

class stream_overlay_windows {
    struct channel {
        std::atomic_bool requested{false},ready{false},closed{false},valid_frame{false},failed{false};
        std::atomic<stream_background> background{stream_background::dark};
        std::atomic<uint64_t> submitted_ms{0};
        std::mutex mutex;
        std::shared_ptr<const stream_frame> pending;
        std::mutex geometry_mutex;
        stream_window_rect geometry{};
        bool geometry_dirty=false;
        // Worker-owned state below.
        HWND hwnd=nullptr;
        stream_bitmap pixels;
        std::shared_ptr<const stream_frame> painted;
        stream_background painted_background=stream_background::dark;
        bool shown=false;
        unsigned index=0;
    };
    std::array<channel,static_cast<unsigned>(stream_widget::count)> channels_;
    std::atomic_bool stopping_{false},worker_alive_{false};
    std::thread worker_;
    HANDLE wake_=nullptr;
    HWND game_=nullptr;
    bool started_=false;
    std::shared_ptr<const stream_atlas> atlas_; // render-thread only
    const void* atlas_pixels_=nullptr;
    ImTextureID atlas_texture_{};
    uint64_t last_capture_[2]{};
    bool sent_[2]{};
    static LRESULT CALLBACK wndproc(HWND,UINT,WPARAM,LPARAM);
    static void paint(channel&,HDC,const RECT&);
    static void apply_background(channel&,stream_background);
    static constexpr unsigned slot(stream_widget w) noexcept {return static_cast<unsigned>(w);}
    void worker_loop() noexcept;
    void ensure_started(HWND game) noexcept;
public:
    stream_overlay_windows() noexcept;
    ~stream_overlay_windows() noexcept;
    stream_overlay_windows(const stream_overlay_windows&)=delete;
    void stop() noexcept;
    void request(stream_widget,bool enabled,stream_background,HWND game) noexcept;
    void reopen(stream_widget) noexcept;
    void restore_rect(stream_widget,stream_window_rect) noexcept;
    bool take_rect(stream_widget,stream_window_rect&) noexcept;
    bool ready(stream_widget w) const noexcept{return channels_[slot(w)].ready.load();}
    bool closed(stream_widget w) const noexcept{return channels_[slot(w)].closed.load();}
    bool failed(stream_widget w) const noexcept{return channels_[slot(w)].failed.load();}
    void begin_frame() noexcept {sent_[0]=sent_[1]=false;}
    void end_frame() noexcept;
    // Capture only indices emitted by one HUD after its normal layout. Same
    // triangles/font/clock in Both mode; no duplicate sampling or replay.
    void capture(stream_widget,const ImDrawList&,unsigned first_index,ImVec2 origin,float width,float height) noexcept;
};
}
