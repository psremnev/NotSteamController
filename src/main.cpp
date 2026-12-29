#include <Windows.h>
#include <cmath>
#include <algorithm>
#include <shellapi.h>
#include <dwmapi.h>
#include <d3d11.h>
#include <tchar.h>
#include <string>

#include <SDL3/SDL.h>

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

#include "Version.h"
#include "Localization.h"
#include "Config.h"
#include "ValveHid.h"
#include "InputProcessor.h"
#include "SettingsTabs.h"

#define WM_TRAYICON (WM_USER + 1)
#define ID_TRAY_OPEN 1001
#define ID_TRAY_EXIT 1002

static ID3D11Device*           g_pd3dDevice = nullptr;
static ID3D11DeviceContext*    g_pd3dDeviceContext = nullptr;
static IDXGISwapChain*         g_pSwapChain = nullptr;
static bool                    g_SwapChainOccluded = false;
static UINT                    g_ResizeWidth = 0, g_ResizeHeight = 0;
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

bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

HICON CreateAppControllerIcon() {
    HICON hResIcon = static_cast<HICON>(LoadImageW(
        GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1), IMAGE_ICON, 128, 128, LR_DEFAULTCOLOR));
    if (hResIcon) return hResIcon;

    const int w = 128, h = 128;
    BITMAPV5HEADER bi{};
    bi.bV5Size = sizeof(BITMAPV5HEADER);
    bi.bV5Width = w;
    bi.bV5Height = -h;
    bi.bV5Planes = 1;
    bi.bV5BitCount = 32;
    bi.bV5Compression = BI_BITFIELDS;
    bi.bV5RedMask   = 0x00FF0000;
    bi.bV5GreenMask = 0x0000FF00;
    bi.bV5BlueMask  = 0x000000FF;
    bi.bV5AlphaMask = 0xFF000000;

    HDC hdc = GetDC(nullptr);
    uint32_t* bits = nullptr;
    HBITMAP hColor = CreateDIBSection(hdc, reinterpret_cast<BITMAPINFO*>(&bi), DIB_RGB_COLORS, reinterpret_cast<void**>(&bits), nullptr, 0);
    HBITMAP hMask = CreateBitmap(w, h, 1, 1, nullptr);
    ReleaseDC(nullptr, hdc);
    if (!bits) return LoadIconW(nullptr, MAKEINTRESOURCEW(32512));

    auto distToSeg = [](float px, float py, float ax, float ay, float bx, float by) -> float {
        float vx = bx - ax, vy = by - ay;
        float wx = px - ax, wy = py - ay;
        float lenSq = vx * vx + vy * vy;
        float t = (lenSq > 0.0001f) ? std::clamp((wx * vx + wy * vy) / lenSq, 0.0f, 1.0f) : 0.0f;
        return std::hypot(px - (ax + t * vx), py - (ay + t * vy));
    };

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            float nx = x + 0.5f, ny = y + 0.5f;
            float dist = std::hypot(nx - 64.0f, ny - 64.0f);
            if (dist > 60.0f) {
                bits[y * w + x] = 0x00000000;
                continue;
            }
            float grad = ny / 128.0f;
            uint8_t r = static_cast<uint8_t>(14 + 18 * grad);
            uint8_t g = static_cast<uint8_t>(68 + 72 * grad);
            uint8_t b = static_cast<uint8_t>(138 + 90 * grad);
            uint32_t col = 0xFF000000 | (r << 16) | (g << 8) | b;

            float d1 = std::hypot(nx - 77.0f, ny - 46.0f);
            float d2 = std::hypot(nx - 51.0f, ny - 82.0f);
            float dl1 = distToSeg(nx, ny, 77.0f, 46.0f, 51.0f, 82.0f);
            float dl2 = distToSeg(nx, ny, 16.0f, 68.0f, 51.0f, 82.0f);
            bool inWhite = (d1 <= 21.0f && d1 >= 12.5f) || (d1 <= 7.5f) ||
                           (d2 <= 15.5f && d2 >= 7.5f) || (dl1 <= 6.0f) || (dl2 <= 6.0f);
            if (inWhite) col = 0xFFF4F8FC;

            float diag = std::abs((nx - 64.0f) - (ny - 64.0f)) / 1.41421356f;
            if ((dist >= 49.0f && dist <= 60.0f) || (diag <= 5.5f && dist <= 56.0f)) {
                col = 0xFFDC3530;
            }
            bits[y * w + x] = col;
        }
    }

    ICONINFO ii{};
    ii.fIcon = TRUE;
    ii.hbmMask = hMask;
    ii.hbmColor = hColor;
    HICON hIcon = CreateIconIndirect(&ii);
    DeleteObject(hColor);
    DeleteObject(hMask);
    return hIcon;
}

