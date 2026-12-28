#include "SettingsTabs.h"
#include "Visualizer.h"
#include "DiagnosticsTab.h"
#include "ValveHid.h"
#include "imgui.h"
#include <string>

namespace SettingsTabs {

template <typename ResetFunc>
static void DrawTabFooter(const char* resetLabel, const char* idSuffix, ResetFunc&& onReset, bool& needSave) {
    float footerTopY = ImGui::GetWindowContentRegionMax().y - 44.0f;
    if (ImGui::GetCursorPosY() < footerTopY) {
        ImGui::SetCursorPosY(footerTopY);
    }

    ImGui::Separator();
    ImGui::Spacing();

    float btnWidth = 240.0f;
    ImGui::SetCursorPosX(ImGui::GetWindowContentRegionMax().x - btnWidth);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.24f, 0.16f, 0.18f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.38f, 0.20f, 0.22f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.50f, 0.22f, 0.25f, 1.0f));
    std::string btnId = std::string(resetLabel) + "##" + idSuffix;
    if (ImGui::Button(btnId.c_str(), ImVec2(btnWidth, 34))) {
        onReset();
        needSave = true;
    }
    ImGui::PopStyleColor(3);
}

void Render(InputProcessor& processor, bool hasGamepad, const LangStrings& tr, bool& needSave, int& requestedTabIdx, int& currentTabIdx) {
    (void)hasGamepad;
    const float vizWidth = 340.0f;
    bool isDesktop = (processor.config.currentMode == AppMode::Desktop);
    auto& prof = processor.config.ActiveProfile();

    if (!ImGui::BeginTabBar("SettingsTabs", ImGuiTabBarFlags_None)) return;

    auto tabFlags = [&](int idx) -> ImGuiTabItemFlags {
        return (requestedTabIdx == idx) ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
    };

    // 1. ОБЩИЕ
    if (ImGui::BeginTabItem(tr.tabGeneral, nullptr, tabFlags(0))) {
        if (ImGui::IsItemClicked()) currentTabIdx = 0;
        const bool isRu = (processor.config.language == AppLanguage::Russian);

        ImGui::BeginChild("GeneralScrollArea", ImVec2(0, -52.0f), ImGuiChildFlags_None);
        {
            // Зона 1: Виброотдача и звук
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 14));
            ImGui::BeginChild("GenZoneFeedback", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
            ImGui::TextDisabled("%s", isRu ? "ОТКЛИК И ЗВУК КОНТРОЛЛЕРА" : "HAPTICS & AUDIO FEEDBACK");
            ImGui::Spacing();

            if (ImGui::Checkbox(tr.enableRumbleLabel, &processor.config.enableRumble)) needSave = true;
            if (processor.config.enableRumble) {
                ImGui::Text("%s", tr.rumbleStrengthLabel);
                ImGui::SetNextItemWidth(380.0f);
                float rumblePct = processor.config.rumbleStrength * 100.0f;
                if (ImGui::SliderFloat("##RumblePct", &rumblePct, 10.0f, 150.0f, "%.0f%%")) {
                    processor.config.rumbleStrength = rumblePct / 100.0f;
                    needSave = true;
                }
            }

            if (ImGui::Checkbox(tr.enableHapticsLabel, &processor.config.enableTrackpadHaptics)) needSave = true;
            if (ImGui::Checkbox(tr.soundFeedbackLabel, &processor.config.soundFeedback)) needSave = true;

            ImGui::Spacing();
            ImGui::Text("%s", tr.startupChimeLabel);
            ImGui::SetNextItemWidth(340.0f);
            int chimeIdx = static_cast<int>(processor.config.startupChime);
            if (ImGui::Combo("##StartupChime", &chimeIdx, tr.startupChimeOptions, 8)) {
                processor.config.startupChime = static_cast<StartupChimeType>(chimeIdx);
                processor.PlayStartupChime();
                needSave = true;
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();

            ImGui::Spacing();

            // Зона 2: Система, управление и питание
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 14));
            ImGui::BeginChild("GenZoneSystem", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
            ImGui::TextDisabled("%s", isRu ? "СИСТЕМА И ПИТАНИЕ" : "SYSTEM & POWER");
            ImGui::Spacing();

            if (ImGui::Checkbox(tr.enableChordsLabel, &processor.config.enableSteamChords)) needSave = true;
            if (ImGui::Checkbox(tr.runAtStartupLabel, &processor.config.runAtStartup)) {
                AppConfig::ApplyWindowsStartup(processor.config.runAtStartup);
                needSave = true;
            }
            if (ImGui::Checkbox(tr.showDiagLabel, &processor.config.showDiagnosticsTab)) needSave = true;

            ImGui::Spacing();
            ImGui::Text("%s", tr.autoSleepLabel);
            ImGui::SetNextItemWidth(380.0f);
            if (ImGui::SliderInt("##AutoSleep", &processor.config.autoSleepMinutes, 0, 60, "%d min")) needSave = true;
            ImGui::EndChild();
            ImGui::PopStyleVar();

            ImGui::Spacing();

            // Зона 3: Совместимость со старыми играми (USB-донгл)
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 14));
            ImGui::BeginChild("GenZoneCompat", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
            ImGui::TextDisabled("%s", isRu ? "СОВМЕСТИМОСТЬ СО СТАРЫМИ ИГРАМИ" : "LEGACY GAMES COMPATIBILITY");
            ImGui::Spacing();

            if (ImGui::Checkbox(tr.restartUsbStartupLabel, &processor.config.restartUsbOnStartup)) needSave = true;
            ImGui::Spacing();
            if (ImGui::Button(tr.restartUsbNowBtn, ImVec2(320.0f, 34.0f))) {
                ValveHid::RestartValveUsbTree();
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
        }
        ImGui::EndChild();

        DrawTabFooter(tr.btnResetDefaults, "ResetGen", [&]() { processor.config.ResetGeneral(); }, needSave);
        ImGui::EndTabItem();
    }

    // 2. ТРЕКПАДЫ
    if (ImGui::BeginTabItem(tr.tabTrackpads, nullptr, tabFlags(1))) {
        if (ImGui::IsItemClicked()) currentTabIdx = 1;

        ImGui::BeginChild("TrackpadsBody", ImVec2(0, -52.0f), ImGuiChildFlags_None);
        {
            float leftW = ImGui::GetContentRegionAvail().x - vizWidth - ImGui::GetStyle().ItemSpacing.x;

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 16));
            ImGui::BeginChild("TrackpadsLeft", ImVec2(leftW, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);

            if (!isDesktop) {
                ImGui::Text("%s", tr.gameOutputModeLabel);
                ImGui::SetNextItemWidth(-1);
                const char* outModes[3] = { tr.gameOutputStick, tr.gameOutputMouse, tr.gameOutputDisabled };
                int rpMode = static_cast<int>(prof.rightPadGameMode);
                if (ImGui::Combo("##RightPadGameMode", &rpMode, outModes, 3)) {
                    prof.rightPadGameMode = static_cast<GameAimOutputMode>(rpMode);
                    needSave = true;
                }
                ImGui::Spacing();
            }

            ImGui::BeginDisabled(!isDesktop && prof.rightPadGameMode == GameAimOutputMode::Disabled);
            ImGui::Text("%s", tr.rightPadDesktopSens);
            ImGui::SetNextItemWidth(-1);
            if (ImGui::SliderFloat("##TpMouse", &prof.rightPadSens, 300.0f, 4000.0f, "%.0f")) needSave = true;
            ImGui::EndDisabled();

            ImGui::Spacing();
            if (isDesktop) {
                ImGui::Text("%s", tr.leftPadDesktopScroll);
                ImGui::SetNextItemWidth(-1);
                if (ImGui::SliderFloat("##TpScroll", &prof.leftPadSens, 200.0f, 3500.0f, "%.0f")) needSave = true;
            } else {
                ImGui::Spacing();
                if (ImGui::Checkbox(tr.disableLeftPadGameLabel, &prof.disableLeftPadInGame)) needSave = true;

                ImGui::BeginDisabled(prof.disableLeftPadInGame);
                ImGui::Text("%s", tr.leftPadGameDpadDz);
                ImGui::SetNextItemWidth(-1);
                if (ImGui::SliderFloat("##TpDpadDz", &prof.leftPadDeadzone, 0.15f, 0.65f, "%.2f")) needSave = true;
                ImGui::EndDisabled();
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();

            ImGui::SameLine();
            ImGui::BeginChild("TrackpadsRight", ImVec2(0, 0), ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
            Visualizer::DrawTrackpadsBox(processor.telemetry, prof, !isDesktop, tr);
            ImGui::EndChild();
        }
        ImGui::EndChild();

        DrawTabFooter(tr.btnResetDefaults, "ResetTp", [&]() { prof.ResetTrackpads(!isDesktop); }, needSave);
        ImGui::EndTabItem();
    }

    // 3. СТИКИ
    if (ImGui::BeginTabItem(tr.tabSticks, nullptr, tabFlags(2))) {
        if (ImGui::IsItemClicked()) currentTabIdx = 2;

        ImGui::BeginChild("SticksBody", ImVec2(0, -52.0f), ImGuiChildFlags_None);
        {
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
        }
        ImGui::EndChild();

        DrawTabFooter(tr.btnResetDefaults, "ResetSticks", [&]() { prof.ResetSticks(); }, needSave);
        ImGui::EndTabItem();
    }

    // 4. ТРИГГЕРЫ
    if (ImGui::BeginTabItem(tr.tabTriggers, nullptr, tabFlags(3))) {
        if (ImGui::IsItemClicked()) currentTabIdx = 3;

        ImGui::BeginChild("TriggersBody", ImVec2(0, -52.0f), ImGuiChildFlags_None);
        {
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
            if (ImGui::Checkbox(tr.triggerHapticsLabel, &prof.triggerHaptics)) needSave = true;

            ImGui::EndChild();
            ImGui::PopStyleVar();

            ImGui::SameLine();
            ImGui::BeginChild("TriggersRight", ImVec2(0, 0), ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
            Visualizer::DrawTriggersBox(processor.telemetry, prof, tr);
            ImGui::EndChild();
        }
        ImGui::EndChild();

        DrawTabFooter(tr.btnResetDefaults, "ResetTrig", [&]() { prof.ResetTriggers(); }, needSave);
        ImGui::EndTabItem();
    }

    // 5. ГИРОСКОП
    if (ImGui::BeginTabItem(tr.tabGyro, nullptr, tabFlags(4))) {
        if (ImGui::IsItemClicked()) currentTabIdx = 4;

        ImGui::BeginChild("GyroBody", ImVec2(0, -52.0f), ImGuiChildFlags_None);
        {
            float leftW = ImGui::GetContentRegionAvail().x - vizWidth - ImGui::GetStyle().ItemSpacing.x;

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 16));
            ImGui::BeginChild("GyroLeft", ImVec2(leftW, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);

            if (!isDesktop) {
                ImGui::Text("%s", tr.gameOutputModeLabel);
                ImGui::SetNextItemWidth(-1);
                const char* outModes[3] = { tr.gameOutputStick, tr.gameOutputMouse, tr.gameOutputDisabled };
                int gyroMode = static_cast<int>(prof.gyroGameMode);
                if (ImGui::Combo("##GyroGameMode", &gyroMode, outModes, 3)) {
                    prof.gyroGameMode = static_cast<GameAimOutputMode>(gyroMode);
                    needSave = true;
                }
                ImGui::Spacing();
            }

            ImGui::BeginDisabled(!isDesktop && prof.gyroGameMode == GameAimOutputMode::Disabled);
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
            if (ImGui::SliderFloat("##GyroSens", &prof.gyroSens, 1.0f, 80.0f, "%.1f")) needSave = true;
            ImGui::EndDisabled();

            ImGui::EndChild();
            ImGui::PopStyleVar();

            ImGui::SameLine();
            ImGui::BeginChild("GyroRight", ImVec2(0, 0), ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
            Visualizer::DrawGyroBox(processor.telemetry, prof, tr);
            ImGui::EndChild();
        }
        ImGui::EndChild();

        DrawTabFooter(tr.btnResetDefaults, "ResetGyro", [&]() { prof.ResetGyro(!isDesktop); }, needSave);
        ImGui::EndTabItem();
    }

    // 6. ГОРЯЧИЕ КЛАВИШИ
    if (ImGui::BeginTabItem(tr.tabHotkeys, nullptr, tabFlags(5))) {
        if (ImGui::IsItemClicked()) currentTabIdx = 5;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(22, 18));
        ImGui::BeginChild("HotkeysScroll", ImVec2(0, -52.0f), ImGuiChildFlags_Border, ImGuiWindowFlags_AlwaysUseWindowPadding);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float btnH = 22.0f;

        // 1. Векторная кнопка STEAM + описание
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

            ImGui::Dummy(ImVec2(26.0f, btnH));
            ImGui::SameLine(0.0f, 6.0f);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (btnH - ImGui::GetTextLineHeight()) * 0.5f);
            ImGui::TextDisabled("%s", tr.hintSteamButton);
        }

        // 2. Векторная кнопка с ТРЕМЯ ТОЧКАМИ + описание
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

            ImGui::Dummy(ImVec2(26.0f, btnH));
            ImGui::SameLine(0.0f, 6.0f);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (btnH - ImGui::GetTextLineHeight()) * 0.5f);
            ImGui::TextDisabled("%s", tr.hintDotsButton);
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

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

        drawChordRow(tr.comboSteamY,  "##ActY",  processor.config.chordSteamY);
        drawChordRow(tr.comboSteamB,  "##ActB",  processor.config.chordSteamB);
        drawChordRow(tr.comboSteamX,  "##ActX",  processor.config.chordSteamX);
        drawChordRow(tr.comboSteamRB, "##ActRB", processor.config.chordSteamRB);
        drawChordRow(tr.comboSteamLB, "##ActLB", processor.config.chordSteamLB);

        ImGui::EndChild();
        ImGui::PopStyleVar();

        DrawTabFooter(tr.btnResetDefaults, "ResetKeys", [&]() { processor.config.ResetHotkeys(); }, needSave);
        ImGui::EndTabItem();
    }

        // 7. ЛЕПЕСТКИ
    if (ImGui::BeginTabItem(tr.tabPaddles, nullptr, tabFlags(6))) {
        if (ImGui::IsItemClicked()) currentTabIdx = 6;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(22, 18));
        ImGui::BeginChild("PaddlesScroll", ImVec2(0, -52.0f), ImGuiChildFlags_Border, ImGuiWindowFlags_AlwaysUseWindowPadding);

        ImGui::Text("%s", tr.paddlesHeader);
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        float colW = (ImGui::GetContentRegionAvail().x - 32.0f) * 0.5f;

        auto drawPaddleRow = [&](const char* label, const char* id, PaddleKeyAction& actRef) {
            ImGui::Text("%s", label);
            ImGui::SetNextItemWidth(colW - 10.0f);
            int idx = static_cast<int>(actRef);
            if (ImGui::Combo(id, &idx, tr.paddleKeyNames, 17)) {
                actRef = static_cast<PaddleKeyAction>(idx);
                needSave = true;
            }
            ImGui::Spacing();
        };

        // Левая колонка: L4 и L5
        ImGui::BeginGroup();
        drawPaddleRow(tr.paddleLabels[0], "##PadL4", prof.paddleL4);
        drawPaddleRow(tr.paddleLabels[2], "##PadL5", prof.paddleL5);
        ImGui::EndGroup();

        ImGui::SameLine(colW + 32.0f);

        // Правая колонка: R4 и R5
        ImGui::BeginGroup();
        drawPaddleRow(tr.paddleLabels[1], "##PadR4", prof.paddleR4);
        drawPaddleRow(tr.paddleLabels[3], "##PadR5", prof.paddleR5);
        ImGui::EndGroup();

        ImGui::EndChild();
        ImGui::PopStyleVar();

        DrawTabFooter(tr.btnResetDefaults, "ResetPaddles", [&]() { prof.ResetPaddles(); }, needSave);
        ImGui::EndTabItem();
    }

    // 8. ДИАГНОСТИКА
    if (processor.config.showDiagnosticsTab && ImGui::BeginTabItem(tr.tabDiagnostics, nullptr, tabFlags(7))) {
        if (ImGui::IsItemClicked()) currentTabIdx = 7;
        DiagnosticsTab::Render(processor, tr);
        ImGui::EndTabItem();
    }

    // Подсказка навигации бамперами в правом краю строки вкладок
    {
        const bool isRu = (processor.config.language == AppLanguage::Russian);
        const char* hintText = isRu ? "[LB / RB] Вкладки" : "[LB / RB] Tabs";

                ImGui::BeginDisabled();
        ImGui::PushStyleColor(ImGuiCol_Tab, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_TabHovered, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_TabActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::TabItemButton(hintText, ImGuiTabItemFlags_Trailing | ImGuiTabItemFlags_NoTooltip);
        ImGui::PopStyleColor(3);
        ImGui::EndDisabled();
    }

    ImGui::EndTabBar();
}

} // namespace SettingsTabs

            
