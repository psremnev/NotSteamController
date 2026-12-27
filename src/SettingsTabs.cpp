#include "SettingsTabs.h"
#include "Visualizer.h"
#include "imgui.h"
#include <string>

namespace SettingsTabs {

template <typename ResetFunc>
static void DrawTabFooter(const char* resetLabel, const char* idSuffix, ResetFunc&& onReset, bool& needSave) {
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

void Render(InputProcessor& processor, bool hasGamepad, const LangStrings& tr, bool& needSave) {
    const float footerHeight = 58.0f;
    const float vizWidth = 340.0f;
    bool isDesktop = (processor.config.currentMode == AppMode::Desktop);
    auto& prof = processor.config.ActiveProfile();

    if (!ImGui::BeginTabBar("SettingsTabs", ImGuiTabBarFlags_None)) return;

    // 1. ОБЩИЕ
    if (ImGui::BeginTabItem(tr.tabGeneral)) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 16));
        ImGui::BeginChild("GeneralScroll", ImVec2(0, -footerHeight), true, ImGuiWindowFlags_AlwaysUseWindowPadding);

        if (ImGui::Checkbox(tr.enableRumbleLabel, &processor.config.enableRumble)) needSave = true;
        if (processor.config.enableRumble) {
            ImGui::Text("%s", tr.rumbleStrengthLabel);
            ImGui::SetNextItemWidth(420.0f);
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
        ImGui::SetNextItemWidth(420.0f);
        if (ImGui::SliderInt("##AutoSleep", &processor.config.autoSleepMinutes, 0, 60, "%d min")) needSave = true;

        ImGui::Spacing();
        if (hasGamepad) {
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

    // 2. ТРЕКПАДЫ (Без лишних подписей режимов + живая визуализация трекпадов справа)
    if (ImGui::BeginTabItem(tr.tabTrackpads)) {
        float leftW = ImGui::GetContentRegionAvail().x - vizWidth - ImGui::GetStyle().ItemSpacing.x;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 16));
        ImGui::BeginChild("TrackpadsLeft", ImVec2(leftW, -footerHeight), true, ImGuiWindowFlags_AlwaysUseWindowPadding);
        if (isDesktop) {
            ImGui::Text("%s", tr.rightPadDesktopSens);
            ImGui::SetNextItemWidth(-1);
            if (ImGui::SliderFloat("##TpMouse", &prof.rightPadSens, 300.0f, 4000.0f, "%.0f")) needSave = true;

            ImGui::Spacing();
            ImGui::Text("%s", tr.leftPadDesktopScroll);
            ImGui::SetNextItemWidth(-1);
            if (ImGui::SliderFloat("##TpScroll", &prof.leftPadSens, 200.0f, 3500.0f, "%.0f")) needSave = true;
        } else {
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

        ImGui::SameLine();
        ImGui::BeginChild("TrackpadsRight", ImVec2(0, -footerHeight), false);
        Visualizer::DrawTrackpadsBox(processor.telemetry, prof, !isDesktop, tr);
        ImGui::EndChild();

        DrawTabFooter(tr.btnResetDefaults, "ResetTp", [&]() { prof.ResetTrackpads(!isDesktop); }, needSave);
        ImGui::EndTabItem();
    }

    // 3. СТИКИ (Ползунки слева + живая визуализация стиков справа)
    if (ImGui::BeginTabItem(tr.tabSticks)) {
        float leftW = ImGui::GetContentRegionAvail().x - vizWidth - ImGui::GetStyle().ItemSpacing.x;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 16));
        ImGui::BeginChild("SticksLeft", ImVec2(leftW, -footerHeight), true, ImGuiWindowFlags_AlwaysUseWindowPadding);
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

        ImGui::SameLine();
        ImGui::BeginChild("SticksRight", ImVec2(0, -footerHeight), false);
        Visualizer::DrawSticksBox(processor.telemetry, prof, tr);
        ImGui::EndChild();

        DrawTabFooter(tr.btnResetDefaults, "ResetSticks", [&]() { prof.ResetSticks(); }, needSave);
        ImGui::EndTabItem();
    }
