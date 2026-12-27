#include "InputProcessor.h"
#include <SDL3/SDL_hidapi.h>
#include <cmath>
#include <algorithm>

InputProcessor::InputProcessor() {
    lastActivityTime_ = std::chrono::steady_clock::now();
}

InputProcessor::~InputProcessor() {
    if (vigemClient_) {
        if (x360Target_) {
            vigem_target_x360_unregister_notification(x360Target_);
            vigem_target_remove(vigemClient_, x360Target_);
            vigem_target_free(x360Target_);
        }
        vigem_disconnect(vigemClient_);
        vigem_free(vigemClient_);
    }
}

void CALLBACK InputProcessor::OnX360Notification(
    PVIGEM_CLIENT, PVIGEM_TARGET,
    UCHAR LargeMotor, UCHAR SmallMotor, UCHAR, LPVOID UserContext) {
    auto* self = static_cast<InputProcessor*>(UserContext);
    if (self && self->currentGamepad_ && self->config.enableRumble && self->config.rumbleStrength > 0.01f) {
        float scale = self->config.rumbleStrength;
        Uint16 lowFreq  = static_cast<Uint16>(std::clamp(LargeMotor * 257.0f * scale, 0.0f, 65535.0f));
        Uint16 highFreq = static_cast<Uint16>(std::clamp(SmallMotor * 257.0f * scale, 0.0f, 65535.0f));
        SDL_RumbleGamepad(self->currentGamepad_, lowFreq, highFreq, 150);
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

    vigem_target_x360_register_notification(vigemClient_, x360Target_, &InputProcessor::OnX360Notification, this);

    vigemConnected_ = true;
    driverStatus_ = DriverStatus::Ready;
    return true;
}

void InputProcessor::ResetIdleTimer() {
    lastActivityTime_ = std::chrono::steady_clock::now();
}

void InputProcessor::PowerOffController() {
    if (config.soundFeedback) {
        Beep(750, 70);
        Beep(450, 110);
    }

    SDL_hid_device_info* devs = SDL_hid_enumerate(0x28DE, 0x0000);
    for (SDL_hid_device_info* cur = devs; cur != nullptr; cur = cur->next) {
        SDL_hid_device* handle = SDL_hid_open_path(cur->path);
        if (handle) {
            unsigned char buf[65] = { 0 };
            buf[0] = 0x00;
            buf[1] = 0x9F; // ID_TURN_OFF_CONTROLLER
            buf[2] = 0x04;
            buf[3] = 'o';
            buf[4] = 'f';
            buf[5] = 'f';
            buf[6] = '!';
            SDL_hid_send_feature_report(handle, buf, sizeof(buf));
            SDL_hid_close(handle);
        }
    }
    if (devs) SDL_hid_free_enumeration(devs);
}

void InputProcessor::SetMode(AppMode mode) {
    if (config.currentMode == mode) return;
    config.currentMode = mode;
    mouseAccumX_ = mouseAccumY_ = scrollAccumY_ = 0.0f;
    config.Save();

    if (config.currentMode == AppMode::Desktop) {
        if (vigemConnected_) {
            XUSB_REPORT emptyReport{};
            vigem_target_x360_update(vigemClient_, x360Target_, emptyReport);
        }
        if (config.soundFeedback) Beep(600, 80);
    } else {
        if (config.soundFeedback) Beep(950, 80);
    }
}

void InputProcessor::ToggleMode() {
    SetMode(config.currentMode == AppMode::Desktop ? AppMode::Game : AppMode::Desktop);
}

void InputProcessor::SendKeyCombo(WORD mod1, WORD mod2, WORD mainKey) {
    INPUT inputs[6] = {};
    int count = 0;
    auto pushKey = [&](WORD vk, DWORD flags) {
        if (vk == 0) return;
        inputs[count].type = INPUT_KEYBOARD;
        inputs[count].ki.wVk = vk;
        inputs[count].ki.dwFlags = flags;
        count++;
    };
    pushKey(mod1, 0);
    pushKey(mod2, 0);
    pushKey(mainKey, 0);
    pushKey(mainKey, KEYEVENTF_KEYUP);
    pushKey(mod2, KEYEVENTF_KEYUP);
    pushKey(mod1, KEYEVENTF_KEYUP);
    SendInput(count, inputs, sizeof(INPUT));
}

void InputProcessor::ExecuteChordAction(ChordAction action) {
    switch (action) {
        case ChordAction::None:
            break;
        case ChordAction::PowerOffController:
            PowerOffController();
            break;
        case ChordAction::ToggleProfile:
            ToggleMode();
            break;
        case ChordAction::OnScreenKeyboard:
            ShellExecuteW(nullptr, L"open", L"osk.exe", nullptr, nullptr, SW_SHOW);
            break;
        case ChordAction::Screenshot:
            SendKeyCombo(VK_LWIN, 0, VK_SNAPSHOT);
            if (config.soundFeedback) Beep(1100, 60);
            break;
        case ChordAction::VolumeUp:
            SendKeyCombo(0, 0, VK_VOLUME_UP);
            break;
        case ChordAction::VolumeDown:
            SendKeyCombo(0, 0, VK_VOLUME_DOWN);
            break;
        case ChordAction::AltTab:
            SendKeyCombo(VK_MENU, 0, VK_TAB);
            break;
        case ChordAction::TaskManager:
            SendKeyCombo(VK_CONTROL, VK_SHIFT, VK_ESCAPE);
            break;
    }
}

bool InputProcessor::HandleSteamChords(SDL_Gamepad* gamepad, float dt) {
    bool guide = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_GUIDE);
    auto now = std::chrono::steady_clock::now();

    if (guide && !prevGuidePressed_) {
        guidePressStart_ = now;
        chordUsedThisHold_ = false;
        prevChordAction_ = false;
    }

    if (guide) {
        ResetIdleTimer();

        float heldSec = std::chrono::duration<float>(now - guidePressStart_).count();
        if (heldSec >= 5.0f && !chordUsedThisHold_) {
            chordUsedThisHold_ = true;
            ExecuteChordAction(config.chordLongPress);
            prevGuidePressed_ = guide;
            return true;
        }

        bool btnY      = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_NORTH);
        bool btnX      = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_WEST);
        bool btnRB     = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
        bool btnLB     = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
        bool btnDUp    = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_UP);
        bool btnDDown  = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
        bool btnDRight = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);

        bool anyDiscrete = btnY || btnX || btnRB || btnLB || btnDUp || btnDDown || btnDRight;
        if (anyDiscrete && !prevChordAction_) {
            chordUsedThisHold_ = true;
            if (btnY)      ExecuteChordAction(config.chordSteamY);
            if (btnX)      ExecuteChordAction(config.chordSteamX);
            if (btnRB)     ExecuteChordAction(config.chordSteamRB);
            if (btnLB)     ExecuteChordAction(config.chordSteamLB);
            if (btnDUp)    ExecuteChordAction(config.chordSteamDUp);
            if (btnDDown)  ExecuteChordAction(config.chordSteamDDown);
            if (btnDRight) ExecuteChordAction(config.chordSteamDRight);
        }
        prevChordAction_ = anyDiscrete;

        // Временная мышь по правому трекпаду при зажатой кнопке Steam
        bool rightDown = false;
        float rx = 0.0f, ry = 0.0f, rp = 0.0f;
        if (SDL_GetGamepadTouchpadFinger(gamepad, 1, 0, &rightDown, &rx, &ry, &rp) && rightDown) {
            chordUsedThisHold_ = true;
            if (prevRightTouch_) {
                SendMouseMove((rx - prevRightX_) * config.trackpadMouseSens, (ry - prevRightY_) * config.trackpadMouseSens);
            }
            prevRightX_ = rx;
            prevRightY_ = ry;
            prevRightTouch_ = true;
        } else {
            prevRightTouch_ = false;
        }

        bool rtClick = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 16000;
        bool ltClick = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16000;
        if (rtClick || ltClick) chordUsedThisHold_ = true;
        SendMouseButton(MOUSEEVENTF_LEFTDOWN, MOUSEEVENTF_LEFTUP, rtClick, prevRightPadClick_);
        SendMouseButton(MOUSEEVENTF_RIGHTDOWN, MOUSEEVENTF_RIGHTUP, ltClick, prevLeftPadClick_);

        prevGuidePressed_ = guide;
        return true;
    }

    if (!guide && prevGuidePressed_ && !chordUsedThisHold_ && config.currentMode == AppMode::Game && vigemConnected_) {
        XUSB_REPORT rep{};
        rep.wButtons = XUSB_GAMEPAD_GUIDE;
        vigem_target_x360_update(vigemClient_, x360Target_, rep);
        Sleep(25);
        rep.wButtons = 0;
        vigem_target_x360_update(vigemClient_, x360Target_, rep);
    }

    prevGuidePressed_ = guide;
    return false;
}

