#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <d3d11.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <algorithm>
#include <cstdlib>
#include <cwchar>

#include "imgui.h"
#include "imgui_internal.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"
#include "menu.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace {
using Microsoft::WRL::ComPtr;

// Paint the normal window immediately, even on a cold graphics-driver start.
bool opening = true;

LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM wp, LPARAM lp) {
    if (ImGui_ImplWin32_WndProcHandler(hwnd, message, wp, lp)) return 1;
    switch (message) {
    case WM_PAINT:
        if (opening) {
            PAINTSTRUCT paint{};
            HDC dc = BeginPaint(hwnd, &paint);
            RECT rect{};
            GetClientRect(hwnd, &rect);
            SetDCBrushColor(dc, RGB(29, 21, 49));
            FillRect(dc, &rect, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
            SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, RGB(236, 227, 255));
            DrawTextW(dc, L"Opening Fatality menu\u2026", -1, &rect,
                      DT_SINGLELINE | DT_CENTER | DT_VCENTER);
            EndPaint(hwnd, &paint);
            return 0;
        }
        break;
    case WM_SYSCOMMAND:
        if ((wp & 0xfff0) == SC_KEYMENU || (wp & 0xfff0) == SC_MAXIMIZE) return 0;
        break;
    case WM_CLOSE:
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wp, lp);
}

HWND create_window(HINSTANCE instance) {
    WNDCLASSW wc{};
    wc.hInstance = instance;
    wc.lpfnWndProc = window_proc;
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(101));
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    wc.lpszClassName = L"FatalityMenuWindow";
    if (!RegisterClassW(&wc)) return nullptr;

    RECT area{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    const int x = area.left + (area.right - area.left - menu::Width) / 2;
    const int y = area.top + (area.bottom - area.top - menu::Height) / 2;
    return CreateWindowExW(WS_EX_APPWINDOW, wc.lpszClassName, L"Opening Fatality menu",
        WS_POPUP | WS_SYSMENU | WS_MINIMIZEBOX, x, y, menu::Width, menu::Height,
        nullptr, nullptr, instance, nullptr);
}

// The fixed DXGI backbuffer stretches to the window's client rectangle. Keep
// layout and input in the original logical coordinates at every window size.
struct WindowScale {
    ImU32 next_event = 0;

    void update(HWND hwnd) {
        MONITORINFO monitor{sizeof(MONITORINFO)};
        RECT current{};
        if (!GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor) ||
            !GetWindowRect(hwnd, &current)) return;
        const RECT& area = monitor.rcWork;
        const int level = std::clamp(menu::scale_index(), 1, 5);
        float factor = 1.f + .25f * (level - 1);
        factor = std::min(factor, float(area.right - area.left) / menu::Width);
        factor = std::min(factor, float(area.bottom - area.top) / menu::Height);
        const LONG w = LONG(menu::Width * factor + .5f);
        const LONG h = LONG(menu::Height * factor + .5f);
        if (w == current.right - current.left && h == current.bottom - current.top) return;
        const LONG x = std::clamp(current.left + (current.right - current.left - w) / 2,
                                  area.left, area.right - w);
        const LONG y = std::clamp(current.top + (current.bottom - current.top - h) / 2,
                                  area.top, area.bottom - h);
        SetWindowPos(hwnd, nullptr, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
        // Re-evaluate hover immediately, even when the pointer stays still.
        POINT pt{};
        if (GetCursorPos(&pt) && ScreenToClient(hwnd, &pt))
            ImGui::GetIO().AddMousePosEvent(float(pt.x), float(pt.y));
    }

    void new_frame() {
        ImGui_ImplWin32_NewFrame();
        ImGuiContext& ctx = *ImGui::GetCurrentContext();
        ImGuiIO& io = ctx.IO;
        const ImVec2 physical = io.DisplaySize;
        io.DisplaySize = ImVec2(float(menu::Width), float(menu::Height));
        // Win32 supplies mouse coordinates from messages and from its frame
        // polling fallback. ImGui can keep some events queued for later frames.
        // Transform each newly arrived position only once, before hit testing.
        if (physical.x > 0 && physical.y > 0) {
            for (auto& event : ctx.InputEventsQueue) {
                if (event.EventId < next_event || event.Type != ImGuiInputEventType_MousePos) continue;
                auto& pt = event.MousePos;
                if (pt.PosX <= -FLT_MAX || pt.PosY <= -FLT_MAX) continue;
                pt.PosX *= io.DisplaySize.x / physical.x;
                pt.PosY *= io.DisplaySize.y / physical.y;
            }
        }
        next_event = ctx.InputEventsNextEventId;
    }
};

