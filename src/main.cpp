#include "AppInfo.h"
#include "AppIcon.h"
#include "Localization.h"
#include "InputProcessor.h"
#include "ValveHid.h"
#include "SettingsTabs.h"
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

#include <SDL3/SDL.h>
#include <d3d11.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <chrono>
#include <string>

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_CAPTION_COLOR
#define DWMWA_CAPTION_COLOR 35
#endif

#define WM_TRAYICON (WM_USER + 1)
#define ID_TRAY_SHOW 1001
#define ID_TRAY_EXIT 1002

static ID3D11Device* g_pd3dDevice = nullptr;
static ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
static IDXGISwapChain* g_pSwapChain = nullptr;
static ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;
static NOTIFYICONDATAW g_nid{};
static HICON g_appIcon = nullptr;
static bool g_appRunning = true;
static AppLanguage g_currentLang = AppLanguage::Russian;
static HWND g_osdHwnd = nullptr;
static float g_osdTimer = 0.0f;
static AppMode g_osdMode = AppMode::Desktop;

LRESULT WINAPI OsdWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hWnd, &ps);
        RECT rc{};
        GetClientRect(hWnd, &rc);

        // Заливаем углы ключевым цветом прозрачности RGB(1, 2, 3)
        HBRUSH keyBrush = CreateSolidBrush(RGB(1, 2, 3));
        FillRect(hdc, &rc, keyBrush);
        DeleteObject(keyBrush);

        bool isGame = (g_osdMode == AppMode::Game);
        HBRUSH bgBrush = CreateSolidBrush(isGame ? RGB(22, 115, 82) : RGB(20, 95, 165));
        HPEN borderPen = CreatePen(PS_SOLID, 2, isGame ? RGB(65, 220, 155) : RGB(80, 180, 255));
        HGDIOBJ oldBrush = SelectObject(hdc, bgBrush);
        HGDIOBJ oldPen = SelectObject(hdc, borderPen);

        RoundRect(hdc, rc.left + 1, rc.top + 1, rc.right - 1, rc.bottom - 1, 18, 18);

        SelectObject(hdc, oldPen);
        SelectObject(hdc, oldBrush);
        DeleteObject(bgBrush);
        DeleteObject(borderPen);

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(245, 250, 255));
        HFONT hFont = CreateFontW(21, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        HGDIOBJ oldFont = SelectObject(hdc, hFont);

        const wchar_t* label = L"";
        if (g_currentLang == AppLanguage::Russian) {
            label = isGame ? L"🎮  ИГРОВОЙ РЕЖИМ (Xbox 360)" : L"🖱  РЕЖИМ РАБОЧЕГО СТОЛА";
        } else {
            label = isGame ? L"🎮  GAME MODE (Xbox 360)" : L"🖱  DESKTOP MODE";
        }
        DrawTextW(hdc, label, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SelectObject(hdc, oldFont);
        DeleteObject(hFont);
        EndPaint(hWnd, &ps);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

void ApplyDarkTitleBar(HWND hwnd) {
    BOOL useDark = TRUE;
    DwmSetWindowAttribute(hwnd, 20, &useDark, sizeof(useDark));
    DWORD cornerPref = 2; // DWMWCP_ROUND
    DwmSetWindowAttribute(hwnd, 33, &cornerPref, sizeof(cornerPref));
    COLORREF borderColor = RGB(45, 75, 115);
    DwmSetWindowAttribute(hwnd, 34, &borderColor, sizeof(borderColor)); // DWMWA_BORDER_COLOR
}

void ApplySteamInputTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowPadding     = ImVec2(20, 16);
    style.FramePadding      = ImVec2(12, 8);
    style.ItemSpacing       = ImVec2(14, 12);
    style.ItemInnerSpacing  = ImVec2(8, 6);
    style.WindowRounding    = 0.0f;
    style.ChildRounding     = 10.0f;
    style.FrameRounding     = 6.0f;
    style.GrabRounding      = 12.0f;
    style.GrabMinSize       = 16.0f;
    style.TabRounding       = 6.0f;
    style.ScrollbarRounding = 8.0f;
    style.ChildBorderSize   = 1.0f;
    style.FrameBorderSize   = 0.0f;

    ImVec4* c = style.Colors;
    c[ImGuiCol_WindowBg]         = ImVec4(0.06f, 0.08f, 0.11f, 1.00f);
    c[ImGuiCol_ChildBg]          = ImVec4(0.09f, 0.12f, 0.16f, 1.00f);
    c[ImGuiCol_Border]           = ImVec4(0.18f, 0.25f, 0.34f, 0.70f);
    c[ImGuiCol_FrameBg]          = ImVec4(0.13f, 0.17f, 0.23f, 1.00f);
    c[ImGuiCol_FrameBgHovered]   = ImVec4(0.17f, 0.23f, 0.31f, 1.00f);
    c[ImGuiCol_FrameBgActive]    = ImVec4(0.20f, 0.28f, 0.38f, 1.00f);
    c[ImGuiCol_Tab]              = ImVec4(0.11f, 0.15f, 0.20f, 1.00f);
    c[ImGuiCol_TabHovered]       = ImVec4(0.14f, 0.45f, 0.78f, 1.00f);
    c[ImGuiCol_TabActive]        = ImVec4(0.10f, 0.62f, 1.00f, 1.00f);
    c[ImGuiCol_SliderGrab]       = ImVec4(0.10f, 0.62f, 1.00f, 1.00f);
    c[ImGuiCol_SliderGrabActive] = ImVec4(0.30f, 0.74f, 1.00f, 1.00f);
    c[ImGuiCol_CheckMark]        = ImVec4(0.10f, 0.62f, 1.00f, 1.00f);
    c[ImGuiCol_Button]           = ImVec4(0.14f, 0.19f, 0.26f, 1.00f);
    c[ImGuiCol_ButtonHovered]    = ImVec4(0.19f, 0.26f, 0.35f, 1.00f);
    c[ImGuiCol_ButtonActive]     = ImVec4(0.10f, 0.62f, 1.00f, 1.00f);
    c[ImGuiCol_PopupBg]          = ImVec4(0.10f, 0.13f, 0.18f, 0.98f);
    c[ImGuiCol_Text]             = ImVec4(0.92f, 0.95f, 0.98f, 1.00f);
    c[ImGuiCol_TextDisabled]     = ImVec4(0.50f, 0.58f, 0.68f, 1.00f);
}

void CreateRenderTarget() {
    ID3D11Texture2D* pBackBuffer = nullptr;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    if (pBackBuffer) {
        g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
        pBackBuffer->Release();
    }
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) {
        g_mainRenderTargetView->Release();
        g_mainRenderTargetView = nullptr;
    }
}