bool InputProcessor::CheckGyroTrigger(SDL_Gamepad* gamepad, bool rightPadDown) const {
    switch (config.gyroActivation) {
        case GyroActivationMode::AlwaysOn:
            return true;

        case GyroActivationMode::RightTrackpadTouch:
            return rightPadDown;

        case GyroActivationMode::LeftBumperHold:
            return SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);

        case GyroActivationMode::LeftTriggerHold: {
            float lt = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) / 32767.0f;
            return lt > config.leftTriggerThreshold;
        }

        case GyroActivationMode::RightStickTouch: {
            SDL_Joystick* joy = SDL_GetGamepadJoystick(gamepad);
            if (!joy) return false;

            // Проверяем дополнительные датчики джойстика (индексы 16+),
            // исключая касания трекпадов и нажатия задних лепестков
            if (!leftPadTouched && !rightPadDown) {
                bool anyPaddle =
                    SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_PADDLE1) ||
                    SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_PADDLE1) ||
                    SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_PADDLE2) ||
                    SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_PADDLE2);

                if (!anyPaddle) {
                    int totalButtons = SDL_GetNumJoystickButtons(joy);
                    for (int i = 16; i < totalButtons; ++i) {
                        if (SDL_GetJoystickButton(joy, i)) {
                            return true;
                        }
                    }
                }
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
    currentGamepad_ = gamepad;
    activeRawButtons.clear();

    bool anyUserActivity = false;
    SDL_Joystick* joy = SDL_GetGamepadJoystick(gamepad);
    if (joy) {
        int numButtons = SDL_GetNumJoystickButtons(joy);
        for (int i = 0; i < numButtons; ++i) {
            if (SDL_GetJoystickButton(joy, i)) {
                activeRawButtons.push_back(i);
                anyUserActivity = true;
            }
        }
    }

    if (std::abs(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX)) > 6000 ||
        std::abs(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY)) > 6000 ||
        std::abs(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTX)) > 6000 ||
        std::abs(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTY)) > 6000 ||
        SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 4000 ||
        SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 4000) {
        anyUserActivity = true;
    }

    bool lTouch = false, rTouch = false;
    float dummy = 0.0f;
    SDL_GetGamepadTouchpadFinger(gamepad, 0, 0, &lTouch, &dummy, &dummy, &dummy);
    SDL_GetGamepadTouchpadFinger(gamepad, 1, 0, &rTouch, &dummy, &dummy, &dummy);
    if (lTouch || rTouch) anyUserActivity = true;

    if (anyUserActivity) {
        ResetIdleTimer();
    } else if (config.autoSleepMinutes > 0) {
        auto idleSec = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - lastActivityTime_).count();
        if (idleSec >= static_cast<long long>(config.autoSleepMinutes) * 60) {
            ResetIdleTimer();
            PowerOffController();
            return;
        }
    }

    if (config.enableSteamChords && HandleSteamChords(gamepad, dt)) {
        return;
    }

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

    float rtNorm = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.0f;
    float ltNorm = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) / 32767.0f;
    bool rClick = (rightDown && rp > 0.75f) || (rtNorm > config.rightTriggerThreshold);
    bool lClick = (leftDown && lp > 0.75f) || (ltNorm > config.leftTriggerThreshold);
    SendMouseButton(MOUSEEVENTF_LEFTDOWN, MOUSEEVENTF_LEFTUP, rClick, prevRightPadClick_);
    SendMouseButton(MOUSEEVENTF_RIGHTDOWN, MOUSEEVENTF_RIGHTUP, lClick, prevLeftPadClick_);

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

