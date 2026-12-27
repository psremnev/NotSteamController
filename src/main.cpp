#include "AppInfo.h"
#include "AppIcon.h"
#include "Localization.h"
#include "InputProcessor.h"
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

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

void ApplyDarkTitleBar(HWND hwnd) {
    BOOL useDark = TRUE;
    DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &useDark, sizeof(useDark));
    COLORREF captionColor = RGB(15, 20, 28); // #0F141C в тон фона окна
    DwmSetWindowAttribute(hwnd, DWMWA_CAPTION_COLOR, &captionColor, sizeof(captionColor));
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
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_STEAM, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_STEAMDECK, "1");

    if (!SDL_Init(SDL_INIT_GAMEPAD | SDL_INIT_SENSOR)) {
        MessageBoxA(nullptr, SDL_GetError(), AppInfo::NameA, MB_ICONERROR);
        return 1;
    }

    g_appIcon = CreateControllerAppIcon(64);

    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, hInstance, g_appIcon, nullptr, nullptr, nullptr, AppInfo::WndClass, g_appIcon };
    RegisterClassExW(&wc);

    HWND hwnd = CreateWindowW(wc.lpszClassName, AppInfo::NameW,
        WS_OVERLAPPEDWINDOW,
        80, 50, 1140, 740, nullptr, nullptr, wc.hInstance, nullptr);

    ApplyDarkTitleBar(hwnd);
    SendMessageW(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(g_appIcon));
    SendMessageW(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(g_appIcon));

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    InitTrayIcon(hwnd, g_appIcon);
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
    processor.InitViGEm();

    SDL_Gamepad* activeGamepad = nullptr;
    auto isRealSteamController = [](SDL_JoystickID id) -> bool {
        Uint16 vid = SDL_GetJoystickVendorForID(id);
        Uint16 pid = SDL_GetJoystickProductForID(id);
        // Игнорируем виртуальный Xbox 360 (VID 0x045E, PID 0x028E)
        if (vid == 0x045E && pid == 0x028E) return false;
        // Приоритет устройствам Valve (0x28DE) или любым другим физическим геймпадам
        return true;
    };

    auto tryAttachExistingGamepad = [&]() {
        if (activeGamepad) return;
        int count = 0;
        SDL_JoystickID* ids = SDL_GetGamepads(&count);
        if (ids) {
            // Сначала ищем именно устройство Valve (0x28DE)
            SDL_JoystickID targetId = 0;
            for (int i = 0; i < count; ++i) {
                if (SDL_GetJoystickVendorForID(ids[i]) == 0x28DE) {
                    targetId = ids[i];
                    break;
                }
            }
            // Если Valve не найден, берём любой другой не-виртуальный геймпад
            if (targetId == 0) {
                for (int i = 0; i < count; ++i) {
                    if (isRealSteamController(ids[i])) {
                        targetId = ids[i];
                        break;
                    }
                }
            }
            if (targetId != 0) {
                activeGamepad = SDL_OpenGamepad(targetId);
                if (activeGamepad) {
                    processor.EnableValveFullMode();
                    if (SDL_GamepadHasSensor(activeGamepad, SDL_SENSOR_GYRO)) {
                        SDL_SetGamepadSensorEnabled(activeGamepad, SDL_SENSOR_GYRO, true);
                    }
                }
            }
            SDL_free(ids);
        }
    };
    tryAttachExistingGamepad();

    auto lastTime = std::chrono::steady_clock::now();
    float hidKeepAliveTimer = 0.0f;
    bool needSave = false;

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
            if (event.type == SDL_EVENT_GAMEPAD_ADDED && !activeGamepad) {
                if (isRealSteamController(event.gdevice.which)) {
                    activeGamepad = SDL_OpenGamepad(event.gdevice.which);
                    if (activeGamepad) {
                        processor.EnableValveFullMode();
                        if (SDL_GamepadHasSensor(activeGamepad, SDL_SENSOR_GYRO)) {
                            SDL_SetGamepadSensorEnabled(activeGamepad, SDL_SENSOR_GYRO, true);
                        }
                    }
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
            else processor.EnableValveFullMode();
        }

        if (activeGamepad) {
            processor.ProcessFrame(activeGamepad, dt);
        }

        if (IsWindowVisible(hwnd) && !IsIconic(hwnd)) {
            const auto& tr = GetStrings(processor.config.language);

            ImGui_ImplDX11_NewFrame();
            ImGui_ImplWin32_NewFrame();
            ImGui::NewFrame();

            ImGui::SetNextWindowPos(ImVec2(0, 0));
            ImGui::SetNextWindowSize(io.DisplaySize);
            ImGui::Begin("MainPanel", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);

            // 1. ВЕРХНЯЯ ШАПКА СТАТУСА И ЯЗЫКА (БЕЗ СКРОЛЛА, С БЕЙДЖЕМ АКТИВНОСТИ)
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 14));
            ImGui::BeginChild("TopStatusBar", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
            {
                ImGui::BeginGroup();
                ImGui::Text("%s %s", tr.controllerLabel, activeGamepad ? SDL_GetGamepadName(activeGamepad) : tr.controllerDisconnected);
                ImGui::SameLine();

                // Бейдж АКТИВЕН / НЕ АКТИВЕН
                ImGui::PushStyleColor(ImGuiCol_Button, activeGamepad ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, activeGamepad ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, activeGamepad ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
                ImGui::SmallButton(activeGamepad ? tr.statusActiveBadge : tr.statusInactiveBadge);
                ImGui::PopStyleColor(3);

                const char* drvText = tr.driverWaiting;
                switch (processor.GetDriverStatus()) {
                    case DriverStatus::ErrorAlloc: drvText = tr.driverErrorAlloc; break;
                    case DriverStatus::NotFound:   drvText = tr.driverNotFound; break;
                    case DriverStatus::ErrorXbox:  drvText = tr.driverErrorXbox; break;
                    case DriverStatus::Ready:      drvText = tr.driverReady; break;
                    default: break;
                }
                ImGui::TextColored(processor.IsViGEmConnected() ? ImVec4(0.25f, 0.90f, 0.45f, 1.0f) : ImVec4(1.0f, 0.40f, 0.40f, 1.0f),
                    "[*] %s %s", tr.driverLabel, drvText);
                ImGui::EndGroup();

                float langBoxW = 200.0f;
                ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - langBoxW);
                ImGui::BeginGroup();
                ImGui::TextDisabled("%s", tr.languageLabel);
                ImGui::SetNextItemWidth(langBoxW);
                const char* langNames[2] = { "Русский", "English" };
                int langIdx = static_cast<int>(processor.config.language);
                if (ImGui::Combo("##LangCombo", &langIdx, langNames, 2)) {
                    processor.config.language = static_cast<AppLanguage>(langIdx);
                    g_currentLang = processor.config.language;
                    needSave = true;
                }
                ImGui::EndGroup();
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();

            ImGui::Spacing();

            // 2. КАРТОЧКА ВЫБОРА ПРОФИЛЯ (АВТОВЫСОТА БЕЗ СКРОЛЛА)
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 14));
            ImGui::BeginChild("ProfileSelectorBox", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
            {
                ImGui::TextDisabled("%s", tr.profileHeader);
                ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - 180.0f);
                ImGui::TextColored(ImVec4(0.35f, 0.75f, 1.0f, 0.90f), "OK] %s", tr.autoSaveNote);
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
            SettingsTabs::Render(processor, activeGamepad != nullptr, tr, needSave);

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
    if (activeGamepad) SDL_CloseGamepad(activeGamepad);
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupDeviceD3D();
    if (g_appIcon) DestroyIcon(g_appIcon);
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    SDL_Quit();
    return 0;
}
