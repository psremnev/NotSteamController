#include "InputProcessor.h"
#include <cmath>
#include <algorithm>

InputProcessor::InputProcessor() = default;

InputProcessor::~InputProcessor() {
    if (vigemClient_) {
        if (x360Target_) {
            vigem_target_remove(vigemClient_, x360Target_);
            vigem_target_free(x360Target_);
        }
        vigem_disconnect(vigemClient_);
        vigem_free(vigemClient_);
    }
}

bool InputProcessor::InitViGEm() {
    vigemClient_ = vigem_alloc();
    if (!vigemClient_) {
        driverStatus_ = DriverStatus::ErrorAlloc;
        return false;
    }

    if (!VIGEM_SUCCESS(vigem_connect(vigemClient_))) {
        driverStatus_ = DriverStatus::NotFound;
        vigemConnected_ = false;
        return false;
    }

    x360Target_ = vigem_target_x360_alloc();
    if (!VIGEM_SUCCESS(vigem_target_add(vigemClient_, x360Target_))) {
        driverStatus_ = DriverStatus::ErrorXbox;
        vigemConnected_ = false;
        return false;
    }

    vigemConnected_ = true;
    driverStatus_ = DriverStatus::Ready;
    return true;
}

void InputProcessor::SetMode(AppMode mode) {
    if (config.currentMode == mode) return;
    config.currentMode = mode;
    mouseAccumX_ = mouseAccumY_ = scrollAccumY_ = 0.0f;

    if (config.currentMode == AppMode::Desktop) {
        if (vigemConnected_) {
            XUSB_REPORT emptyReport{};
            vigem_target_x360_update(vigemClient_, x360Target_, emptyReport);
        }
        Beep(600, 80);
    } else {
        Beep(950, 80);
    }
}

void InputProcessor::ToggleMode() {
    SetMode(config.currentMode == AppMode::Desktop ? AppMode::Game : AppMode::Desktop);
}

bool InputProcessor::CheckGyroTrigger(SDL_Gamepad* gamepad, bool rightPadDown) const {
    switch (config.gyroActivation) {
        case GyroActivationMode::AlwaysOn:
            return true;
        case GyroActivationMode::RightTrackpadTouch:
            return rightPadDown;
        case GyroActivationMode::LeftBumperHold:
            return SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
        case GyroActivationMode::LeftTriggerHold:
            return SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 8000;
        case GyroActivationMode::RightStickTouch: {
            SDL_Joystick* joy = SDL_GetGamepadJoystick(gamepad);
            if (joy && config.rawRightStickCapButton >= 0) {
                return SDL_GetJoystickButton(joy, config.rawRightStickCapButton);
            }
            return false;
        }
    }
    return false;
}

void InputProcessor::SendMouseMove(float dx, float dy) {
    mouseAccumX_ += dx;
    mouseAccumY_ += dy;

    int moveX = static_cast<int>(std::trunc(mouseAccumX_));
    int moveY = static_cast<int>(std::trunc(mouseAccumY_));

    if (moveX != 0 || moveY != 0) {
        mouseAccumX_ -= static_cast<float>(moveX);
        mouseAccumY_ -= static_cast<float>(moveY);

        INPUT input{};
        input.type = INPUT_MOUSE;
        input.mi.dx = moveX;
        input.mi.dy = moveY;
        input.mi.dwFlags = MOUSEEVENTF_MOVE;
        SendInput(1, &input, sizeof(INPUT));
    }
}

void InputProcessor::SendMouseWheel(float dy) {
    scrollAccumY_ += dy;
    int wheelDelta = static_cast<int>(std::trunc(scrollAccumY_));

    if (wheelDelta != 0) {
        scrollAccumY_ -= static_cast<float>(wheelDelta);

        INPUT input{};
        input.type = INPUT_MOUSE;
        input.mi.mouseData = static_cast<DWORD>(wheelDelta);
        input.mi.dwFlags = MOUSEEVENTF_WHEEL;
        SendInput(1, &input, sizeof(INPUT));
    }
}

void InputProcessor::SendMouseButton(DWORD downFlag, DWORD upFlag, bool isPressed, bool& prevState) {
    if (isPressed != prevState) {
        INPUT input{};
        input.type = INPUT_MOUSE;
        input.mi.dwFlags = isPressed ? downFlag : upFlag;
        SendInput(1, &input, sizeof(INPUT));
        prevState = isPressed;
    }
}

