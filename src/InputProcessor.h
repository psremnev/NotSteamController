#pragma once
#include "Config.h"
#include <SDL3/SDL.h>
#include <Windows.h>
#include <ViGEm/Client.h>
#include <vector>

enum class DriverStatus {
    Waiting,
    ErrorAlloc,
    NotFound,
    ErrorXbox,
    Ready
};

class InputProcessor {
public:
    InputProcessor();
    ~InputProcessor();

    bool InitViGEm();
    bool IsViGEmConnected() const { return vigemConnected_; }
    DriverStatus GetDriverStatus() const { return driverStatus_; }

    void ProcessFrame(SDL_Gamepad* gamepad, float dt);
    void SetMode(AppMode mode);
    void ToggleMode();

    bool isGyroCurrentlyActive = false;
    bool leftPadTouched = false;
    bool rightPadTouched = false;
    std::vector<int> activeRawButtons;

    AppConfig config;

private:
    PVIGEM_CLIENT vigemClient_ = nullptr;
    PVIGEM_TARGET x360Target_ = nullptr;
    bool vigemConnected_ = false;
    DriverStatus driverStatus_ = DriverStatus::Waiting;

    bool prevLeftTouch_ = false;
    float prevLeftX_ = 0.0f;
    float prevLeftY_ = 0.0f;

    bool prevRightTouch_ = false;
    float prevRightX_ = 0.0f;
    float prevRightY_ = 0.0f;

    float mouseAccumX_ = 0.0f;
    float mouseAccumY_ = 0.0f;
    float scrollAccumY_ = 0.0f;

    bool prevLeftPadClick_ = false;
    bool prevRightPadClick_ = false;
    bool prevToggleCombo_ = false;

    bool CheckGyroTrigger(SDL_Gamepad* gamepad, bool rightPadDown) const;
    void SendMouseMove(float dx, float dy);
    void SendMouseWheel(float dy);
    void SendMouseButton(DWORD downFlag, DWORD upFlag, bool isPressed, bool& prevState);

    void UpdateDesktopMode(SDL_Gamepad* gamepad, float dt);
    void UpdateGameMode(SDL_Gamepad* gamepad, float dt);
};
