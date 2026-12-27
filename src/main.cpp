#include "AppInfo.h"
#include "AppIcon.h"
#include "Localization.h"
#include "InputProcessor.h"
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

#include <SDL3/SDL.h>
#include <d3d11.h>
#include <shellapi.h>
#include <chrono>
#include <string>
#include <cmath>
#include <algorithm>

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

void ApplySteamInputTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowPadding     = ImVec2(18, 16);
    style.FramePadding      = ImVec2(12, 8);
    style.ItemSpacing       = ImVec2(12, 12);
    style.ItemInnerSpacing  = ImVec2(8, 6);
    style.WindowRounding    = 0.0f;
    style.ChildRounding     = 10.0f;
    style.FrameRounding     = 6.0f;
    style.GrabRounding      = 12.0f; // Круглые ползунки в стиле Steam
    style.GrabMinSize       = 16.0f;
    style.TabRounding       = 6.0f;
    style.ScrollbarRounding = 8.0f;
    style.ChildBorderSize   = 1.0f;
    style.FrameBorderSize   = 0.0f;

    ImVec4* c = style.Colors;
    c[ImGuiCol_WindowBg]         = ImVec4(0.06f, 0.08f, 0.11f, 1.00f); // #0F141C Steam Dark
    c[ImGuiCol_ChildBg]          = ImVec4(0.09f, 0.12f, 0.16f, 1.00f); // #171E29 Карточки
    c[ImGuiCol_Border]           = ImVec4(0.18f, 0.25f, 0.34f, 0.70f);
    c[ImGuiCol_FrameBg]          = ImVec4(0.13f, 0.17f, 0.23f, 1.00f);
    c[ImGuiCol_FrameBgHovered]   = ImVec4(0.17f, 0.23f, 0.31f, 1.00f);
    c[ImGuiCol_FrameBgActive]    = ImVec4(0.20f, 0.28f, 0.38f, 1.00f);
    c[ImGuiCol_Tab]              = ImVec4(0.11f, 0.15f, 0.20f, 1.00f);
    c[ImGuiCol_TabHovered]       = ImVec4(0.14f, 0.45f, 0.78f, 1.00f);
    c[ImGuiCol_TabActive]        = ImVec4(0.10f, 0.62f, 1.00f, 1.00f); // #1A9FFF Steam Blue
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