void InputProcessor::ProcessFrame(SDL_Gamepad* gamepad, float dt) {
    // Считываем активные сырые кнопки для диагностики в UI
    activeRawButtons.clear();
    SDL_Joystick* joy = SDL_GetGamepadJoystick(gamepad);
    if (joy) {
        int numButtons = SDL_GetNumJoystickButtons(joy);
        for (int i = 0; i < numButtons; ++i) {
            if (SDL_GetJoystickButton(joy, i)) {
                activeRawButtons.push_back(i);
            }
        }
    }

    // Переключение режимов по QAM или Start + Back
    bool qam = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_MISC1);
    bool combo = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_START) &&
                 SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_BACK);
    bool togglePressed = qam || combo;

    if (togglePressed && !prevToggleCombo_) {
        ToggleMode();
    }
    prevToggleCombo_ = togglePressed;

    if (config.currentMode == AppMode::Desktop) {
        UpdateDesktopMode(gamepad, dt);
    } else {
        UpdateGameMode(gamepad, dt);
    }
}

void InputProcessor::UpdateDesktopMode(SDL_Gamepad* gamepad, float dt) {
    // 1. Левый трекпад -> Колесо прокрутки
    bool leftDown = false;
    float lx = 0.0f, ly = 0.0f, lp = 0.0f;
    if (SDL_GetGamepadTouchpadFinger(gamepad, 0, 0, &leftDown, &lx, &ly, &lp) && leftDown) {
        if (prevLeftTouch_) {
            float dy = (prevLeftY_ - ly) * config.trackpadScrollSens;
            SendMouseWheel(dy);
        }
        prevLeftX_ = lx;
        prevLeftY_ = ly;
        prevLeftTouch_ = true;
    } else {
        prevLeftTouch_ = false;
    }
    leftPadTouched = leftDown;

    // 2. Правый трекпад -> Указатель мыши
    bool rightDown = false;
    float rx = 0.0f, ry = 0.0f, rp = 0.0f;
    if (SDL_GetGamepadTouchpadFinger(gamepad, 1, 0, &rightDown, &rx, &ry, &rp) && rightDown) {
        if (prevRightTouch_) {
            float dx = (rx - prevRightX_) * config.trackpadMouseSens;
            float dy = (ry - prevRightY_) * config.trackpadMouseSens;
            SendMouseMove(dx, dy);
        }
        prevRightX_ = rx;
        prevRightY_ = ry;
        prevRightTouch_ = true;
    } else {
        prevRightTouch_ = false;
    }
    rightPadTouched = rightDown;

    bool rClick = (rightDown && rp > 0.75f) || (SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 16000);
    bool lClick = (leftDown && lp > 0.75f) || (SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16000);
    SendMouseButton(MOUSEEVENTF_LEFTDOWN, MOUSEEVENTF_LEFTUP, rClick, prevRightPadClick_);
    SendMouseButton(MOUSEEVENTF_RIGHTDOWN, MOUSEEVENTF_RIGHTUP, lClick, prevLeftPadClick_);

    // 3. Гироскоп -> Указатель мыши
    isGyroCurrentlyActive = CheckGyroTrigger(gamepad, rightDown);
    if (isGyroCurrentlyActive) {
        float gyro[3] = {0.0f, 0.0f, 0.0f};
        if (SDL_GetGamepadSensorData(gamepad, SDL_SENSOR_GYRO, gyro, 3)) {
            float dx = -gyro[1] * config.gyroMouseSens;
            float dy = -gyro[0] * config.gyroMouseSens * (config.invertGyroY ? -1.0f : 1.0f);
            SendMouseMove(dx, dy);
        }
    }
}

