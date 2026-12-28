#pragma once
#include "Localization.h"
#include "InputProcessor.h"

namespace SettingsTabs {
    void Render(InputProcessor& processor, bool hasGamepad, const LangStrings& tr, bool& needSave, int& requestedTabIdx, int& currentTabIdx);
}