void DrawLiveVisualizerPanel(const LiveTelemetry& tel, const LangStrings& tr) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 16));
    ImGui::BeginChild("LiveVizCard", ImVec2(0, 0), true, ImGuiWindowFlags_AlwaysUseWindowPadding);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::TextColored(ImVec4(0.22f, 0.68f, 1.0f, 1.0f), "%s", tr.liveTestTitle);
    ImGui::Separator();
    ImGui::Spacing();

    // 1. Триггеры LT / RT
    ImGui::TextDisabled("%s", tr.liveTriggers);
    ImGui::ProgressBar(tel.leftTrigger, ImVec2(-1, 18), "LT");
    ImGui::ProgressBar(tel.rightTrigger, ImVec2(-1, 18), "RT");
    ImGui::Spacing();

    // 2. Трекпады (2 интерактивных круга рядом)
    ImGui::TextDisabled("%s", tr.livePadsAndSticks);
    float availW = ImGui::GetContentRegionAvail().x;
    float radius = std::min(58.0f, (availW - 24.0f) * 0.24f);
    ImVec2 p0 = ImGui::GetCursorScreenPos();

    auto drawPad = [&](ImVec2 center, bool touched, float px, float py, const char* lbl) {
        dl->AddCircleFilled(center, radius, IM_COL32(22, 29, 39, 255), 36);
        dl->AddCircle(center, radius, touched ? IM_COL32(26, 159, 255, 255) : IM_COL32(55, 72, 95, 255), 36, 2.0f);
        dl->AddLine(ImVec2(center.x - radius + 6, center.y), ImVec2(center.x + radius - 6, center.y), IM_COL32(40, 52, 68, 160));
        dl->AddLine(ImVec2(center.x, center.y - radius + 6), ImVec2(center.x, center.y + radius - 6), IM_COL32(40, 52, 68, 160));
        if (touched) {
            float fx = center.x + (px - 0.5f) * 2.0f * (radius - 8.0f);
            float fy = center.y + (py - 0.5f) * 2.0f * (radius - 8.0f);
            dl->AddCircleFilled(ImVec2(fx, fy), 8.0f, IM_COL32(56, 189, 248, 255));
        }
        ImVec2 ts = ImGui::CalcTextSize(lbl);
        dl->AddText(ImVec2(center.x - ts.x * 0.5f, center.y + radius + 5.0f), IM_COL32(140, 160, 185, 255), lbl);
    };

    ImVec2 leftPadC(p0.x + radius + 8.0f, p0.y + radius + 4.0f);
    ImVec2 rightPadC(p0.x + availW - radius - 8.0f, p0.y + radius + 4.0f);
    drawPad(leftPadC, tel.leftPadTouch, tel.leftPadX, tel.leftPadY, "L-PAD");
    drawPad(rightPadC, tel.rightPadTouch, tel.rightPadX, tel.rightPadY, "R-PAD");
    ImGui::Dummy(ImVec2(0, radius * 2.0f + 26.0f));

    // 3. Стики + ёмкостные датчики касания
    p0 = ImGui::GetCursorScreenPos();
    auto drawStick = [&](ImVec2 center, float sx, float sy, bool capTouch, const char* lbl) {
        dl->AddCircleFilled(center, radius, IM_COL32(22, 29, 39, 255), 36);
        dl->AddCircle(center, radius, capTouch ? IM_COL32(45, 212, 191, 255) : IM_COL32(55, 72, 95, 255), 36, capTouch ? 3.0f : 1.5f);
        float dx = center.x + sx * (radius - 10.0f);
        float dy = center.y + sy * (radius - 10.0f);
        dl->AddLine(center, ImVec2(dx, dy), IM_COL32(26, 159, 255, 180), 2.0f);
        dl->AddCircleFilled(ImVec2(dx, dy), 9.0f, capTouch ? IM_COL32(45, 212, 191, 255) : IM_COL32(26, 159, 255, 255));
        ImVec2 ts = ImGui::CalcTextSize(lbl);
        dl->AddText(ImVec2(center.x - ts.x * 0.5f, center.y + radius + 5.0f), IM_COL32(140, 160, 185, 255), lbl);
    };

    ImVec2 leftStkC(p0.x + radius + 8.0f, p0.y + radius + 4.0f);
    ImVec2 rightStkC(p0.x + availW - radius - 8.0f, p0.y + radius + 4.0f);
    drawStick(leftStkC, tel.leftStickX, tel.leftStickY, tel.leftStickTouch, "L-STICK");
    drawStick(rightStkC, tel.rightStickX, tel.rightStickY, tel.rightStickTouch, "R-STICK");
    ImGui::Dummy(ImVec2(0, radius * 2.0f + 28.0f));

    // 4. Индикаторы ёмкостных датчиков и гироскопа
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::TextDisabled("%s", tr.liveGyroAndCap);

    auto capBadge = [&](bool active, const char* name) {
        ImGui::TextColored(active ? ImVec4(0.18f, 0.85f, 0.75f, 1.0f) : ImVec4(0.45f, 0.52f, 0.60f, 1.0f),
            "%s %s", active ? "[●]" : "[○]", name);
    };
    capBadge(tel.leftStickTouch, tr.capLeftStick);
    capBadge(tel.rightStickTouch, tr.capRightStick);

    ImGui::Spacing();
    ImGui::Text("Gyro X: %.2f | Y: %.2f", tel.gyroPitch, tel.gyroYaw);
    ImGui::TextColored(tel.gyroActive ? ImVec4(0.25f, 0.95f, 0.45f, 1.0f) : ImVec4(0.50f, 0.58f, 0.68f, 1.0f),
        "● %s", tel.gyroActive ? tr.gyroStatusActive : tr.gyroStatusIdle);

    ImGui::EndChild();
    ImGui::PopStyleVar();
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
            mmi->ptMinTrackSize.x = 880; // Минимальная ширина окна
            mmi->ptMinTrackSize.y = 660; // Минимальная высота окна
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

