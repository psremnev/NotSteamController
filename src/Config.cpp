#include "Config.h"
#include <Windows.h>

void AppConfig::ApplyWindowsStartup(bool enable) {
    HKEY hKey = nullptr;
    const wchar_t* subKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    if (RegOpenKeyExW(HKEY_CURRENT_USER, subKey, 0, KEY_SET_VALUE, &hKey) == ERROR_SUCCESS) {
        if (enable) {
            wchar_t exePath[MAX_PATH] = {0};
            GetModuleFileNameW(nullptr, exePath, MAX_PATH);
            std::wstring quoted = L"\"" + std::wstring(exePath) + L"\"";
            RegSetValueExW(hKey, L"NotSteamController", 0, REG_SZ,
                reinterpret_cast<const BYTE*>(quoted.c_str()),
                static_cast<DWORD>((quoted.size() + 1) * sizeof(wchar_t)));
        } else {
            RegDeleteValueW(hKey, L"NotSteamController");
        }
        RegCloseKey(hKey);
    }
}

void AppConfig::Save(const std::string& path) const {
    std::ofstream out(path);
    if (!out) return;

    auto writeProfile = [&](const std::string& p, const ProfileSettings& s) {
        out << p << "rightPadSens=" << s.rightPadSens << "\n";
        out << p << "leftPadSens=" << s.leftPadSens << "\n";
        out << p << "leftPadDeadzone=" << s.leftPadDeadzone << "\n";
        out << p << "leftStickDeadzone=" << s.leftStickDeadzone << "\n";
        out << p << "rightStickDeadzone=" << s.rightStickDeadzone << "\n";
        out << p << "stickSensitivity=" << s.stickSensitivity << "\n";
        out << p << "leftTriggerThreshold=" << s.leftTriggerThreshold << "\n";
        out << p << "rightTriggerThreshold=" << s.rightTriggerThreshold << "\n";
        out << p << "hairTriggerMode=" << (s.hairTriggerMode ? 1 : 0) << "\n";
        out << p << "triggerHaptics=" << (s.triggerHaptics ? 1 : 0) << "\n";
        out << p << "gyroActivation=" << static_cast<int>(s.gyroActivation) << "\n";
        out << p << "gyroSens=" << s.gyroSens << "\n";
        out << p << "gameStickDeadzone=" << s.gameStickDeadzone << "\n";
        out << p << "invertGyroY=" << (s.invertGyroY ? 1 : 0) << "\n";
        out << p << "disableLeftPadInGame=" << (s.disableLeftPadInGame ? 1 : 0) << "\n";
        out << p << "rightPadGameMode=" << static_cast<int>(s.rightPadGameMode) << "\n";
        out << p << "gyroGameMode=" << static_cast<int>(s.gyroGameMode) << "\n";
        out << p << "paddleL4=" << static_cast<int>(s.paddleL4) << "\n";
        out << p << "paddleR4=" << static_cast<int>(s.paddleR4) << "\n";
        out << p << "paddleL5=" << static_cast<int>(s.paddleL5) << "\n";
        out << p << "paddleR5=" << static_cast<int>(s.paddleR5) << "\n";
    };

    out << "language=" << static_cast<int>(language) << "\n";
    out << "currentMode=" << static_cast<int>(currentMode) << "\n";
    out << "soundFeedback=" << (soundFeedback ? 1 : 0) << "\n";
    out << "restartUsbOnStartup=" << (restartUsbOnStartup ? 1 : 0) << "\n";
    out << "startupChime=" << static_cast<int>(startupChime) << "\n";
    out << "enableRumble=" << (enableRumble ? 1 : 0) << "\n";
    out << "rumbleStrength=" << rumbleStrength << "\n";
    out << "enableTrackpadHaptics=" << (enableTrackpadHaptics ? 1 : 0) << "\n";
    out << "enableSteamChords=" << (enableSteamChords ? 1 : 0) << "\n";
    out << "showDiagnosticsTab=" << (showDiagnosticsTab ? 1 : 0) << "\n";
    out << "runAtStartup=" << (runAtStartup ? 1 : 0) << "\n";
    out << "autoSleepMinutes=" << autoSleepMinutes << "\n";

    writeProfile("desk_", desktop);
    writeProfile("game_", game);

    out << "chordSteamY=" << static_cast<int>(chordSteamY) << "\n";
    out << "chordSteamB=" << static_cast<int>(chordSteamB) << "\n";
    out << "chordSteamX=" << static_cast<int>(chordSteamX) << "\n";
    out << "chordSteamRB=" << static_cast<int>(chordSteamRB) << "\n";
    out << "chordSteamLB=" << static_cast<int>(chordSteamLB) << "\n";
}

