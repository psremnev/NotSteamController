#pragma once
#include "InputProcessor.h"
#include "Localization.h"

namespace Visualizer {
    void DrawTrackpadsBox(const LiveTelemetry& tel, const ProfileSettings& prof, bool isGame, const LangStrings& tr);
    void DrawSticksBox(const LiveTelemetry& tel, const ProfileSettings& prof, const LangStrings& tr);
    void DrawTriggersBox(const LiveTelemetry& tel, const ProfileSettings& prof, const LangStrings& tr);
    void DrawGyroBox(const LiveTelemetry& tel, const ProfileSettings& prof, const LangStrings& tr);
}