// The Win32 backend owns mouse capture. Decide who handles a press after all
// widgets have registered their hit boxes, and keep that decision until release.
struct WindowDrag {
    bool moving = false;
    POINT offset{};

    void update(HWND hwnd) {
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left) || GetCapture() != hwnd) {
            moving = false;
            return;
        }
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            moving = ImGui::IsMousePosValid() && !ImGui::IsAnyItemHovered() &&
                     !ImGui::IsAnyItemActive() && !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup);
            if (moving) moving = GetCursorPos(&offset) && ScreenToClient(hwnd, &offset);
        }
        POINT mouse{};
        if (moving && GetCursorPos(&mouse)) {
            SetWindowPos(hwnd, nullptr, mouse.x - offset.x, mouse.y - offset.y, 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
    }
};

bool encode_png(const wchar_t* path, const D3D11_MAPPED_SUBRESOURCE& pixels) {
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
    return SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                      IID_PPV_ARGS(&factory))) &&
           SUCCEEDED(factory->CreateStream(&stream)) &&
           SUCCEEDED(stream->InitializeFromFilename(path, GENERIC_WRITE)) &&
           SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) &&
           SUCCEEDED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache)) &&
           SUCCEEDED(encoder->CreateNewFrame(&frame, nullptr)) &&
           SUCCEEDED(frame->Initialize(nullptr)) &&
           SUCCEEDED(frame->SetSize(menu::Width, menu::Height)) &&
           SUCCEEDED(frame->SetPixelFormat(&format)) && format == GUID_WICPixelFormat32bppBGRA &&
           SUCCEEDED(frame->WritePixels(menu::Height, pixels.RowPitch, pixels.RowPitch * menu::Height,
                                        static_cast<BYTE*>(pixels.pData))) &&
           SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}

struct Renderer {
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    ComPtr<IDXGISwapChain> chain;
    ComPtr<ID3D11Texture2D> surface;
    ComPtr<ID3D11RenderTargetView> target;

    bool init(HWND hwnd) {
        constexpr DXGI_FORMAT format = DXGI_FORMAT_B8G8R8A8_UNORM;
        constexpr UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
        if (hwnd) {
            DXGI_SWAP_CHAIN_DESC desc{};
            desc.BufferDesc.Width = menu::Width;
            desc.BufferDesc.Height = menu::Height;
            desc.BufferDesc.Format = format;
            desc.SampleDesc.Count = 1;
            desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            desc.BufferCount = 2;
            desc.OutputWindow = hwnd;
            desc.Windowed = TRUE;
            desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
            auto create = [&](D3D_DRIVER_TYPE driver) {
                return D3D11CreateDeviceAndSwapChain(nullptr, driver, nullptr, flags, nullptr, 0,
                    D3D11_SDK_VERSION, &desc, &chain, &device, nullptr, &context);
            };
            if (FAILED(create(D3D_DRIVER_TYPE_HARDWARE)) && FAILED(create(D3D_DRIVER_TYPE_WARP)))
                return false;
            ComPtr<IDXGIFactory> factory;
            if (SUCCEEDED(chain->GetParent(IID_PPV_ARGS(&factory))))
                factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);
            if (FAILED(chain->GetBuffer(0, IID_PPV_ARGS(&surface)))) return false;
        } else {
            // Offscreen capture has no window, swap chain or dependency on a physical GPU.
            if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags, nullptr,
                0, D3D11_SDK_VERSION, &device, nullptr, &context))) return false;
            D3D11_TEXTURE2D_DESC desc{};
            desc.Width = menu::Width;
            desc.Height = menu::Height;
            desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
            desc.Format = format;
            desc.BindFlags = D3D11_BIND_RENDER_TARGET;
            if (FAILED(device->CreateTexture2D(&desc, nullptr, &surface))) return false;
        }
        return SUCCEEDED(device->CreateRenderTargetView(surface.Get(), nullptr, &target));
    }

    void render() {
        constexpr float clear[] = { 0.04f, 0.035f, 0.08f, 1.0f };
        context->OMSetRenderTargets(1, target.GetAddressOf(), nullptr);
        context->ClearRenderTargetView(target.Get(), clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    }

    bool save(const wchar_t* path) {
        D3D11_TEXTURE2D_DESC desc{};
        surface->GetDesc(&desc);
        desc.Usage = D3D11_USAGE_STAGING;
        desc.BindFlags = 0;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Texture2D> staging;
        if (FAILED(device->CreateTexture2D(&desc, nullptr, &staging))) return false;
        context->CopyResource(staging.Get(), surface.Get());
        D3D11_MAPPED_SUBRESOURCE pixels{};
        if (FAILED(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &pixels))) return false;
        const bool ok = encode_png(path, pixels);
        context->Unmap(staging.Get(), 0);
        return ok;
    }
};