static void ApplyRadialDeadzone(float& x, float& y, float dz, float sens) {
    float nx = x / 32767.0f;
    float ny = y / 32767.0f;
    float mag = std::hypot(nx, ny);
    if (mag < dz) {
        x = 0.0f;
        y = 0.0f;
    } else {
        float rescaled = std::min(1.0f, ((mag - dz) / (1.0f - dz)) * sens);
        x = (nx / mag) * rescaled * 32767.0f;
        y = (ny / mag) * rescaled * 32767.0f;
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

    bool leftDown = false;
    float lx = 0.0f, ly = 0.0f, lp = 0.0f;
    if (SDL_GetGamepadTouchpadFinger(gamepad, 0, 0, &leftDown, &lx, &ly, &lp) && leftDown) {
        float nx = (lx - 0.5f) * 2.0f;
        float ny = (ly - 0.5f) * 2.0f;
        float dz = config.leftPadDpadDeadzone;

        if (ny < -dz) report.wButtons |= XUSB_GAMEPAD_DPAD_UP;
        if (ny >  dz) report.wButtons |= XUSB_GAMEPAD_DPAD_DOWN;
        if (nx < -dz) report.wButtons |= XUSB_GAMEPAD_DPAD_LEFT;
        if (nx >  dz) report.wButtons |= XUSB_GAMEPAD_DPAD_RIGHT;
    }
    leftPadTouched = leftDown;

    auto processTrigger = [&](SDL_GamepadAxis axis, float threshold) -> BYTE {
        float val = SDL_GetGamepadAxis(gamepad, axis) / 32767.0f;
        if (val < threshold) return 0;
        if (config.hairTriggerMode) return 255;
        float norm = (val - threshold) / std::max(0.01f, 1.0f - threshold);
        return static_cast<BYTE>(std::clamp(norm * 255.0f, 0.0f, 255.0f));
    };
    report.bLeftTrigger  = processTrigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER, config.leftTriggerThreshold);
    report.bRightTrigger = processTrigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, config.rightTriggerThreshold);

    float lxIn = static_cast<float>(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX));
    float lyIn = static_cast<float>(-SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY));
    ApplyRadialDeadzone(lxIn, lyIn, config.leftStickDeadzone, config.stickSensitivity);
    report.sThumbLX = static_cast<SHORT>(std::clamp(lxIn, -32768.0f, 32767.0f));
    report.sThumbLY = static_cast<SHORT>(std::clamp(lyIn, -32768.0f, 32767.0f));

    float rxOut = static_cast<float>(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTX));
    float ryOut = static_cast<float>(-SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTY));
    ApplyRadialDeadzone(rxOut, ryOut, config.rightStickDeadzone, config.stickSensitivity);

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