bool CreateDeviceD3D(HWND hWnd) {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[1] = { D3D_FEATURE_LEVEL_11_0 };
    HRESULT res = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, featureLevelArray, 1,
        D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res != S_OK) return false;

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

void InitTrayIcon(HWND hWnd, HICON icon) {
    g_nid.cbSize = sizeof(NOTIFYICONDATAW);
    g_nid.hWnd = hWnd;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAYICON;
    g_nid.hIcon = icon;
    wcscpy_s(g_nid.szTip, AppInfo::NameW);
    Shell_NotifyIconW(NIM_ADD, &g_nid);
}

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg) {
        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = 980;
            mmi->ptMinTrackSize.y = 640;
            return 0;
        }
        case WM_SIZE:
            if (g_pd3dDevice != nullptr && wParam != SIZE_MINIMIZED) {
                CleanupRenderTarget();
                g_pSwapChain->ResizeBuffers(0, (UINT)LOWORD(lParam), (UINT)HIWORD(lParam), DXGI_FORMAT_UNKNOWN, 0);
                CreateRenderTarget();
            }
            return 0;
        case WM_CLOSE:
            ShowWindow(hWnd, SW_HIDE);
            return 0;
        case WM_TRAYICON:
            if (lParam == WM_LBUTTONDBLCLK || lParam == WM_LBUTTONUP) {
                ShowWindow(hWnd, SW_SHOW);
                SetForegroundWindow(hWnd);
            } else if (lParam == WM_RBUTTONUP) {
                const auto& tr = GetStrings(g_currentLang);
                POINT pt;
                GetCursorPos(&pt);
                HMENU hMenu = CreatePopupMenu();
                AppendMenuW(hMenu, MF_STRING, ID_TRAY_SHOW, tr.trayOpen);
                AppendMenuW(hMenu, MF_STRING, ID_TRAY_EXIT, tr.trayExit);
                SetForegroundWindow(hWnd);
                int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, hWnd, nullptr);
                DestroyMenu(hMenu);
                if (cmd == ID_TRAY_SHOW) {
                    ShowWindow(hWnd, SW_SHOW);
                    SetForegroundWindow(hWnd);
                } else if (cmd == ID_TRAY_EXIT) {
                    g_appRunning = false;
                }
            }
            return 0;
        case WM_DESTROY:
            Shell_NotifyIconW(NIM_DELETE, &g_nid);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int) {
    HANDLE hSingleInstance = CreateMutexW(nullptr, TRUE, L"Global\\NotSteamController_SingleInstance_Mutex");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = FindWindowW(AppInfo::WndClass, nullptr);
        if (existing) {
            ShowWindow(existing, SW_RESTORE);
            SetForegroundWindow(existing);
        }
        if (hSingleInstance) CloseHandle(hSingleInstance);
        return 0;
    }
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_STEAM, "1");
    SDL_SetHint("SDL_JOYSTICK_HIDAPI_STEAM_TRITON", "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_STEAMDECK, "1");

    if (!SDL_Init(SDL_INIT_GAMEPAD | SDL_INIT_SENSOR)) {
        MessageBoxA(nullptr, SDL_GetError(), AppInfo::NameA, MB_ICONERROR);
        return 1;
    }

    g_appIcon = CreateControllerAppIcon(64);

    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, hInstance, g_appIcon, nullptr, nullptr, nullptr, AppInfo::WndClass, g_appIcon };
    RegisterClassExW(&wc);

    int winW = 1160;
    int winH = 760;
    RECT workArea{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
    int posX = workArea.left + ((workArea.right - workArea.left) - winW) / 2;
    int posY = workArea.top  + ((workArea.bottom - workArea.top) - winH) / 2;

    HWND hwnd = CreateWindowExW(
        WS_EX_TOPMOST,
        wc.lpszClassName, AppInfo::NameW,
        WS_POPUP,
        posX, posY, winW, winH, nullptr, nullptr, wc.hInstance, nullptr);

    ApplyDarkTitleBar(hwnd);
    SendMessageW(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(g_appIcon));
    SendMessageW(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(g_appIcon));

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    InitTrayIcon(hwnd, g_appIcon);

    WNDCLASSEXW osdWc = { sizeof(osdWc), CS_HREDRAW | CS_VREDRAW, OsdWndProc, 0L, 0L, hInstance, nullptr, nullptr, nullptr, nullptr, L"NotSteamControllerOSD", nullptr };
    RegisterClassExW(&osdWc);
    int osdW = 340, osdH = 54;
    int osdX = workArea.right - osdW - 28;
    int osdY = workArea.top + 28;
    g_osdHwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_NOACTIVATE,
        osdWc.lpszClassName, L"", WS_POPUP,
        osdX, osdY, osdW, osdH, nullptr, nullptr, hInstance, nullptr);
    SetLayeredWindowAttributes(g_osdHwnd, RGB(1, 2, 3), 238, LWA_COLORKEY | LWA_ALPHA);
    
    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;

    io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 20.0f, nullptr, io.Fonts->GetGlyphRangesCyrillic());
    ApplySteamInputTheme();

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    InputProcessor processor;
    processor.config.Load();
    g_currentLang = processor.config.language;

    SDL_Gamepad* activeGamepad = nullptr;

    auto openTargetGamepad = [&](SDL_JoystickID id) {
        if (activeGamepad) {
            SDL_CloseGamepad(activeGamepad);
            activeGamepad = nullptr;
        }
        activeGamepad = SDL_OpenGamepad(id);
        if (activeGamepad) {
            SDL_SetGamepadSensorEnabled(activeGamepad, SDL_SENSOR_GYRO, true);
            processor.EnableValveFullMode(true);
        }
    };
    
    auto tryAttachExistingGamepad = [&]() {
        bool alreadyHasValve = activeGamepad && (SDL_GetJoystickVendorForID(SDL_GetGamepadID(activeGamepad)) == 0x28DE);
        if (alreadyHasValve) return;

        int count = 0;
        SDL_JoystickID* ids = SDL_GetGamepads(&count);
        if (ids) {
            SDL_JoystickID valveId = 0;
            SDL_JoystickID fallbackId = 0;
            for (int i = 0; i < count; ++i) {
                Uint16 vid = SDL_GetJoystickVendorForID(ids[i]);
                Uint16 pid = SDL_GetJoystickProductForID(ids[i]);
                if (vid == 0x045E && pid == 0x028E) continue;

                if (vid == 0x28DE) { valveId = ids[i]; break; }
                if (fallbackId == 0) fallbackId = ids[i];
            }

            if (valveId != 0) openTargetGamepad(valveId);
            else if (!activeGamepad && fallbackId != 0) openTargetGamepad(fallbackId);

            SDL_free(ids);
        }
    };
    tryAttachExistingGamepad();
    processor.InitViGEm();

    if (processor.config.restartUsbOnStartup) {
        int splashSize = 220;
        int sx = workArea.left + ((workArea.right - workArea.left) - splashSize) / 2;
        int sy = workArea.top + ((workArea.bottom - workArea.top) - splashSize) / 2;

        HWND splash = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_LAYERED,
            L"STATIC", L"", WS_POPUP,
            sx, sy, splashSize, splashSize, nullptr, nullptr, hInstance, nullptr);

        SetLayeredWindowAttributes(splash, 0, 0, LWA_ALPHA);
        ShowWindow(splash, SW_SHOWNOACTIVATE);

        HDC hdc = GetDC(splash);
        RECT rc = { 0, 0, splashSize, splashSize };
        HBRUSH bg = CreateSolidBrush(RGB(15, 20, 28));
        FillRect(hdc, &rc, bg);
        DeleteObject(bg);
        DrawIconEx(hdc, (splashSize - 96) / 2, (splashSize - 96) / 2, g_appIcon, 96, 96, 0, nullptr, DI_NORMAL);
        ReleaseDC(splash, hdc);

        // Плавное появление (Fade-In)
        for (int alpha = 0; alpha <= 255; alpha += 25) {
            SetLayeredWindowAttributes(splash, 0, static_cast<BYTE>(alpha), LWA_ALPHA);
            Sleep(12);
        }

        ValveHid::RestartValveUsbTree();

        // Плавное исчезновение (Fade-Out)
        for (int alpha = 255; alpha >= 0; alpha -= 25) {
            SetLayeredWindowAttributes(splash, 0, static_cast<BYTE>(alpha), LWA_ALPHA);
            Sleep(12);
        }
        DestroyWindow(splash);
    }

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);
    
    if (processor.config.currentMode == AppMode::Game) {
        ValveHid::RestartValveUsbTree();
    }
    
    auto lastTime = std::chrono::steady_clock::now();
    float hidKeepAliveTimer = 0.0f;
    bool needSave = false;
    bool wasGameBeforeOverlay = false;

    int requestedTabIdx = -1;
    bool prevUiLB = false;
    bool prevUiRB = false;
    
    while (g_appRunning) {
        MSG msg;
        while (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT) g_appRunning = false;
        }
        if (!g_appRunning) break;

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_GAMEPAD_ADDED) {
                Uint16 vid = SDL_GetJoystickVendorForID(event.gdevice.which);
                Uint16 pid = SDL_GetJoystickProductForID(event.gdevice.which);
                if (vid == 0x045E && pid == 0x028E) continue;

                bool hasValve = activeGamepad && (SDL_GetJoystickVendorForID(SDL_GetGamepadID(activeGamepad)) == 0x28DE);
                if (vid == 0x28DE || (!activeGamepad && !hasValve)) {
                    openTargetGamepad(event.gdevice.which);
                }
            } else if (event.type == SDL_EVENT_GAMEPAD_REMOVED) {
                if (activeGamepad && SDL_GetGamepadID(activeGamepad) == event.gdevice.which) {
                    SDL_CloseGamepad(activeGamepad);
                    activeGamepad = nullptr;
                }
            }
        }

        auto now = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;

        hidKeepAliveTimer += dt;
        if (hidKeepAliveTimer >= 2.0f) {
            hidKeepAliveTimer = 0.0f;
            if (!activeGamepad) tryAttachExistingGamepad();
        }

        if (activeGamepad) {
            processor.ProcessFrame(activeGamepad, dt);
        }

        if (processor.showModeOsdRequested) {
            processor.showModeOsdRequested = false;
            g_osdMode = processor.config.currentMode;
            g_osdTimer = 2.2f;
            if (g_osdHwnd) {
                SetWindowPos(g_osdHwnd, HWND_TOPMOST, 0, 0, 0, 0,
                    SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
                InvalidateRect(g_osdHwnd, nullptr, TRUE);
                UpdateWindow(g_osdHwnd);
            }
        }
        if (g_osdTimer > 0.0f) {
            g_osdTimer -= dt;
            if (g_osdTimer <= 0.0f && g_osdHwnd) {
                ShowWindow(g_osdHwnd, SW_HIDE);
            }
        }

        // 1. Обработка нажатия кнопки Steam (показать или свернуть окно настроек)
        if (processor.toggleOverlayRequested) {
            processor.toggleOverlayRequested = false;
            bool isVis = (IsWindowVisible(hwnd) && !IsIconic(hwnd));
            if (isVis) {
                ShowWindow(hwnd, SW_HIDE);
            } else {
                HWND fgWnd = GetForegroundWindow();
                DWORD fgThread = fgWnd ? GetWindowThreadProcessId(fgWnd, nullptr) : 0;
                DWORD curThread = GetCurrentThreadId();
                if (fgThread && fgThread != curThread) AttachThreadInput(curThread, fgThread, TRUE);

                ShowWindow(hwnd, SW_RESTORE);
                SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
                SetForegroundWindow(hwnd);
                BringWindowToTop(hwnd);

                if (fgThread && fgThread != curThread) AttachThreadInput(curThread, fgThread, FALSE);
            }
        }

         // 2. Отрисовываем интерфейс только когда окно видимо
        bool curWindowVisible = (IsWindowVisible(hwnd) && !IsIconic(hwnd));
        if (curWindowVisible) {
            int totalTabs = processor.config.showDiagnosticsTab ? 7 : 6;
            static int currentTabIdx = 0;
            if (currentTabIdx >= totalTabs) currentTabIdx = 0;

            if (activeGamepad && !SDL_GetGamepadButton(activeGamepad, SDL_GAMEPAD_BUTTON_GUIDE)) {
                bool lb = SDL_GetGamepadButton(activeGamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
                bool rb = SDL_GetGamepadButton(activeGamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
                if (lb && !prevUiLB) {
                    currentTabIdx = (currentTabIdx - 1 + totalTabs) % totalTabs;
                    requestedTabIdx = currentTabIdx;
                }
                if (rb && !prevUiRB) {
                    currentTabIdx = (currentTabIdx + 1) % totalTabs;
                    requestedTabIdx = currentTabIdx;
                }
                prevUiLB = lb;
                prevUiRB = rb;
            } else {
                prevUiLB = false;
                prevUiRB = false;
            }
            
            const auto& tr = GetStrings(processor.config.language);

            ImGui_ImplDX11_NewFrame();
            ImGui_ImplWin32_NewFrame();
            ImGui::NewFrame();

            ImGui::SetNextWindowPos(ImVec2(0, 0));
            ImGui::SetNextWindowSize(io.DisplaySize);
            ImGui::Begin("MainPanel", nullptr,
                ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar);

            // 1. ВЕРХНЯЯ ШАПКА: ТОЛЬКО КОНТРОЛЛЕР + БЕЙДЖ И ВЫБОР ЯЗЫКА
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14, 10));
            ImGui::BeginChild("UnifiedTopBar", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
            {
                // 1. Слева: Статус геймпада
                bool gpOk = (activeGamepad != nullptr);
                ImGui::PushStyleColor(ImGuiCol_Button, gpOk ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, gpOk ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, gpOk ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
                ImGui::Button(gpOk ? "Steam Controller" : tr.controllerDisconnected);
                ImGui::PopStyleColor(3);

                // 2. По центру: Компактный переключатель профилей
                bool isDesktop = (processor.config.currentMode == AppMode::Desktop);
                float modeBtnW = 195.0f;
                float centerStartX = (ImGui::GetWindowContentRegionMax().x - (modeBtnW * 2.0f + ImGui::GetStyle().ItemSpacing.x)) * 0.5f;
                if (centerStartX > ImGui::GetCursorPosX() + 12.0f) {
                    ImGui::SameLine(centerStartX);
                } else {
                    ImGui::SameLine();
                }

                ImGui::PushStyleColor(ImGuiCol_Button,        isDesktop ? ImVec4(0.10f, 0.52f, 0.88f, 1.00f) : ImVec4(0.13f, 0.17f, 0.23f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, isDesktop ? ImVec4(0.16f, 0.60f, 0.96f, 1.00f) : ImVec4(0.18f, 0.24f, 0.32f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.08f, 0.45f, 0.78f, 1.00f));
                if (ImGui::Button(tr.profileDesktopTitle, ImVec2(modeBtnW, 0))) {
                    processor.SetMode(AppMode::Desktop);
                }
                ImGui::PopStyleColor(3);

                ImGui::SameLine();

                ImGui::PushStyleColor(ImGuiCol_Button,        !isDesktop ? ImVec4(0.12f, 0.58f, 0.45f, 1.00f) : ImVec4(0.13f, 0.17f, 0.23f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, !isDesktop ? ImVec4(0.16f, 0.68f, 0.52f, 1.00f) : ImVec4(0.18f, 0.24f, 0.32f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.10f, 0.50f, 0.38f, 1.00f));
                if (ImGui::Button(tr.profileGameTitle, ImVec2(modeBtnW, 0))) {
                    processor.SetMode(AppMode::Game);
                }
                ImGui::PopStyleColor(3);

                // 3. Справа: Язык и кнопка закрытия в трей
                float closeBtnW = 38.0f;
                float langComboW = 120.0f;
                float spacingW = ImGui::GetStyle().ItemSpacing.x;
                ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - langComboW - closeBtnW - spacingW);
                ImGui::SetNextItemWidth(langComboW);
                const char* langNames[2] = { "Русский", "English" };
                int langIdx = static_cast<int>(processor.config.language);
                if (ImGui::Combo("##LangCombo", &langIdx, langNames, 2)) {
                    processor.config.language = static_cast<AppLanguage>(langIdx);
                    g_currentLang = processor.config.language;
                    needSave = true;
                }

                ImGui::SameLine();
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.55f, 0.16f, 0.18f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.75f, 0.20f, 0.22f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.85f, 0.24f, 0.26f, 1.0f));
                if (ImGui::Button("X##HideToTray", ImVec2(closeBtnW, 0))) {
                    ShowWindow(hwnd, SW_HIDE);
                }
                ImGui::PopStyleColor(3);

                // Перетаскивание окна за пустое место шапки
                if (ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) &&
                    !ImGui::IsAnyItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                    ReleaseCapture();
                    SendMessageW(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
                }
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();

            ImGui::Spacing();
            
            // 2. КАРТОЧКА ВЫБОРА ПРОФИЛЯ
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 14));
            ImGui::BeginChild("ProfileSelectorBox", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
            {
                ImGui::TextDisabled("%s", tr.profileHeader);
                float noteW = ImGui::CalcTextSize(tr.autoSaveNote).x;
                ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - noteW);
                ImGui::TextColored(ImVec4(0.25f, 0.90f, 0.45f, 1.0f), "%s", tr.autoSaveNote);
                ImGui::Spacing();

                float cardWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
                bool isDesktop = (processor.config.currentMode == AppMode::Desktop);

                ImGui::PushStyleColor(ImGuiCol_Button,        isDesktop ? ImVec4(0.10f, 0.52f, 0.88f, 1.00f) : ImVec4(0.11f, 0.14f, 0.19f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, isDesktop ? ImVec4(0.16f, 0.60f, 0.96f, 1.00f) : ImVec4(0.16f, 0.21f, 0.28f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.08f, 0.45f, 0.78f, 1.00f));
                std::string deskBtnLabel = std::string(tr.profileDesktopTitle) + "\n" + tr.profileDesktopDesc;
                if (ImGui::Button(deskBtnLabel.c_str(), ImVec2(cardWidth, 64))) {
                    processor.SetMode(AppMode::Desktop);
                }
                ImGui::PopStyleColor(3);

                ImGui::SameLine();

                ImGui::PushStyleColor(ImGuiCol_Button,        !isDesktop ? ImVec4(0.12f, 0.58f, 0.45f, 1.00f) : ImVec4(0.11f, 0.14f, 0.19f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, !isDesktop ? ImVec4(0.16f, 0.68f, 0.52f, 1.00f) : ImVec4(0.16f, 0.21f, 0.28f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.10f, 0.50f, 0.38f, 1.00f));
                std::string gameBtnLabel = std::string(tr.profileGameTitle) + "\n" + tr.profileGameDesc;
                if (ImGui::Button(gameBtnLabel.c_str(), ImVec2(cardWidth, 64))) {
                    processor.SetMode(AppMode::Game);
                }
                ImGui::PopStyleColor(3);
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();

            ImGui::Spacing();

           // 3. ВКЛАДКИ НАСТРОЕК + ВИЗУАЛИЗАТОРЫ + ДИАГНОСТИКА
            SettingsTabs::Render(processor, activeGamepad != nullptr, tr, needSave, requestedTabIdx, currentTabIdx);
            requestedTabIdx = -1;
            
            if (ImGui::IsAnyItemHovered()) {
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            }

            if (needSave && !ImGui::IsAnyItemActive()) {
                processor.config.Save();
                needSave = false;
            }

            ImGui::End();

            ImGui::Render();
            const float clear_color[4] = { 0.06f, 0.08f, 0.11f, 1.00f };
            g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
            g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color);
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
            g_pSwapChain->Present(1, 0);
        } else {
            Sleep(2);
        }
    }

    processor.config.Save();
    if (activeGamepad) {
        ValveHid::RestoreLizardMode();
        SDL_CloseGamepad(activeGamepad);
    }
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupDeviceD3D();
    if (g_appIcon) DestroyIcon(g_appIcon);
    DestroyWindow(hwnd);
    if (g_osdHwnd) DestroyWindow(g_osdHwnd); UnregisterClassW(osdWc.lpszClassName, hInstance);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    SDL_Quit();
    return 0;
}
