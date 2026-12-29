#include "SettingsTabs.h"
#include "Visualizer.h"
#include "ValveHid.h"
#include "imgui.h"
#include <string>

namespace SettingsTabs {

template <typename ResetFunc>
static void DrawTabFooter(const char* resetLabel, const char* idSuffix, ResetFunc&& onReset, bool& needSave) {
    float btnH = ImGui::GetFrameHeight() + 4.0f;
    float footerTopY = ImGui::GetWindowContentRegionMax().y - (btnH + 22.0f);
    if (ImGui::GetCursorPosY() < footerTopY) {
        ImGui::SetCursorPosY(footerTopY);
    }

    ImGui::Separator();
    ImGui::Spacing();

    float btnWidth = ImGui::CalcTextSize(resetLabel).x + 48.0f;
    ImGui::SetCursorPosX(ImGui::GetWindowContentRegionMax().x - btnWidth);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.24f, 0.16f, 0.18f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.38f, 0.20f, 0.22f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.50f, 0.22f, 0.25f, 1.0f));
    std::string btnId = std::string(resetLabel) + "##" + idSuffix;
    if (ImGui::Button(btnId.c_str(), ImVec2(btnWidth, btnH))) {
        onReset();
        needSave = true;
    }
    ImGui::PopStyleColor(3);
}