void ApplyDarkTitleBar(HWND hwnd) {
    BOOL useDark = TRUE;
    DwmSetWindowAttribute(hwnd, 20, &useDark, sizeof(useDark));

    // Точный цвет фона окна WindowBg (0.055f, 0.070f, 0.095f) в формате COLORREF (0x00BBGGRR) -> RGB(14, 18, 24)
    COLORREF captionColor = RGB(14, 18, 24);
    DwmSetWindowAttribute(hwnd, 35, &captionColor, sizeof(captionColor)); // DWMWA_CAPTION_COLOR
}

void ApplySteamInputTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowPadding     = ImVec2(20, 16);
    style.FramePadding      = ImVec2(12, 8);
    style.ItemSpacing       = ImVec2(14, 12);
    style.ItemInnerSpacing  = ImVec2(10, 6);
    style.WindowRounding    = 0.0f;
    style.ChildRounding     = 10.0f;
    style.FrameRounding     = 6.0f;
    style.GrabRounding      = 12.0f;
    style.GrabMinSize       = 16.0f;
    style.TabRounding       = 6.0f;
    style.ScrollbarRounding = 10.0f;
    style.ChildBorderSize   = 1.0f;
    style.FrameBorderSize   = 0.0f;

    ImVec4* c = style.Colors;
    c[ImGuiCol_Text]                 = ImVec4(0.93f, 0.95f, 0.98f, 1.00f);
    c[ImGuiCol_TextDisabled]         = ImVec4(0.50f, 0.56f, 0.65f, 1.00f);
    c[ImGuiCol_WindowBg]             = ImVec4(0.055f, 0.070f, 0.095f, 1.00f);
    c[ImGuiCol_ChildBg]              = ImVec4(0.085f, 0.105f, 0.140f, 1.00f);
    c[ImGuiCol_PopupBg]              = ImVec4(0.09f, 0.11f, 0.15f, 0.98f);
    c[ImGuiCol_Border]               = ImVec4(0.16f, 0.21f, 0.28f, 0.85f);
    c[ImGuiCol_FrameBg]              = ImVec4(0.12f, 0.15f, 0.20f, 1.00f);
    c[ImGuiCol_FrameBgHovered]       = ImVec4(0.17f, 0.22f, 0.29f, 1.00f);
    c[ImGuiCol_FrameBgActive]        = ImVec4(0.20f, 0.27f, 0.36f, 1.00f);
    c[ImGuiCol_CheckMark]            = ImVec4(0.18f, 0.72f, 1.00f, 1.00f);
    c[ImGuiCol_SliderGrab]           = ImVec4(0.16f, 0.65f, 0.98f, 1.00f);
    c[ImGuiCol_SliderGrabActive]     = ImVec4(0.32f, 0.78f, 1.00f, 1.00f);
    c[ImGuiCol_Button]               = ImVec4(0.14f, 0.19f, 0.26f, 1.00f);
    c[ImGuiCol_ButtonHovered]        = ImVec4(0.20f, 0.27f, 0.37f, 1.00f);
    c[ImGuiCol_ButtonActive]         = ImVec4(0.12f, 0.56f, 0.92f, 1.00f);
    c[ImGuiCol_Header]               = ImVec4(0.15f, 0.45f, 0.75f, 0.45f);
    c[ImGuiCol_HeaderHovered]        = ImVec4(0.18f, 0.55f, 0.88f, 0.65f);
    c[ImGuiCol_HeaderActive]         = ImVec4(0.18f, 0.62f, 0.96f, 0.85f);
    c[ImGuiCol_Tab]                  = ImVec4(0.09f, 0.12f, 0.16f, 1.00f);
    c[ImGuiCol_TabHovered]           = ImVec4(0.18f, 0.48f, 0.78f, 0.80f);
    c[ImGuiCol_TabActive]            = ImVec4(0.14f, 0.54f, 0.90f, 1.00f);
    c[ImGuiCol_Separator]            = ImVec4(0.16f, 0.21f, 0.28f, 0.80f);
}

