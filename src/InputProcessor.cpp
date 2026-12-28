#include "InputProcessor.h"
#include "ValveHid.h"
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
    if (!vigemClient_) { driverStatus_ = DriverStatus::ErrorAlloc; return false; }

    if (!VIGEM_SUCCESS(vigem_connect(vigemClient_))) {
        driverStatus_ = DriverStatus::NotFound; vigemConnected_ = false; return false;
    }

    x360Target_ = vigem_target_x360_alloc();
    if (!VIGEM_SUCCESS(vigem_target_add(vigemClient_, x360Target_))) {
        driverStatus_ = DriverStatus::ErrorXbox; vigemConnected_ = false; return false;
    }

    vigem_target_x360_register_notification(vigemClient_, x360Target_, &InputProcessor::OnX360Notification, this);
    vigemConnected_ = true;
    driverStatus_ = DriverStatus::Ready;
    return true;
}

void InputProcessor::EnableValveFullMode() {
    if (ValveHid::EnableFullMode(currentGamepad_) > 0) {
        valveFullModeConfirmed_ = true;
        if (currentGamepad_) {
            SDL_SetGamepadSensorEnabled(currentGamepad_, SDL_SENSOR_GYRO, true);
            ValveHid::LogDebug("Gyro sensor enabled AFTER radio wake-up!");
        }
    }
}

void InputProcessor::ResetValveFullModeState() {
    valveFullModeConfirmed_ = false;
    valveRetryTimer_ = 0.0f;
}

void InputProcessor::PowerOffController() {
    if (config.soundFeedback) {
        ValveHid::PlayControllerTone(currentGamepad_, 784, 70);
        Sleep(75);
        ValveHid::PlayControllerTone(currentGamepad_, 523, 120);
    }
    ValveHid::PowerOffController(currentGamepad_);
}

void InputProcessor::ResetIdleTimer() { lastActivityTime_ = std::chrono::steady_clock::now(); }