void Render(InputProcessor& processor, bool hasGamepad, const LangStrings& tr, bool& needSave, int& requestedTabIdx, int& currentTabIdx) {
    (void)hasGamepad;
    const float vizWidth = 350.0f;
    bool isDesktop = (processor.config.currentMode == AppMode::Desktop);
    auto& prof = processor.config.ActiveProfile();

    if (!ImGui::BeginTabBar("SettingsTabs", ImGuiTabBarFlags_None)) return;

    auto tabFlags = [&](int idx) -> ImGuiTabItemFlags {
        return (requestedTabIdx == idx) ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
    };

    // 1. ОБЩИЕ (сверху на всю ширину: Совместимость, ниже 2 колонки: Отклик и Система)
    if (ImGui::BeginTabItem(tr.tabGeneral, nullptr, tabFlags(0))) {
        if (ImGui::IsItemClicked()) currentTabIdx = 0;
        const bool isRu = (processor.config.language == AppLanguage::Russian);

        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::BeginChild("GeneralScrollArea", ImVec2(0, -74.0f), ImGuiChildFlags_None);
        ImGui::PopStyleColor();
        {
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(14, 8));

            // ВЕРХНИЙ БЛОК НА ВСЮ ШИРИНУ: Совместимость со старыми играми
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 10));
            ImGui::BeginChild("GenZoneCompat", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
            ImGui::TextDisabled("%s", isRu ? "СОВМЕСТИМОСТЬ СО СТАРЫМИ ИГРАМИ" : "LEGACY GAMES COMPATIBILITY");

            if (ImGui::Checkbox(tr.restartUsbStartupLabel, &processor.config.restartUsbOnStartup)) needSave = true;

            ImGui::SameLine(0.0f, 8.0f);
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.24f, 0.34f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.24f, 0.36f, 0.52f, 1.0f));
            ImGui::SmallButton("?");
            ImGui::PopStyleColor(2);
            if (ImGui::IsItemHovered() || ImGui::IsItemClicked()) {
                ImGui::BeginTooltip();
                ImGui::TextUnformatted(tr.restartUsbTooltip);
                ImGui::EndTooltip();
            }

            float usbBtnW = ImGui::CalcTextSize(tr.restartUsbNowBtn).x + 44.0f;
            float usbBtnH = ImGui::GetFrameHeight() + 2.0f;
            float rightBtnX = ImGui::GetWindowContentRegionMax().x - usbBtnW;
            if (rightBtnX > ImGui::GetCursorPosX() + 16.0f) {
                ImGui::SameLine(rightBtnX);
            } else {
                ImGui::Spacing();
            }
            if (ImGui::Button(tr.restartUsbNowBtn, ImVec2(usbBtnW, usbBtnH))) {
                ValveHid::RestartValveUsbTree();
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();

            ImGui::Spacing();

            float colSpacing = ImGui::GetStyle().ItemSpacing.x;
            float colW = (ImGui::GetContentRegionAvail().x - colSpacing) * 0.5f;

            // НИЖНЯЯ ЛЕВАЯ КОЛОНКА: Отклик и звук контроллера
            ImGui::BeginGroup();
            {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 10));
                ImGui::BeginChild("GenZoneFeedback", ImVec2(colW, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
                ImGui::TextDisabled("%s", isRu ? "ОТКЛИК И ЗВУК КОНТРОЛЛЕРА" : "HAPTICS & AUDIO FEEDBACK");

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

                if (ImGui::Checkbox(tr.enableHapticsLabel, &processor.config.enableTrackpadHaptics)) needSave = true;

                ImGui::Text("%s", tr.startupChimeLabel);
                ImGui::SetNextItemWidth(-1);
                int chimeIdx = static_cast<int>(processor.config.startupChime);
                if (ImGui::Combo("##StartupChime", &chimeIdx, tr.startupChimeOptions, 53)) {
                    processor.config.startupChime = static_cast<StartupChimeType>(chimeIdx);
                    processor.PlayStartupChime();
                    needSave = true;
                }
                ImGui::EndChild();
                ImGui::PopStyleVar();
            }
            ImGui::EndGroup();

            ImGui::SameLine();

            // НИЖНЯЯ ПРАВАЯ КОЛОНКА: Система и питание
            ImGui::BeginGroup();
            {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 10));
                ImGui::BeginChild("GenZoneSystem", ImVec2(colW, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
                ImGui::TextDisabled("%s", isRu ? "СИСТЕМА И ПИТАНИЕ" : "SYSTEM & POWER");

                if (ImGui::Checkbox(tr.enableChordsLabel, &processor.config.enableSteamChords)) needSave = true;
                if (ImGui::Checkbox(tr.runAtStartupLabel, &processor.config.runAtStartup)) {
                    AppConfig::ApplyWindowsStartup(processor.config.runAtStartup);
                    needSave = true;
                }

                ImGui::Text("%s", tr.autoSleepLabel);
                ImGui::SetNextItemWidth(-1);
                if (ImGui::SliderInt("##AutoSleep", &processor.config.autoSleepMinutes, 0, 60, "%d min")) needSave = true;
                ImGui::EndChild();
                ImGui::PopStyleVar();
            }
            ImGui::EndGroup();

            ImGui::PopStyleVar();
        }
        ImGui::EndChild();

        DrawTabFooter(tr.btnResetDefaults, "ResetGen", [&]() { processor.config.ResetGeneral(); }, needSave);
        ImGui::EndTabItem();
    }

    // 2. ТРЕКПАДЫ
    if (ImGui::BeginTabItem(tr.tabTrackpads, nullptr, tabFlags(1))) {
        if (ImGui::IsItemClicked()) currentTabIdx = 1;

        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::BeginChild("TrackpadsBody", ImVec2(0, -74.0f), ImGuiChildFlags_None);
        ImGui::PopStyleColor();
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
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
            ImGui::BeginChild("TrackpadsRight", ImVec2(0, 0), ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
            ImGui::PopStyleColor();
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

        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::BeginChild("SticksBody", ImVec2(0, -74.0f), ImGuiChildFlags_None);
        ImGui::PopStyleColor();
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
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
            ImGui::BeginChild("SticksRight", ImVec2(0, 0), ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
            ImGui::PopStyleColor();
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

        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::BeginChild("TriggersBody", ImVec2(0, -74.0f), ImGuiChildFlags_None);
        ImGui::PopStyleColor();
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
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
            ImGui::BeginChild("TriggersRight", ImVec2(0, 0), ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
            ImGui::PopStyleColor();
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

        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::BeginChild("GyroBody", ImVec2(0, -74.0f), ImGuiChildFlags_None);
        ImGui::PopStyleColor();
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
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
            ImGui::BeginChild("GyroRight", ImVec2(0, 0), ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
            ImGui::PopStyleColor();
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
        ImGui::BeginChild("HotkeysScroll", ImVec2(0, -74.0f), ImGuiChildFlags_Border, ImGuiWindowFlags_AlwaysUseWindowPadding);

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
        ImGui::BeginChild("PaddlesScroll", ImVec2(0, -74.0f), ImGuiChildFlags_Border, ImGuiWindowFlags_AlwaysUseWindowPadding);

                ImGui::Text("%s", tr.paddlesHeader);
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        float colW = (ImGui::GetContentRegionAvail().x - 32.0f) * 0.5f;

        auto drawPaddleRow = [&](const char* label, const char* id, PaddleKeyAction& actRef) {
            ImGui::Text("%s", label);
            ImGui::SetNextItemWidth(colW - 10.0f);
            int idx = static_cast<int>(actRef);
            if (ImGui::Combo(id, &idx, tr.paddleKeyNames, 20)) {
                actRef = static_cast<PaddleKeyAction>(idx);
                needSave = true;
            }
            ImGui::Spacing();
        };

        ImGui::BeginGroup();
        drawPaddleRow(tr.paddleLabels[0], "##PadL4", prof.paddleL4);
        drawPaddleRow(tr.paddleLabels[2], "##PadL5", prof.paddleL5);
        ImGui::EndGroup();

        ImGui::SameLine(colW + 32.0f);

        ImGui::BeginGroup();
        drawPaddleRow(tr.paddleLabels[1], "##PadR4", prof.paddleR4);
        drawPaddleRow(tr.paddleLabels[3], "##PadR5", prof.paddleR5);
        ImGui::EndGroup();

        ImGui::EndChild();
        ImGui::PopStyleVar();

        DrawTabFooter(tr.btnResetDefaults, "ResetPaddles", [&]() { prof.ResetPaddles(); }, needSave);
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

            
