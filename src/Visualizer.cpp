#include "Visualizer.h"
#include "imgui.h"
#include <cmath>
#include <algorithm>

namespace Visualizer {

void DrawTrackpadsBox(const LiveTelemetry& tel, const ProfileSettings& prof, bool isGame, const LangStrings& tr) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 16));
    ImGui::BeginChild("VizTrackpads", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::TextDisabled("%s", tr.liveTestTitle);
    ImGui::Spacing();

    float availW = ImGui::GetContentRegionAvail().x;
    float radius = std::min(78.0f, (availW - 30.0f) * 0.24f);
    ImVec2 p0 = ImGui::GetCursorScreenPos();

    auto drawPad = [&](ImVec2 center, bool touched, float px, float py, float dz, const char* lbl) {
        dl->AddCircleFilled(center, radius, IM_COL32(20, 27, 36, 255), 40);
        dl->AddCircle(center, radius, touched ? IM_COL32(26, 159, 255, 255) : IM_COL32(55, 72, 95, 255), 40, 2.0f);
        if (dz > 0.01f) {
            dl->AddCircle(center, radius * dz, IM_COL32(255, 180, 50, 110), 32, 1.5f);
        }
        dl->AddLine(ImVec2(center.x - radius + 8, center.y), ImVec2(center.x + radius - 8, center.y), IM_COL32(45, 58, 76, 150));
        dl->AddLine(ImVec2(center.x, center.y - radius + 8), ImVec2(center.x, center.y + radius - 8), IM_COL32(45, 58, 76, 150));
        if (touched) {
            float fx = center.x + (px - 0.5f) * 2.0f * (radius - 10.0f);
            float fy = center.y + (py - 0.5f) * 2.0f * (radius - 10.0f);
            dl->AddCircleFilled(ImVec2(fx, fy), 9.0f, IM_COL32(56, 189, 248, 255));
        }
        ImVec2 ts = ImGui::CalcTextSize(lbl);
        dl->AddText(ImVec2(center.x - ts.x * 0.5f, center.y + radius + 8.0f), IM_COL32(150, 170, 195, 255), lbl);
    };

    ImVec2 leftC(p0.x + radius + 10.0f, p0.y + radius + 6.0f);
    ImVec2 rightC(p0.x + availW - radius - 10.0f, p0.y + radius + 6.0f);
    drawPad(leftC, tel.leftPadTouch, tel.leftPadX, tel.leftPadY, isGame ? prof.leftPadDeadzone : 0.0f, "L-PAD");
    drawPad(rightC, tel.rightPadTouch, tel.rightPadX, tel.rightPadY, 0.0f, "R-PAD");

    ImGui::Dummy(ImVec2(0, radius * 2.0f + 34.0f));
    ImGui::EndChild();
    ImGui::PopStyleVar();
}
void DrawSticksBox(const LiveTelemetry& tel, const ProfileSettings& prof, const LangStrings& tr) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 16));
    ImGui::BeginChild("VizSticks", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::TextDisabled("%s", tr.liveTestTitle);
    ImGui::Spacing();

    float availW = ImGui::GetContentRegionAvail().x;
    float radius = std::min(74.0f, (availW - 30.0f) * 0.24f);
    ImVec2 p0 = ImGui::GetCursorScreenPos();

    auto drawStick = [&](ImVec2 center, float sx, float sy, float dz, bool capTouch, const char* lbl) {
        dl->AddCircleFilled(center, radius, IM_COL32(20, 27, 36, 255), 40);
        dl->AddCircle(center, radius, capTouch ? IM_COL32(45, 212, 191, 255) : IM_COL32(55, 72, 95, 255), 40, capTouch ? 3.0f : 1.5f);
        if (dz > 0.01f) {
            dl->AddCircle(center, radius * dz, IM_COL32(255, 100, 100, 130), 32, 1.5f);
        }
        float dx = center.x + sx * (radius - 10.0f);
        float dy = center.y + sy * (radius - 10.0f);
        dl->AddLine(center, ImVec2(dx, dy), IM_COL32(26, 159, 255, 200), 2.5f);
        dl->AddCircleFilled(ImVec2(dx, dy), 10.0f, capTouch ? IM_COL32(45, 212, 191, 255) : IM_COL32(26, 159, 255, 255));
        ImVec2 ts = ImGui::CalcTextSize(lbl);
        dl->AddText(ImVec2(center.x - ts.x * 0.5f, center.y + radius + 8.0f), IM_COL32(150, 170, 195, 255), lbl);
    };

    ImVec2 leftC(p0.x + radius + 10.0f, p0.y + radius + 6.0f);
    ImVec2 rightC(p0.x + availW - radius - 10.0f, p0.y + radius + 6.0f);
    drawStick(leftC, tel.leftStickX, tel.leftStickY, prof.leftStickDeadzone, tel.leftStickTouch, "L-STICK");
    drawStick(rightC, tel.rightStickX, tel.rightStickY, prof.rightStickDeadzone, tel.rightStickTouch, "R-STICK");

    ImGui::Dummy(ImVec2(0, radius * 2.0f + 34.0f));
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::TextColored(tel.leftStickTouch ? ImVec4(0.18f, 0.85f, 0.75f, 1.0f) : ImVec4(0.45f, 0.52f, 0.60f, 1.0f),
        "%s %s", tel.leftStickTouch ? "[●]" : "[○]", tr.capLeftStick);
    ImGui::TextColored(tel.rightStickTouch ? ImVec4(0.18f, 0.85f, 0.75f, 1.0f) : ImVec4(0.45f, 0.52f, 0.60f, 1.0f),
        "%s %s", tel.rightStickTouch ? "[●]" : "[○]", tr.capRightStick);

    ImGui::EndChild();
    ImGui::PopStyleVar();
}