void InitTrayIcon(HWND hwnd, HICON hIcon) {
    g_nid.cbSize = sizeof(NOTIFYICONDATAW);
    g_nid.hWnd = hwnd;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAYICON;
    g_nid.hIcon = hIcon;
    wcscpy_s(g_nid.szTip, AppInfo::NameW);
    Shell_NotifyIconW(NIM_ADD, &g_nid);
}

void RemoveTrayIcon() {
    Shell_NotifyIconW(NIM_DELETE, &g_nid);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR lpCmdLine, int) {
    HANDLE hMutex = CreateMutexW(nullptr, TRUE, L"Local\\NotSteamController_SingleInstance_Mutex");
    if (hMutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existingHwnd = FindWindowW(L"NotSteamControllerClass", nullptr);
        if (existingHwnd) {
            ShowWindow(existingHwnd, SW_RESTORE);
            SetForegroundWindow(existingHwnd);
        }
        CloseHandle(hMutex);
        return 0;
    }

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    g_appIcon = CreateAppControllerIcon();

    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, hInstance, g_appIcon, nullptr, nullptr, nullptr, L"NotSteamControllerClass", g_appIcon };
    RegisterClassExW(&wc);

    RECT workArea{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
    int winW = std::min<int>(1380, (workArea.right - workArea.left) - 40);
    int winH = std::min<int>(860,  (workArea.bottom - workArea.top) - 40);
    int posX = workArea.left + ((workArea.right - workArea.left) - winW) / 2;
    int posY = workArea.top  + ((workArea.bottom - workArea.top) - winH) / 2;

    HWND hwnd = CreateWindowExW(
        0,
        wc.lpszClassName, AppInfo::NameW,
        WS_OVERLAPPEDWINDOW,
        posX, posY, winW, winH, nullptr, nullptr, wc.hInstance, nullptr);

    ApplyDarkTitleBar(hwnd);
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

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    ApplySteamInputTheme();
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

    io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 27.0f, nullptr, io.Fonts->GetGlyphRangesCyrillic());

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_STEAM, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_STEAM, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_TRACKPAD_IS_TOUCH_ONLY, "1");
    SDL_Init(SDL_INIT_GAMEPAD | SDL_INIT_SENSOR);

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
            processor.PlayStartupChime();
        }
    };

    auto tryAttachExistingGamepad = [&]() {
        int count = 0;
        SDL_JoystickID* joysticks = SDL_GetGamepads(&count);
        if (joysticks) {
            SDL_JoystickID chosenId = 0;
            for (int i = 0; i < count; ++i) {
                Uint16 vid = SDL_GetJoystickVendorForID(joysticks[i]);
                Uint16 pid = SDL_GetJoystickProductForID(joysticks[i]);
                if (vid == 0x045E && pid == 0x028E) continue;
                if (vid == 0x28DE) { chosenId = joysticks[i]; break; }
                if (chosenId == 0) chosenId = joysticks[i];
            }
            if (chosenId != 0) openTargetGamepad(chosenId);
            SDL_free(joysticks);
        }
    };

    tryAttachExistingGamepad();
    processor.InitViGEm();

    if (processor.config.restartUsbOnStartup) {
        int splashSize = 180;
        int iconSize = 128;
        int sx = workArea.left + ((workArea.right - workArea.left) - splashSize) / 2;
        int sy = workArea.top + ((workArea.bottom - workArea.top) - splashSize) / 2;

        HWND splash = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_LAYERED,
            L"STATIC", L"", WS_POPUP,
            sx, sy, splashSize, splashSize, nullptr, nullptr, hInstance, nullptr);

        SetLayeredWindowAttributes(splash, RGB(1, 2, 3), 0, LWA_COLORKEY | LWA_ALPHA);
        ShowWindow(splash, SW_SHOWNOACTIVATE);

        HDC hdc = GetDC(splash);
        RECT rc = { 0, 0, splashSize, splashSize };

        HBRUSH keyBrush = CreateSolidBrush(RGB(1, 2, 3));
        FillRect(hdc, &rc, keyBrush);
        DeleteObject(keyBrush);

        HBRUSH circleBrush = CreateSolidBrush(RGB(18, 25, 36));
        HPEN circlePen = CreatePen(PS_SOLID, 3, RGB(45, 145, 230));
        HGDIOBJ oldBrush = SelectObject(hdc, circleBrush);
        HGDIOBJ oldPen = SelectObject(hdc, circlePen);

        Ellipse(hdc, 2, 2, splashSize - 2, splashSize - 2);

        SelectObject(hdc, oldPen);
        SelectObject(hdc, oldBrush);
        DeleteObject(circleBrush);
        DeleteObject(circlePen);

        int iconOffset = (splashSize - iconSize) / 2;
        DrawIconEx(hdc, iconOffset, iconOffset, g_appIcon, iconSize, iconSize, 0, nullptr, DI_NORMAL);
        ReleaseDC(splash, hdc);

        for (int alpha = 0; alpha <= 255; alpha += 25) {
            SetLayeredWindowAttributes(splash, RGB(1, 2, 3), static_cast<BYTE>(alpha), LWA_COLORKEY | LWA_ALPHA);
            Sleep(12);
        }

        ValveHid::RestartValveUsbTree();

        for (int alpha = 255; alpha >= 0; alpha -= 25) {
            SetLayeredWindowAttributes(splash, RGB(1, 2, 3), static_cast<BYTE>(alpha), LWA_COLORKEY | LWA_ALPHA);
            Sleep(12);
        }
        DestroyWindow(splash);
    }

    bool startMinimized = (lpCmdLine && strstr(lpCmdLine, "--minimized") != nullptr);
    if (!startMinimized) {
        ShowWindow(hwnd, SW_SHOWDEFAULT);
        UpdateWindow(hwnd);
    }

    LARGE_INTEGER freq, lastTime;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&lastTime);

    bool prevGuideBtn = false;
    bool prevWindowVisible = true;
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

        if (!activeGamepad) {
            static float rescanTimer = 0.0f;
            rescanTimer += 0.008f;
            if (rescanTimer >= 1.0f) {
                rescanTimer = 0.0f;
                tryAttachExistingGamepad();
            }
        }

        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        float dt = static_cast<float>(now.QuadPart - lastTime.QuadPart) / static_cast<float>(freq.QuadPart);
        lastTime = now;
        if (dt > 0.05f) dt = 0.05f;

        if (activeGamepad) {
            processor.ProcessFrame(activeGamepad, dt);

            bool guideNow = SDL_GetGamepadButton(activeGamepad, SDL_GAMEPAD_BUTTON_GUIDE);
            if (prevGuideBtn && !guideNow && !processor.WasChordTriggered()) {
                if (IsWindowVisible(hwnd) && !IsIconic(hwnd)) {
                    ShowWindow(hwnd, SW_HIDE);
                } else {
                    ShowWindow(hwnd, SW_RESTORE);
                    SetForegroundWindow(hwnd);
                }
            }
            prevGuideBtn = guideNow;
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

        bool curWindowVisible = IsWindowVisible(hwnd) && !IsIconic(hwnd);
        if (prevWindowVisible && !curWindowVisible) {
            processor.config.Save();
        }
        prevWindowVisible = curWindowVisible;

        if (curWindowVisible) {
            if (g_SwapChainOccluded && g_pSwapChain->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED) {
                Sleep(10);
                continue;
            }
            g_SwapChainOccluded = false;

            if (g_ResizeWidth != 0 && g_ResizeHeight != 0) {
                CleanupRenderTarget();
                g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
                g_ResizeWidth = g_ResizeHeight = 0;
                CreateRenderTarget();
            }

            ImGui_ImplDX11_NewFrame();
            ImGui_ImplWin32_NewFrame();
            ImGui::NewFrame();
            
            POINT pt;
            GetCursorPos(&pt);
            LRESULT hit = DefWindowProcW(hwnd, WM_NCHITTEST, 0, MAKELPARAM(pt.x, pt.y));
            if (hit == HTCLIENT) {
                SetCursor(LoadCursorW(nullptr, ImGui::IsAnyItemHovered() ? MAKEINTRESOURCEW(32649) : MAKEINTRESOURCEW(32512)));
            }

            const LangStrings& tr = GetStrings(processor.config.language);
            bool needSave = false;

            const int totalTabs = 7;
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

            const ImGuiViewport* viewport = ImGui::GetMainViewport();
            ImGui::SetNextWindowPos(viewport->WorkPos);
            ImGui::SetNextWindowSize(viewport->WorkSize);
            ImGui::Begin("MainPanel", nullptr,
                ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar);

            // 1. ЕДИНАЯ КОМПАКТНАЯ ШАПКА: Статус + Профили + Язык + Подсказки кнопок
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14, 10));
            ImGui::BeginChild("UnifiedTopBar", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
            {
                bool gpOk = (activeGamepad != nullptr);
                ImGui::PushStyleColor(ImGuiCol_Button, gpOk ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, gpOk ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, gpOk ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
                ImGui::Button(gpOk ? "Steam Controller" : tr.controllerDisconnected);
                
                if (gpOk) {
                    int batPct = -1;
                    SDL_PowerState pwrState = SDL_GetGamepadPowerInfo(activeGamepad, &batPct);
                    if (batPct < 0) batPct = ValveHid::GetBatteryPercent();

                    // Считаем, что идёт зарядка, если SDL сообщает CHARGING/CHARGED или контроллер подключён по USB-кабелю (PID_TRITON)
                    Uint16 pid = SDL_GetJoystickProductForID(SDL_GetGamepadID(activeGamepad));
                    bool isCharging = (pwrState == SDL_POWERSTATE_CHARGING || pwrState == SDL_POWERSTATE_CHARGED || pid == TritonProtocol::PID_TRITON);

                    if (batPct >= 0 || isCharging) {
                        ImGui::SameLine(0.0f, 10.0f);
                        ImDrawList* dl = ImGui::GetWindowDrawList();
                        ImVec2 p = ImGui::GetCursorScreenPos();
                        float frameH = ImGui::GetFrameHeight();
                        float batW = 36.0f, batH = 18.0f;
                        float by = p.y + (frameH - batH) * 0.5f;

                        ImU32 fillCol = isCharging ? IM_COL32(55, 185, 255, 255)
                                      : (batPct > 50) ? IM_COL32(55, 210, 110, 255)
                                      : (batPct > 20) ? IM_COL32(245, 185, 45, 255)
                                                      : IM_COL32(235, 65, 60, 255);

                        // Корпус батареи + плюсовой контакт
                        dl->AddRect(ImVec2(p.x, by), ImVec2(p.x + batW, by + batH), IM_COL32(160, 180, 205, 220), 3.0f, 0, 1.5f);
                        dl->AddRectFilled(ImVec2(p.x + batW + 1.0f, by + 5.0f), ImVec2(p.x + batW + 4.0f, by + batH - 5.0f), IM_COL32(160, 180, 205, 220), 1.0f);

                        // Внутренняя заливка пропорционально заряду
                        int showPct = (batPct >= 0) ? batPct : 100;
                        float innerW = (batW - 6.0f) * (std::clamp(showPct, 0, 100) / 100.0f);
                        if (innerW > 1.0f) {
                            dl->AddRectFilled(ImVec2(p.x + 3.0f, by + 3.0f), ImVec2(p.x + 3.0f + innerW, by + batH - 3.0f), fillCol, 1.5f);
                        }

                        // Значок молнии поверх батареи во время зарядки
                        if (isCharging) {
                            float cx = p.x + batW * 0.5f;
                            float cy = by + batH * 0.5f;
                            ImVec2 b1(cx + 2.0f, cy - 6.0f);
                            ImVec2 b2(cx - 3.0f, cy + 0.5f);
                            ImVec2 b3(cx + 0.5f, cy + 0.5f);
                            ImVec2 b4(cx - 2.0f, cy + 6.0f);
                            dl->AddLine(b1, b2, IM_COL32(255, 245, 120, 255), 2.0f);
                            dl->AddLine(b2, b3, IM_COL32(255, 245, 120, 255), 2.0f);
                            dl->AddLine(b3, b4, IM_COL32(255, 245, 120, 255), 2.0f);
                        }

                        ImGui::Dummy(ImVec2(batW + 6.0f, frameH));
                        if (batPct >= 0) {
                            ImGui::SameLine(0.0f, 4.0f);
                            ImGui::AlignTextToFramePadding();
                            ImGui::TextColored(isCharging ? ImVec4(0.45f, 0.85f, 1.0f, 1.0f) : ImVec4(0.85f, 0.90f, 0.96f, 1.0f),
                                "%d%%", batPct);
                        }
                    }
                }

                ImGui::PopStyleColor(3);

                bool isDesktop = (processor.config.currentMode == AppMode::Desktop);
                float modeBtnW = 205.0f;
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

                float langComboW = 145.0f;
                float langLabelW = ImGui::CalcTextSize(tr.languageLabel).x + 10.0f;
                ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - langComboW - langLabelW);
                ImGui::AlignTextToFramePadding();
                ImGui::TextDisabled("%s", tr.languageLabel);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(langComboW);
                const char* langNames[2] = { "Русский", "English" };
                int langIdx = static_cast<int>(processor.config.language);
                if (ImGui::Combo("##LangCombo", &langIdx, langNames, 2)) {
                    processor.config.language = static_cast<AppLanguage>(langIdx);
                    g_currentLang = processor.config.language;
                    needSave = true;
                }

                // Вторая строка шапки: подсказки по кнопкам Steam и •••
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                ImDrawList* dl = ImGui::GetWindowDrawList();
                const float btnH = 24.0f;
                const float gapBetween = 32.0f;
                float totalRowW = (24.0f + 6.0f + ImGui::CalcTextSize(tr.hintSteamButton).x)
                                + gapBetween
                                + (24.0f + 6.0f + ImGui::CalcTextSize(tr.hintDotsButton).x);
                
                float rowStartX = (ImGui::GetWindowContentRegionMax().x - totalRowW) * 0.5f;
                if (rowStartX > 0.0f) ImGui::SetCursorPosX(rowStartX);

                {
                    ImVec2 p = ImGui::GetCursorScreenPos();
                    ImVec2 center(p.x + 11.0f, p.y + btnH * 0.5f);
                    dl->AddCircleFilled(center, 10.5f, IM_COL32(36, 46, 58, 255), 24);
                    dl->AddCircle(center, 10.5f, IM_COL32(110, 145, 185, 255), 24, 1.3f);
                    ImVec2 p1(center.x - 5.5f, center.y + 2.5f);
                    ImVec2 p2(center.x + 0.5f, center.y + 3.0f);
                    ImVec2 p3(center.x + 3.5f, center.y - 2.5f);
                    dl->AddLine(p1, p2, IM_COL32(225, 235, 245, 255), 2.0f);
                    dl->AddLine(p2, p3, IM_COL32(225, 235, 245, 255), 2.0f);
                    dl->AddCircleFilled(p2, 2.2f, IM_COL32(225, 235, 245, 255), 12);
                                        dl->AddCircle(p3, 3.0f, IM_COL32(225, 235, 245, 255), 14, 1.5f);

                    ImGui::Dummy(ImVec2(24.0f, btnH));
                    ImGui::SameLine(0.0f, 4.0f);
                    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (btnH - ImGui::GetTextLineHeight()) * 0.5f);
                    ImGui::TextDisabled("%s", tr.hintSteamButton);
                }

                ImGui::SameLine(0.0f, 28.0f);

                {
                    ImVec2 p = ImGui::GetCursorScreenPos();
                    ImVec2 pMin(p.x, p.y + 2.0f);
                    ImVec2 pMax(p.x + 22.0f, p.y + btnH - 2.0f);
                    dl->AddRectFilled(pMin, pMax, IM_COL32(36, 46, 58, 255), 5.0f);
                    dl->AddRect(pMin, pMax, IM_COL32(110, 145, 185, 255), 5.0f, 0, 1.3f);
                    float cy = (pMin.y + pMax.y) * 0.5f;
                    float cx = (pMin.x + pMax.x) * 0.5f;
                    dl->AddCircleFilled(ImVec2(cx - 5.0f, cy), 1.6f, IM_COL32(225, 235, 245, 255), 10);
                    dl->AddCircleFilled(ImVec2(cx,        cy), 1.6f, IM_COL32(225, 235, 245, 255), 10);
                    dl->AddCircleFilled(ImVec2(cx + 5.0f, cy), 1.6f, IM_COL32(225, 235, 245, 255), 10);

                    ImGui::Dummy(ImVec2(24.0f, btnH));
                    ImGui::SameLine(0.0f, 4.0f);
                    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (btnH - ImGui::GetTextLineHeight()) * 0.5f);
                    ImGui::TextDisabled("%s", tr.hintDotsButton);
                }
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();

            ImGui::Spacing();

            // 2. ВКЛАДКИ НАСТРОЕК + ВИЗУАЛИЗАТОРЫ
            SettingsTabs::Render(processor, activeGamepad != nullptr, tr, needSave, requestedTabIdx, currentTabIdx);
            requestedTabIdx = -1;

            if (needSave) processor.config.Save();

            ImGui::End();

            ImGui::Render();
            const float clearColor[4] = { 0.055f, 0.070f, 0.095f, 1.00f };
            g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
            g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clearColor);
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

            HRESULT hr = g_pSwapChain->Present(1, 0);
            g_SwapChainOccluded = (hr == DXGI_STATUS_OCCLUDED);
        } else {
            Sleep(8);
        }
    }

    processor.config.Save();
    if (activeGamepad) {
        ValveHid::RestoreLizardMode();
        SDL_CloseGamepad(activeGamepad);
    }
    processor.ShutdownViGEm();
    SDL_Quit();

    RemoveTrayIcon();
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    if (g_osdHwnd) DestroyWindow(g_osdHwnd);
    UnregisterClassW(osdWc.lpszClassName, hInstance);
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    if (g_appIcon) DestroyIcon(g_appIcon);
    if (hMutex) CloseHandle(hMutex);
    return 0;
}