void InputProcessor::UpdateGameMode(SDL_Gamepad* gamepad, float dt) {
    if (!vigemConnected_) return;

    XUSB_REPORT report{};

    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_SOUTH)) report.wButtons |= XUSB_GAMEPAD_A;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_EAST))  report.wButtons |= XUSB_GAMEPAD_B;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_WEST))  report.wButtons |= XUSB_GAMEPAD_X;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_NORTH)) report.wButtons |= XUSB_GAMEPAD_Y;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER))  report.wButtons |= XUSB_GAMEPAD_LEFT_SHOULDER;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)) report.wButtons |= XUSB_GAMEPAD_RIGHT_SHOULDER;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_START)) report.wButtons |= XUSB_GAMEPAD_START;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_BACK))  report.wButtons |= XUSB_GAMEPAD_BACK;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_STICK))  report.wButtons |= XUSB_GAMEPAD_LEFT_THUMB;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_STICK)) report.wButtons |= XUSB_GAMEPAD_RIGHT_THUMB;

    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_UP))    report.wButtons |= XUSB_GAMEPAD_DPAD_UP;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_DOWN))  report.wButtons |= XUSB_GAMEPAD_DPAD_DOWN;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_LEFT))  report.wButtons |= XUSB_GAMEPAD_DPAD_LEFT;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT)) report.wButtons |= XUSB_GAMEPAD_DPAD_RIGHT;

    // 1. Левый трекпад -> D-Pad
    bool leftDown = false;
    float lx = 0.0f, ly = 0.0f, lp = 0.0f;
    if (SDL_GetGamepadTouchpadFinger(gamepad, 0, 0, &leftDown, &lx, &ly, &lp) && leftDown) {
        float nx = (lx - 0.5f) * 2.0f;
        float ny = (ly - 0.5f) * 2.0f;
        const float deadzone = 0.35f;

        if (ny < -deadzone) report.wButtons |= XUSB_GAMEPAD_DPAD_UP;
        if (ny >  deadzone) report.wButtons |= XUSB_GAMEPAD_DPAD_DOWN;
        if (nx < -deadzone) report.wButtons |= XUSB_GAMEPAD_DPAD_LEFT;
        if (nx >  deadzone) report.wButtons |= XUSB_GAMEPAD_DPAD_RIGHT;
    }
    leftPadTouched = leftDown;

    report.bLeftTrigger  = static_cast<BYTE>(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) >> 7);
    report.bRightTrigger = static_cast<BYTE>(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) >> 7);

    report.sThumbLX = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX);
    int rawLY = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY);
    report.sThumbLY = static_cast<SHORT>(std::clamp(-rawLY, -32768, 32767));

    float rxOut = static_cast<float>(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTX));
    float ryOut = static_cast<float>(-SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTY));

    // 2. Правый трекпад -> Правый стик
    bool rightDown = false;
    float rx = 0.0f, ry = 0.0f, rp = 0.0f;
    if (SDL_GetGamepadTouchpadFinger(gamepad, 1, 0, &rightDown, &rx, &ry, &rp) && rightDown) {
        if (prevRightTouch_ && dt > 0.0001f) {
            float vx = (rx - prevRightX_) / dt;
            float vy = (prevRightY_ - ry) / dt;
            rxOut += vx * (config.trackpadStickSens * 0.02f);
            ryOut += vy * (config.trackpadStickSens * 0.02f);
        }
        prevRightX_ = rx;
        prevRightY_ = ry;
        prevRightTouch_ = true;
    } else {
        prevRightTouch_ = false;
    }
    rightPadTouched = rightDown;

    // 3. Гироскоп -> Правый стик
    isGyroCurrentlyActive = CheckGyroTrigger(gamepad, rightDown);
    if (isGyroCurrentlyActive) {
        float gyro[3] = {0.0f, 0.0f, 0.0f};
        if (SDL_GetGamepadSensorData(gamepad, SDL_SENSOR_GYRO, gyro, 3)) {
            float gx = -gyro[1] * config.gyroStickSens;
            float gy =  gyro[0] * config.gyroStickSens * (config.invertGyroY ? -1.0f : 1.0f);

            float mag = std::hypot(gx, gy);
            if (mag > 150.0f) {
                float dzOffset = config.gameStickDeadzone * 32767.0f;
                float scale = (mag + dzOffset) / mag;
                rxOut += gx * scale;
                ryOut += gy * scale;
            }
        }
    }

    report.sThumbRX = static_cast<SHORT>(std::clamp(rxOut, -32768.0f, 32767.0f));
    report.sThumbRY = static_cast<SHORT>(std::clamp(ryOut, -32768.0f, 32767.0f));

    vigem_target_x360_update(vigemClient_, x360Target_, report);
}
