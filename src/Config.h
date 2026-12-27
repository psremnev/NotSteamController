#pragma once
#include "Localization.h"
#include <string>
#include <fstream>

enum class AppMode : int {
    Desktop = 0,
    Game = 1
};

enum class GyroActivationMode : int {
    RightStickTouch = 0,
    RightTrackpadTouch = 1,
    LeftBumperHold = 2,
    LeftTriggerHold = 3,
    AlwaysOn = 4
};

enum class ChordAction : int {
    None = 0,
    PowerOffController = 1,
    ToggleProfile = 2,
    OnScreenKeyboard = 3,
    Screenshot = 4,
    VolumeUp = 5,
    VolumeDown = 6,
    AltTab = 7,
    TaskManager = 8
};

struct AppConfig {
    // 1. Общие
    AppLanguage language = AppLanguage::Russian;
    AppMode currentMode = AppMode::Desktop;
    bool soundFeedback = true;
    bool enableRumble = true;
    float rumbleStrength = 1.0f; // 0.0 .. 1.5
    bool enableSteamChords = true;
    int autoSleepMinutes = 15;

    // 2. Трекпады
    float trackpadMouseSens = 1800.0f;
    float trackpadScrollSens = 1400.0f;
    float trackpadStickSens = 45000.0f;
    float leftPadDpadDeadzone = 0.35f;

    // 3. Стики
    float leftStickDeadzone = 0.10f;
    float rightStickDeadzone = 0.10f;
    float stickSensitivity = 1.00f;

    // 4. Триггеры
    float leftTriggerThreshold = 0.15f;
    float rightTriggerThreshold = 0.15f;
    bool hairTriggerMode = false;

    // 5. Гироскоп
    GyroActivationMode gyroActivation = GyroActivationMode::RightStickTouch;
    float gyroMouseSens = 22.0f;
    float gyroStickSens = 9500.0f;
    float gameStickDeadzone = 0.12f;
    bool invertGyroY = false;
    int rawRightStickCapButton = 18;

    // 6. Горячие клавиши (Аккорды кнопки Steam)
    ChordAction chordSteamY      = ChordAction::PowerOffController;
    ChordAction chordSteamX      = ChordAction::OnScreenKeyboard;
    ChordAction chordSteamRB     = ChordAction::Screenshot;
    ChordAction chordSteamLB     = ChordAction::ToggleProfile;
    ChordAction chordSteamDUp    = ChordAction::VolumeUp;
    ChordAction chordSteamDDown  = ChordAction::VolumeDown;
    ChordAction chordSteamDRight = ChordAction::AltTab;
    ChordAction chordLongPress   = ChordAction::PowerOffController;

    void ResetGeneral() {
        soundFeedback = true;
        enableRumble = true;
        rumbleStrength = 1.0f;
        enableSteamChords = true;
        autoSleepMinutes = 15;
    }

    void ResetTrackpads() {
        trackpadMouseSens = 1800.0f;
        trackpadScrollSens = 1400.0f;
        trackpadStickSens = 45000.0f;
        leftPadDpadDeadzone = 0.35f;
    }

    void ResetSticks() {
        leftStickDeadzone = 0.10f;
        rightStickDeadzone = 0.10f;
        stickSensitivity = 1.00f;
    }

    void ResetTriggers() {
        leftTriggerThreshold = 0.15f;
        rightTriggerThreshold = 0.15f;
        hairTriggerMode = false;
    }

    void ResetGyro() {
        gyroActivation = GyroActivationMode::RightStickTouch;
        gyroMouseSens = 22.0f;
        gyroStickSens = 9500.0f;
        gameStickDeadzone = 0.12f;
        invertGyroY = false;
        rawRightStickCapButton = 18;
    }

    void ResetHotkeys() {
        chordSteamY      = ChordAction::PowerOffController;
        chordSteamX      = ChordAction::OnScreenKeyboard;
        chordSteamRB     = ChordAction::Screenshot;
        chordSteamLB     = ChordAction::ToggleProfile;
        chordSteamDUp    = ChordAction::VolumeUp;
        chordSteamDDown  = ChordAction::VolumeDown;
        chordSteamDRight = ChordAction::AltTab;
        chordLongPress   = ChordAction::PowerOffController;
    }

