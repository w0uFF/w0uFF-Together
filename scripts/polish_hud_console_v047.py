#!/usr/bin/env python3
"""Polish startup attribution and reusable draggable HUD behavior.

Requires v0.4.6 source. No changes to player resolver or gameplay features.
"""
from pathlib import Path

root = Path("w0uFF-Together")
main = root / "src/main.cpp"
src = main.read_text(encoding="utf-8")
lines = src.splitlines(keepends=True)
matching = [i for i, line in enumerate(lines) if 'LOG(INFO) << "Lua manager initialized.";' in line]
assert len(matching) == 1, "Lua initialization log marker changed"
at = matching[0]
indent = lines[at].split("LOG(INFO)")[0]
assert "w0uFF Together initialized successfully." not in src
credit = [
    indent + '// Log success after renderer, hooks and Lua are initialized.\n',
    indent + 'if (!g_abort)\n',
    indent + '{\n',
    indent + '\tLOG(INFO) << "w0uFF Together initialized successfully.";\n',
    indent + '\tLOG(INFO) << "Original mod: UnchainedTogether by xiaoxiao921 (Quentin).";\n',
    indent + '\tLOG(INFO) << "Upstream: https://github.com/xiaoxiao921/UnchainedTogether";\n',
    indent + '\tLOG(INFO) << "w0uFF Together reuses substantial parts of the upstream GPL-3.0 project as its foundation.";\n',
    indent + '\tLOG(INFO) << "We adapted that foundation to newer Chained Together releases and added our own features.";\n',
    indent + '\tLOG(INFO) << "Credits and GPL-3.0 obligations: see NOTICE.md and LICENSE.";\n',
    indent + '}\n',
]
lines[at + 1 : at + 1] = credit
# The logger already writes LogOutput.log. Do not steal a terminal that was
# already attached to another process; hide only our own console.
console_marker = 'auto logger_instance = std::make_unique<logger>(rom::g_project_name, g_file_manager.get_project_file("./LogOutput.log"));'
console_indices = [i for i,line in enumerate(lines) if console_marker in line]
assert len(console_indices)==1, "Logger initialization marker changed"
ci=console_indices[0]
pfx=lines[ci].split('auto logger_instance')[0]
lines[ci+1:ci+1]=[
    pfx+'DWORD console_pids[2]{};\n',
    pfx+'if (::GetConsoleProcessList(console_pids, 2)==1 && console_pids[0]==::GetCurrentProcessId())\n',
    pfx+'    if (const HWND console=::GetConsoleWindow()) ::ShowWindow(console, SW_HIDE);\n',
]
main.write_text("".join(lines), encoding="utf-8")

gui = root / "src/gui/gui.cpp"
src = gui.read_text(encoding="utf-8")
needle = """\t\t\tconst auto flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
\t\t\t    ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav;"""
assert src.count(needle)==1,"Coordinates HUD ImGui flags marker changed"
new = """\t\t\t// Shared HUD policy: normal gameplay is non-interactive; opening INSERT
\t\t\t// exposes the title bar so widgets can be dragged. Saved ImGui window
\t\t\t// settings retain their positions when the backend supports persistence.
\t\t\t// Future HUD widgets should use this same policy.
\t\t\tconst auto flags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoNav |
\t\t\t    (m_is_open ? ImGuiWindowFlags_NoCollapse :
\t\t\t     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs);"""
src=src.replace(needle,new)
intro='ImGui::TextDisabled("Optional overlays; nothing enabled automatically.");'
assert src.count(intro)==1, "Visuals menu marker changed"
src=src.replace(intro,intro+'\n                        ImGui::TextDisabled("With INSERT open, drag a HUD widget by its title bar to reposition it.");')
assert src.count("ImGuiWindowFlags_NoSavedSettings")==0,"Unexpected duplicate coordinates HUD"
assert src.count("ImGuiWindowFlags_NoInputs")==1
gui.write_text(src,encoding="utf-8")
print("v0.4.7: Startup success + proper upstream credit; draggable HUD in menu, click-through during play.")

