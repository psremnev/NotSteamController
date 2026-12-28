#include "SettingsTabs.h"
#include "Visualizer.h"
#include "DiagnosticsTab.h"
#include "imgui.h"
#include <string>

namespace SettingsTabs {

template <typename ResetFunc>
static void DrawTabFooter(const char* resetLabel, const char* idSuffix, ResetFunc&& onReset, bool& needSave) {
    ImGui::Spacing();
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
    const float vizWidth = 340.0f;
    bool isDesktop = (processor.config.currentMode == AppMode::Desktop);
    auto& prof = processor.config.ActiveProfile();

    if (!ImGui::BeginTabBar("SettingsTabs", ImGuiTabBarFlags_None)) return;

    // 1. ОБЩИЕ
    if (ImGui::BeginTabItem(tr.tabGeneral)) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 16));
        ImGui::BeginChild("GeneralScroll", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);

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

        if (ImGui::Checkbox(tr.enableHapticsLabel, &processor.config.enableTrackpadHaptics)) needSave = true;

        ImGui::Spacing();
        if (ImGui::Checkbox(tr.soundFeedbackLabel, &processor.config.soundFeedback)) needSave = true;
        if (ImGui::Checkbox(tr.enableChordsLabel, &processor.config.enableSteamChords)) needSave = true;
        if (ImGui::Checkbox(tr.showDiagLabel, &processor.config.showDiagnosticsTab)) needSave = true;
        if (ImGui::Checkbox(tr.runAtStartupLabel, &processor.config.runAtStartup)) {
            AppConfig::ApplyWindowsStartup(processor.config.runAtStartup);
            needSave = true;
        }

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

    // 2. ТРЕКПАДЫ
    if (ImGui::BeginTabItem(tr.tabTrackpads)) {
        float leftW = ImGui::GetContentRegionAvail().x - vizWidth - ImGui::GetStyle().ItemSpacing.x;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 16));
        ImGui::BeginChild("TrackpadsLeft", ImVec2(leftW, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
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
        ImGui::BeginChild("TrackpadsRight", ImVec2(0, 0), ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
        Visualizer::DrawTrackpadsBox(processor.telemetry, prof, !isDesktop, tr);
        ImGui::EndChild();

        DrawTabFooter(tr.btnResetDefaults, "ResetTp", [&]() { prof.ResetTrackpads(!isDesktop); }, needSave);
        ImGui::EndTabItem();
    }

    // 3. СТИКИ
    if (ImGui::BeginTabItem(tr.tabSticks)) {
        float leftW = ImGui::GetContentRegionAvail().x - vizWidth - ImGui::GetStyle().ItemSpacing.x;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 16));
        ImGui::BeginChild("SticksLeft", ImVec2(leftW, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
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
        ImGui::BeginChild("SticksRight", ImVec2(0, 0), ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
        Visualizer::DrawSticksBox(processor.telemetry, prof, tr);
        ImGui::EndChild();

        DrawTabFooter(tr.btnResetDefaults, "ResetSticks", [&]() { prof.ResetSticks(); }, needSave);
        ImGui::EndTabItem();
    }
        // 4. ТРИГГЕРЫ
    if (ImGui::BeginTabItem(tr.tabTriggers)) {
        float leftW = ImGui::GetContentRegionAvail().x - vizWidth - ImGui::GetStyle().ItemSpacing.x;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 16));
        ImGui::BeginChild("TriggersLeft", ImVec2(leftW, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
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

        ImGui::SameLine();
        ImGui::BeginChild("TriggersRight", ImVec2(0, 0), ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
        Visualizer::DrawTriggersBox(processor.telemetry, prof, tr);
        ImGui::EndChild();

        DrawTabFooter(tr.btnResetDefaults, "ResetTrig", [&]() { prof.ResetTriggers(); }, needSave);
        ImGui::EndTabItem();
    }

    // 5. ГИРОСКОП
    if (ImGui::BeginTabItem(tr.tabGyro)) {
        float leftW = ImGui::GetContentRegionAvail().x - vizWidth - ImGui::GetStyle().ItemSpacing.x;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 16));
        ImGui::BeginChild("GyroLeft", ImVec2(leftW, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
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
            "[*] %s", processor.telemetry.gyroActive ? tr.gyroStatusActive : tr.gyroStatusIdle);

        if (ImGui::Checkbox(tr.gyroInvertY, &prof.invertGyroY)) needSave = true;

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::Text("%s", tr.gyroSensLabel);
        ImGui::SetNextItemWidth(-1);
        if (isDesktop) {
            if (ImGui::SliderFloat("##GyroSens", &prof.gyroSens, 1.0f, 80.0f, "%.1f")) needSave = true;
        } else {
            if (ImGui::SliderFloat("##GyroSens", &prof.gyroSens, 2000.0f, 80000.0f, "%.0f")) needSave = true;
            ImGui::Spacing();
            ImGui::Text("%s", tr.gameDeadzone);
            ImGui::SetNextItemWidth(-1);
            if (ImGui::SliderFloat("##GyroDz", &prof.gameStickDeadzone, 0.0f, 0.35f, "%.2f")) needSave = true;
        }
        ImGui::EndChild();
        ImGui::PopStyleVar();

        ImGui::SameLine();
        ImGui::BeginChild("GyroRight", ImVec2(0, 0), ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
        Visualizer::DrawGyroBox(processor.telemetry, prof, tr);
        ImGui::EndChild();

        DrawTabFooter(tr.btnResetDefaults, "ResetGyro", [&]() { prof.ResetGyro(!isDesktop); }, needSave);
        ImGui::EndTabItem();
    }

    // 6. ГОРЯЧИЕ КЛАВИШИ
    if (ImGui::BeginTabItem(tr.tabHotkeys)) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(22, 18));
        ImGui::BeginChild("HotkeysScroll", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);

        ImGui::Text("%s", tr.hotkeysHeader);
        ImGui::Spacing();

        auto drawChordRow = [&](const char* label, const char* id, ChordAction& actionRef) {
            ImGui::AlignTextToFramePadding();
            ImGui::Text("%s", label);
            ImGui::SameLine(300.0f);
            ImGui::SetNextItemWidth(-1);
            int actIdx = static_cast<int>(actionRef);
            if (ImGui::Combo(id, &actIdx, tr.chordActionNames, 8)) {
                actionRef = static_cast<ChordAction>(actIdx);
                needSave = true;
            }
            if (actionRef == ChordAction::Screenshot && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) {
                ImGui::BeginTooltip();
                ImGui::TextUnformatted(tr.screenshotTooltip);
                ImGui::EndTooltip();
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

    // 7. ДИАГНОСТИКА
    if (processor.config.showDiagnosticsTab && ImGui::BeginTabItem(tr.tabDiagnostics)) {
        DiagnosticsTab::Render(processor, tr);
        ImGui::EndTabItem();
    }

    ImGui::EndTabBar();
}

} // namespace SettingsTabs
