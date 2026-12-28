#include "DiagnosticsTab.h"
#include "ValveHid.h"
#include "imgui.h"
#include <vector>

namespace DiagnosticsTab {

void Render(InputProcessor& processor, bool hasGamepad, const LangStrings& tr) {
    (void)hasGamepad;
    if (!processor.config.showDiagnosticsTab) return;

    if (ImGui::BeginTabItem(tr.tabDiagnostics)) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(22, 18));
        ImGui::BeginChild("DiagScroll", ImVec2(0, 0), ImGuiChildFlags_Border, ImGuiWindowFlags_AlwaysUseWindowPadding);

        ImGui::AlignTextToFramePadding();
        ImGui::Text("%s", tr.driverLabel);
        ImGui::SameLine();

        bool drvOk = processor.IsViGEmReady();
        ImGui::PushStyleColor(ImGuiCol_Button, drvOk ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, drvOk ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, drvOk ? ImVec4(0.12f, 0.55f, 0.28f, 1.0f) : ImVec4(0.62f, 0.16f, 0.18f, 1.0f));
        if (!drvOk) {
            const char* errText = (processor.GetViGEmErrorCode() == 1) ? tr.driverErrorAlloc :
                                  (processor.GetViGEmErrorCode() == 2) ? tr.driverNotFound : tr.driverErrorXbox;
            ImGui::Button(errText);
        } else {
            ImGui::Button(tr.driverReady);
        }
        ImGui::PopStyleColor(3);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        static std::vector<ValveHidInterfaceInfo> cachedDevices;
        static bool firstScan = true;
        if (firstScan || ImGui::Button("Refresh HID Interfaces")) {
            cachedDevices = ValveHid::EnumerateDevices();
            firstScan = false;
        }

        ImGui::Spacing();
        for (size_t i = 0; i < cachedDevices.size(); ++i) {
            const auto& d = cachedDevices[i];
            ImGui::Text("[%zu] VID:0x%04X PID:0x%04X | UsagePage:0x%04X Usage:0x%04X | IF:%d | %s",
                i, d.vendorId, d.productId, d.usagePage, d.usage, d.interfaceNumber, d.productName.c_str());
        }

        ImGui::EndChild();
        ImGui::PopStyleVar();
        ImGui::EndTabItem();
    }
}

} // namespace DiagnosticsTab
