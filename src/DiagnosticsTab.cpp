#include "DiagnosticsTab.h"
#include "ValveHid.h"
#include "imgui.h"
#include <SDL3/SDL.h>
#include <cstdio>

namespace DiagnosticsTab {

void Render(const InputProcessor& processor, const LangStrings& tr) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 16));
    ImGui::BeginChild("DiagScroll", ImVec2(0, 0), true, ImGuiWindowFlags_AlwaysUseWindowPadding);

    const char* drvText = tr.driverWaiting;
    switch (processor.GetDriverStatus()) {
        case DriverStatus::ErrorAlloc: drvText = tr.driverErrorAlloc; break;
        case DriverStatus::NotFound:   drvText = tr.driverNotFound; break;
        case DriverStatus::ErrorXbox:  drvText = tr.driverErrorXbox; break;
        case DriverStatus::Ready:      drvText = tr.driverReady; break;
        default: break;
    }
    ImGui::Text("%s %s", tr.driverLabel, drvText);
    ImGui::SameLine();
    bool drvOk = processor.IsViGEmConnected();
    ImGui::PushStyleColor(ImGuiCol_Button, drvOk ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, drvOk ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, drvOk ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
    ImGui::SmallButton(drvOk ? tr.statusActiveBadge : tr.statusInactiveBadge);
    ImGui::PopStyleColor(3);
    ImGui::Separator();
    ImGui::Spacing();
    
    static auto hidList = ValveHid::EnumerateDevices();
    static int selectedIdx = 0;
    static std::string lastCmdResult = "-";

    if (ImGui::Button("Обновить список устройств / Refresh", ImVec2(320, 38))) {
        hidList = ValveHid::EnumerateDevices();
        selectedIdx = 0;
    }
    ImGui::SameLine();
    ImGui::Text("Найдено интерфейсов Valve (0x28DE): %d", static_cast<int>(hidList.size()));

    // Проверка джойстиков SDL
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
    ImGui::Separator();
    ImGui::Spacing();

    // Список HID интерфейсов Valve
    for (int i = 0; i < static_cast<int>(hidList.size()); ++i) {
        const auto& d = hidList[i];
        char label[256];
        std::snprintf(label, sizeof(label), "[%d] PID: 0x%04X | UsagePage: 0x%04X | Usage: 0x%04X | IF: %d (%s)",
            i, d.productId, d.usagePage, d.usage, d.interfaceNumber, d.productName.c_str());
        if (ImGui::Selectable(label, selectedIdx == i)) {
            selectedIdx = i;
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Тестовые кнопки отправки команд инициализации
    if (ImGui::Button("Тест 1: Откл. Lizard + IMU (65B)", ImVec2(290, 38))) {
        int res = ValveHid::EnableFullMode();
        lastCmdResult = "EnableFullMode ok=" + std::to_string(res);
    }
    ImGui::SameLine();
    if (ImGui::Button("Тест 2: Вкл. только IMU 0x87 (0x1C)", ImVec2(290, 38))) {
        int r1 = ValveHid::SendCustomFeatureReport(0x87, 0x03, 0x30, 0x1C, 0x00, true);
        int r2 = ValveHid::SendCustomFeatureReport(0x87, 0x03, 0x30, 0x1C, 0x00, false);
        lastCmdResult = "0x87(0x1C) 65B=" + std::to_string(r1) + " 64B=" + std::to_string(r2);
    }
    ImGui::TextDisabled("Результат последней команды: %s", lastCmdResult.c_str());

    // Живой дамп входящих байтов выбранного HID-интерфейса
    if (selectedIdx >= 0 && selectedIdx < static_cast<int>(hidList.size())) {
        auto pkt = ValveHid::ReadRawPacketSample(hidList[selectedIdx].path);
        static std::vector<uint8_t> lastPkt;
        if (!pkt.empty()) lastPkt = pkt;

        if (!lastPkt.empty()) {
            std::string hex;
            for (size_t i = 0; i < std::min<size_t>(lastPkt.size(), 24); ++i) {
                char b[8];
                std::snprintf(b, sizeof(b), "%02X ", lastPkt[i]);
                hex += b;
            }
            ImGui::TextColored(ImVec4(0.3f, 0.9f, 0.5f, 1.0f), "Сырой пакет (%zu байт): %s", lastPkt.size(), hex.c_str());
        } else {
            ImGui::TextDisabled("Выберите интерфейс с UsagePage 0xFF00 или 0x0001 и потрогайте стик/трекпад...");
        }
    }

    ImGui::EndChild();
    ImGui::PopStyleVar();
}

} // namespace DiagnosticsTab