void AppConfig::Load(const std::string& path) {
    std::ifstream in(path);
    if (!in) return;

    auto readProfile = [](const std::string& key, const std::string& val, const std::string& p, ProfileSettings& s) -> bool {
        if (key.rfind(p, 0) != 0) return false;
        std::string k = key.substr(p.size());
        if (k == "rightPadSens") s.rightPadSens = std::stof(val);
        else if (k == "leftPadSens") s.leftPadSens = std::stof(val);
        else if (k == "leftPadDeadzone") s.leftPadDeadzone = std::stof(val);
        else if (k == "leftStickDeadzone") s.leftStickDeadzone = std::stof(val);
        else if (k == "rightStickDeadzone") s.rightStickDeadzone = std::stof(val);
        else if (k == "stickSensitivity") s.stickSensitivity = std::stof(val);
        else if (k == "leftTriggerThreshold") s.leftTriggerThreshold = std::stof(val);
        else if (k == "rightTriggerThreshold") s.rightTriggerThreshold = std::stof(val);
        else if (k == "hairTriggerMode") s.hairTriggerMode = (std::stoi(val) != 0);
        else if (k == "triggerHaptics") s.triggerHaptics = (std::stoi(val) != 0);
        else if (k == "gyroActivation") s.gyroActivation = static_cast<GyroActivationMode>(std::stoi(val));
        else if (k == "gyroSens") s.gyroSens = std::stof(val);
        else if (k == "gameStickDeadzone") s.gameStickDeadzone = std::stof(val);
        else if (k == "invertGyroY") s.invertGyroY = (std::stoi(val) != 0);
        else if (k == "disableLeftPadInGame") s.disableLeftPadInGame = (std::stoi(val) != 0);
        else if (k == "rightPadGameMode") s.rightPadGameMode = static_cast<GameAimOutputMode>(std::stoi(val));
        else if (k == "gyroGameMode") s.gyroGameMode = static_cast<GameAimOutputMode>(std::stoi(val));
        else if (k == "paddleL4") s.paddleL4 = static_cast<PaddleKeyAction>(std::stoi(val));
        else if (k == "paddleR4") s.paddleR4 = static_cast<PaddleKeyAction>(std::stoi(val));
        else if (k == "paddleL5") s.paddleL5 = static_cast<PaddleKeyAction>(std::stoi(val));
        else if (k == "paddleR5") s.paddleR5 = static_cast<PaddleKeyAction>(std::stoi(val));
        return true;
    };

    std::string line;
    while (std::getline(in, line)) {
        auto pos = line.find('=');
        if (pos == std::string::npos) continue;
        std::string key = line.substr(0, pos);
        std::string val = line.substr(pos + 1);
        try {
            if (readProfile(key, val, "desk_", desktop)) continue;
            if (readProfile(key, val, "game_", game)) continue;

            if (key == "language") language = static_cast<AppLanguage>(std::stoi(val));
            else if (key == "currentMode") currentMode = static_cast<AppMode>(std::stoi(val));
            else if (key == "soundFeedback") soundFeedback = (std::stoi(val) != 0);
            else if (key == "restartUsbOnStartup") restartUsbOnStartup = (std::stoi(val) != 0);
            else if (key == "startupChime") startupChime = static_cast<StartupChimeType>(std::stoi(val));
            else if (key == "enableRumble") enableRumble = (std::stoi(val) != 0);
            else if (key == "rumbleStrength") rumbleStrength = std::stof(val);
            else if (key == "enableTrackpadHaptics") enableTrackpadHaptics = (std::stoi(val) != 0);
            else if (key == "enableSteamChords") enableSteamChords = (std::stoi(val) != 0);
            else if (key == "showDiagnosticsTab") showDiagnosticsTab = (std::stoi(val) != 0);
            else if (key == "runAtStartup") runAtStartup = (std::stoi(val) != 0);
            else if (key == "autoSleepMinutes") autoSleepMinutes = std::stoi(val);
            else if (key == "chordSteamY") chordSteamY = static_cast<ChordAction>(std::stoi(val));
            else if (key == "chordSteamB") chordSteamB = static_cast<ChordAction>(std::stoi(val));
            else if (key == "chordSteamX") chordSteamX = static_cast<ChordAction>(std::stoi(val));
            else if (key == "chordSteamRB") chordSteamRB = static_cast<ChordAction>(std::stoi(val));
            else if (key == "chordSteamLB") chordSteamLB = static_cast<ChordAction>(std::stoi(val));
        } catch (...) {}
    }
}