# The renderer must leave native Slate input alone when the mod menu is closed.
# Raw input observation callbacks still run and static_wndproc still forwards
# every message to Unreal's original WndProc.
renderer = root / "src/gui/renderer.cpp"
src = renderer.read_text(encoding="utf-8")
marker = '#include "gui.hpp"'
assert src.count(marker) == 1
src = src.replace(marker, marker+'\n#include "features/passive_ui_input.hpp"')
old = """\tvoid renderer::wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
\t{
\t\tfor (const auto& cb : m_wndproc_callbacks)
\t\t{
\t\t\tcb(hwnd, msg, wparam, lparam);
\t\t}

\t\tImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam);
\t}"""
new = """\tvoid renderer::wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
\t{
        static wouff::passive_ui_input policy;
        const bool was_open=g_gui && g_gui->is_open();
\t\tfor (const auto& cb : m_wndproc_callbacks)
\t\t{
\t\t\tcb(hwnd, msg, wparam, lparam);
\t\t}
        const bool open=g_gui && g_gui->is_open();
        using edge=wouff::ui_input_edge;
        edge e=edge::other;unsigned button=0;
        switch(msg){
            case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:e=edge::pointer_down;button=1;break;
            case WM_RBUTTONDOWN:case WM_RBUTTONDBLCLK:e=edge::pointer_down;button=2;break;
            case WM_MBUTTONDOWN:case WM_MBUTTONDBLCLK:e=edge::pointer_down;button=4;break;
            case WM_XBUTTONDOWN:case WM_XBUTTONDBLCLK:e=edge::pointer_down;button=HIWORD(wparam)==XBUTTON1?8:16;break;
            case WM_LBUTTONUP:e=edge::pointer_up;button=1;break;
            case WM_RBUTTONUP:e=edge::pointer_up;button=2;break;
            case WM_MBUTTONUP:e=edge::pointer_up;button=4;break;
            case WM_XBUTTONUP:e=edge::pointer_up;button=HIWORD(wparam)==XBUTTON1?8:16;break;
            case WM_KEYUP:case WM_SYSKEYUP:e=edge::key_up;break;
            case WM_SETFOCUS:case WM_KILLFOCUS:e=edge::focus;break;
            case WM_CAPTURECHANGED:e=edge::capture_changed;break;
        }
        if(policy.route(was_open,open,e,button))
            ImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam);
\t}"""
assert src.count(old) == 1, "Native/ImGui dispatch marker changed"
assert src.count("return CallWindowProcW(g_renderer->m_og_wndproc, hwnd, msg, wparam, lparam);")==1
renderer.write_text(src.replace(old,new), encoding="utf-8")
print("Passive HUD input: only open ImGui receives pointer presses; native WndProc always receives input.")

# Frame pacing: do not wait on the game thread from presentation, do not
# draw twice during nested Present/Present1, and fence allocator reuse.
src = renderer.read_text(encoding="utf-8")
def once(old, new):
    global src
    assert src.count(old)==1, "Renderer marker changed: "+old[:100]
    src=src.replace(old,new)
