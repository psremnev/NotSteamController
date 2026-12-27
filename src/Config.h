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

struct AppConfig {
    AppLanguage language = AppLanguage::Russian;
    AppMode currentMode = AppMode::Desktop;
    GyroActivationMode gyroActivation = GyroActivationMode::RightStickTouch;

    float trackpadMouseSens = 1800.0f;
    float trackpadScrollSens = 1400.0f;
    float gyroMouseSens = 22.0f;

    float trackpadStickSens = 45000.0f;
    float gyroStickSens = 9500.0f;
    float gameStickDeadzone = 0.12f;
    bool invertGyroY = false;

    int rawRightStickCapButton = 18;

    void Save(const std::string& path = "config.ini") const {
        std::ofstream out(path);
        if (!out) return;
        out << "language=" << static_cast<int>(language) << "\n";
        out << "currentMode=" << static_cast<int>(currentMode) << "\n";
        out << "gyroActivation=" << static_cast<int>(gyroActivation) << "\n";
        out << "trackpadMouseSens=" << trackpadMouseSens << "\n";
        out << "trackpadScrollSens=" << trackpadScrollSens << "\n";
        out << "gyroMouseSens=" << gyroMouseSens << "\n";
        out << "trackpadStickSens=" << trackpadStickSens << "\n";
        out << "gyroStickSens=" << gyroStickSens << "\n";
        out << "gameStickDeadzone=" << gameStickDeadzone << "\n";
        out << "invertGyroY=" << (invertGyroY ? 1 : 0) << "\n";
        out << "rawRightStickCapButton=" << rawRightStickCapButton << "\n";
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
                else if (key == "gyroActivation") gyroActivation = static_cast<GyroActivationMode>(std::stoi(val));
                else if (key == "trackpadMouseSens") trackpadMouseSens = std::stof(val);
                else if (key == "trackpadScrollSens") trackpadScrollSens = std::stof(val);
                else if (key == "gyroMouseSens") gyroMouseSens = std::stof(val);
                else if (key == "trackpadStickSens") trackpadStickSens = std::stof(val);
                else if (key == "gyroStickSens") gyroStickSens = std::stof(val);
                else if (key == "gameStickDeadzone") gameStickDeadzone = std::stof(val);
                else if (key == "invertGyroY") invertGyroY = (std::stoi(val) != 0);
                else if (key == "rawRightStickCapButton") rawRightStickCapButton = std::stoi(val);
            } catch (...) {}
        }
    }
};
