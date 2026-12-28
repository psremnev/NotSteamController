#pragma once
#include "Localization.h"
#include <string>
#include <fstream>

enum class AppMode : int { Desktop = 0, Game = 1 };

enum class GyroActivationMode : int {
    RightStickTouch = 0,
    RightTrackpadTouch = 1,
    LeftBumperHold = 2,
    LeftTriggerHold = 3,
    AlwaysOn = 4
};

enum class ChordAction : int {
    None = 0, PowerOffController = 1, ToggleProfile = 2, OnScreenKeyboard = 3,
    Screenshot = 4, AltTab = 5, TaskManager = 6, SwitchToBluetooth = 7
};

struct ProfileSettings {
     // Трекпады (1200 по умолчанию для обоих режимов)
    float rightPadSens = 1200.0f;
    float leftPadSens = 1200.0f;
    float leftPadDeadzone = 0.35f;

    // Стики
    float leftStickDeadzone = 0.10f;
    float rightStickDeadzone = 0.10f;
    float stickSensitivity = 1.00f;

    // Триггеры
    float leftTriggerThreshold = 0.15f;
    float rightTriggerThreshold = 0.15f;
    bool hairTriggerMode = false;

    // Гироскоп
    GyroActivationMode gyroActivation = GyroActivationMode::RightStickTouch;
    float gyroSens = 22.0f;
    float gameStickDeadzone = 0.12f;
    bool invertGyroY = false;

    void ResetTrackpads(bool isGame) {
        rightPadSens = isGame ? 45000.0f : 1200.0f;
        leftPadSens = 1200.0f;
        leftPadDeadzone = 0.35f;
    }
    void ResetSticks() { leftStickDeadzone = 0.10f; rightStickDeadzone = 0.10f; stickSensitivity = 1.00f; }
    void ResetTriggers() { leftTriggerThreshold = 0.15f; rightTriggerThreshold = 0.15f; hairTriggerMode = false; }
    void ResetGyro(bool isGame) {
        gyroActivation = isGame ? GyroActivationMode::RightStickTouch : GyroActivationMode::RightTrackpadTouch;
        gyroSens = isGame ? 28000.0f : 22.0f;
        gameStickDeadzone = 0.22f;
        invertGyroY = false;
    }
};

struct AppConfig {
    AppLanguage language = AppLanguage::Russian;
    AppMode currentMode = AppMode::Desktop;
    bool soundFeedback = true;
    bool enableRumble = true;
    float rumbleStrength = 1.0f;
    bool enableTrackpadHaptics = true;
    bool enableSteamChords = true;
    bool showDiagnosticsTab = true; // По умолчанию включено для отладки, потом можно скрыть
    bool runAtStartup = false;
    int autoSleepMinutes = 15;
    
    ProfileSettings desktop;
    ProfileSettings game;

    ChordAction chordSteamY = ChordAction::PowerOffController;
    ChordAction chordSteamX = ChordAction::OnScreenKeyboard;
    ChordAction chordSteamRB = ChordAction::Screenshot;
    ChordAction chordSteamLB = ChordAction::ToggleProfile;
    ChordAction chordSteamDUp = ChordAction::TaskManager;
    ChordAction chordSteamDDown = ChordAction::OnScreenKeyboard;
    ChordAction chordSteamDRight = ChordAction::AltTab;
    ChordAction chordLongPress = ChordAction::PowerOffController;
    ChordAction chordSteamB = ChordAction::SwitchToBluetooth;

    AppConfig() {
        desktop.ResetTrackpads(false);
        desktop.ResetGyro(false);
        game.ResetTrackpads(true);
        game.ResetGyro(true);
    }

    ProfileSettings& ActiveProfile() { return (currentMode == AppMode::Desktop) ? desktop : game; }
    const ProfileSettings& ActiveProfile() const { return (currentMode == AppMode::Desktop) ? desktop : game; }

    void ResetGeneral() {
        soundFeedback = true;
        enableRumble = true;
        rumbleStrength = 1.0f;
        enableTrackpadHaptics = true;
        enableSteamChords = true;
        autoSleepMinutes = 15;
        showDiagnosticsTab = false;
    }

    void ResetHotkeys() {
        chordSteamY = ChordAction::PowerOffController;
        chordSteamB = ChordAction::SwitchToBluetooth;
        chordSteamX = ChordAction::OnScreenKeyboard;
        chordSteamRB = ChordAction::Screenshot;
        chordSteamLB = ChordAction::ToggleProfile;
        chordSteamDUp = ChordAction::TaskManager;
        chordSteamDDown = ChordAction::OnScreenKeyboard;
        chordSteamDRight = ChordAction::AltTab;
        chordLongPress = ChordAction::PowerOffController;
    }

    void Save(const std::string& path = "config.ini") const;
    void Load(const std::string& path = "config.ini");
    static void ApplyWindowsStartup(bool enable);
};