once('#include "features/passive_ui_input.hpp"', '#include "features/passive_ui_input.hpp"\n#include "features/frame_metrics.hpp"')
once('static ID3D12CommandQueue* m_command_queue = nullptr;', '''static ID3D12CommandQueue* m_command_queue = nullptr;
static ID3D12Fence* g_overlayFence=nullptr;
static HANDLE g_overlayFenceEvent=nullptr;
static ID3D12CommandQueue* g_overlayQueue=nullptr;
static std::vector<UINT64> g_overlayFenceValues;
static UINT64 g_overlayFenceCounter=0,g_overlaySubmitCount=0;
static bool g_overlayFenceFailed=false;
static thread_local bool g_insidePresent=false;

static bool wait_overlay_idle(){
    if(!g_overlayFence||!g_overlayFenceCounter)return true;
    const auto completed=g_overlayFence->GetCompletedValue();
    if(completed==UINT64_MAX||completed>=g_overlayFenceCounter)return true;
    if(!g_overlayFenceEvent||FAILED(g_overlayFence->SetEventOnCompletion(g_overlayFenceCounter,g_overlayFenceEvent)))return false;
    return WaitForSingleObject(g_overlayFenceEvent,2000)==WAIT_OBJECT_0;
}''')
once('''static void create_render_target(IDXGISwapChain* pSwapChain, int buffer_count)
{
\tgCommandAllocators.resize(buffer_count);''','''static void create_render_target(IDXGISwapChain* pSwapChain, int buffer_count)
{
    // Descriptor heap and ImGui frame resources were allocated for the original
    // buffer count. Never index a new count through stale descriptors.
    if(buffer_count<=0||static_cast<size_t>(buffer_count)!=gCommandAllocators.size())return;''')
once('''static void release_render_target_resources()
{
\tfor (auto& resource : gMainRenderTargetResource)''','''static bool release_render_target_resources()
{
    // A resize is not the normal presentation path. Wait only here before
    // releasing backbuffer references used by submitted HUD commands.
    if(!wait_overlay_idle())return false;
\tfor (auto& resource : gMainRenderTargetResource)''')
once('''\t}
}

static void CleanupDeviceD3D12()
{
\trelease_render_target_resources();''','''\t}
    return true;
}

static void CleanupDeviceD3D12()
{
    if(!release_render_target_resources())return;
    if(g_overlayFence){g_overlayFence->Release();g_overlayFence=nullptr;}
    if(g_overlayFenceEvent){CloseHandle(g_overlayFenceEvent);g_overlayFenceEvent=nullptr;}
    g_overlayFenceValues.clear();g_overlayFenceCounter=0;g_overlaySubmitCount=0;
    g_overlayQueue=nullptr;g_overlayFenceFailed=false;''')
