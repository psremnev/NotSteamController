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

enum class GameAimOutputMode : int {
    RightStick = 0,
    Mouse = 1,
    Disabled = 2
};

enum class StartupChimeType : int {
    None = 0,
    SteamClassic = 1,
    ValveSoft = 2,
    MarioCoin = 3,
    SilentHill1Radio = 4,
    HalfLifeHEV = 5,
    ZeldaSecret = 6,
    PortalChime = 7,
    DoomE1M1 = 8,
    SonicRing = 9,
    TetrisTheme = 10,
    StarWarsMarch = 11,
    MetalGearAlert = 12,
    GearsOfWar = 13,
    SkyrimDovahkiin = 14,
    Witcher3Lelele = 15,
    UndertaleMegalovania = 16,
    HaloTheme = 17,
    Cyberpunk2077 = 18,
    PacManStart = 19,
    GtaSanAndreas = 20,
    MortalKombat = 21,
    MorrowindTheme = 22,
    GodOfWar = 23,
    LastOfUs = 24,
    MinecraftSweden = 25,
    CounterStrikeBomb = 26,
    StreetFighterGuile = 27,
    CastlevaniaTheme = 28,
    HarryPotter = 29,
    GameOfThrones = 30,
    XFilesTheme = 31,
    PiratesCaribbean = 32,
    Terminator2 = 33,
    StrangerThings = 34,
    MissionImpossible = 35,
    Mandalorian = 36,
    Interstellar = 37,
    BackToTheFuture = 38,
    PinkPanther = 39,
    NokiaRingtone = 40,
    EvangelionOp = 41,
    NarutoTheme = 42,
    AttackOnTitan = 43,
    JoJoGiorno = 44,
    DeathNoteL = 45,
    CowboyBebopTank = 46,
    PokemonTheme = 47,
    DemonSlayerGurenge = 48,
    TokyoGhoulUnravel = 49,
    ResidentEvilSave = 50,
    ResidentEvil2RPD = 51,
    ResidentEvil4Serenity = 52
};

enum class ChordAction : int {
    None = 0, PowerOffController = 1, ToggleProfile = 2, OnScreenKeyboard = 3,
    Screenshot = 4, AltTab = 5, TaskManager = 6, RestartUsbDongle = 7
};

enum class PaddleKeyAction : int {
    None = 0,
    Space = 1,
    LShift = 2,
    LCtrl = 3,
    LAlt = 4,
    KeyE = 5,
    KeyF = 6,
    KeyR = 7,
    KeyQ = 8,
    KeyC = 9,
    KeyV = 10,
    KeyG = 11,
    Tab = 12,
    Escape = 13,
    Key1 = 14,
    Key2 = 15,
    Key3 = 16,
    Key4 = 17,
    MouseLeft = 18,
    MouseRight = 19
};

struct ProfileSettings {
    // Трекпады (1200 по умолчанию для обоих режимов)
    float rightPadSens = 1200.0f;
    float leftPadSens = 1200.0f;
    float leftPadDeadzone = 0.35f;
    bool disableLeftPadInGame = false;

    // Режим вывода в Игровом профиле (Правый стик / Мышь / Отключено)
    GameAimOutputMode rightPadGameMode = GameAimOutputMode::RightStick;
    GameAimOutputMode gyroGameMode = GameAimOutputMode::RightStick;

    // Стики
    float leftStickDeadzone = 0.10f;
    float rightStickDeadzone = 0.10f;
    float stickSensitivity = 1.00f;

    // Триггеры
    float leftTriggerThreshold = 0.15f;
    float rightTriggerThreshold = 0.15f;
    bool hairTriggerMode = false;
    bool triggerHaptics = false;

    // Гироскоп
    GyroActivationMode gyroActivation = GyroActivationMode::RightStickTouch;
    float gyroSens = 22.0f;
    float gameStickDeadzone = 0.12f;
    bool invertGyroY = false;

    // Задние лепестки L4 / R4 / L5 / R5
    PaddleKeyAction paddleL4 = PaddleKeyAction::None;
    PaddleKeyAction paddleR4 = PaddleKeyAction::None;
    PaddleKeyAction paddleL5 = PaddleKeyAction::None;
    PaddleKeyAction paddleR5 = PaddleKeyAction::None;

    void ResetPaddles() {
        paddleL4 = PaddleKeyAction::None;
        paddleR4 = PaddleKeyAction::None;
        paddleL5 = PaddleKeyAction::None;
        paddleR5 = PaddleKeyAction::None;
    }

    void ResetTrackpads(bool isGame) {
        if (isGame) disableLeftPadInGame = false;
        if (isGame) rightPadGameMode = GameAimOutputMode::RightStick;
        rightPadSens = isGame ? 1600.0f : 1200.0f;
        leftPadSens = 1200.0f;
        leftPadDeadzone = 0.35f;
    }
    void ResetSticks() { leftStickDeadzone = 0.10f; rightStickDeadzone = 0.10f; stickSensitivity = 1.00f; }
    void ResetTriggers() { leftTriggerThreshold = 0.15f; rightTriggerThreshold = 0.15f; hairTriggerMode = false; triggerHaptics = false; }
    void ResetGyro(bool isGame) {
        if (isGame) gyroGameMode = GameAimOutputMode::RightStick;
        gyroActivation = GyroActivationMode::RightStickTouch;
        gyroSens = isGame ? 26.0f : 22.0f;
        gameStickDeadzone = 0.22f;
        invertGyroY = false;
    }
};

struct AppConfig {
    AppLanguage language = AppLanguage::Russian;
    AppMode currentMode = AppMode::Desktop;
    StartupChimeType startupChime = StartupChimeType::SteamClassic;
    bool enableRumble = true;
    float rumbleStrength = 1.0f;
    bool enableTrackpadHaptics = true;
    bool enableSteamChords = true;
    bool runAtStartup = false;
    bool restartUsbOnStartup = false;
    int autoSleepMinutes = 15;

    ProfileSettings desktop;
    ProfileSettings game;

    ChordAction chordSteamY  = ChordAction::PowerOffController;
    ChordAction chordSteamB  = ChordAction::None;
    ChordAction chordSteamX  = ChordAction::None;
    ChordAction chordSteamRB = ChordAction::None;
    ChordAction chordSteamLB = ChordAction::None;

    AppConfig() {
        desktop.ResetTrackpads(false);
        desktop.ResetGyro(false);
        game.ResetTrackpads(true);
        game.ResetGyro(true);
    }

    ProfileSettings& ActiveProfile() { return (currentMode == AppMode::Desktop) ? desktop : game; }
    const ProfileSettings& ActiveProfile() const { return (currentMode == AppMode::Desktop) ? desktop : game; }

    void ResetGeneral() {
        enableRumble = true;
        rumbleStrength = 1.0f;
        restartUsbOnStartup = false;
        enableTrackpadHaptics = true;
        enableSteamChords = true;
        autoSleepMinutes = 15;
        startupChime = StartupChimeType::SteamClassic;
    }

    void ResetHotkeys() {
        chordSteamY  = ChordAction::PowerOffController;
        chordSteamB  = ChordAction::None;
        chordSteamX  = ChordAction::None;
        chordSteamRB = ChordAction::None;
        chordSteamLB = ChordAction::None;
    }

    void Save(const std::string& path = "config.ini") const;
    void Load(const std::string& path = "config.ini");
    static void ApplyWindowsStartup(bool enable);
};