int run(HWND hwnd, const wchar_t* path, int tab, int sub, bool test_window = false) {
    Renderer renderer;
    if (!renderer.init(hwnd)) return 2;
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    if (hwnd && !ImGui_ImplWin32_Init(hwnd)) {
        ImGui::DestroyContext();
        return 3;
    }
    if (!ImGui_ImplDX11_Init(renderer.device.Get(), renderer.context.Get())) {
        if (hwnd) ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        return 3;
    }

    menu::init();
    if (path) {
        io.DisplaySize = ImVec2(float(menu::Width), float(menu::Height));
        io.DeltaTime = 1.f / 60.f;
        menu::select_page(tab, sub);
    }

    WindowScale scale;
    WindowDrag drag;
    // A window test passes only after visible frames and a normal WM_CLOSE.
    int result = test_window ? 6 : 0;
    const ULONGLONG started = GetTickCount64();
    int visible_frames = 0;
    bool occluded = false;
    for (unsigned frame = 0; ; ++frame) {
        if (hwnd) {
            MSG message{};
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
                if (message.message == WM_QUIT) break;
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
            if (message.message == WM_QUIT) break;
            if (test_window && GetTickCount64() - started > 15000) break;
            if (IsIconic(hwnd)) {
                if (test_window) break;
                WaitMessage();
                continue;
            }
            if (occluded && renderer.chain->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED) {
                Sleep(50);
                continue;
            }
        }

        ImGui_ImplDX11_NewFrame();
        if (hwnd) {
            if (!drag.moving) scale.update(hwnd);
            scale.new_frame();
        }
        ImGui::NewFrame();
        menu::draw();
        if (hwnd) drag.update(hwnd);
        ImGui::Render();
        if (path && frame < 23) continue; // Let layout and short transitions settle.
        renderer.render();
        if (path) {
            if (!renderer.save(path)) result = 4;
            break;
        }
        if (menu::wants_close()) break;
        const HRESULT hr = renderer.chain->Present(1, 0);
        if (FAILED(hr)) {
            result = 5;
            break;
        }
        occluded = hr == DXGI_STATUS_OCCLUDED;
        if (opening && !occluded) {
            opening = false;
            SetWindowTextW(hwnd, L"Fatality");
        }
        if (test_window && hr == S_OK && IsWindowVisible(hwnd) && !IsIconic(hwnd) &&
            MonitorFromWindow(hwnd, MONITOR_DEFAULTTONULL) && ImGui::GetDrawData()->TotalVtxCount > 0 &&
            ++visible_frames == 10) {
            if (!PostMessageW(hwnd, WM_CLOSE, 0, 0)) break;
            result = 0;
        }
    }
    ImGui_ImplDX11_Shutdown();
    if (hwnd) ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    return result;
}
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) return 1;
    const bool capture = argc > 1 && wcscmp(argv[1], L"--capture") == 0;
    const bool test_window = argc > 1 && wcscmp(argv[1], L"--window-test") == 0;
    int result = 1;
    if (capture) {
        if (argc >= 3 && SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) {
            result = run(nullptr, argv[2], argc > 3 ? _wtoi(argv[3]) : 0,
                         argc > 4 ? _wtoi(argv[4]) : 0);
            CoUninitialize();
        }
    } else {
        ImGui_ImplWin32_EnableDpiAwareness();
        if (HWND hwnd = create_window(instance)) {
            ShowWindow(hwnd, SW_SHOWNORMAL);
            if (!IsWindowVisible(hwnd) || IsIconic(hwnd)) ShowWindow(hwnd, SW_RESTORE);
            UpdateWindow(hwnd);
            result = run(hwnd, nullptr, 0, 0, test_window);
            DestroyWindow(hwnd);
        }
        if (result && !test_window) {
            const wchar_t* error = result == 1 ? L"Windows could not create the menu window." :
                                   result == 2 ? L"Direct3D 11 could not initialize a display device." :
                                   result == 3 ? L"Dear ImGui could not initialize the menu." :
                                                 L"Direct3D 11 could not display the menu frame.";
            MessageBoxW(nullptr, error, L"Fatality", MB_ICONERROR);
        }
    }
    LocalFree(argv);
    return result;
}