void InputProcessor::SetMode(AppMode mode, bool silent) {
    if (config.currentMode == mode) return;
    ValveHid::LogDebug(std::string("SetMode() -> ") + (mode == AppMode::Game ? "GAME" : "DESKTOP") + (silent ? " (silent)" : ""));
    config.currentMode = mode;
    mouseAccumX_ = mouseAccumY_ = scrollAccumY_ = 0.0f;
    config.Save();

    if (currentGamepad_) {
        if (mode == AppMode::Game) {
            EnableValveFullMode();
        }
        SDL_SetGamepadSensorEnabled(currentGamepad_, SDL_SENSOR_GYRO, false);
        SDL_SetGamepadSensorEnabled(currentGamepad_, SDL_SENSOR_GYRO, true);
    }

    if (!silent) {
        if (config.soundFeedback) {
            if (config.currentMode == AppMode::Desktop) {
                ValveHid::PlayControllerTone(currentGamepad_, 220, 85, 3500);
                Sleep(90);
                ValveHid::PlayControllerTone(currentGamepad_, 165, 110, 3500);
            } else {
                ValveHid::PlayControllerTone(currentGamepad_, 165, 85, 3500);
                Sleep(90);
                ValveHid::PlayControllerTone(currentGamepad_, 247, 110, 3500);
            }
        } else if (config.enableTrackpadHaptics) {
            ValveHid::TriggerHaptic(currentGamepad_, 0, 500, 1200, 2);
            ValveHid::TriggerHaptic(currentGamepad_, 1, 500, 1200, 2);
        }
    }

    if (config.currentMode == AppMode::Desktop && vigemConnected_) {
        XUSB_REPORT emptyReport{};
        vigem_target_x360_update(vigemClient_, x360Target_, emptyReport);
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
        case ChordAction::None: break;
        case ChordAction::PowerOffController: PowerOffController(); break;
        case ChordAction::ToggleProfile: ToggleMode(); break;
        case ChordAction::OnScreenKeyboard:
            ShellExecuteW(nullptr, L"open", L"osk.exe", nullptr, nullptr, SW_SHOW);
            break;
        case ChordAction::Screenshot:
            SendKeyCombo(VK_LWIN, 0, VK_SNAPSHOT);
            if (config.soundFeedback) Beep(1100, 60);
            break;
        case ChordAction::AltTab: SendKeyCombo(VK_MENU, 0, VK_TAB); break;
        case ChordAction::TaskManager: SendKeyCombo(VK_CONTROL, VK_SHIFT, VK_ESCAPE); break;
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
            prevGuidePressed_ = guide;
            return true;
        }

        uint32_t rawBtns = 0;
        bool btnY      = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_NORTH)          || ((rawBtns & TritonProtocol::LBUTTON_Y) != 0);
        bool btnB      = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_EAST)           || ((rawBtns & TritonProtocol::LBUTTON_B) != 0);
        bool btnX      = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_WEST)           || ((rawBtns & TritonProtocol::LBUTTON_X) != 0);
        bool btnRB     = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) || ((rawBtns & TritonProtocol::LBUTTON_R) != 0);
        bool btnLB     = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)  || ((rawBtns & TritonProtocol::LBUTTON_L) != 0);
        bool anyDiscrete = btnY || btnB || btnX || btnRB || btnLB;
        
        if (anyDiscrete && !prevChordAction_) {
            chordUsedThisHold_ = true;
            if (btnY)      ExecuteChordAction(config.chordSteamY);
            if (btnB)      ExecuteChordAction(config.chordSteamB);
            if (btnX)      ExecuteChordAction(config.chordSteamX);
            if (btnRB)     ExecuteChordAction(config.chordSteamRB);
            if (btnLB)     ExecuteChordAction(config.chordSteamLB);
        }
        prevChordAction_ = anyDiscrete;

        if (telemetry.rightPadTouch) {
            chordUsedThisHold_ = true;
            if (prevRightTouch_) {
                SendMouseMove((telemetry.rightPadX - prevRightX_) * config.desktop.rightPadSens,
                              (telemetry.rightPadY - prevRightY_) * config.desktop.rightPadSens);
            }
            prevRightX_ = telemetry.rightPadX;
            prevRightY_ = telemetry.rightPadY;
            prevRightTouch_ = true;
        } else {
            prevRightTouch_ = false;
        }

        bool rtClick = telemetry.rightTrigger > 0.5f;
        bool ltClick = telemetry.leftTrigger > 0.5f;
        if (rtClick || ltClick) chordUsedThisHold_ = true;
        SendMouseButton(MOUSEEVENTF_LEFTDOWN, MOUSEEVENTF_LEFTUP, rtClick, prevRightPadClick_);
        SendMouseButton(MOUSEEVENTF_RIGHTDOWN, MOUSEEVENTF_RIGHTUP, ltClick, prevLeftPadClick_);

        prevGuidePressed_ = guide;
        return true;
    }

   // Короткое одиночное нажатие кнопки Steam (без аккордов) -> открыть/свернуть окно настроек поверх игры
    if (!guide && prevGuidePressed_ && !chordUsedThisHold_) {
        toggleOverlayRequested = true;
    }

    prevGuidePressed_ = guide;
    return false;
}

