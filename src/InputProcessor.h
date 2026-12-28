#pragma once
#include "Config.h"
#include <SDL3/SDL.h>
#include <Windows.h>
#include <ViGEm/Client.h>
#include <vector>
#include <chrono>

enum class DriverStatus { Waiting, ErrorAlloc, NotFound, ErrorXbox, Ready };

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

    int outXboxLX = 0, outXboxLY = 0;
    int outXboxRX = 0, outXboxRY = 0;
};

class InputProcessor {
public:
    InputProcessor();
    ~InputProcessor();

    bool toggleOverlayRequested = false;
    bool InitViGEm();
    bool IsViGEmConnected() const { return vigemConnected_; }
    uint8_t prevLeftDpadMask_ = 0;
    int outXboxRX = 0, outXboxRY = 0;
    int outXboxLX = 0, outXboxLY = 0;
    DriverStatus GetDriverStatus() const { return driverStatus_; }

    void EnableValveFullMode();
    void ResetValveFullModeState();
    void PowerOffController();

    void ProcessFrame(SDL_Gamepad* gamepad, float dt);
    void SetMode(AppMode mode, bool silent = false);
    void ToggleMode();
    void ResetIdleTimer();

    LiveTelemetry telemetry;
    AppConfig config;

private:
    PVIGEM_CLIENT vigemClient_ = nullptr;
    PVIGEM_TARGET x360Target_ = nullptr;
    SDL_Gamepad* currentGamepad_ = nullptr;
    bool vigemConnected_ = false;
    DriverStatus driverStatus_ = DriverStatus::Waiting;

    std::chrono::steady_clock::time_point lastActivityTime_;
    std::chrono::steady_clock::time_point guidePressStart_;
    bool prevGuidePressed_ = false;
    bool chordUsedThisHold_ = false;
    bool prevChordAction_ = false;

    bool prevLeftTouch_ = false;
    bool valveFullModeConfirmed_ = false;
    float valveRetryTimer_ = 0.0f;
    float prevLeftX_ = 0.0f, prevLeftY_ = 0.0f;
    float hapticAccumLeft_ = 0.0f;

    bool prevRightTouch_ = false;
    float prevRightX_ = 0.0f, prevRightY_ = 0.0f;
    float smoothRightX_ = 0.0f, smoothRightY_ = 0.0f;
    float hapticAccumRight_ = 0.0f;

    float mouseAccumX_ = 0.0f, mouseAccumY_ = 0.0f, scrollAccumY_ = 0.0f;
    bool prevLeftPadClick_ = false, prevRightPadClick_ = false, prevToggleCombo_ = false;

    static void CALLBACK OnX360Notification(
        PVIGEM_CLIENT Client, PVIGEM_TARGET Target,
        UCHAR LargeMotor, UCHAR SmallMotor, UCHAR LedNumber, LPVOID UserContext);

    void ExecuteChordAction(ChordAction action);
    bool HandleSteamChords(SDL_Gamepad* gamepad, float dt);
    bool CheckGyroTrigger(SDL_Gamepad* gamepad, bool rightPadDown) const;
    void SendMouseMove(float dx, float dy);
    void SendMouseWheel(float dy);
    void SendMouseButton(DWORD downFlag, DWORD upFlag, bool isPressed, bool& prevState);
    void SendKeyCombo(WORD mod1, WORD mod2, WORD mainKey);

    void UpdateDesktopMode(SDL_Gamepad* gamepad, float dt);
    void UpdateGameMode(SDL_Gamepad* gamepad, float dt);
};
