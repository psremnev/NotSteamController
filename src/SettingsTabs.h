#pragma once
#include "InputProcessor.h"
#include "Localization.h"

namespace SettingsTabs {
    void Render(InputProcessor& processor, bool hasGamepad, const LangStrings& tr, bool& needSave);
}