bool CreateDeviceD3D(HWND hWnd) {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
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

void CreateRenderTarget() {
    ID3D11Texture2D* pBackBuffer = nullptr;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    if (pBackBuffer) {
        g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
        pBackBuffer->Release();
    }
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = nullptr; }
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) return true;

    switch (msg) {
        case WM_GETMINMAXINFO: {
            MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = 1140;
            mmi->ptMinTrackSize.y = 740;
            return 0;
        }

        case WM_SIZE:
            if (wParam == SIZE_MINIMIZED) return 0;
            g_ResizeWidth = (UINT)LOWORD(lParam);
            g_ResizeHeight = (UINT)HIWORD(lParam);
            return 0;

        case WM_CLOSE:
            ShowWindow(hWnd, SW_HIDE);
            return 0;

        case WM_TRAYICON:
            if (lParam == WM_LBUTTONDBLCLK || lParam == WM_LBUTTONUP) {
                ShowWindow(hWnd, SW_RESTORE);
                SetForegroundWindow(hWnd);
            } else if (lParam == WM_RBUTTONUP) {
                POINT pt;
                GetCursorPos(&pt);
                HMENU hMenu = CreatePopupMenu();
                const LangStrings& tr = GetStrings(g_currentLang);
                AppendMenuW(hMenu, MF_STRING, ID_TRAY_OPEN, tr.trayOpen);
                AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
                AppendMenuW(hMenu, MF_STRING, ID_TRAY_EXIT, tr.trayExit);
                SetForegroundWindow(hWnd);
                TrackPopupMenu(hMenu, TPM_BOTTOMALIGN | TPM_LEFTALIGN, pt.x, pt.y, 0, hWnd, nullptr);
                DestroyMenu(hMenu);
            }
            return 0;

        case WM_COMMAND:
            if (LOWORD(wParam) == ID_TRAY_OPEN) {
                ShowWindow(hWnd, SW_RESTORE);
                SetForegroundWindow(hWnd);
            } else if (LOWORD(wParam) == ID_TRAY_EXIT) {
                g_appRunning = false;
                PostQuitMessage(0);
            }
            return 0;

        case WM_DESTROY:
            g_appRunning = false;
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}