template <typename ResetFunc>
void DrawTabFooter(const char* resetLabel, const char* idSuffix, ResetFunc&& onReset, bool& needSave) {
    ImGui::Separator();
    ImGui::Spacing();
    float btnWidth = 240.0f;
    ImGui::SetCursorPosX(ImGui::GetContentRegionAvail().x - btnWidth + ImGui::GetCursorPosX());
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.24f, 0.16f, 0.18f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.38f, 0.20f, 0.22f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.50f, 0.22f, 0.25f, 1.0f));
    std::string btnId = std::string(resetLabel) + "##" + idSuffix;
    if (ImGui::Button(btnId.c_str(), ImVec2(btnWidth, 38))) {
        onReset();
        needSave = true;
    }
    ImGui::PopStyleColor(3);
}
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int) {
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (!SDL_Init(SDL_INIT_GAMEPAD | SDL_INIT_SENSOR)) {
        MessageBoxA(nullptr, SDL_GetError(), AppInfo::NameA, MB_ICONERROR);
        return 1;
    }

    g_appIcon = CreateControllerAppIcon(64);

    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, hInstance, g_appIcon, nullptr, nullptr, nullptr, AppInfo::WndClass, g_appIcon };
    RegisterClassExW(&wc);

    // Широкое окно 1060x750 с возможностью изменять размер (WS_OVERLAPPEDWINDOW)
    HWND hwnd = CreateWindowW(wc.lpszClassName, AppInfo::NameW,
        WS_OVERLAPPEDWINDOW,
        80, 60, 1060, 750, nullptr, nullptr, wc.hInstance, nullptr);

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
    auto lastTime = std::chrono::steady_clock::now();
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
                activeGamepad = SDL_OpenGamepad(event.gdevice.which);
                if (activeGamepad) {
                    // Отключаем Lizard Mode и активируем IMU + ёмкостные датчики Valve
                    processor.EnableValveFullMode();
                    if (SDL_GamepadHasSensor(activeGamepad, SDL_SENSOR_GYRO)) {
                        SDL_SetGamepadSensorEnabled(activeGamepad, SDL_SENSOR_GYRO, true);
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

            // ==========================================
            // ВЕРХНЯЯ ПАНЕЛЬ СТАТУСА И ВЫБОРА ЯЗЫКА (БЕЗ СКРОЛЛА)
            // ==========================================
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 12));
            ImGui::BeginChild("TopStatusBar", ImVec2(0, 84), true, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
            {
                ImGui::BeginGroup();
                ImGui::TextColored(activeGamepad ? ImVec4(0.25f, 0.90f, 0.45f, 1.0f) : ImVec4(1.0f, 0.40f, 0.40f, 1.0f),
                    "● %s %s", tr.controllerLabel, activeGamepad ? SDL_GetGamepadName(activeGamepad) : tr.controllerDisconnected);

                const char* drvText = tr.driverWaiting;
                switch (processor.GetDriverStatus()) {
                    case DriverStatus::ErrorAlloc: drvText = tr.driverErrorAlloc; break;
                    case DriverStatus::NotFound:   drvText = tr.driverNotFound; break;
                    case DriverStatus::ErrorXbox:  drvText = tr.driverErrorXbox; break;
                    case DriverStatus::Ready:      drvText = tr.driverReady; break;
                    default: break;
                }
                ImGui::TextColored(processor.IsViGEmConnected() ? ImVec4(0.25f, 0.90f, 0.45f, 1.0f) : ImVec4(1.0f, 0.40f, 0.40f, 1.0f),
                    "● %s %s", tr.driverLabel, drvText);
                ImGui::EndGroup();

                float langBoxW = 190.0f;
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

            // ==========================================
            // РАЗДЕЛЕНИЕ НА 2 КОЛОНКИ: СЛЕВА НАСТРОЙКИ, СПРАВА ВИЗУАЛИЗАТОР
            // ==========================================
            float totalAvailW = ImGui::GetContentRegionAvail().x;
            float vizWidth = 300.0f;
            float leftColWidth = totalAvailW - vizWidth - ImGui::GetStyle().ItemSpacing.x;

            ImGui::BeginChild("LeftSettingsColumn", ImVec2(leftColWidth, 0), false);
            {
                // ШАПКА ВЫБОРА ПРОФИЛЯ
                ImGui::TextDisabled("%s", tr.profileHeader);
                ImGui::SameLine(ImGui::GetContentRegionAvail().x - 165.0f);
                ImGui::TextColored(ImVec4(0.35f, 0.75f, 1.0f, 0.90f), "✓ %s", tr.autoSaveNote);

                float cardWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
                bool isDesktop = (processor.config.currentMode == AppMode::Desktop);

                ImGui::PushStyleColor(ImGuiCol_Button,        isDesktop ? ImVec4(0.10f, 0.52f, 0.88f, 1.00f) : ImVec4(0.11f, 0.14f, 0.19f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, isDesktop ? ImVec4(0.16f, 0.60f, 0.96f, 1.00f) : ImVec4(0.16f, 0.21f, 0.28f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.08f, 0.45f, 0.78f, 1.00f));
                std::string deskBtnLabel = std::string(tr.profileDesktopTitle) + "\n" + tr.profileDesktopDesc;
                if (ImGui::Button(deskBtnLabel.c_str(), ImVec2(cardWidth, 68))) {
                    processor.SetMode(AppMode::Desktop);
                }
                ImGui::PopStyleColor(3);

                ImGui::SameLine();

                ImGui::PushStyleColor(ImGuiCol_Button,        !isDesktop ? ImVec4(0.12f, 0.58f, 0.45f, 1.00f) : ImVec4(0.11f, 0.14f, 0.19f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, !isDesktop ? ImVec4(0.16f, 0.68f, 0.52f, 1.00f) : ImVec4(0.16f, 0.21f, 0.28f, 1.00f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.10f, 0.50f, 0.38f, 1.00f));
                std::string gameBtnLabel = std::string(tr.profileGameTitle) + "\n" + tr.profileGameDesc;
                if (ImGui::Button(gameBtnLabel.c_str(), ImVec2(cardWidth, 68))) {
                    processor.SetMode(AppMode::Game);
                }
                ImGui::PopStyleColor(3);

                ImGui::Spacing();
                                const float footerHeight = 58.0f;
                auto& prof = processor.config.ActiveProfile();

                if (ImGui::BeginTabBar("SettingsTabs", ImGuiTabBarFlags_None)) {

                    // 1. ОБЩИЕ (Глобальные настройки приложения)
                    if (ImGui::BeginTabItem(tr.tabGeneral)) {
                        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 14));
                        ImGui::BeginChild("GeneralScroll", ImVec2(0, -footerHeight), true, ImGuiWindowFlags_AlwaysUseWindowPadding);

                        if (ImGui::Checkbox(tr.enableRumbleLabel, &processor.config.enableRumble)) needSave = true;
                        if (processor.config.enableRumble) {
                            ImGui::Text("%s", tr.rumbleStrengthLabel);
                            ImGui::SetNextItemWidth(-1);
                            float rumblePct = processor.config.rumbleStrength * 100.0f;
                            if (ImGui::SliderFloat("##RumblePct", &rumblePct, 10.0f, 150.0f, "%.0f%%")) {
                                processor.config.rumbleStrength = rumblePct / 100.0f;
                                needSave = true;
                            }
                        }

                        ImGui::Spacing();
                        if (ImGui::Checkbox(tr.soundFeedbackLabel, &processor.config.soundFeedback)) needSave = true;
                        if (ImGui::Checkbox(tr.enableChordsLabel, &processor.config.enableSteamChords)) needSave = true;

                        ImGui::Spacing();
                        ImGui::Text("%s", tr.autoSleepLabel);
                        ImGui::SetNextItemWidth(-1);
                        if (ImGui::SliderInt("##AutoSleep", &processor.config.autoSleepMinutes, 0, 60, "%d min")) needSave = true;

                        ImGui::Spacing();
                        if (activeGamepad) {
                            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.55f, 0.18f, 0.20f, 1.0f));
                            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.70f, 0.22f, 0.24f, 1.0f));
                            if (ImGui::Button(tr.powerOffBtnLabel, ImVec2(290, 40))) {
                                processor.PowerOffController();
                            }
                            ImGui::PopStyleColor(2);
                            ImGui::Spacing();
                        }

                        ImGui::TextDisabled("%s", tr.trayHint);
                        ImGui::EndChild();
                        ImGui::PopStyleVar();

                        DrawTabFooter(tr.btnResetDefaults, "ResetGen", [&]() { processor.config.ResetGeneral(); }, needSave);
                        ImGui::EndTabItem();
                    }

                    // 2. ТРЕКПАДЫ (Настройки только для выбранного в шапке профиля!)
                    if (ImGui::BeginTabItem(tr.tabTrackpads)) {
                        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 14));
                        ImGui::BeginChild("TrackpadsScroll", ImVec2(0, -footerHeight), true, ImGuiWindowFlags_AlwaysUseWindowPadding);

                        if (isDesktop) {
                            ImGui::TextColored(ImVec4(0.22f, 0.68f, 1.0f, 1.0f), "● %s", tr.profileDesktopTitle);
                            ImGui::Spacing();

                            ImGui::Text("%s", tr.rightPadDesktopSens);
                            ImGui::SetNextItemWidth(-1);
                            if (ImGui::SliderFloat("##TpMouse", &prof.rightPadSens, 300.0f, 4000.0f, "%.0f")) needSave = true;

                            ImGui::Spacing();
                            ImGui::Text("%s", tr.leftPadDesktopScroll);
                            ImGui::SetNextItemWidth(-1);
                            if (ImGui::SliderFloat("##TpScroll", &prof.leftPadSens, 200.0f, 3500.0f, "%.0f")) needSave = true;
                        } else {
                            ImGui::TextColored(ImVec4(0.22f, 0.85f, 0.62f, 1.0f), "● %s", tr.profileGameTitle);
                            ImGui::Spacing();

                            ImGui::Text("%s", tr.rightPadGameSens);
                            ImGui::SetNextItemWidth(-1);
                            if (ImGui::SliderFloat("##TpStick", &prof.rightPadSens, 10000.0f, 90000.0f, "%.0f")) needSave = true;

                            ImGui::Spacing();
                            ImGui::Text("%s", tr.leftPadGameDpadDz);
                            ImGui::SetNextItemWidth(-1);
                            if (ImGui::SliderFloat("##TpDpadDz", &prof.leftPadDeadzone, 0.15f, 0.65f, "%.2f")) needSave = true;
                        }

                        ImGui::EndChild();
                        ImGui::PopStyleVar();

                        DrawTabFooter(tr.btnResetDefaults, "ResetTp", [&]() { prof.ResetTrackpads(!isDesktop); }, needSave);
                        ImGui::EndTabItem();
                    }

                    // 3. СТИКИ (Для активного профиля)
                    if (ImGui::BeginTabItem(tr.tabSticks)) {
                        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 14));
                        ImGui::BeginChild("SticksScroll", ImVec2(0, -footerHeight), true, ImGuiWindowFlags_AlwaysUseWindowPadding);

                        ImGui::Text("%s", tr.leftStickDeadzone);
                        ImGui::SetNextItemWidth(-1);
                        if (ImGui::SliderFloat("##LsDz", &prof.leftStickDeadzone, 0.0f, 0.40f, "%.2f")) needSave = true;

                        ImGui::Spacing();
                        ImGui::Text("%s", tr.rightStickDeadzone);
                        ImGui::SetNextItemWidth(-1);
                        if (ImGui::SliderFloat("##RsDz", &prof.rightStickDeadzone, 0.0f, 0.40f, "%.2f")) needSave = true;

                        ImGui::Spacing();
                        ImGui::Text("%s", tr.stickSensitivity);
                        ImGui::SetNextItemWidth(-1);
                        if (ImGui::SliderFloat("##StickSens", &prof.stickSensitivity, 0.50f, 1.50f, "%.2fx")) needSave = true;

                        ImGui::EndChild();
                        ImGui::PopStyleVar();

                        DrawTabFooter(tr.btnResetDefaults, "ResetSticks", [&]() { prof.ResetSticks(); }, needSave);
                        ImGui::EndTabItem();
                    }

                    // 4. ТРИГГЕРЫ (Для активного профиля)
                    if (ImGui::BeginTabItem(tr.tabTriggers)) {
                        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 14));
                        ImGui::BeginChild("TriggersScroll", ImVec2(0, -footerHeight), true, ImGuiWindowFlags_AlwaysUseWindowPadding);

                        ImGui::Text("%s", tr.leftTriggerThreshold);
                        ImGui::SetNextItemWidth(-1);
                        if (ImGui::SliderFloat("##LtThresh", &prof.leftTriggerThreshold, 0.05f, 0.80f, "%.2f")) needSave = true;

                        ImGui::Spacing();
                        ImGui::Text("%s", tr.rightTriggerThreshold);
                        ImGui::SetNextItemWidth(-1);
                        if (ImGui::SliderFloat("##RtThresh", &prof.rightTriggerThreshold, 0.05f, 0.80f, "%.2f")) needSave = true;

                        ImGui::Spacing();
                        if (ImGui::Checkbox(tr.hairTriggerMode, &prof.hairTriggerMode)) needSave = true;

                        ImGui::EndChild();
                        ImGui::PopStyleVar();

                        DrawTabFooter(tr.btnResetDefaults, "ResetTrig", [&]() { prof.ResetTriggers(); }, needSave);
                        ImGui::EndTabItem();
                    }

                                        // 5. ГИРОСКОП (Адаптирован под активный профиль)
                    if (ImGui::BeginTabItem(tr.tabGyro)) {
                        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 14));
                        ImGui::BeginChild("GyroScroll", ImVec2(0, -footerHeight), true, ImGuiWindowFlags_AlwaysUseWindowPadding);

                        ImGui::Text("%s", tr.gyroActivationLabel);
                        ImGui::SetNextItemWidth(-1);
                        int gyroIdx = static_cast<int>(prof.gyroActivation);
                        if (ImGui::Combo("##GyroAct", &gyroIdx, tr.gyroActOptions, 5)) {
                            prof.gyroActivation = static_cast<GyroActivationMode>(gyroIdx);
                            needSave = true;
                        }

                        ImGui::Text("%s", tr.gyroStatusLabel);
                        ImGui::SameLine();
                        ImGui::TextColored(processor.telemetry.gyroActive ? ImVec4(0.25f, 0.95f, 0.45f, 1.0f) : ImVec4(0.55f, 0.60f, 0.68f, 1.0f),
                            "● %s", processor.telemetry.gyroActive ? tr.gyroStatusActive : tr.gyroStatusIdle);

                        if (ImGui::Checkbox(tr.gyroInvertY, &prof.invertGyroY)) needSave = true;

                        ImGui::Spacing();
                        ImGui::Separator();
                        ImGui::Spacing();

                        ImGui::Text("%s", tr.gyroSensLabel);
                        ImGui::SetNextItemWidth(-1);
                        if (isDesktop) {
                            if (ImGui::SliderFloat("##GyroSens", &prof.gyroSens, 1.0f, 80.0f, "%.1f")) needSave = true;
                        } else {
                            if (ImGui::SliderFloat("##GyroSens", &prof.gyroSens, 1000.0f, 25000.0f, "%.0f")) needSave = true;
                            ImGui::Spacing();
                            ImGui::Text("%s", tr.gameDeadzone);
                            ImGui::SetNextItemWidth(-1);
                            if (ImGui::SliderFloat("##GyroDz", &prof.gameStickDeadzone, 0.0f, 0.35f, "%.2f")) needSave = true;
                        }

                        ImGui::EndChild();
                        ImGui::PopStyleVar();

                        DrawTabFooter(tr.btnResetDefaults, "ResetGyro", [&]() { prof.ResetGyro(!isDesktop); }, needSave);
                        ImGui::EndTabItem();
                    }

                    // 6. ГОРЯЧИЕ КЛАВИШИ (Аккорды кнопки Steam + Bluetooth)
                    if (ImGui::BeginTabItem(tr.tabHotkeys)) {
                        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 14));
                        ImGui::BeginChild("HotkeysScroll", ImVec2(0, -footerHeight), true, ImGuiWindowFlags_AlwaysUseWindowPadding);

                        ImGui::Text("%s", tr.hotkeysHeader);
                        ImGui::Spacing();

                        auto drawChordRow = [&](const char* label, const char* id, ChordAction& actionRef) {
                            ImGui::AlignTextToFramePadding();
                            ImGui::Text("%s", label);
                            ImGui::SameLine(280.0f);
                            ImGui::SetNextItemWidth(-1);
                            int actIdx = static_cast<int>(actionRef);
                            if (ImGui::Combo(id, &actIdx, tr.chordActionNames, 10)) {
                                actionRef = static_cast<ChordAction>(actIdx);
                                needSave = true;
                            }
                        };

                        drawChordRow(tr.comboSteamY,      "##ActY",      processor.config.chordSteamY);
                        drawChordRow(tr.comboSteamB,      "##ActB",      processor.config.chordSteamB);
                        drawChordRow(tr.comboSteamX,      "##ActX",      processor.config.chordSteamX);
                        drawChordRow(tr.comboSteamRB,     "##ActRB",     processor.config.chordSteamRB);
                        drawChordRow(tr.comboSteamLB,     "##ActLB",     processor.config.chordSteamLB);
                        drawChordRow(tr.comboSteamDUp,    "##ActDUp",    processor.config.chordSteamDUp);
                        drawChordRow(tr.comboSteamDDown,  "##ActDDown",  processor.config.chordSteamDDown);
                        drawChordRow(tr.comboSteamDRight, "##ActDRight", processor.config.chordSteamDRight);
                        drawChordRow(tr.comboLongPress,   "##ActLong",   processor.config.chordLongPress);

                        ImGui::Spacing();
                        ImGui::Separator();
                        ImGui::Spacing();
                        ImGui::TextWrapped("%s", tr.hotkeysFixedHint);

                        ImGui::EndChild();
                        ImGui::PopStyleVar();

                        DrawTabFooter(tr.btnResetDefaults, "ResetKeys", [&]() { processor.config.ResetHotkeys(); }, needSave);
                        ImGui::EndTabItem();
                    }

                    ImGui::EndTabBar();
                }
            }
            ImGui::EndChild(); // Конец левой колонки настроек

            // ПРАВАЯ КОЛОНКА: ЖИВОЙ ВИЗУАЛИЗАТОР
            ImGui::SameLine();
            DrawLiveVisualizerPanel(processor.telemetry, tr);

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
