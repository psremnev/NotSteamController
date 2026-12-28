#include "DiagnosticsTab.h"
#include "ValveHid.h"
#include "imgui.h"
#include <SDL3/SDL.h>
#include <cstdio>

namespace DiagnosticsTab {

void Render(const InputProcessor& processor, const LangStrings& tr) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 16));
    ImGui::BeginChild("DiagScroll", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);

    // 1. Статус виртуального драйвера ViGEmBus
    const char* drvText = tr.driverWaiting;
    switch (processor.GetDriverStatus()) {
        case DriverStatus::ErrorAlloc: drvText = tr.driverErrorAlloc; break;
        case DriverStatus::NotFound:   drvText = tr.driverNotFound; break;
        case DriverStatus::ErrorXbox:  drvText = tr.driverErrorXbox; break;
        case DriverStatus::Ready:      drvText = tr.driverReady; break;
        default: break;
    }
    
    ImGui::Text("Xbox 360 Out -> L-Stick: (%d, %d) | R-Stick: (%d, %d) | GyroActive: %s",
    processor.telemetry.outXboxLX, processor.telemetry.outXboxLY,
    processor.telemetry.outXboxRX, processor.telemetry.outXboxRY,
    processor.telemetry.gyroActive ? "YES" : "NO");
    
    ImGui::Text("%s %s", tr.driverLabel, drvText);
    ImGui::SameLine();
    bool drvOk = processor.IsViGEmConnected();
    ImGui::PushStyleColor(ImGuiCol_Button, drvOk ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, drvOk ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, drvOk ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
    ImGui::SmallButton(drvOk ? tr.statusActiveBadge : tr.statusInactiveBadge);
    ImGui::PopStyleColor(3);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // 2. Список устройств SDL и HID-интерфейсов Valve
    static auto hidList = ValveHid::EnumerateDevices();
    if (ImGui::Button("Обновить список устройств / Refresh", ImVec2(320, 38))) {
        hidList = ValveHid::EnumerateDevices();
    }
    ImGui::SameLine();
    ImGui::Text("Найдено интерфейсов Valve (0x28DE): %d", static_cast<int>(hidList.size()));

    int joyCount = 0;
    SDL_JoystickID* joys = SDL_GetJoysticks(&joyCount);
    ImGui::Text("SDL Joysticks: %d", joyCount);
    if (joys) {
        for (int i = 0; i < joyCount; ++i) {
            const char* jName = SDL_GetJoystickNameForID(joys[i]);
            bool isGp = SDL_IsGamepad(joys[i]);
            ImGui::BulletText("[%d] %s (IsGamepad: %s, VID: 0x%04X, PID: 0x%04X)",
                i, jName ? jName : "Unknown", isGp ? "YES" : "NO",
                SDL_GetJoystickVendorForID(joys[i]), SDL_GetJoystickProductForID(joys[i]));
        }
        SDL_free(joys);
    }

    ImGui::Spacing();
    for (int i = 0; i < static_cast<int>(hidList.size()); ++i) {
        const auto& d = hidList[i];
        ImGui::BulletText("[%d] PID: 0x%04X | UsagePage: 0x%04X | Usage: 0x%04X | IF: %d (%s)",
            i, d.productId, d.usagePage, d.usage, d.interfaceNumber, d.productName.c_str());
    }

    ImGui::EndChild();
    ImGui::PopStyleVar();
}

} // namespace DiagnosticsTab
