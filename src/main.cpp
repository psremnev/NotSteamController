#include "AppInfo.h"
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

#define WM_TRAYICON (WM_USER + 1)
#define ID_TRAY_SHOW 1001
#define ID_TRAY_EXIT 1002

static ID3D11Device* g_pd3dDevice = nullptr;
static ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
static IDXGISwapChain* g_pSwapChain = nullptr;
static ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;
static NOTIFYICONDATAW g_nid{};
static bool g_appRunning = true;
static AppLanguage g_currentLang = AppLanguage::Russian;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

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

void InitTrayIcon(HWND hWnd) {
    g_nid.cbSize = sizeof(NOTIFYICONDATAW);
    g_nid.hWnd = hWnd;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAYICON;
    g_nid.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wcscpy_s(g_nid.szTip, AppInfo::NameW);
    Shell_NotifyIconW(NIM_ADD, &g_nid);
}

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg) {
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
    if (!SDL_Init(SDL_INIT_GAMEPAD | SDL_INIT_SENSOR)) {
        MessageBoxA(nullptr, SDL_GetError(), AppInfo::NameA, MB_ICONERROR);
        return 1;
    }

    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, hInstance, nullptr, nullptr, nullptr, nullptr, AppInfo::WndClass, nullptr };
    RegisterClassExW(&wc);
    HWND hwnd = CreateWindowW(wc.lpszClassName, AppInfo::NameW,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        100, 100, 560, 650, nullptr, nullptr, wc.hInstance, nullptr);

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    InitTrayIcon(hwnd);
    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 18.0f, nullptr, io.Fonts->GetGlyphRangesCyrillic());

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 8.0f;
    style.FrameRounding = 5.0f;
    style.GrabRounding = 4.0f;

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    InputProcessor processor;
    processor.config.Load();
    g_currentLang = processor.config.language;
    processor.InitViGEm();

    SDL_Gamepad* activeGamepad = nullptr;
    auto lastTime = std::chrono::steady_clock::now();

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
                if (activeGamepad && SDL_GamepadHasSensor(activeGamepad, SDL_SENSOR_GYRO)) {
                    SDL_SetGamepadSensorEnabled(activeGamepad, SDL_SENSOR_GYRO, true);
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

            // Переключатель языка вверху окна
            ImGui::Text("%s", tr.languageLabel);
            ImGui::SameLine();
            ImGui::SetNextItemWidth(160.0f);
            const char* langNames[2] = { "Русский", "English" };
            int langIdx = static_cast<int>(processor.config.language);
            if (ImGui::Combo("##LangCombo", &langIdx, langNames, 2)) {
                processor.config.language = static_cast<AppLanguage>(langIdx);
                g_currentLang = processor.config.language;
            }

            ImGui::Separator();
            ImGui::Spacing();

            // Статус контроллера и драйвера
            ImGui::TextColored(activeGamepad ? ImVec4(0.3f, 0.9f, 0.4f, 1.0f) : ImVec4(1.0f, 0.4f, 0.4f, 1.0f),
                "%s %s", tr.controllerLabel, activeGamepad ? SDL_GetGamepadName(activeGamepad) : tr.controllerDisconnected);

            const char* drvText = tr.driverWaiting;
            switch (processor.GetDriverStatus()) {
                case DriverStatus::ErrorAlloc: drvText = tr.driverErrorAlloc; break;
                case DriverStatus::NotFound:   drvText = tr.driverNotFound; break;
                case DriverStatus::ErrorXbox:  drvText = tr.driverErrorXbox; break;
                case DriverStatus::Ready:      drvText = tr.driverReady; break;
                default: break;
            }
            ImGui::TextColored(processor.IsViGEmConnected() ? ImVec4(0.3f, 0.9f, 0.4f, 1.0f) : ImVec4(1.0f, 0.4f, 0.4f, 1.0f),
                "%s %s", tr.driverLabel, drvText);

            ImGui::Separator();
            ImGui::Spacing();

            // Режим работы
            ImGui::Text("%s", tr.modeHeader);
            int modeIdx = static_cast<int>(processor.config.currentMode);
            if (ImGui::RadioButton(tr.modeDesktop, &modeIdx, 0)) processor.SetMode(AppMode::Desktop);
            if (ImGui::RadioButton(tr.modeGame, &modeIdx, 1))    processor.SetMode(AppMode::Game);

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

             // Настройки гироскопа
            ImGui::Text("%s", tr.gyroActivationLabel);
            int gyroIdx = static_cast<int>(processor.config.gyroActivation);
            if (ImGui::Combo("##GyroAct", &gyroIdx, tr.gyroActOptions, 5)) {
                processor.config.gyroActivation = static_cast<GyroActivationMode>(gyroIdx);
            }

            ImGui::Text("%s", tr.gyroStatusLabel);
            ImGui::SameLine();
            ImGui::TextColored(processor.isGyroCurrentlyActive ? ImVec4(0.2f, 1.0f, 0.3f, 1.0f) : ImVec4(0.6f, 0.6f, 0.6f, 1.0f),
                "%s", processor.isGyroCurrentlyActive ? tr.gyroStatusActive : tr.gyroStatusIdle);

            ImGui::Checkbox(tr.gyroInvertY, &processor.config.invertGyroY);

            if (processor.config.gyroActivation == GyroActivationMode::RightStickTouch) {
                ImGui::InputInt(tr.rightStickCapIndex, &processor.config.rawRightStickCapButton);
                if (!processor.activeRawButtons.empty()) {
                    std::string btnList;
                    for (int b : processor.activeRawButtons) btnList += std::to_string(b) + " ";
                    ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.2f, 1.0f), "%s %s", tr.activeRawButtons, btnList.c_str());
                    ImGui::SameLine();
                    if (ImGui::SmallButton(tr.rememberFirstBtn)) {
                        processor.config.rawRightStickCapButton = processor.activeRawButtons[0];
                    }
                }
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::CollapsingHeader(tr.desktopSettingsHeader, ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::SliderFloat(tr.trackpadMouseSens, &processor.config.trackpadMouseSens, 300.0f, 4000.0f, "%.0f");
                ImGui::SliderFloat(tr.trackpadScrollSens, &processor.config.trackpadScrollSens, 200.0f, 3500.0f, "%.0f");
                ImGui::SliderFloat(tr.gyroMouseSens, &processor.config.gyroMouseSens, 1.0f, 80.0f, "%.1f");
            }

            if (ImGui::CollapsingHeader(tr.gameSettingsHeader, ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::SliderFloat(tr.trackpadStickSens, &processor.config.trackpadStickSens, 10000.0f, 90000.0f, "%.0f");
                ImGui::SliderFloat(tr.gyroStickSens, &processor.config.gyroStickSens, 1000.0f, 25000.0f, "%.0f");
                ImGui::SliderFloat(tr.gameDeadzone, &processor.config.gameStickDeadzone, 0.0f, 0.35f, "%.2f");
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::Button(tr.btnSave, ImVec2(200, 35)))         processor.config.Save();
            ImGui::SameLine();
            if (ImGui::Button(tr.btnMinimizeTray, ImVec2(160, 35))) ShowWindow(hwnd, SW_HIDE);
            ImGui::SameLine();
            if (ImGui::Button(tr.btnExit, ImVec2(120, 35)))         g_appRunning = false;

            ImGui::End();

            ImGui::Render();
            const float clear_color[4] = { 0.10f, 0.10f, 0.12f, 1.00f };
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
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    SDL_Quit();
    return 0;
}