bool InputProcessor::CheckGyroTrigger(SDL_Gamepad* gamepad, bool rightPadDown) const {
    const auto& prof = config.ActiveProfile();
    switch (prof.gyroActivation) {
        case GyroActivationMode::AlwaysOn:
            return true;
        case GyroActivationMode::RightTrackpadTouch:
            return rightPadDown;
        case GyroActivationMode::LeftBumperHold:
            return SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
        case GyroActivationMode::LeftTriggerHold:
            return telemetry.leftTrigger > prof.leftTriggerThreshold;
        case GyroActivationMode::RightStickTouch:
            return telemetry.rightStickTouch;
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
    
    if (!valveFullModeConfirmed_) {
            valveRetryTimer_ += dt;
            if (valveRetryTimer_ >= 0.5f) {
                valveRetryTimer_ = 0.0f;
                EnableValveFullMode();
            }
    }
    
    telemetry.leftStickX  = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX) / 32767.0f;
    telemetry.leftStickY  = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY) / 32767.0f;
    telemetry.rightStickX = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTX) / 32767.0f;
    telemetry.rightStickY = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTY) / 32767.0f;
    telemetry.leftTrigger  = std::max(0.0f, SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) / 32767.0f);
    telemetry.rightTrigger = std::max(0.0f, SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.0f);

    float lp = 0.0f, rp = 0.0f;
    SDL_GetGamepadTouchpadFinger(gamepad, 0, 0, &telemetry.leftPadTouch, &telemetry.leftPadX, &telemetry.leftPadY, &lp);
    SDL_GetGamepadTouchpadFinger(gamepad, 1, 0, &telemetry.rightPadTouch, &telemetry.rightPadX, &telemetry.rightPadY, &rp);

    // Ёмкостные датчики стиков напрямую из официального API SDL3 (CapSense)
    telemetry.leftStickTouch  = SDL_GetGamepadCapSense(gamepad, SDL_GAMEPAD_CAPSENSE_LEFT_STICK);
    telemetry.rightStickTouch = SDL_GetGamepadCapSense(gamepad, SDL_GAMEPAD_CAPSENSE_RIGHT_STICK);

    float gyro[3] = {0.0f, 0.0f, 0.0f};
    if (SDL_GetGamepadSensorData(gamepad, SDL_SENSOR_GYRO, gyro, 3)) {
        telemetry.gyroPitch = gyro[0];
        telemetry.gyroYaw   = gyro[1];
        telemetry.gyroRoll  = gyro[2];
    }

    bool anyUserActivity = telemetry.leftPadTouch || telemetry.rightPadTouch ||
                           telemetry.leftStickTouch || telemetry.rightStickTouch ||
                           telemetry.leftTrigger > 0.1f || telemetry.rightTrigger > 0.1f ||
                           std::hypot(telemetry.leftStickX, telemetry.leftStickY) > 0.15f ||
                           std::hypot(telemetry.rightStickX, telemetry.rightStickY) > 0.15f;

    for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT; ++b) {
        if (SDL_GetGamepadButton(gamepad, static_cast<SDL_GamepadButton>(b))) {
            anyUserActivity = true;
            break;
        }
    }

    telemetry.gyroActive = CheckGyroTrigger(gamepad, telemetry.rightPadTouch);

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
    const auto& prof = config.desktop;

    // Левый трекпад -> Колесо прокрутки + тактильный отклик через SDL_RumbleGamepad
    if (telemetry.leftPadTouch) {
        if (prevLeftTouch_) {
            float deltaY = prevLeftY_ - telemetry.leftPadY;
            if (std::abs(deltaY) > 0.0015f) {
                SendMouseWheel(deltaY * prof.leftPadSens);
                hapticAccumLeft_ += std::abs(deltaY);
                if (config.enableTrackpadHaptics && hapticAccumLeft_ >= 0.045f) {
                    hapticAccumLeft_ = 0.0f;
                    SDL_RumbleGamepad(gamepad, 0, 16000, 14);
                }
            }
        } else {
            hapticAccumLeft_ = 0.0f;
        }
        prevLeftX_ = telemetry.leftPadX;
        prevLeftY_ = telemetry.leftPadY;
        prevLeftTouch_ = true;
    } else {
        prevLeftTouch_ = false;
    }

    // Правый трекпад -> Указатель мыши со сглаживанием от дрожания + тактильный отклик
    if (telemetry.rightPadTouch) {
        if (prevRightTouch_) {
            smoothRightX_ = smoothRightX_ * 0.45f + telemetry.rightPadX * 0.55f;
            smoothRightY_ = smoothRightY_ * 0.45f + telemetry.rightPadY * 0.55f;

            float rawDx = smoothRightX_ - prevRightX_;
            float rawDy = smoothRightY_ - prevRightY_;
            float dist = std::hypot(rawDx, rawDy);

            if (dist > 0.0012f) {
                SendMouseMove(rawDx * prof.rightPadSens, rawDy * prof.rightPadSens);
                hapticAccumRight_ += dist;
                if (config.enableTrackpadHaptics && hapticAccumRight_ >= 0.035f) {
                    hapticAccumRight_ = 0.0f;
                    SDL_RumbleGamepad(gamepad, 0, 14000, 12);
                }
            }
            prevRightX_ = smoothRightX_;
            prevRightY_ = smoothRightY_;
        } else {
            smoothRightX_ = prevRightX_ = telemetry.rightPadX;
            smoothRightY_ = prevRightY_ = telemetry.rightPadY;
            hapticAccumRight_ = 0.0f;
        }
        prevRightTouch_ = true;
    } else {
        prevRightTouch_ = false;
    }

    float lp = 0.0f, rp = 0.0f, dummy = 0.0f;
    bool lDown = false, rDown = false;
    SDL_GetGamepadTouchpadFinger(gamepad, 0, 0, &lDown, &dummy, &dummy, &lp);
    SDL_GetGamepadTouchpadFinger(gamepad, 1, 0, &rDown, &dummy, &dummy, &rp);

    bool rClick = (rDown && rp > 0.75f) || (telemetry.rightTrigger > prof.rightTriggerThreshold);
    bool lClick = (lDown && lp > 0.75f) || (telemetry.leftTrigger > prof.leftTriggerThreshold);
    SendMouseButton(MOUSEEVENTF_LEFTDOWN, MOUSEEVENTF_LEFTUP, rClick, prevRightPadClick_);
    SendMouseButton(MOUSEEVENTF_RIGHTDOWN, MOUSEEVENTF_RIGHTUP, lClick, prevLeftPadClick_);

    if (telemetry.gyroActive) {
        float dx = -telemetry.gyroYaw * prof.gyroSens;
        float dy = -telemetry.gyroPitch * prof.gyroSens * (prof.invertGyroY ? -1.0f : 1.0f);
        SendMouseMove(dx, dy);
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
    const auto& prof = config.game;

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

    uint8_t curDpadMask = 0;
    if (!prof.disableLeftPadInGame && telemetry.leftPadTouch) {
        float nx = (telemetry.leftPadX - 0.5f) * 2.0f;
        float ny = (telemetry.leftPadY - 0.5f) * 2.0f;
        float dz = prof.leftPadDeadzone;
        if (ny < -dz) { report.wButtons |= XUSB_GAMEPAD_DPAD_UP;    curDpadMask |= 0x01; }
        if (ny >  dz) { report.wButtons |= XUSB_GAMEPAD_DPAD_DOWN;  curDpadMask |= 0x02; }
        if (nx < -dz) { report.wButtons |= XUSB_GAMEPAD_DPAD_LEFT;  curDpadMask |= 0x04; }
        if (nx >  dz) { report.wButtons |= XUSB_GAMEPAD_DPAD_RIGHT; curDpadMask |= 0x08; }
    }

    // Тактильный щелчок только при входе в краевую зону D-Pad или смене направления
    if (curDpadMask != 0 && curDpadMask != prevLeftDpadMask_ && config.enableTrackpadHaptics) {
        ValveHid::TriggerHaptic(gamepad, 1, 0, 900, 2); // Двойной тактильный щелчок левого трекпада
    }
    prevLeftDpadMask_ = curDpadMask;

    auto processTrigger = [&](float val, float threshold) -> BYTE {
        if (val < threshold) return 0;
        if (prof.hairTriggerMode) return 255;
        float norm = (val - threshold) / std::max(0.01f, 1.0f - threshold);
        return static_cast<BYTE>(std::clamp(norm * 255.0f, 0.0f, 255.0f));
    };
    report.bLeftTrigger  = processTrigger(telemetry.leftTrigger, prof.leftTriggerThreshold);
    report.bRightTrigger = processTrigger(telemetry.rightTrigger, prof.rightTriggerThreshold);

    float lxIn = telemetry.leftStickX * 32767.0f;
    float lyIn = -telemetry.leftStickY * 32767.0f;
    ApplyRadialDeadzone(lxIn, lyIn, prof.leftStickDeadzone, prof.stickSensitivity);
    report.sThumbLX = static_cast<SHORT>(std::clamp(lxIn, -32768.0f, 32767.0f));
    report.sThumbLY = static_cast<SHORT>(std::clamp(lyIn, -32768.0f, 32767.0f));

    float rxOut = telemetry.rightStickX * 32767.0f;
    float ryOut = -telemetry.rightStickY * 32767.0f;
    ApplyRadialDeadzone(rxOut, ryOut, prof.rightStickDeadzone, prof.stickSensitivity);

    // Правый трекпад в Игровом режиме -> Правый стик Xbox 360 (Joystick Mouse с анти-мёртвой зоной)
    if (telemetry.rightPadTouch) {
        if (prevRightTouch_ && dt > 0.0001f) {
            smoothRightX_ = smoothRightX_ * 0.45f + telemetry.rightPadX * 0.55f;
            smoothRightY_ = smoothRightY_ * 0.45f + telemetry.rightPadY * 0.55f;

            float rawDx = smoothRightX_ - prevRightX_;
            float rawDy = prevRightY_ - smoothRightY_; // Инверсия Y для стика (вверх = +)
            float dist = std::hypot(rawDx, rawDy);

            if (dist > 0.0012f) {
                float vx = rawDx / dt;
                float vy = rawDy / dt;
                // Масштабируем скорость пальца (prof.rightPadSens по умолчанию 1600) в отклонение стика
                float padStickX = vx * (prof.rightPadSens * 14.0f);
                float padStickY = vy * (prof.rightPadSens * 14.0f);
                float padMag = std::hypot(padStickX, padStickY);
                if (padMag > 50.0f) {
                    float antiDeadzone = 7200.0f; // Преодолеваем мёртвую зону камеры в игре
                    float scale = (padMag + antiDeadzone) / padMag;
                    rxOut += padStickX * scale;
                    ryOut += padStickY * scale;
                }

                hapticAccumRight_ += dist;
                if (config.enableTrackpadHaptics && hapticAccumRight_ >= 0.065f) {
                    hapticAccumRight_ = 0.0f;
                    ValveHid::TriggerHaptic(gamepad, 0, 0, 450, 1);
                }
            }
            prevRightX_ = smoothRightX_;
            prevRightY_ = smoothRightY_;
        } else {
            smoothRightX_ = prevRightX_ = telemetry.rightPadX;
            smoothRightY_ = prevRightY_ = telemetry.rightPadY;
            hapticAccumRight_ = 0.0f;
        }
        prevRightTouch_ = true;
    } else {
        prevRightTouch_ = false;
    }

    // Гироскоп в Игровом режиме -> Правый стик Xbox 360 (проходит через ViGEmBus даже в играх с Raw Input / античитом!)
    if (telemetry.gyroActive) {
        float gx = -telemetry.gyroYaw * (prof.gyroSens * 1200.0f);
        float gy =  telemetry.gyroPitch * (prof.gyroSens * 1200.0f) * (prof.invertGyroY ? -1.0f : 1.0f);
        float mag = std::hypot(gx, gy);
        if (mag > 45.0f) {
            // Преодолеваем стандартную мёртвую зону правого стика в играх (~23% от 32767 = 7500)
            float antiDeadzone = 7500.0f;
            float scale = (mag + antiDeadzone) / mag;
            rxOut += gx * scale;
            ryOut += gy * scale;
        }
    }

    report.sThumbRX = static_cast<SHORT>(std::clamp(rxOut, -32768.0f, 32767.0f));
    report.sThumbRY = static_cast<SHORT>(std::clamp(ryOut, -32768.0f, 32767.0f));

    telemetry.outXboxLX = report.sThumbLX;
    telemetry.outXboxLY = report.sThumbLY;
    telemetry.outXboxRX = report.sThumbRX;
    telemetry.outXboxRY = report.sThumbRY;
    
    static bool loggedFirstGyroOut = false;
    if (telemetry.gyroActive && (std::abs(report.sThumbRX) > 100 || std::abs(report.sThumbRY) > 100) && !loggedFirstGyroOut) {
        loggedFirstGyroOut = true;
        ValveHid::LogDebug("FIRST GAME GYRO OUT -> RX=" + std::to_string(report.sThumbRX) +
                           " RY=" + std::to_string(report.sThumbRY) +
                           " vigem=" + std::to_string(vigemConnected_ ? 1 : 0));
    }
    
    vigem_target_x360_update(vigemClient_, x360Target_, report);
}
