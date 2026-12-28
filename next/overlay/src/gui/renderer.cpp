#include "gui/renderer.hpp"

#include "file_manager/file_manager.hpp"
#include "fonts/fonts.hpp"
#include "gui.hpp"
#include "gui/menu_controller.hpp"
#include <array>
#include <atomic>
#include <mutex>

namespace big { void stop_leaderboard_client() noexcept; }
#include "features/passive_ui_input.hpp"
#include "features/frame_metrics.hpp"
#include "hooks/hooking.hpp"

#include <backends/imgui_impl_dx12.h>
#include <backends/imgui_impl_win32.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <lua/lua_manager.hpp>
#include <lua_extensions/lua_manager_extension.hpp>
#include <memory/gm_address.hpp>
#include <typeinfo>
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dxguid.lib")

static IDXGIFactory4* gDxgiFactory                 = nullptr;
static ID3D12Device* gPd3DDevice                   = nullptr;
static IDXGISwapChain3* gPSwapChain                = nullptr;
static ID3D12DescriptorHeap* gPd3DRtvDescHeap      = nullptr;
static ID3D12DescriptorHeap* gPd3DSrvDescHeap      = nullptr;
static ID3D12GraphicsCommandList* gPd3DCommandList = nullptr;
static std::vector<ID3D12CommandAllocator*> gCommandAllocators;
static std::vector<ID3D12Resource*> gMainRenderTargetResource;
static std::vector<D3D12_CPU_DESCRIPTOR_HANDLE> gMainRenderTargetDescriptor;
static bool m_using_proton_swapchain       = false;
static size_t m_command_queue_offset       = 0;
static size_t m_proton_swapchain_offset    = 0;
static ID3D12CommandQueue* m_command_queue = nullptr;
static ID3D12Fence* g_overlayFence=nullptr;
static HANDLE g_overlayFenceEvent=nullptr;
static ID3D12CommandQueue* g_overlayQueue=nullptr;
static std::vector<UINT64> g_overlayFenceValues;
static UINT64 g_overlayFenceCounter=0,g_overlaySubmitCount=0;
static bool g_overlayFenceFailed=false;
static DXGI_FORMAT g_overlayRtvFormat=DXGI_FORMAT_UNKNOWN;
static thread_local bool g_insidePresent=false;

static bool wait_overlay_idle(){
    if(!g_overlayFence||!g_overlayFenceCounter)return true;
    const auto completed=g_overlayFence->GetCompletedValue();
    if(completed==UINT64_MAX||completed>=g_overlayFenceCounter)return true;
    if(!g_overlayFenceEvent||FAILED(g_overlayFence->SetEventOnCompletion(g_overlayFenceCounter,g_overlayFenceEvent)))return false;
    return WaitForSingleObject(g_overlayFenceEvent,2000)==WAIT_OBJECT_0;
}

static DXGI_FORMAT get_correct_dxgi_format(DXGI_FORMAT current_format)
{
	switch (current_format)
	{
	case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: return DXGI_FORMAT_R8G8B8A8_UNORM;
	case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: return DXGI_FORMAT_B8G8R8A8_UNORM;
	}

	return current_format;
}

static void create_render_target(IDXGISwapChain* pSwapChain, int buffer_count)
{
    // Descriptor heap and ImGui frame resources were allocated for the original
    // buffer count. Never index a new count through stale descriptors.
    if(buffer_count<=0||static_cast<size_t>(buffer_count)!=gCommandAllocators.size())return;
	gMainRenderTargetResource.resize(buffer_count);
	gMainRenderTargetDescriptor.resize(buffer_count);

	for (UINT i = 0; i < buffer_count; ++i)
	{
		ID3D12Resource* backBuffer = nullptr;
		HRESULT buffer             = pSwapChain->GetBuffer(i, IID_PPV_ARGS(&backBuffer));
		if (SUCCEEDED(buffer))
		{
			const auto format=get_correct_dxgi_format(backBuffer->GetDesc().Format);
            // Never bind an RTV whose format differs from the ImGui pipeline.
            if(format!=g_overlayRtvFormat){
                LOG(ERROR) << "Wouff DX12 RTV format changed: " << static_cast<int>(g_overlayRtvFormat)
                           << " -> " << static_cast<int>(format) << "; restart game to recreate overlay.";
                backBuffer->Release();
                g_overlayFenceFailed=true;
                return;
            }
			D3D12_RENDER_TARGET_VIEW_DESC desc = {};
			desc.Format        = g_overlayRtvFormat;
			desc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;

			gPd3DDevice->CreateRenderTargetView(backBuffer, &desc, gMainRenderTargetDescriptor[i]);

			gMainRenderTargetResource[i] = backBuffer;
		}
		else
		{
			LOG(ERROR) << "Failed getting buffer " << i;
		}
	}
}

static bool release_render_target_resources()
{
    // A resize is not the normal presentation path. Wait only here before
    // releasing backbuffer references used by submitted HUD commands.
    if(!wait_overlay_idle())return false;
	for (auto& resource : gMainRenderTargetResource)
	{
		if (resource)
		{
			resource->Release();
			resource = nullptr;
		}
	}
    return true;
}

static void CleanupDeviceD3D12()
{
    if(!release_render_target_resources())return;
    if(g_overlayFence){g_overlayFence->Release();g_overlayFence=nullptr;}
    if(g_overlayFenceEvent){CloseHandle(g_overlayFenceEvent);g_overlayFenceEvent=nullptr;}
    g_overlayFenceValues.clear();g_overlayFenceCounter=0;g_overlaySubmitCount=0;
    g_overlayQueue=nullptr;g_overlayFenceFailed=false;g_overlayRtvFormat=DXGI_FORMAT_UNKNOWN;

	if (gPSwapChain)
	{
		gPSwapChain->Release();
		gPSwapChain = nullptr;
	}

	for (auto& g_commandAllocator : gCommandAllocators)
	{
		if (g_commandAllocator)
		{
			g_commandAllocator->Release();
			g_commandAllocator = nullptr;
		}
	}

	if (gPd3DCommandList)
	{
		gPd3DCommandList->Release();
		gPd3DCommandList = nullptr;
	}
	if (gPd3DDevice)
	{
		gPd3DDevice->Release();
		gPd3DDevice = nullptr;
	}
	if (gDxgiFactory)
	{
		gDxgiFactory->Release();
		gDxgiFactory = nullptr;
	}

	auto ReleaseDescriptors = [](ID3D12DescriptorHeap*& heap)
	{
		if (heap)
		{
			heap->Release();
			heap = nullptr;
		}
	};

	ReleaseDescriptors(gPd3DRtvDescHeap);
	ReleaseDescriptors(gPd3DSrvDescHeap);
}

