#pragma once
#include "Config.h"
#include <SDL3/SDL.h>
#include <Windows.h>
#include <ViGEm/Client.h>
#include <chrono>
#include <cstdint>
#include <vector>

struct LiveTelemetry {
    float leftStickX = 0.0f, leftStickY = 0.0f;
    float rightStickX = 0.0f, rightStickY = 0.0f;
    bool leftStickTouch = false, rightStickTouch = false;

    bool leftPadTouch = false;
    float leftPadX = 0.5f, leftPadY = 0.5f;
    bool rightPadTouch = false;
    float rightPadX = 0.5f, rightPadY = 0.5f;

    float leftTrigger = 0.0f, rightTrigger = 0.0f;
    float gyroPitch = 0.0f, gyroYaw = 0.0f, gyroRoll = 0.0f;
    bool gyroActive = false;
};

class InputProcessor {
public:
    AppConfig config;
    LiveTelemetry telemetry;
    bool toggleOverlayRequested = false;
    bool showModeOsdRequested = false;

    InputProcessor();
    ~InputProcessor();

    bool InitViGEm();
    void ShutdownViGEm();
    bool IsViGEmReady() const { return vigemConnected_; }
    bool WasChordTriggered() const { return chordExecuted_; }
    int GetViGEmErrorCode() const { return vigemErrorCode_; }

    void EnableValveFullMode(bool resetConfirmation = false);
    void PowerOffController();
    void PlayStartupChime();

    void ProcessFrame(SDL_Gamepad* gamepad, float dt);
    void SetMode(AppMode mode, bool silent = false);
    void ToggleMode();

private:
    PVIGEM_CLIENT vigemClient_ = nullptr;
    PVIGEM_TARGET x360Target_ = nullptr;
    SDL_Gamepad* currentGamepad_ = nullptr;
    bool vigemConnected_ = false;
    bool prevLeftTrigActuated_ = false;
    bool prevRightTrigActuated_ = false;
    int vigemErrorCode_ = 0;

    bool valveFullModeConfirmed_ = false;
    float valveRetryTimer_ = 0.0f;

    bool prevRightTouch_ = false;
    float prevRightX_ = 0.0f, prevRightY_ = 0.0f;
    float smoothRightX_ = 0.0f, smoothRightY_ = 0.0f;
    float mouseAccumX_ = 0.0f, mouseAccumY_ = 0.0f;
    float hapticAccumRight_ = 0.0f;

    bool prevLeftTouch_ = false;
    float prevLeftY_ = 0.0f;
    float scrollAccumY_ = 0.0f;
    uint8_t prevLeftDpadMask_ = 0;
    uint8_t lastDpadDir_ = 0;
    float dpadRepeatCooldown_ = 0.0f;

    bool prevPaddleState_[4] = { false, false, false, false };
    void UpdateBackPaddles(SDL_Gamepad* gamepad, const ProfileSettings& prof);

    bool prevGuideBtn_ = false;
    bool prevQamBtn_ = false;
    bool chordExecuted_ = false;
    bool prevChordMask_[5] = { false, false, false, false, false };

    std::chrono::steady_clock::time_point lastActivityTime_;

    void UpdateDesktopMode(SDL_Gamepad* gamepad, float dt);
    void UpdateGameMode(SDL_Gamepad* gamepad, float dt);
    void HandleSteamChords(SDL_Gamepad* gamepad, float dt);
    void ExecuteChordAction(ChordAction action);

    void SendMouseMove(float dx, float dy);
    void SendMouseClick(DWORD downFlag, DWORD upFlag);
    void SendMouseWheel(int delta);
    void SendKeyCombo(WORD mod1, WORD mod2, WORD key);
    void OpenOnScreenKeyboard();
    void TakeSystemScreenshot();

    static void CALLBACK ViGEmNotificationCallback(
        PVIGEM_CLIENT Client, PVIGEM_TARGET Target,
        UCHAR LargeMotor, UCHAR SmallMotor, UCHAR LedNumber, LPVOID UserData);

    struct ChimeNote {
        int freqHz;
        int durationMs;
        float pauseAfterSec;
    };
    std::vector<ChimeNote> chimeQueue_;
    float chimeWaitTimer_ = 0.0f;
};