    void Save(const std::string& path = "config.ini") const {
        std::ofstream out(path);
        if (!out) return;
        out << "language=" << static_cast<int>(language) << "\n";
        out << "currentMode=" << static_cast<int>(currentMode) << "\n";
        out << "soundFeedback=" << (soundFeedback ? 1 : 0) << "\n";
        out << "enableRumble=" << (enableRumble ? 1 : 0) << "\n";
        out << "rumbleStrength=" << rumbleStrength << "\n";
        out << "enableSteamChords=" << (enableSteamChords ? 1 : 0) << "\n";
        out << "autoSleepMinutes=" << autoSleepMinutes << "\n";

        out << "trackpadMouseSens=" << trackpadMouseSens << "\n";
        out << "trackpadScrollSens=" << trackpadScrollSens << "\n";
        out << "trackpadStickSens=" << trackpadStickSens << "\n";
        out << "leftPadDpadDeadzone=" << leftPadDpadDeadzone << "\n";

        out << "leftStickDeadzone=" << leftStickDeadzone << "\n";
        out << "rightStickDeadzone=" << rightStickDeadzone << "\n";
        out << "stickSensitivity=" << stickSensitivity << "\n";

        out << "leftTriggerThreshold=" << leftTriggerThreshold << "\n";
        out << "rightTriggerThreshold=" << rightTriggerThreshold << "\n";
        out << "hairTriggerMode=" << (hairTriggerMode ? 1 : 0) << "\n";

        out << "gyroActivation=" << static_cast<int>(gyroActivation) << "\n";
        out << "gyroMouseSens=" << gyroMouseSens << "\n";
        out << "gyroStickSens=" << gyroStickSens << "\n";
        out << "gameStickDeadzone=" << gameStickDeadzone << "\n";
        out << "invertGyroY=" << (invertGyroY ? 1 : 0) << "\n";
        out << "rawRightStickCapButton=" << rawRightStickCapButton << "\n";

        out << "chordSteamY=" << static_cast<int>(chordSteamY) << "\n";
        out << "chordSteamX=" << static_cast<int>(chordSteamX) << "\n";
        out << "chordSteamRB=" << static_cast<int>(chordSteamRB) << "\n";
        out << "chordSteamLB=" << static_cast<int>(chordSteamLB) << "\n";
        out << "chordSteamDUp=" << static_cast<int>(chordSteamDUp) << "\n";
        out << "chordSteamDDown=" << static_cast<int>(chordSteamDDown) << "\n";
        out << "chordSteamDRight=" << static_cast<int>(chordSteamDRight) << "\n";
        out << "chordLongPress=" << static_cast<int>(chordLongPress) << "\n";
    }

    void Load(const std::string& path = "config.ini") {
        std::ifstream in(path);
        if (!in) return;
        std::string line;
        while (std::getline(in, line)) {
            auto pos = line.find('=');
            if (pos == std::string::npos) continue;
            std::string key = line.substr(0, pos);
            std::string val = line.substr(pos + 1);
            try {
                if (key == "language") language = static_cast<AppLanguage>(std::stoi(val));
                else if (key == "currentMode") currentMode = static_cast<AppMode>(std::stoi(val));
                else if (key == "soundFeedback") soundFeedback = (std::stoi(val) != 0);
                else if (key == "enableRumble") enableRumble = (std::stoi(val) != 0);
                else if (key == "rumbleStrength") rumbleStrength = std::stof(val);
                else if (key == "enableSteamChords") enableSteamChords = (std::stoi(val) != 0);
                else if (key == "autoSleepMinutes") autoSleepMinutes = std::stoi(val);

                else if (key == "trackpadMouseSens") trackpadMouseSens = std::stof(val);
                else if (key == "trackpadScrollSens") trackpadScrollSens = std::stof(val);
                else if (key == "trackpadStickSens") trackpadStickSens = std::stof(val);
                else if (key == "leftPadDpadDeadzone") leftPadDpadDeadzone = std::stof(val);

                else if (key == "leftStickDeadzone") leftStickDeadzone = std::stof(val);
                else if (key == "rightStickDeadzone") rightStickDeadzone = std::stof(val);
                else if (key == "stickSensitivity") stickSensitivity = std::stof(val);

                else if (key == "leftTriggerThreshold") leftTriggerThreshold = std::stof(val);
                else if (key == "rightTriggerThreshold") rightTriggerThreshold = std::stof(val);
                else if (key == "hairTriggerMode") hairTriggerMode = (std::stoi(val) != 0);

                else if (key == "gyroActivation") gyroActivation = static_cast<GyroActivationMode>(std::stoi(val));
                else if (key == "gyroMouseSens") gyroMouseSens = std::stof(val);
                else if (key == "gyroStickSens") gyroStickSens = std::stof(val);
                else if (key == "gameStickDeadzone") gameStickDeadzone = std::stof(val);
                else if (key == "invertGyroY") invertGyroY = (std::stoi(val) != 0);
                else if (key == "rawRightStickCapButton") rawRightStickCapButton = std::stoi(val);

                else if (key == "chordSteamY") chordSteamY = static_cast<ChordAction>(std::stoi(val));
                else if (key == "chordSteamX") chordSteamX = static_cast<ChordAction>(std::stoi(val));
                else if (key == "chordSteamRB") chordSteamRB = static_cast<ChordAction>(std::stoi(val));
                else if (key == "chordSteamLB") chordSteamLB = static_cast<ChordAction>(std::stoi(val));
                else if (key == "chordSteamDUp") chordSteamDUp = static_cast<ChordAction>(std::stoi(val));
                else if (key == "chordSteamDDown") chordSteamDDown = static_cast<ChordAction>(std::stoi(val));
                else if (key == "chordSteamDRight") chordSteamDRight = static_cast<ChordAction>(std::stoi(val));
                else if (key == "chordLongPress") chordLongPress = static_cast<ChordAction>(std::stoi(val));
            } catch (...) {}
        }
    }
};