static void BuildRendererUserData(IDXGISwapChain3* pSwapChain, int buffer_count)
{
    // Match the PSO and RTV to the actual Direct3D resource (including SDR
    // BGRA and 10-bit formats); fixed RGBA8 can corrupt colors on AMD.
    if(buffer_count<=0)return;
    ID3D12Resource* firstBuffer=nullptr;
    if(FAILED(pSwapChain->GetBuffer(0,IID_PPV_ARGS(&firstBuffer)))||!firstBuffer)return;
    const auto actualFormat=firstBuffer->GetDesc().Format;
    firstBuffer->Release();
    g_overlayRtvFormat=get_correct_dxgi_format(actualFormat);
    if(g_overlayRtvFormat==DXGI_FORMAT_UNKNOWN)return;
    LOG(INFO) << "Wouff DX12 overlay: resource format=" << static_cast<int>(actualFormat)
              << ", RTV/PSO format=" << static_cast<int>(g_overlayRtvFormat)
              << ", buffers=" << buffer_count << ", opaque alpha cap=254";
	gCommandAllocators.resize(buffer_count);
	gMainRenderTargetResource.resize(buffer_count);
	gMainRenderTargetDescriptor.resize(buffer_count);

	if (SUCCEEDED(pSwapChain->GetDevice(IID_PPV_ARGS(&gPd3DDevice))))
	{
		{
			D3D12_DESCRIPTOR_HEAP_DESC desc = {};
			desc.Flags                      = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
			desc.NodeMask                   = 1;
			desc.NumDescriptors             = buffer_count;
			desc.Type                       = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
			if (gPd3DDevice->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&gPd3DRtvDescHeap)) != S_OK)
			{
				return;
			}

			SIZE_T rtvDescriptorSize = gPd3DDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
			D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = gPd3DRtvDescHeap->GetCPUDescriptorHandleForHeapStart();
			for (auto& cpuHandle : gMainRenderTargetDescriptor)
			{
				cpuHandle      = rtvHandle;
				rtvHandle.ptr += rtvDescriptorSize;
			}
		}

		{
			D3D12_DESCRIPTOR_HEAP_DESC desc = {};
			desc.Flags                      = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
			desc.NumDescriptors             = 1;
			desc.Type                       = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
			if (gPd3DDevice->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&gPd3DSrvDescHeap)) != S_OK)
			{
				return;
			}
		}

		for (auto& gCommandAllocator : gCommandAllocators)
		{
			if (gPd3DDevice->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&gCommandAllocator)) != S_OK)
			{
				return;
			}
		}

		if (gPd3DDevice->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, gCommandAllocators[0], nullptr, IID_PPV_ARGS(&gPd3DCommandList)) != S_OK
		    || gPd3DCommandList->Close() != S_OK)
		{
			return;
		}

        if(!g_overlayFence){
            if(FAILED(gPd3DDevice->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&g_overlayFence)))){
                g_overlayFenceFailed=true;return;
            }
            g_overlayFenceEvent=CreateEventW(nullptr,FALSE,FALSE,nullptr);
            g_overlayFenceValues.assign(buffer_count,0);
            g_overlayFenceCounter=0;g_overlaySubmitCount=0;g_overlayQueue=nullptr;
            if(!g_overlayFenceEvent){g_overlayFenceFailed=true;return;}
        }
		ImGui_ImplDX12_Init(gPd3DDevice,
		                    buffer_count,
		                    g_overlayRtvFormat,
		                    gPd3DSrvDescHeap,
		                    gPd3DSrvDescHeap->GetCPUDescriptorHandleForHeapStart(),
		                    gPd3DSrvDescHeap->GetGPUDescriptorHandleForHeapStart());
	}
}

static HRESULT WINAPI hook_Present(IDXGISwapChain3* pSwapChain, UINT SyncInterval, UINT Flags)
{
    wouff::present_scope guard(g_insidePresent);
    if(guard.owner()&&((Flags & (UINT)DXGI_PRESENT_TEST)==0)){
        wouff::record_present_interval();
        const auto start=wouff::perf_clock::now();
        big::g_renderer->render_imgui(pSwapChain);
        wouff::record_overlay_cpu(start);
    }else if(!guard.owner())wouff::nested_present_calls.fetch_add(1,std::memory_order_relaxed);

	const auto res = big::g_hooking->get_original<hook_Present>()(pSwapChain, SyncInterval, Flags);

	return res;
}

static HRESULT WINAPI hook_Present1(IDXGISwapChain3* pSwapChain, UINT SyncInterval, UINT PresentFlags, const DXGI_PRESENT_PARAMETERS* pPresentParameters)
{
    wouff::present_scope guard(g_insidePresent);
    if(guard.owner()&&((PresentFlags & (UINT)DXGI_PRESENT_TEST)==0)){
        wouff::record_present_interval();
        const auto start=wouff::perf_clock::now();
        big::g_renderer->render_imgui(pSwapChain);
        wouff::record_overlay_cpu(start);
    }else if(!guard.owner())wouff::nested_present_calls.fetch_add(1,std::memory_order_relaxed);

	const auto res = big::g_hooking->get_original<hook_Present1>()(pSwapChain, SyncInterval, PresentFlags, pPresentParameters);

	return res;
}

static HRESULT WINAPI hook_ResizeBuffers(IDXGISwapChain* pSwapChain, UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags)
{
	release_render_target_resources();

	return big::g_hooking->get_original<hook_ResizeBuffers>()(pSwapChain, BufferCount, Width, Height, NewFormat, SwapChainFlags);
}

static HRESULT WINAPI hook_ResizeBuffers1(IDXGISwapChain3* pSwapChain, UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags, const UINT* pCreationNodeMask, IUnknown* const* ppPresentQueue)
{
	release_render_target_resources();

	return big::g_hooking->get_original<hook_ResizeBuffers1>()(pSwapChain, BufferCount, Width, Height, NewFormat, SwapChainFlags, pCreationNodeMask, ppPresentQueue);
}

static HRESULT WINAPI hook_CreateSwapChain(IDXGIFactory* pFactory, IUnknown* pDevice, DXGI_SWAP_CHAIN_DESC* pDesc, IDXGISwapChain** ppSwapChain)
{
	release_render_target_resources();

	return big::g_hooking->get_original<hook_CreateSwapChain>()(pFactory, pDevice, pDesc, ppSwapChain);
}

static HRESULT WINAPI hook_CreateSwapChainForHwnd(IDXGIFactory* pFactory, IUnknown* pDevice, HWND hWnd, const DXGI_SWAP_CHAIN_DESC1* pDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* pFullscreenDesc, IDXGIOutput* pRestrictToOutput, IDXGISwapChain1** ppSwapChain)
{
	release_render_target_resources();

	return big::g_hooking->get_original<hook_CreateSwapChainForHwnd>()(pFactory, pDevice, hWnd, pDesc, pFullscreenDesc, pRestrictToOutput, ppSwapChain);
}

static HRESULT WINAPI hook_CreateSwapChainForCoreWindow(IDXGIFactory* pFactory, IUnknown* pDevice, IUnknown* pWindow, const DXGI_SWAP_CHAIN_DESC1* pDesc, IDXGIOutput* pRestrictToOutput, IDXGISwapChain1** ppSwapChain)
{
	release_render_target_resources();

	return big::g_hooking->get_original<hook_CreateSwapChainForCoreWindow>()(pFactory, pDevice, pWindow, pDesc, pRestrictToOutput, ppSwapChain);
}

static HRESULT WINAPI hook_CreateSwapChainForComposition(IDXGIFactory* pFactory, IUnknown* pDevice, const DXGI_SWAP_CHAIN_DESC1* pDesc, IDXGIOutput* pRestrictToOutput, IDXGISwapChain1** ppSwapChain)
{
	release_render_target_resources();

	return big::g_hooking->get_original<hook_CreateSwapChainForComposition>()(pFactory, pDevice, pDesc, pRestrictToOutput, ppSwapChain);
}

IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace big
{

    // The pinned Win32 backend already maps XInput to ImGui navigation. Feed it
    // only a state observed from the actual shipping executable's own polling.
    // No OS-wide XInputEnable, synthetic keyboard/mouse events, or gameplay input.
    static std::atomic_bool menu_pad_open{false};
    static std::atomic<HWND> menu_pad_window{nullptr};
    static std::atomic<ULONGLONG> menu_pad_native_edge{0};
    static std::atomic<ULONGLONG> menu_pad_shortcut_context{0},menu_pad_open_request{0};
    static wouff::menu_pad_chord menu_pad_shortcut{};
    static std::uintptr_t game_image_begin=0,game_image_end=0;
    static std::mutex menu_pad_mutex;
    static std::array<wouff::menu_pad_route,4> menu_pad_routes{};
    static XINPUT_STATE menu_pad_sample{};
    static ULONGLONG menu_pad_sample_time=0;
    static bool menu_pad_sample_armed=false;
    static thread_local bool menu_pad_backend_poll=false;
    static thread_local bool menu_pad_backend_seen=false;
    static thread_local bool menu_pad_back_allowed=false;
    static std::atomic_bool menu_pad_backend_available{false};
    static std::array<HMODULE,5> menu_pad_modules{};
    static std::array<void*,5> menu_pad_targets{};

    void menu_controller_set_open(bool open) noexcept {
        menu_pad_open.store(open,std::memory_order_release);
        menu_pad_native_edge.store(0,std::memory_order_release);
        menu_pad_open_request.store(0,std::memory_order_release);
        std::lock_guard lock(menu_pad_mutex);
        menu_pad_sample_armed=false;
        for(auto& route:menu_pad_routes)route.armed=false;
    }
    static bool menu_pad_foreground() noexcept {
        const auto hwnd=menu_pad_window.load(std::memory_order_acquire);
        return hwnd&&GetForegroundWindow()==hwnd;
    }
    void menu_controller_set_shortcut_context(bool allowed) noexcept {
        menu_pad_shortcut_context.store(allowed?GetTickCount64():0,std::memory_order_release);
    }
    static bool menu_pad_context_ready(ULONGLONG now) noexcept {
        const auto verified=menu_pad_shortcut_context.load(std::memory_order_acquire);
        return verified&&now-verified<=250;
    }
    static bool menu_pad_take_open_request() noexcept {
        const auto when=menu_pad_open_request.exchange(0,std::memory_order_acq_rel);
        const auto now=GetTickCount64();
        return when&&now-when<=500&&menu_pad_foreground()&&menu_pad_context_ready(now);
    }
    bool menu_controller_native_direction() noexcept {
        if(menu_pad_open.load()||!menu_pad_foreground())return false;
        const auto when=menu_pad_native_edge.exchange(0,std::memory_order_acq_rel);
        return when&&GetTickCount64()-when<=250;
    }
    bool menu_controller_supported() noexcept {
        std::lock_guard lock(menu_pad_mutex);
        return menu_pad_backend_available.load(std::memory_order_acquire)&&menu_pad_sample_time&&GetTickCount64()-menu_pad_sample_time<=500;
    }
    bool menu_controller_back_requested() noexcept {
        return menu_pad_back_allowed&&(ImGui::GetIO().ConfigFlags&ImGuiConfigFlags_NavEnableGamepad)&&
            ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight,false);
    }
    static wouff::menu_pad_state convert_menu_pad(const XINPUT_GAMEPAD& p) noexcept {
        return {p.wButtons,p.bLeftTrigger,p.bRightTrigger,p.sThumbLX,p.sThumbLY,p.sThumbRX,p.sThumbRY};
    }
    template<unsigned I>
    static DWORD WINAPI hook_menu_pad_state(DWORD index,XINPUT_STATE* state){
        const auto caller=reinterpret_cast<std::uintptr_t>(_ReturnAddress());
        const auto result=g_hooking->get_original<hook_menu_pad_state<I>>()(index,state);
        if(!state||index>=menu_pad_routes.size())return result;
        if(menu_pad_backend_poll){
            menu_pad_backend_seen=true;
            // Pinned ImGui polls controller 0. No second player's input can
            // navigate the mod or leak through the controller ownership gate.
            std::lock_guard lock(menu_pad_mutex);
            const bool feed=result==ERROR_SUCCESS&&index==0&&menu_pad_open.load()&&
                menu_pad_foreground()&&menu_pad_sample_armed&&menu_pad_sample_time&&
                GetTickCount64()-menu_pad_sample_time<=500;
            if(result==ERROR_SUCCESS)*state=feed?menu_pad_sample:XINPUT_STATE{};
            return result;
        }
        // Keep external consumers (Steam overlay, OS libraries, other DLLs)
        // untouched. Only an observed direct shipping-executable poll proves
        // this device's gameplay path is isolated.
        if(caller<game_image_begin||caller>=game_image_end||index!=0)return result;
        std::lock_guard lock(menu_pad_mutex);
        auto& route=menu_pad_routes[index];
        const bool ok=result==ERROR_SUCCESS;
        const auto pad=ok?convert_menu_pad(state->Gamepad):wouff::menu_pad_state{};
        const bool foreground=menu_pad_foreground();
        const auto now=GetTickCount64();
        const bool backend_ready=menu_pad_backend_available.load(std::memory_order_acquire);
        const bool already_open=menu_pad_open.load(std::memory_order_acquire);
        if(menu_pad_shortcut.poll(ok&&!already_open&&foreground&&backend_ready&&menu_pad_context_ready(now),pad))
            menu_pad_open_request.store(now,std::memory_order_release);
        const auto request=menu_pad_open_request.load(std::memory_order_acquire);
        const bool open=already_open||(request&&now-request<=500);
        const bool capture=route.poll(open&&backend_ready,foreground,ok,pad);
        if(index==0){
            menu_pad_sample=ok?*state:XINPUT_STATE{};
            menu_pad_sample_time=ok?GetTickCount64():0;
            menu_pad_sample_armed=ok&&route.armed&&open&&foreground;
            if(ok&&!capture&&!open&&foreground&&route.navigation_pressed(pad))
                menu_pad_native_edge.store(GetTickCount64(),std::memory_order_release);
            else if(open||capture||!ok||!foreground)route.nav_held=wouff::menu_pad_navigation(pad);
        }
        if(ok&&capture){
            state->Gamepad={};
            state->dwPacketNumber^=0x80000000u;
        }
        return result;
    }
    static void register_menu_pad_hooks(){
        const auto image=reinterpret_cast<const unsigned char*>(GetModuleHandleW(nullptr));
        if(!image)return;
        const auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
        if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<=0)return;
        const auto nt=reinterpret_cast<const IMAGE_NT_HEADERS*>(image+dos->e_lfanew);
        if(nt->Signature!=IMAGE_NT_SIGNATURE||!nt->OptionalHeader.SizeOfImage)return;
        game_image_begin=reinterpret_cast<std::uintptr_t>(image);
        game_image_end=game_image_begin+nt->OptionalHeader.SizeOfImage;
        constexpr const wchar_t* names[]={L"xinput1_4.dll",L"xinput1_3.dll",L"xinput9_1_0.dll",L"xinput1_2.dll",L"xinput1_1.dll"};
        for(unsigned i=0;i<menu_pad_modules.size();++i){
            auto dll=LoadLibraryExW(names[i],nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
            if(!dll)continue;
            menu_pad_modules[i]=dll;
            auto target=reinterpret_cast<void*>(GetProcAddress(dll,"XInputGetState"));
            if(!target||std::find(menu_pad_targets.begin(),menu_pad_targets.end(),target)!=menu_pad_targets.end())continue;
            menu_pad_targets[i]=target;
            switch(i){
                case 0:hooking::detour_hook_helper::add<hook_menu_pad_state<0>>("MenuPad14",target);break;
                case 1:hooking::detour_hook_helper::add<hook_menu_pad_state<1>>("MenuPad13",target);break;
                case 2:hooking::detour_hook_helper::add<hook_menu_pad_state<2>>("MenuPad910",target);break;
                case 3:hooking::detour_hook_helper::add<hook_menu_pad_state<3>>("MenuPad12",target);break;
                case 4:hooking::detour_hook_helper::add<hook_menu_pad_state<4>>("MenuPad11",target);break;
            }
        }
    }

    // Secondary dashboard text uses the installed Windows italic face.
    // No font files are copied into or redistributed with the mod.
    static ImFont* g_studio_summary_font=nullptr;
    ImFont* studio_summary_font() noexcept { return g_studio_summary_font; }

    static ImFont* load_studio_summary_font(ImFontAtlas* atlas){
        try{
            wchar_t windows_dir[4096]{};
            const auto count=::GetWindowsDirectoryW(windows_dir,4096);
            if(!count||count>=4096)return nullptr;
            const auto path=std::filesystem::path(windows_dir)/L"Fonts"/L"segoeuii.ttf";
            std::ifstream file(path,std::ios::binary|std::ios::ate);
            if(!file)return nullptr;
            const auto length=file.tellg();
            if(length<1024||length>8*1024*1024)return nullptr;
            const auto size=static_cast<int>(length);
            std::unique_ptr<void,decltype(&ImGui::MemFree)> data(ImGui::MemAlloc(size),&ImGui::MemFree);
            if(!data)return nullptr;
            file.seekg(0);
            if(!file.read(static_cast<char*>(data.get()),size))return nullptr;
            const auto* signature=static_cast<const unsigned char*>(data.get());
            if(!(signature[0]==0&&signature[1]==1&&signature[2]==0&&signature[3]==0))return nullptr;
            ImFontConfig config{};
            config.FontDataOwnedByAtlas=true;
            std::strcpy(config.Name,"StudioSummaryItalic17px");
            auto* font=atlas->AddFontFromMemoryTTF(data.get(),size,17.f,&config,atlas->GetGlyphRangesDefault());
            if(font)data.release(); // ImGui owns the font bytes for later atlas builds.
            return font;
        }catch(...){return nullptr;}
    }

    // The game can receive both Win32 mouse messages and raw mouse packets.
    // Track their edges separately (the same physical click can generate both).
    static bool capture_native_mouse(bool open, UINT msg, WPARAM wparam, LPARAM lparam)
    {
        static wouff::native_pointer_input legacy;
        static wouff::native_pointer_input raw_mouse;

        if(msg==WM_KILLFOCUS || (msg==WM_ACTIVATEAPP && !wparam)){
            legacy.focus_lost();
            raw_mouse.focus_lost();
        }

        const unsigned xbutton=HIWORD(wparam)==XBUTTON1?8u:16u;
        switch(msg){
            case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:return legacy.route_buttons(open,1,0);
            case WM_RBUTTONDOWN:case WM_RBUTTONDBLCLK:return legacy.route_buttons(open,2,0);
            case WM_MBUTTONDOWN:case WM_MBUTTONDBLCLK:return legacy.route_buttons(open,4,0);
            case WM_XBUTTONDOWN:case WM_XBUTTONDBLCLK:return legacy.route_buttons(open,xbutton,0);
            case WM_LBUTTONUP:return legacy.route_buttons(open,0,1);
            case WM_RBUTTONUP:return legacy.route_buttons(open,0,2);
            case WM_MBUTTONUP:return legacy.route_buttons(open,0,4);
            case WM_XBUTTONUP:return legacy.route_buttons(open,0,xbutton);
            case WM_MOUSEMOVE:{
                const unsigned held=(wparam&MK_LBUTTON?1u:0u)|(wparam&MK_RBUTTON?2u:0u)|
                    (wparam&MK_MBUTTON?4u:0u)|(wparam&MK_XBUTTON1?8u:0u)|(wparam&MK_XBUTTON2?16u:0u);
                return legacy.route_motion(open,held);
            }
            case WM_MOUSEHOVER:return legacy.route_motion(open,0);
            case WM_MOUSEWHEEL:case WM_MOUSEHWHEEL:return legacy.route_scroll(open);
            case WM_INPUT:{
                RAWINPUT raw{};
                UINT size=sizeof(raw);
                const UINT read=GetRawInputData(reinterpret_cast<HRAWINPUT>(lparam),RID_INPUT,
                    &raw,&size,sizeof(RAWINPUTHEADER));
                if(read==static_cast<UINT>(-1)||read<sizeof(RAWINPUTHEADER)||
                    raw.header.dwType!=RIM_TYPEMOUSE)return false; // Preserve keyboard/HID input.
                const auto f=raw.data.mouse.usButtonFlags;
                const unsigned down=(f&RI_MOUSE_LEFT_BUTTON_DOWN?1u:0u)|
                    (f&RI_MOUSE_RIGHT_BUTTON_DOWN?2u:0u)|(f&RI_MOUSE_MIDDLE_BUTTON_DOWN?4u:0u)|
                    (f&RI_MOUSE_BUTTON_4_DOWN?8u:0u)|(f&RI_MOUSE_BUTTON_5_DOWN?16u:0u);
                const unsigned up=(f&RI_MOUSE_LEFT_BUTTON_UP?1u:0u)|
                    (f&RI_MOUSE_RIGHT_BUTTON_UP?2u:0u)|(f&RI_MOUSE_MIDDLE_BUTTON_UP?4u:0u)|
                    (f&RI_MOUSE_BUTTON_4_UP?8u:0u)|(f&RI_MOUSE_BUTTON_5_UP?16u:0u);
                return (down||up)?raw_mouse.route_buttons(open,down,up):raw_mouse.route_motion(open);
            }
            default:return false;
        }
    }

    static LRESULT static_wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
    {
        if(g_running){
            if(msg==WM_KILLFOCUS||(msg==WM_ACTIVATEAPP&&!wparam)){
                std::lock_guard lock(menu_pad_mutex);
                menu_pad_sample_armed=false;menu_pad_native_edge.store(0);menu_pad_open_request.store(0);
                menu_pad_shortcut_context.store(0);menu_pad_shortcut.ready=false;
                for(auto& route:menu_pad_routes)route.armed=false;
            }
            // Decide before ImGui dispatch: its SetCapture/ReleaseCapture may
            // synchronously re-enter this window procedure.
            const bool consume=capture_native_mouse(g_gui && g_gui->is_open(),msg,wparam,lparam);
            g_renderer->wndproc(hwnd,msg,wparam,lparam);
            if(consume){
                // The system requires default cleanup for foreground WM_INPUT.
                if(msg==WM_INPUT)return DefWindowProcW(hwnd,msg,wparam,lparam);
                if(msg==WM_XBUTTONDOWN||msg==WM_XBUTTONUP||msg==WM_XBUTTONDBLCLK)return TRUE;
                return 0;
            }
        }
        return CallWindowProcW(g_renderer->m_og_wndproc,hwnd,msg,wparam,lparam);
    }

	void renderer::wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
	{
        static wouff::passive_ui_input policy;
        const bool was_open=g_gui && g_gui->is_open();
		for (const auto& cb : m_wndproc_callbacks)
		{
			cb(hwnd, msg, wparam, lparam);
		}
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
	}

	void init_imgui_context(HWND window_handle)
	{
		if (ImGui::GetCurrentContext())
		{
			return;
		}

		ImGui::CreateContext();
		ImGui_ImplWin32_Init(window_handle);
	}

	bool renderer::hook()
	{
		IDXGISwapChain1* swap_chain1{nullptr};
		IDXGISwapChain3* swap_chain{nullptr};
		ID3D12Device* device{nullptr};

		D3D_FEATURE_LEVEL feature_level = D3D_FEATURE_LEVEL_11_0;
		DXGI_SWAP_CHAIN_DESC1 swap_chain_desc1;

		ZeroMemory(&swap_chain_desc1, sizeof(swap_chain_desc1));

		swap_chain_desc1.Format           = DXGI_FORMAT_B8G8R8A8_UNORM;
		swap_chain_desc1.BufferUsage      = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		swap_chain_desc1.SwapEffect       = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
		swap_chain_desc1.BufferCount      = 2;
		swap_chain_desc1.SampleDesc.Count = 1;
		swap_chain_desc1.AlphaMode        = DXGI_ALPHA_MODE_PREMULTIPLIED;
		swap_chain_desc1.Width            = 1;
		swap_chain_desc1.Height           = 1;

		// Manually get D3D12CreateDevice export because the user may be running Windows 7
		const auto d3d12_module = LoadLibraryA("d3d12.dll");
		if (d3d12_module == nullptr)
		{
			LOG(ERROR) << "Failed to load d3d12.dll";
			return false;
		}

		auto d3d12_create_device = (decltype(D3D12CreateDevice)*)GetProcAddress(d3d12_module, "D3D12CreateDevice");
		if (d3d12_create_device == nullptr)
		{
			LOG(ERROR) << "Failed to get D3D12CreateDevice export";
			return false;
		}

		LOG(INFO) << "Creating dummy device";

		if (FAILED(d3d12_create_device(nullptr, feature_level, IID_PPV_ARGS(&device))))
		{
			LOG(ERROR) << "Failed to create D3D12 Dummy device";
			return false;
		}

		LOG(INFO) << "Dummy device: " << HEX_TO_UPPER(device);

		// Manually get CreateDXGIFactory export because the user may be running Windows 7
		const auto dxgi_module = LoadLibraryA("dxgi.dll");
		if (dxgi_module == nullptr)
		{
			LOG(ERROR) << "Failed to load dxgi.dll";
			return false;
		}

		auto create_dxgi_factory = (decltype(CreateDXGIFactory)*)GetProcAddress(dxgi_module, "CreateDXGIFactory");

		if (create_dxgi_factory == nullptr)
		{
			LOG(ERROR) << "Failed to get CreateDXGIFactory export";
			return false;
		}

		LOG(INFO) << "Creating dummy DXGI factory";

		IDXGIFactory4* factory{nullptr};
		if (FAILED(create_dxgi_factory(IID_PPV_ARGS(&factory))))
		{
			LOG(ERROR) << "Failed to create D3D12 Dummy DXGI Factory";
			return false;
		}

		D3D12_COMMAND_QUEUE_DESC queue_desc{};
		queue_desc.Type     = D3D12_COMMAND_LIST_TYPE_DIRECT;
		queue_desc.Priority = 0;
		queue_desc.Flags    = D3D12_COMMAND_QUEUE_FLAG_NONE;
		queue_desc.NodeMask = 0;

		LOG(INFO) << "Creating dummy command queue";

		ID3D12CommandQueue* command_queue{nullptr};
		if (FAILED(device->CreateCommandQueue(&queue_desc, IID_PPV_ARGS(&command_queue))))
		{
			LOG(ERROR) << "Failed to create D3D12 Dummy Command Queue";
			return false;
		}

		LOG(INFO) << "Creating dummy swapchain";

		// used in CreateSwapChainForHwnd fallback
		HWND hwnd = 0;
		WNDCLASSEX wc{};

		auto init_dummy_window = [&]()
		{
			// fallback to CreateSwapChainForHwnd
			wc.cbSize        = sizeof(WNDCLASSEX);
			wc.style         = CS_HREDRAW | CS_VREDRAW;
			wc.lpfnWndProc   = DefWindowProc;
			wc.cbClsExtra    = 0;
			wc.cbWndExtra    = 0;
			wc.hInstance     = GetModuleHandle(NULL);
			wc.hIcon         = NULL;
			wc.hCursor       = NULL;
			wc.hbrBackground = NULL;
			wc.lpszMenuName  = NULL;
			wc.lpszClassName = TEXT("H2M_DX12_DUMMY");
			wc.hIconSm       = NULL;

			::RegisterClassEx(&wc);

			hwnd = ::CreateWindow(wc.lpszClassName, TEXT("H2M Dummy Window"), WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, NULL, NULL, wc.hInstance, NULL);

			swap_chain_desc1.BufferCount        = 3;
			swap_chain_desc1.Width              = 0;
			swap_chain_desc1.Height             = 0;
			swap_chain_desc1.Format             = DXGI_FORMAT_R8G8B8A8_UNORM;
			swap_chain_desc1.Flags              = DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
			swap_chain_desc1.BufferUsage        = DXGI_USAGE_RENDER_TARGET_OUTPUT;
			swap_chain_desc1.SampleDesc.Count   = 1;
			swap_chain_desc1.SampleDesc.Quality = 0;
			swap_chain_desc1.SwapEffect         = DXGI_SWAP_EFFECT_FLIP_DISCARD;
			swap_chain_desc1.AlphaMode          = DXGI_ALPHA_MODE_UNSPECIFIED;
			swap_chain_desc1.Scaling            = DXGI_SCALING_STRETCH;
			swap_chain_desc1.Stereo             = FALSE;
		};

		std::vector<std::function<bool()>> swapchain_attempts{
		    // we call CreateSwapChainForComposition instead of CreateSwapChainForHwnd
		    // because some overlays will have hooks on CreateSwapChainForHwnd
		    // and all we're doing is creating a dummy swapchain
		    // we don't want to screw up the overlay
		    [&]()
		    {
			    return !FAILED(factory->CreateSwapChainForComposition(command_queue, &swap_chain_desc1, nullptr, &swap_chain1));
		    },
		    [&]()
		    {
			    init_dummy_window();

			    return !FAILED(factory->CreateSwapChainForHwnd(command_queue, hwnd, &swap_chain_desc1, nullptr, nullptr, &swap_chain1));
		    },
		    [&]()
		    {
			    return !FAILED(factory->CreateSwapChainForHwnd(command_queue, GetDesktopWindow(), &swap_chain_desc1, nullptr, nullptr, &swap_chain1));
		    },
		};

		bool any_succeed = false;

		for (auto i = 0; i < swapchain_attempts.size(); i++)
		{
			auto& attempt = swapchain_attempts[i];

			try
			{
				LOG(INFO) << "Trying swapchain attempt " << i;

				if (attempt())
				{
					LOG(INFO) << "Created dummy swapchain on attempt " << i;
					any_succeed = true;
					break;
				}
			}
			catch (std::exception& e)
			{
				LOG(ERROR) << "Failed to create dummy swapchain on attempt " << i << " " << e.what();
			}
			catch (...)
			{
				LOG(ERROR) << "Failed to create dummy swapchain on attempt " << i;
			}

			LOG(ERROR) << "Attempt failed " << i;
		}

		if (!any_succeed)
		{
			LOG(ERROR) << "Failed to create D3D12 Dummy Swap Chain";

			if (hwnd)
			{
				::DestroyWindow(hwnd);
			}

			if (wc.lpszClassName != nullptr)
			{
				::UnregisterClass(wc.lpszClassName, wc.hInstance);
			}

			return false;
		}

		LOG(INFO) << "Querying dummy swapchain";

		if (FAILED(swap_chain1->QueryInterface(IID_PPV_ARGS(&swap_chain))))
		{
			LOG(ERROR) << "Failed to retrieve D3D12 DXGI SwapChain";
			return false;
		}

		try
		{
			const auto& ti = typeid(swap_chain1);

			const std::string swapchain_classname = ti.name() ? ti.name() : "";

			LOG(INFO) << "swapchain classname: " << swapchain_classname;
		}
		catch (const std::exception& e)
		{
			LOG(ERROR) << "Failed to get type info: " << e.what();
		}
		catch (...)
		{
			LOG(ERROR) << "Failed to get type info: unknown exception";
		}

		LOG(INFO) << "Finding command queue offset";


		// Find the command queue offset in the swapchain
		for (auto i = 0; i < 512 * sizeof(void*); i += sizeof(void*))
		{
			const auto base = (uintptr_t)swap_chain1 + i;

			// reached the end
			if (IsBadReadPtr((void*)base, sizeof(void*)))
			{
				break;
			}

			auto data = *(ID3D12CommandQueue**)base;

			if (data == command_queue)
			{
				m_command_queue_offset = i;
				LOG(INFO) << "Found command queue offset: " << i;
				break;
			}
		}

		auto target_swapchain = swap_chain;

		// Scan throughout the swapchain for a valid pointer to scan through
		// this is usually only necessary for Proton
		if (m_command_queue_offset == 0)
		{
			bool should_break = false;

			for (auto base = 0; base < 512 * sizeof(void*); base += sizeof(void*))
			{
				const auto pre_scan_base = (uintptr_t)swap_chain1 + base;

				// reached the end
				if (IsBadReadPtr((void*)pre_scan_base, sizeof(void*)))
				{
					break;
				}

				const auto scan_base = *(uintptr_t*)pre_scan_base;

				if (scan_base == 0 || IsBadReadPtr((void*)scan_base, sizeof(void*)))
				{
					continue;
				}

				for (auto i = 0; i < 512 * sizeof(void*); i += sizeof(void*))
				{
					const auto pre_data = scan_base + i;

					if (IsBadReadPtr((void*)pre_data, sizeof(void*)))
					{
						break;
					}

					auto data = *(ID3D12CommandQueue**)pre_data;

					if (data == command_queue)
					{
						// If we hook Streamline's Swapchain, the menu fails to render correctly/flickers
						// So we switch out the swapchain with the internal one owned by Streamline
						// Side note: Even though we are scanning for Proton here,
						// this doubles as an offset scanner for the real swapchain inside Streamline (or FSR3)
						//if (m_using_frame_generation_swapchain)
						{
							target_swapchain = (IDXGISwapChain3*)scan_base;
						}

						m_using_proton_swapchain  = true;
						m_command_queue_offset    = i;
						m_proton_swapchain_offset = base;
						should_break              = true;

						LOG(INFO) << "Proton potentially detected";
						LOG(INFO) << "Found command queue offset: " << i;
						break;
					}
				}

				//if (m_using_proton_swapchain || should_break)
				if (should_break)
				{
					break;
				}
			}
		}

		if (m_command_queue_offset == 0)
		{
			LOG(ERROR) << "Failed to find command queue offset";
			return false;
		}

		void** swapchain_vtable     = *reinterpret_cast<void***>(target_swapchain);
		void** dxgi_factory_vtable  = *reinterpret_cast<void***>(factory);
		void** command_queue_vtable = *reinterpret_cast<void***>(command_queue);

		device->Release();
		command_queue->Release();
		factory->Release();
		swap_chain1->Release();
		swap_chain->Release();

		if (hwnd)
		{
			::DestroyWindow(hwnd);
		}

		if (wc.lpszClassName != nullptr)
		{
			::UnregisterClass(wc.lpszClassName, wc.hInstance);
		}

		hooking::detour_hook_helper::add<hook_CreateSwapChain>("CSC", dxgi_factory_vtable[10]);
		hooking::detour_hook_helper::add<hook_CreateSwapChainForHwnd>("CSCFH", dxgi_factory_vtable[15]);
		hooking::detour_hook_helper::add<hook_CreateSwapChainForCoreWindow>("CSCFCW", dxgi_factory_vtable[16]);
		hooking::detour_hook_helper::add<hook_CreateSwapChainForComposition>("CSCFC", dxgi_factory_vtable[24]);

		hooking::detour_hook_helper::add<hook_Present>("P", swapchain_vtable[8]);
		hooking::detour_hook_helper::add<hook_Present1>("P1", swapchain_vtable[22]);

		hooking::detour_hook_helper::add<hook_ResizeBuffers>("RB", swapchain_vtable[13]);
		hooking::detour_hook_helper::add<hook_ResizeBuffers1>("RB1", swapchain_vtable[39]);

		register_menu_pad_hooks();
		return true;
	}

	void renderer::init_fonts()
	{
		folder windows_fonts(std::filesystem::path(std::getenv("SYSTEMROOT")) / "Fonts");

		file font_file_path = windows_fonts.get_file("./msyh.ttc");
		if (!font_file_path.exists())
		{
			font_file_path = windows_fonts.get_file("./msyh.ttf");
		}
		auto font_file            = std::ifstream(font_file_path.get_path(), std::ios::binary | std::ios::ate);
		const auto font_data_size = static_cast<int>(font_file.tellg());
		const auto font_data      = std::make_unique<uint8_t[]>(font_data_size);

		font_file.seekg(0);
		font_file.read(reinterpret_cast<char*>(font_data.get()), font_data_size);
		font_file.close();

		auto& io = ImGui::GetIO();

		io.ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
		io.ConfigFlags &= ~ImGuiConfigFlags_NoMouseCursorChange;

		{
			ImFontConfig fnt_cfg{};
			fnt_cfg.FontDataOwnedByAtlas = false;
			strcpy(fnt_cfg.Name, "Fnt20px");

			io.Fonts->AddFontFromMemoryTTF(const_cast<uint8_t*>(font_storopia),
			                               sizeof(font_storopia),
			                               20.f,
			                               &fnt_cfg,
			                               io.Fonts->GetGlyphRangesDefault());
			fnt_cfg.MergeMode = true;
			io.Fonts->AddFontFromMemoryTTF(font_data.get(), font_data_size, 20.f, &fnt_cfg, ImGui::GetIO().Fonts->GetGlyphRangesChineseSimplifiedCommon());
			io.Fonts->AddFontFromMemoryTTF(font_data.get(), font_data_size, 20.f, &fnt_cfg, ImGui::GetIO().Fonts->GetGlyphRangesCyrillic());
			io.Fonts->Build();
		}

		{
			ImFontConfig fnt_cfg{};
			fnt_cfg.FontDataOwnedByAtlas = false;
			strcpy(fnt_cfg.Name, "Fnt28px");

			font_title = io.Fonts->AddFontFromMemoryTTF(const_cast<uint8_t*>(font_storopia), sizeof(font_storopia), 28.f, &fnt_cfg);
			fnt_cfg.MergeMode = true;
			io.Fonts->AddFontFromMemoryTTF(font_data.get(), font_data_size, 28.f, &fnt_cfg, ImGui::GetIO().Fonts->GetGlyphRangesChineseSimplifiedCommon());
			io.Fonts->AddFontFromMemoryTTF(font_data.get(), font_data_size, 28.f, &fnt_cfg, ImGui::GetIO().Fonts->GetGlyphRangesCyrillic());
			io.Fonts->Build();
		}

		{
			ImFontConfig fnt_cfg{};
			fnt_cfg.FontDataOwnedByAtlas = false;
			strcpy(fnt_cfg.Name, "Fnt24px");

			font_sub_title = io.Fonts->AddFontFromMemoryTTF(const_cast<uint8_t*>(font_storopia), sizeof(font_storopia), 24.f, &fnt_cfg);
			fnt_cfg.MergeMode = true;
			io.Fonts->AddFontFromMemoryTTF(font_data.get(), font_data_size, 24.f, &fnt_cfg, ImGui::GetIO().Fonts->GetGlyphRangesChineseSimplifiedCommon());
			io.Fonts->AddFontFromMemoryTTF(font_data.get(), font_data_size, 24.f, &fnt_cfg, ImGui::GetIO().Fonts->GetGlyphRangesCyrillic());
			io.Fonts->Build();
		}

		{
			ImFontConfig fnt_cfg{};
			fnt_cfg.FontDataOwnedByAtlas = false;
			strcpy(fnt_cfg.Name, "Fnt18px");

			font_small = io.Fonts->AddFontFromMemoryTTF(const_cast<uint8_t*>(font_storopia), sizeof(font_storopia), 18.f, &fnt_cfg);
			fnt_cfg.MergeMode = true;
			io.Fonts->AddFontFromMemoryTTF(font_data.get(), font_data_size, 18.f, &fnt_cfg, ImGui::GetIO().Fonts->GetGlyphRangesChineseSimplifiedCommon());
			io.Fonts->AddFontFromMemoryTTF(font_data.get(), font_data_size, 18.f, &fnt_cfg, ImGui::GetIO().Fonts->GetGlyphRangesCyrillic());
			io.Fonts->Build();
		}

        // Add this face once during atlas initialization, never in the render loop.
        g_studio_summary_font=load_studio_summary_font(io.Fonts);
        if(g_studio_summary_font)io.Fonts->Build();
        else g_studio_summary_font=font_small; // Compact regular face if the OS italic is unavailable.

		{
			ImFontConfig font_icons_cfg{};
			font_icons_cfg.FontDataOwnedByAtlas = false;
			std::strcpy(font_icons_cfg.Name, "Icons");
			font_icon = io.Fonts->AddFontFromMemoryTTF(const_cast<uint8_t*>(font_icons), sizeof(font_icons), 24.f, &font_icons_cfg);
		}
	}

	void renderer::init()
	{
		hook();
	}

	renderer::renderer()
	{
		g_renderer = this;

		init();
	}

	renderer::~renderer()
	{
        // Main worker disables hooks, then destroys the renderer before
        // FreeLibraryAndExitThread. Join HTTP worker here, not in CRT detach.
        stop_leaderboard_client();
        menu_pad_open.store(false);
        menu_pad_window.store(nullptr);
        for(auto dll:menu_pad_modules)if(dll)FreeLibrary(dll);
		g_renderer = nullptr;
	}

	bool renderer::add_init_callback(init_callback callback)
	{
		m_init_callbacks.push_back(callback);

		return true;
	}

	bool renderer::add_dx_callback(dx_callback callback)
	{
		m_dx_callbacks.push_back(callback);

		std::sort(m_dx_callbacks.begin(),
		          m_dx_callbacks.end(),
		          [](dx_callback& a, dx_callback& b)
		          {
			          return a.m_priority < b.m_priority;
		          });

		return true;
	}

	void renderer::remove_wndproc_callback(size_t callback_index)
	{
		m_wndproc_callbacks.erase(m_wndproc_callbacks.begin() + callback_index);
	}

	size_t renderer::add_wndproc_callback(wndproc_callback callback)
	{
		m_wndproc_callbacks.emplace_back(callback);

		// Returns index of the just added element.

		return m_wndproc_callbacks.size() - 1;
	}

	struct ImDrawDataSnapshotEntry
	{
		ImDrawList* SrcCopy = NULL; // Drawlist owned by main context
		ImDrawList* OurCopy = NULL; // Our copy
		double LastUsedTime = 0.0;
	};

	struct ImDrawDataSnapshot
	{
		// Members
		ImDrawData DrawData;
		ImPool<ImDrawDataSnapshotEntry> Cache;
		float MemoryCompactTimer = 20.0f; // Discard unused data after 20 seconds

		// Functions
		~ImDrawDataSnapshot()
		{
			Clear();
		}

		void Clear();
		void SnapUsingSwap(ImDrawData* src, double current_time); // Efficient snapshot by swapping data, meaning "src_list" is unusable.

		//void                          SnapUsingCopy(ImDrawData* src, double current_time); // Deep-copy snapshop

		// Internals
		ImGuiID GetDrawListID(ImDrawList* src_list)
		{
			return ImHashData(&src_list, sizeof(src_list));
		} // Hash pointer

		ImDrawDataSnapshotEntry* GetOrAddEntry(ImDrawList* src_list)
		{
			return Cache.GetOrAddByKey(GetDrawListID(src_list));
		}
	};

	void ImDrawDataSnapshot::Clear()
	{
		for (int n = 0; n < Cache.GetMapSize(); n++)
		{
			if (ImDrawDataSnapshotEntry* entry = Cache.TryGetMapData(n))
			{
				IM_DELETE(entry->OurCopy);
			}
		}
		Cache.Clear();
		DrawData.Clear();
	}

	void ImDrawDataSnapshot::SnapUsingSwap(ImDrawData* src, double current_time)
	{
		ImDrawData* dst = &DrawData;
		IM_ASSERT(src != dst && src->Valid);

		// Copy all fields except CmdLists[]
		ImVector<ImDrawList*> backup_draw_list;
		backup_draw_list.swap(src->CmdLists);

		*dst = *src;
		backup_draw_list.swap(src->CmdLists);

		// Swap and mark as used
		for (ImDrawList* src_list : src->CmdLists)
		{
			ImDrawDataSnapshotEntry* entry = GetOrAddEntry(src_list);
			if (entry->OurCopy == NULL)
			{
				entry->SrcCopy = src_list;
				entry->OurCopy = IM_NEW(ImDrawList)(src_list->_Data);
			}
			IM_ASSERT(entry->SrcCopy == src_list);
			entry->SrcCopy->CmdBuffer.swap(entry->OurCopy->CmdBuffer); // Cheap swap
			entry->SrcCopy->IdxBuffer.swap(entry->OurCopy->IdxBuffer);
			entry->SrcCopy->VtxBuffer.swap(entry->OurCopy->VtxBuffer);
			entry->SrcCopy->CmdBuffer.reserve(entry->OurCopy->CmdBuffer.Capacity); // Preserve bigger size to avoid reallocs for two consecutive frames
			entry->SrcCopy->IdxBuffer.reserve(entry->OurCopy->IdxBuffer.Capacity);
			entry->SrcCopy->VtxBuffer.reserve(entry->OurCopy->VtxBuffer.Capacity);
			entry->LastUsedTime = current_time;
			dst->CmdLists.push_back(entry->OurCopy);
		}

		// Cleanup unused data
		const double gc_threshold = current_time - MemoryCompactTimer;
		for (int n = 0; n < Cache.GetMapSize(); n++)
		{
			if (ImDrawDataSnapshotEntry* entry = Cache.TryGetMapData(n))
			{
				if (entry->LastUsedTime > gc_threshold)
				{
					continue;
				}
				IM_DELETE(entry->OurCopy);
				Cache.Remove(GetDrawListID(entry->SrcCopy), entry);
			}
		}
	};

	void renderer::render_imgui(IDXGISwapChain3* pSwapChain)
	{
		static bool init = true;
		if (init)
		{
			init = false;

			pSwapChain->GetHwnd(&g_renderer->m_window_handle);
            menu_pad_window.store(g_renderer->m_window_handle,std::memory_order_release);
			init_imgui_context(g_renderer->m_window_handle);

			auto file_path                             = g_file_manager.get_project_file("./imgui.ini").get_path();
			static std::string path                    = file_path.make_preferred().string();
			ImGui::GetCurrentContext()->IO.IniFilename = path.c_str();

			g_renderer->init_fonts();

			static gui g_gui{};

			for (const auto& init_cb : g_renderer->m_init_callbacks)
			{
				if (init_cb)
				{
					init_cb();
				}
			}

			g_renderer->m_og_wndproc = WNDPROC(SetWindowLongPtrW(g_renderer->m_window_handle, GWLP_WNDPROC, LONG_PTR(&static_wndproc)));

			LOG(INFO) << "render_imgui: init done";
		}

		{
			if (m_using_proton_swapchain)
			{
				const auto real_swapchain = *(uintptr_t*)((uintptr_t)pSwapChain + m_proton_swapchain_offset);
				m_command_queue           = *(ID3D12CommandQueue**)(real_swapchain + m_command_queue_offset);
			}
			else
			{
				m_command_queue = *(ID3D12CommandQueue**)((uintptr_t)pSwapChain + m_command_queue_offset);
			}
		}

        if(g_overlayFenceFailed)return;
		if (!ImGui::GetIO().BackendRendererUserData)
		{
			DXGI_SWAP_CHAIN_DESC sdesc;
			if(FAILED(pSwapChain->GetDesc(&sdesc)))return;
			BuildRendererUserData(pSwapChain, sdesc.BufferCount);
		}

        if(g_overlayFenceFailed||!ImGui::GetIO().BackendRendererUserData||!g_overlayFence||g_overlayFenceValues.empty()||gMainRenderTargetResource.empty())return;
		if (!gMainRenderTargetResource[0])
		{
			DXGI_SWAP_CHAIN_DESC sdesc;
			if(FAILED(pSwapChain->GetDesc(&sdesc)))return;
			create_render_target(pSwapChain, sdesc.BufferCount);
            if(g_overlayFenceFailed)return;
		}

		if (ImGui::GetCurrentContext() && m_command_queue && gMainRenderTargetResource[0])
		{
			ImGui_ImplDX12_NewFrame();
            if(menu_pad_take_open_request()&&g_gui&&!g_gui->is_open())g_gui->toggle(true);
			menu_pad_back_allowed=!ImGui::IsAnyItemActive()&&!ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopupId|ImGuiPopupFlags_AnyPopupLevel);
            menu_pad_backend_seen=false;
            menu_pad_backend_poll=true;
            ImGui_ImplWin32_NewFrame();
            menu_pad_backend_poll=false;
            if(menu_pad_backend_seen)menu_pad_backend_available.store(true,std::memory_order_release);
            auto& menu_io=ImGui::GetIO();
            if(menu_pad_backend_seen&&menu_pad_open.load()&&menu_pad_foreground()&&menu_controller_supported())menu_io.ConfigFlags|=ImGuiConfigFlags_NavEnableGamepad;
            else menu_io.ConfigFlags&=~ImGuiConfigFlags_NavEnableGamepad;

			ImGui::NewFrame();

			for (const auto& cb : g_renderer->m_dx_callbacks)
			{
				cb.m_callback();
			}

			ImGui::Render();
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
            if(FAILED(commandAllocator->Reset())){g_overlayFenceFailed=true;return;}

			D3D12_RESOURCE_BARRIER barrier = {};
			barrier.Flags                  = D3D12_RESOURCE_BARRIER_FLAG_NONE;
			barrier.Transition.pResource   = gMainRenderTargetResource[backBufferIdx];
			barrier.Transition.StateAfter  = D3D12_RESOURCE_STATE_RENDER_TARGET;
			barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
			barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
			barrier.Type                   = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            if(FAILED(gPd3DCommandList->Reset(commandAllocator,nullptr))){g_overlayFenceFailed=true;return;}
			gPd3DCommandList->ResourceBarrier(1, &barrier);

			gPd3DCommandList->OMSetRenderTargets(1, &gMainRenderTargetDescriptor[backBufferIdx], FALSE, nullptr);
			gPd3DCommandList->SetDescriptorHeaps(1, &gPd3DSrvDescHeap);
            // Workaround for AMD DX12 corruption with an exactly opaque
            // packed ImGui vertex color. Preserve RGB and every alpha < 255.
            for(int listIndex=0;listIndex<draw->CmdListsCount;++listIndex){
                auto* list=draw->CmdLists[listIndex];
                for(int vertexIndex=0;vertexIndex<list->VtxBuffer.Size;++vertexIndex){
                    auto& color=list->VtxBuffer[vertexIndex].col;
                    if((color&IM_COL32_A_MASK)==IM_COL32_A_MASK)
                        color&=~(ImU32(1)<<IM_COL32_A_SHIFT);
                }
            }
			ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), gPd3DCommandList);
            ++g_overlaySubmitCount;
			barrier.Transition.StateAfter  = D3D12_RESOURCE_STATE_PRESENT;
			barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
			gPd3DCommandList->ResourceBarrier(1, &barrier);
            if(FAILED(gPd3DCommandList->Close())){g_overlayFenceFailed=true;return;}

			m_command_queue->ExecuteCommandLists(1, reinterpret_cast<ID3D12CommandList* const*>(&gPd3DCommandList));
            const auto value=++g_overlayFenceCounter;
            g_overlayFenceValues[slot]=value;
            if(FAILED(m_command_queue->Signal(g_overlayFence,value)))g_overlayFenceFailed=true;
		}
	}
} // namespace big