once('''\t\tImGui_ImplDX12_Init(gPd3DDevice,''','''        if(!g_overlayFence){
            if(FAILED(gPd3DDevice->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&g_overlayFence)))){
                g_overlayFenceFailed=true;return;
            }
            g_overlayFenceEvent=CreateEventW(nullptr,FALSE,FALSE,nullptr);
            g_overlayFenceValues.assign(buffer_count,0);
            g_overlayFenceCounter=0;g_overlaySubmitCount=0;g_overlayQueue=nullptr;
            if(!g_overlayFenceEvent){g_overlayFenceFailed=true;return;}
        }
\t\tImGui_ImplDX12_Init(gPd3DDevice,''')
once('''\tif (((Flags & (UINT)DXGI_PRESENT_TEST) != (UINT)DXGI_PRESENT_TEST))
\t{
\t\tbig::g_renderer->render_imgui(pSwapChain);
\t}

\tconst auto res = big::g_hooking->get_original<hook_Present>()''','''    wouff::present_scope guard(g_insidePresent);
    if(guard.owner()&&((Flags & (UINT)DXGI_PRESENT_TEST)==0)){
        wouff::record_present_interval();
        const auto start=wouff::perf_clock::now();
        big::g_renderer->render_imgui(pSwapChain);
        wouff::record_overlay_cpu(start);
    }else if(!guard.owner())wouff::nested_present_calls.fetch_add(1,std::memory_order_relaxed);

\tconst auto res = big::g_hooking->get_original<hook_Present>()''')
once('''\tif (((PresentFlags & (UINT)DXGI_PRESENT_TEST) != (UINT)DXGI_PRESENT_TEST))
\t{
\t\tbig::g_renderer->render_imgui(pSwapChain);
\t}

\tconst auto res = big::g_hooking->get_original<hook_Present1>()''','''    wouff::present_scope guard(g_insidePresent);
    if(guard.owner()&&((PresentFlags & (UINT)DXGI_PRESENT_TEST)==0)){
        wouff::record_present_interval();
        const auto start=wouff::perf_clock::now();
        big::g_renderer->render_imgui(pSwapChain);
        wouff::record_overlay_cpu(start);
    }else if(!guard.owner())wouff::nested_present_calls.fetch_add(1,std::memory_order_relaxed);

\tconst auto res = big::g_hooking->get_original<hook_Present1>()''')
once('''\t\tif (!ImGui::GetIO().BackendRendererUserData)
\t\t{''','''        if(g_overlayFenceFailed)return;
\t\tif (!ImGui::GetIO().BackendRendererUserData)
\t\t{''')
once('''\t\tif (!gMainRenderTargetResource[0])
\t\t{''','''        if(g_overlayFenceFailed||!ImGui::GetIO().BackendRendererUserData||!g_overlayFence||g_overlayFenceValues.empty()||gMainRenderTargetResource.empty())return;
\t\tif (!gMainRenderTargetResource[0])
\t\t{''')
once('''\t\t\tImGui::Render();

\t\t\tUINT backBufferIdx                       = pSwapChain->GetCurrentBackBufferIndex();
\t\t\tID3D12CommandAllocator* commandAllocator = gCommandAllocators[backBufferIdx];
\t\t\tcommandAllocator->Reset();''','''\t\t\tImGui::Render();
            const auto* draw=ImGui::GetDrawData();
            if(!draw||draw->TotalVtxCount<=0||draw->CmdListsCount<=0){
                wouff::empty_overlay_frames.fetch_add(1,std::memory_order_relaxed);return;
            }
            const UINT backBufferIdx=pSwapChain->GetCurrentBackBufferIndex();
            if(backBufferIdx>=gMainRenderTargetResource.size()||backBufferIdx>=gMainRenderTargetDescriptor.size()||
               !gMainRenderTargetResource[backBufferIdx])return;
            // Keep the command allocator ring in the same submission order as
            // ImGui's backend vertex/index buffer ring, even if a frame skips.
            const size_t slot=static_cast<size_t>(g_overlaySubmitCount%g_overlayFenceValues.size());
            const auto completed=g_overlayFence->GetCompletedValue();
            if((g_overlayQueue&&g_overlayQueue!=m_command_queue&&completed<g_overlayFenceCounter)||
               !wouff::overlay_slot_ready(completed,g_overlayFenceValues[slot])){
                wouff::busy_overlay_frames.fetch_add(1,std::memory_order_relaxed);return;
            }
            g_overlayQueue=m_command_queue;
            if(slot>=gCommandAllocators.size()||!gCommandAllocators[slot])return;
            ID3D12CommandAllocator* commandAllocator=gCommandAllocators[slot];
            if(FAILED(commandAllocator->Reset())){g_overlayFenceFailed=true;return;}''')
once('''\t\t\tgPd3DCommandList->Reset(commandAllocator, nullptr);''','''            if(FAILED(gPd3DCommandList->Reset(commandAllocator,nullptr))){g_overlayFenceFailed=true;return;}''')
once('''\t\t\tImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), gPd3DCommandList);''','''\t\t\tImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), gPd3DCommandList);
            ++g_overlaySubmitCount;''')
once('''\t\t\tgPd3DCommandList->Close();

\t\t\tm_command_queue->ExecuteCommandLists(1, reinterpret_cast<ID3D12CommandList* const*>(&gPd3DCommandList));''','''            if(FAILED(gPd3DCommandList->Close())){g_overlayFenceFailed=true;return;}

\t\t\tm_command_queue->ExecuteCommandLists(1, reinterpret_cast<ID3D12CommandList* const*>(&gPd3DCommandList));
            const auto value=++g_overlayFenceCounter;
            g_overlayFenceValues[slot]=value;
            if(FAILED(m_command_queue->Signal(g_overlayFence,value)))g_overlayFenceFailed=true;''')
renderer.write_text(src,encoding="utf-8")
print("HUD frame metrics, nonblocking allocator fence, nested Present guard and empty-frame skip.")