void DrawTriggersBox(const LiveTelemetry& tel, const ProfileSettings& prof, const LangStrings& tr) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 16));
    ImGui::BeginChild("VizTriggers", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::TextDisabled("%s", tr.liveTestTitle);
    ImGui::Spacing();

    auto drawTrigBar = [&](const char* lbl, float val, float thresh) {
        ImGui::Text("%s (%.0f%%)", lbl, val * 100.0f);
        ImVec2 p = ImGui::GetCursorScreenPos();
        float w = ImGui::GetContentRegionAvail().x;
        float h = 26.0f;
        dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), IM_COL32(20, 27, 36, 255), 6.0f);
        bool triggered = (val >= thresh);
        if (val > 0.005f) {
            float fillW = prof.hairTriggerMode && triggered ? w : (w * val);
            dl->AddRectFilled(p, ImVec2(p.x + fillW, p.y + h),
                triggered ? IM_COL32(26, 159, 255, 255) : IM_COL32(70, 95, 125, 255), 6.0f);
        }
        float tx = p.x + w * thresh;
        dl->AddLine(ImVec2(tx, p.y - 2), ImVec2(tx, p.y + h + 2), IM_COL32(255, 190, 50, 230), 2.5f);
        ImGui::Dummy(ImVec2(w, h + 10.0f));
    };

    drawTrigBar("LT", tel.leftTrigger, prof.leftTriggerThreshold);
    drawTrigBar("RT", tel.rightTrigger, prof.rightTriggerThreshold);

    ImGui::EndChild();
    ImGui::PopStyleVar();
}

void DrawGyroBox(const LiveTelemetry& tel, const LangStrings& tr) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16, 16));
    ImGui::BeginChild("VizGyro", ImVec2(0, 0), ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::TextDisabled("%s", tr.liveTestTitle);
    ImGui::Spacing();

    float availW = ImGui::GetContentRegionAvail().x;
    float radius = std::min(72.0f, availW * 0.35f);
    ImVec2 p0 = ImGui::GetCursorScreenPos();
    ImVec2 center(p0.x + availW * 0.5f, p0.y + radius + 6.0f);

    dl->AddCircleFilled(center, radius, IM_COL32(20, 27, 36, 255), 40);
    dl->AddCircle(center, radius, tel.gyroActive ? IM_COL32(45, 220, 110, 255) : IM_COL32(55, 72, 95, 255), 40, 2.5f);

    float gx = std::clamp(-tel.gyroYaw * 0.25f, -1.0f, 1.0f) * (radius - 12.0f);
    float gy = std::clamp(-tel.gyroPitch * 0.25f, -1.0f, 1.0f) * (radius - 12.0f);
    dl->AddCircleFilled(ImVec2(center.x + gx, center.y + gy), 11.0f,
        tel.gyroActive ? IM_COL32(45, 220, 110, 255) : IM_COL32(100, 120, 145, 255));

    ImGui::Dummy(ImVec2(0, radius * 2.0f + 16.0f));
    ImGui::Text("Pitch: %.2f | Yaw: %.2f", tel.gyroPitch, tel.gyroYaw);
    ImGui::TextColored(tel.rightStickTouch ? ImVec4(0.18f, 0.85f, 0.75f, 1.0f) : ImVec4(0.45f, 0.52f, 0.60f, 1.0f),
        "%s %s", tel.rightStickTouch ? "[●]" : "[○]", tr.capRightStick);

    std::string rawStr = "Raw Cap: ";
    if (tel.activeRawExtraButtons.empty()) rawStr += "-";
    else {
        for (int b : tel.activeRawExtraButtons) rawStr += std::to_string(b) + " ";
    }
    ImGui::TextDisabled("%s", rawStr.c_str());
    ImGui::EndChild();
    ImGui::PopStyleVar();
}

} // namespace Visualizer
