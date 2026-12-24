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
