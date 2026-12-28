#include "InputProcessor.h"
#include "ValveHid.h"
#include <shellapi.h>
#include <cmath>
#include <algorithm>

InputProcessor::InputProcessor() {
    lastActivityTime_ = std::chrono::steady_clock::now();
}

InputProcessor::~InputProcessor() {
    ShutdownViGEm();
}

bool InputProcessor::InitViGEm() {
    if (vigemConnected_) return true;

    vigemClient_ = vigem_alloc();
    if (!vigemClient_) {
        vigemErrorCode_ = 1;
        return false;
    }

    if (!VIGEM_SUCCESS(vigem_connect(vigemClient_))) {
        vigem_free(vigemClient_);
        vigemClient_ = nullptr;
        vigemErrorCode_ = 2;
        return false;
    }

    x360Target_ = vigem_target_x360_alloc();
    if (!VIGEM_SUCCESS(vigem_target_add(vigemClient_, x360Target_))) {
        vigem_target_free(x360Target_);
        vigem_disconnect(vigemClient_);
        vigem_free(vigemClient_);
        x360Target_ = nullptr;
        vigemClient_ = nullptr;
        vigemErrorCode_ = 3;
        return false;
    }

    vigem_target_x360_register_notification(vigemClient_, x360Target_, &ViGEmNotificationCallback, this);
    vigemConnected_ = true;
    vigemErrorCode_ = 0;
    return true;
}

void InputProcessor::ShutdownViGEm() {
    if (vigemClient_) {
        if (x360Target_) {
            vigem_target_x360_unregister_notification(x360Target_);
            vigem_target_remove(vigemClient_, x360Target_);
            vigem_target_free(x360Target_);
            x360Target_ = nullptr;
        }
        vigem_disconnect(vigemClient_);
        vigem_free(vigemClient_);
        vigemClient_ = nullptr;
    }
    vigemConnected_ = false;
}

void InputProcessor::EnableValveFullMode(bool resetConfirmation) {
    if (resetConfirmation) {
        valveFullModeConfirmed_ = false;
        valveRetryTimer_ = 0.0f;
    }
    bool wasConfirmed = valveFullModeConfirmed_;
    if (ValveHid::EnableFullMode(currentGamepad_)) {
        valveFullModeConfirmed_ = true;
        if (currentGamepad_) {
            SDL_SetGamepadSensorEnabled(currentGamepad_, SDL_SENSOR_GYRO, true);
        }
        if (!wasConfirmed) {
            PlayStartupChime();
        }
    }
}

void InputProcessor::PlayStartupChime() {
    chimeQueue_.clear();
    chimeWaitTimer_ = 0.0f;

    switch (config.startupChime) {
        case StartupChimeType::None:
            break;
        case StartupChimeType::SteamClassic:
            chimeQueue_ = {
                { 523, 110, 0.14f }, // C5
                { 784, 110, 0.14f }, // G5
                { 1046, 200, 0.22f } // C6
            };
            break;
        case StartupChimeType::ValveSoft:
            chimeQueue_ = {
                { 147, 260, 0.30f }, // D3
                { 110, 420, 0.45f }  // A2
            };
            break;
        case StartupChimeType::MarioCoin:
            chimeQueue_ = {
                { 659, 95, 0.13f },  // E5
                { 659, 95, 0.21f },  // E5
                { 659, 95, 0.21f },  // E5
                { 523, 95, 0.13f },  // C5
                { 659, 110, 0.22f }, // E5
                { 784, 180, 0.20f }  // G5
            };
            break;
        case StartupChimeType::SilentHill1Radio:
            // Характерный пульсирующий низкий рокот карманного радио из Silent Hill 1
            chimeQueue_ = {
                { 110, 90,  0.11f },
                { 104, 110, 0.14f },
                { 116, 80,  0.10f },
                { 98,  140, 0.18f },
                { 110, 90,  0.11f },
                { 92,  180, 0.20f }
            };
            break;
        case StartupChimeType::HalfLifeHEV:
            chimeQueue_ = {
                { 349, 100, 0.13f }, // F4
                { 440, 100, 0.13f }, // A4
                { 523, 100, 0.13f }, // C5
                { 698, 210, 0.23f }  // F5
            };
            break;
        case StartupChimeType::ZeldaSecret:
            chimeQueue_ = {
                { 784, 90, 0.11f },  // G5
                { 740, 90, 0.11f },  // F#5
                { 622, 90, 0.11f },  // D#5
                { 440, 90, 0.11f },  // A4
                { 415, 90, 0.11f },  // G#4
                { 659, 90, 0.11f },  // E5
                { 831, 90, 0.11f },  // G#5
                { 1046, 220, 0.24f } // C6
            };
            break;
        case StartupChimeType::PortalChime:
            chimeQueue_ = {
                { 587, 130, 0.16f }, // D5
                { 659, 130, 0.16f }, // E5
                { 440, 240, 0.26f }  // A4
            };
            break;
    }
}

void InputProcessor::PowerOffController() {
    if (config.soundFeedback) {
        ValveHid::PlayControllerTone(currentGamepad_, 247, 85);
        Sleep(90);
        ValveHid::PlayControllerTone(currentGamepad_, 165, 110);
    }
    ValveHid::PowerOffController(currentGamepad_);
}

void InputProcessor::SetMode(AppMode mode, bool silent) {
    if (config.currentMode == mode) return;
    config.currentMode = mode;
    mouseAccumX_ = mouseAccumY_ = scrollAccumY_ = 0.0f;
    config.Save();

    if (currentGamepad_ && mode == AppMode::Game) {
         EnableValveFullMode(true);
    }

    if (!silent) {
        showModeOsdRequested = true;
        if (config.enableTrackpadHaptics) {
            ValveHid::TriggerHaptic(currentGamepad_, 0, 260, 2);
            ValveHid::TriggerHaptic(currentGamepad_, 1, 260, 2);
        }
    }

    if (config.currentMode == AppMode::Desktop && vigemConnected_) {
        XUSB_REPORT emptyReport{};
        vigem_target_x360_update(vigemClient_, x360Target_, emptyReport);
    }
}

void InputProcessor::ToggleMode() {
    SetMode(config.currentMode == AppMode::Desktop ? AppMode::Game : AppMode::Desktop, false);
}

void CALLBACK InputProcessor::ViGEmNotificationCallback(
    PVIGEM_CLIENT, PVIGEM_TARGET,
    UCHAR LargeMotor, UCHAR SmallMotor, UCHAR, LPVOID UserData) {
    auto* self = static_cast<InputProcessor*>(UserData);
    if (!self || !self->currentGamepad_ || !self->config.enableRumble) return;

    float scale = std::clamp(self->config.rumbleStrength, 0.0f, 1.0f);
    Uint16 lowFreq  = static_cast<Uint16>((LargeMotor / 255.0f) * 65535.0f * scale);
    Uint16 highFreq = static_cast<Uint16>((SmallMotor / 255.0f) * 65535.0f * scale);
    SDL_RumbleGamepad(self->currentGamepad_, lowFreq, highFreq, 150);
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
            OpenOnScreenKeyboard();
            break;
        case ChordAction::Screenshot:
            TakeSystemScreenshot();
            break;
        case ChordAction::AltTab:
            SendKeyCombo(VK_MENU, 0, VK_TAB);
            break;
        case ChordAction::TaskManager:
            SendKeyCombo(VK_CONTROL, VK_SHIFT, VK_ESCAPE);
            break;
        case ChordAction::RestartUsbDongle:
            ValveHid::RestartValveUsbTree();
            break;
    }
}

void InputProcessor::HandleSteamChords(SDL_Gamepad* gamepad, float dt) {
    (void)dt;
    bool guidePressed = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_GUIDE);
    SDL_Joystick* joy = SDL_GetGamepadJoystick(gamepad);
    bool qamPressed = joy ? SDL_GetJoystickButton(joy, 11) : false;

    if (qamPressed && !prevQamBtn_) {
        ToggleMode();
    }
    prevQamBtn_ = qamPressed;

    if (guidePressed) {
        if (!prevGuideBtn_) {
            chordExecuted_ = false;
            for (bool& m : prevChordMask_) m = false;
        }

        if (config.enableSteamChords) {
            bool btnY  = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_NORTH);
            bool btnB  = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_EAST);
            bool btnX  = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_WEST);
            bool btnRB = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
            bool btnLB = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);

            struct ChordItem { bool pressed; ChordAction act; };
            ChordItem items[5] = {
                { btnY,  config.chordSteamY  },
                { btnB,  config.chordSteamB  },
                { btnX,  config.chordSteamX  },
                { btnRB, config.chordSteamRB },
                { btnLB, config.chordSteamLB }
            };

            for (int i = 0; i < 5; ++i) {
                if (items[i].pressed && !prevChordMask_[i]) {
                    chordExecuted_ = true;
                    ExecuteChordAction(items[i].act);
                }
                prevChordMask_[i] = items[i].pressed;
            }
        }
    } else if (prevGuideBtn_) {
        if (!chordExecuted_) {
            toggleOverlayRequested = true;
        }
    }

    prevGuideBtn_ = guidePressed;
}

void InputProcessor::ProcessFrame(SDL_Gamepad* gamepad, float dt) {
    currentGamepad_ = gamepad;
    
    if (!chimeQueue_.empty()) {
        if (chimeWaitTimer_ > 0.0f) {
            chimeWaitTimer_ -= dt;
        } else {
            ChimeNote note = chimeQueue_.front();
            chimeQueue_.erase(chimeQueue_.begin());
            ValveHid::PlayControllerTone(gamepad, note.freqHz, note.durationMs);
            chimeWaitTimer_ = note.pauseAfterSec;
        }
    }
    
    if (!valveFullModeConfirmed_) {
        valveRetryTimer_ += dt;
        if (valveRetryTimer_ >= 0.4f) {
            valveRetryTimer_ = 0.0f;
            EnableValveFullMode(false);
        }
    }

    telemetry.leftStickX   = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX) / 32767.0f;
    telemetry.leftStickY   = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY) / 32767.0f;
    telemetry.rightStickX  = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTX) / 32767.0f;
    telemetry.rightStickY  = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTY) / 32767.0f;
    telemetry.leftTrigger  = std::max(0.0f, SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) / 32767.0f);
    telemetry.rightTrigger = std::max(0.0f, SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.0f);

    const auto& activeProf = config.ActiveProfile();
    bool leftActuated  = (telemetry.leftTrigger >= activeProf.leftTriggerThreshold);
    bool rightActuated = (telemetry.rightTrigger >= activeProf.rightTriggerThreshold);

    if (activeProf.triggerHaptics && config.enableTrackpadHaptics) {
        if (leftActuated && !prevLeftTrigActuated_) {
            ValveHid::TriggerHaptic(gamepad, 1, 240, 1); // Левый привод
        }
        if (rightActuated && !prevRightTrigActuated_) {
            ValveHid::TriggerHaptic(gamepad, 0, 240, 1); // Правый привод
        }
    }
    prevLeftTrigActuated_  = leftActuated;
    prevRightTrigActuated_ = rightActuated;

    float lp = 0.0f, rp = 0.0f;
    SDL_GetGamepadTouchpadFinger(gamepad, 0, 0, &telemetry.leftPadTouch, &telemetry.leftPadX, &telemetry.leftPadY, &lp);
    SDL_GetGamepadTouchpadFinger(gamepad, 1, 0, &telemetry.rightPadTouch, &telemetry.rightPadX, &telemetry.rightPadY, &rp);

    telemetry.leftStickTouch = false;
    telemetry.rightStickTouch = false;
    ValveHid::PollStickCapacitiveTouch(telemetry.leftStickTouch, telemetry.rightStickTouch);

    float gyro[3] = { 0.0f, 0.0f, 0.0f };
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

    auto now = std::chrono::steady_clock::now();
    if (anyUserActivity) {
        lastActivityTime_ = now;
    } else if (config.autoSleepMinutes > 0) {
        auto idleSec = std::chrono::duration_cast<std::chrono::seconds>(now - lastActivityTime_).count();
        if (idleSec >= config.autoSleepMinutes * 60) {
            lastActivityTime_ = now;
            PowerOffController();
            return;
        }
    }

    HandleSteamChords(gamepad, dt);

        const auto& prof = config.ActiveProfile();
    switch (prof.gyroActivation) {
        case GyroActivationMode::RightStickTouch:
            telemetry.gyroActive = telemetry.rightStickTouch;
            break;
        case GyroActivationMode::RightTrackpadTouch:
            telemetry.gyroActive = telemetry.rightPadTouch;
            break;
        case GyroActivationMode::LeftBumperHold:
            telemetry.gyroActive = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
            break;
        case GyroActivationMode::LeftTriggerHold:
            telemetry.gyroActive = (telemetry.leftTrigger >= prof.leftTriggerThreshold);
            break;
        case GyroActivationMode::AlwaysOn:
            telemetry.gyroActive = true;
            break;
    }

    if (config.currentMode == AppMode::Desktop) {
        UpdateDesktopMode(gamepad, dt);
    } else {
        UpdateGameMode(gamepad, dt);
    }
    UpdateBackPaddles(gamepad, config.ActiveProfile());
}

void InputProcessor::UpdateDesktopMode(SDL_Gamepad* gamepad, float dt) {
    const auto& prof = config.desktop;

    if (telemetry.rightPadTouch) {
        if (prevRightTouch_) {
            smoothRightX_ = smoothRightX_ * 0.45f + telemetry.rightPadX * 0.55f;
            smoothRightY_ = smoothRightY_ * 0.45f + telemetry.rightPadY * 0.55f;

            float dx = (smoothRightX_ - prevRightX_) * prof.rightPadSens;
            float dy = (smoothRightY_ - prevRightY_) * prof.rightPadSens;
            float dist = std::hypot(smoothRightX_ - prevRightX_, smoothRightY_ - prevRightY_);

            if (dist > 0.0012f) {
                SendMouseMove(dx, dy);
                hapticAccumRight_ += dist;
                if (config.enableTrackpadHaptics && hapticAccumRight_ >= 0.032f) {
                    hapticAccumRight_ = 0.0f;
                    ValveHid::TriggerHaptic(gamepad, 0, 180, 1);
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

    if (telemetry.leftPadTouch) {
        if (prevLeftTouch_) {
            float dy = (telemetry.leftPadY - prevLeftY_) * prof.leftPadSens;
            scrollAccumY_ -= dy;
            if (std::abs(scrollAccumY_) >= 15.0f) {
                int steps = static_cast<int>(scrollAccumY_ / 15.0f);
                SendMouseWheel(steps * 40);
                scrollAccumY_ -= steps * 15.0f;
                if (config.enableTrackpadHaptics) {
                    ValveHid::TriggerHaptic(gamepad, 1, 200, 1);
                }
            }
        }
        prevLeftY_ = telemetry.leftPadY;
        prevLeftTouch_ = true;
    } else {
        prevLeftTouch_ = false;
        scrollAccumY_ = 0.0f;
    }

    float lx = (std::abs(telemetry.leftStickX) > prof.leftStickDeadzone) ? telemetry.leftStickX : 0.0f;
    float ly = (std::abs(telemetry.leftStickY) > prof.leftStickDeadzone) ? telemetry.leftStickY : 0.0f;
    if (lx != 0.0f || ly != 0.0f) {
        SendMouseMove(lx * 950.0f * prof.stickSensitivity * dt, ly * 950.0f * prof.stickSensitivity * dt);
    }

    if (telemetry.gyroActive) {
        float dx = -telemetry.gyroYaw * prof.gyroSens;
        float dy = -telemetry.gyroPitch * prof.gyroSens * (prof.invertGyroY ? -1.0f : 1.0f);
        SendMouseMove(dx, dy);
    }

    static bool prevRB = false, prevLB = false, prevRT = false, prevLT = false, prevA = false, prevB = false;
    bool rb = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
    bool lb = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
    bool rt = (telemetry.rightTrigger >= prof.rightTriggerThreshold);
    bool lt = (telemetry.leftTrigger  >= prof.leftTriggerThreshold);
    bool btnA = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_SOUTH);
    bool btnB = SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_EAST);

    bool lClick = rb || rt || btnA;
    bool prevLClick = prevRB || prevRT || prevA;
    if (lClick && !prevLClick) SendMouseClick(MOUSEEVENTF_LEFTDOWN, 0);
    if (!lClick && prevLClick) SendMouseClick(0, MOUSEEVENTF_LEFTUP);

    bool rClick = lb || lt || btnB;
    bool prevRClick = prevLB || prevLT || prevB;
    if (rClick && !prevRClick) SendMouseClick(MOUSEEVENTF_RIGHTDOWN, 0);
    if (!rClick && prevRClick) SendMouseClick(0, MOUSEEVENTF_RIGHTUP);

    prevRB = rb; prevLB = lb; prevRT = rt; prevLT = lt; prevA = btnA; prevB = btnB;
}

void InputProcessor::UpdateGameMode(SDL_Gamepad* gamepad, float dt) {
    if (!vigemConnected_) return;

    const auto& prof = config.game;
    XUSB_REPORT report{};

    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_SOUTH))          report.wButtons |= XUSB_GAMEPAD_A;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_EAST))           report.wButtons |= XUSB_GAMEPAD_B;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_WEST))           report.wButtons |= XUSB_GAMEPAD_X;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_NORTH))          report.wButtons |= XUSB_GAMEPAD_Y;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER))  report.wButtons |= XUSB_GAMEPAD_LEFT_SHOULDER;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)) report.wButtons |= XUSB_GAMEPAD_RIGHT_SHOULDER;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_BACK))           report.wButtons |= XUSB_GAMEPAD_BACK;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_START))          report.wButtons |= XUSB_GAMEPAD_START;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_STICK))     report.wButtons |= XUSB_GAMEPAD_LEFT_THUMB;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_STICK))    report.wButtons |= XUSB_GAMEPAD_RIGHT_THUMB;

    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_UP))        report.wButtons |= XUSB_GAMEPAD_DPAD_UP;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_DOWN))      report.wButtons |= XUSB_GAMEPAD_DPAD_DOWN;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_LEFT))      report.wButtons |= XUSB_GAMEPAD_DPAD_LEFT;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT))     report.wButtons |= XUSB_GAMEPAD_DPAD_RIGHT;

    // Левый трекпад в Игровом режиме -> D-Pad с гистерезисом, антидребезгом и мощным откликом как в Lizard Mode
    if (dpadRepeatCooldown_ > 0.0f) {
        dpadRepeatCooldown_ -= dt;
    }

    uint8_t curDpadMask = 0;
    if (!prof.disableLeftPadInGame && telemetry.leftPadTouch) {
        float nx = (telemetry.leftPadX - 0.5f) * 2.0f;
        float ny = (telemetry.leftPadY - 0.5f) * 2.0f;
        float dzEnter = prof.leftPadDeadzone;
        float dzExit  = prof.leftPadDeadzone * 0.72f; // Гистерезис: отпускаем только при возврате глубже к центру

        float thUp    = (prevLeftDpadMask_ & 0x01) ? dzExit : dzEnter;
        float thDown  = (prevLeftDpadMask_ & 0x02) ? dzExit : dzEnter;
        float thLeft  = (prevLeftDpadMask_ & 0x04) ? dzExit : dzEnter;
        float thRight = (prevLeftDpadMask_ & 0x08) ? dzExit : dzEnter;

        if (ny < -thUp)    { report.wButtons |= XUSB_GAMEPAD_DPAD_UP;    curDpadMask |= 0x01; }
        if (ny >  thDown)  { report.wButtons |= XUSB_GAMEPAD_DPAD_DOWN;  curDpadMask |= 0x02; }
        if (nx < -thLeft)  { report.wButtons |= XUSB_GAMEPAD_DPAD_LEFT;  curDpadMask |= 0x04; }
        if (nx >  thRight) { report.wButtons |= XUSB_GAMEPAD_DPAD_RIGHT; curDpadMask |= 0x08; }
    }

    uint8_t newlyPressedDpad = curDpadMask & ~prevLeftDpadMask_;
    if (newlyPressedDpad != 0) {
        // Подавляем повторное срабатывание того же направления быстрее 75 мс
        if (newlyPressedDpad == lastDpadDir_ && dpadRepeatCooldown_ > 0.0f) {
            curDpadMask = prevLeftDpadMask_;
            report.wButtons &= ~(XUSB_GAMEPAD_DPAD_UP | XUSB_GAMEPAD_DPAD_DOWN | XUSB_GAMEPAD_DPAD_LEFT | XUSB_GAMEPAD_DPAD_RIGHT);
            if (curDpadMask & 0x01) report.wButtons |= XUSB_GAMEPAD_DPAD_UP;
            if (curDpadMask & 0x02) report.wButtons |= XUSB_GAMEPAD_DPAD_DOWN;
            if (curDpadMask & 0x04) report.wButtons |= XUSB_GAMEPAD_DPAD_LEFT;
            if (curDpadMask & 0x08) report.wButtons |= XUSB_GAMEPAD_DPAD_RIGHT;
        } else {
            lastDpadDir_ = newlyPressedDpad;
            dpadRepeatCooldown_ = 0.075f;
            if (config.enableTrackpadHaptics) {
                ValveHid::TriggerHaptic(gamepad, 1, 1350, 1);
            }
        }
    }
    prevLeftDpadMask_ = curDpadMask;

    // Триггеры
    auto mapTrigger = [&](float val, float thresh) -> BYTE {
        if (val < thresh) return 0;
        if (prof.hairTriggerMode) return 255;
        float norm = (val - thresh) / std::max(0.01f, 1.0f - thresh);
        return static_cast<BYTE>(std::clamp(norm * 255.0f, 0.0f, 255.0f));
    };
    report.bLeftTrigger  = mapTrigger(telemetry.leftTrigger, prof.leftTriggerThreshold);
    report.bRightTrigger = mapTrigger(telemetry.rightTrigger, prof.rightTriggerThreshold);

    // Левый стик
    auto applyStickDz = [&](float x, float y, float dz, float sens, float& outX, float& outY) {
        float mag = std::hypot(x, y);
        if (mag <= dz) {
            outX = 0.0f;
            outY = 0.0f;
            return;
        }
        float norm = std::clamp(((mag - dz) / (1.0f - dz)) * sens, 0.0f, 1.0f);
        outX = (x / mag) * norm * 32767.0f;
        outY = -(y / mag) * norm * 32767.0f;
    };

    float lxOut = 0.0f, lyOut = 0.0f;
    applyStickDz(telemetry.leftStickX, telemetry.leftStickY, prof.leftStickDeadzone, prof.stickSensitivity, lxOut, lyOut);
    report.sThumbLX = static_cast<SHORT>(std::clamp(lxOut, -32767.0f, 32767.0f));
    report.sThumbLY = static_cast<SHORT>(std::clamp(lyOut, -32767.0f, 32767.0f));

    // Правый стик
    float rxOut = 0.0f, ryOut = 0.0f;
    applyStickDz(telemetry.rightStickX, telemetry.rightStickY, prof.rightStickDeadzone, prof.stickSensitivity, rxOut, ryOut);

    // Правый трекпад в Игровом режиме (Правый стик / Мышь / Отключено)
    if (prof.rightPadGameMode != GameAimOutputMode::Disabled && telemetry.rightPadTouch) {
        if (prevRightTouch_ && dt > 0.0001f) {
            smoothRightX_ = smoothRightX_ * 0.45f + telemetry.rightPadX * 0.55f;
            smoothRightY_ = smoothRightY_ * 0.45f + telemetry.rightPadY * 0.55f;

            float rawDx = smoothRightX_ - prevRightX_;
            float rawDy = prevRightY_ - smoothRightY_;
            float dist = std::hypot(rawDx, rawDy);

            if (dist > 0.0012f) {
                if (prof.rightPadGameMode == GameAimOutputMode::Mouse) {
                    float mdx = (smoothRightX_ - prevRightX_) * prof.rightPadSens;
                    float mdy = (smoothRightY_ - prevRightY_) * prof.rightPadSens;
                    SendMouseMove(mdx, mdy);
                } else {
                    float vx = rawDx / dt;
                    float vy = rawDy / dt;
                    float padStickX = vx * (prof.rightPadSens * 14.0f);
                    float padStickY = vy * (prof.rightPadSens * 14.0f);
                    float padMag = std::hypot(padStickX, padStickY);
                    if (padMag > 50.0f) {
                        float antiDeadzone = prof.gameStickDeadzone * 32767.0f;
                        float scale = (padMag + antiDeadzone) / padMag;
                        rxOut += padStickX * scale;
                        ryOut += padStickY * scale;
                    }
                }

                hapticAccumRight_ += dist;
                                if (config.enableTrackpadHaptics && hapticAccumRight_ >= 0.032f) {
                    hapticAccumRight_ = 0.0f;
                    ValveHid::TriggerHaptic(gamepad, 0, 180, 1);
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

    // Гироскоп в Игровом режиме (Правый стик / Мышь / Отключено)
    if (prof.gyroGameMode != GameAimOutputMode::Disabled && telemetry.gyroActive) {
        if (prof.gyroGameMode == GameAimOutputMode::Mouse) {
            float dx = -telemetry.gyroYaw * prof.gyroSens;
            float dy = -telemetry.gyroPitch * prof.gyroSens * (prof.invertGyroY ? -1.0f : 1.0f);
            SendMouseMove(dx, dy);
        } else {
            float gx = -telemetry.gyroYaw * (prof.gyroSens * 1200.0f);
            float gy =  telemetry.gyroPitch * (prof.gyroSens * 1200.0f) * (prof.invertGyroY ? -1.0f : 1.0f);
            float mag = std::hypot(gx, gy);
            if (mag > 45.0f) {
                float antiDeadzone = prof.gameStickDeadzone * 32767.0f;
                float scale = (mag + antiDeadzone) / mag;
                rxOut += gx * scale;
                ryOut += gy * scale;
            }
        }
    }

    report.sThumbRX = static_cast<SHORT>(std::clamp(rxOut, -32767.0f, 32767.0f));
    report.sThumbRY = static_cast<SHORT>(std::clamp(ryOut, -32767.0f, 32767.0f));

    vigem_target_x360_update(vigemClient_, x360Target_, report);
}

void InputProcessor::SendMouseMove(float dx, float dy) {
    mouseAccumX_ += dx;
    mouseAccumY_ += dy;
    int ix = static_cast<int>(mouseAccumX_);
    int iy = static_cast<int>(mouseAccumY_);
    if (ix == 0 && iy == 0) return;

    mouseAccumX_ -= ix;
    mouseAccumY_ -= iy;

    INPUT in{};
    in.type = INPUT_MOUSE;
    in.mi.dx = ix;
    in.mi.dy = iy;
    in.mi.dwFlags = MOUSEEVENTF_MOVE;
    SendInput(1, &in, sizeof(INPUT));
}

void InputProcessor::SendMouseClick(DWORD downFlag, DWORD upFlag) {
    INPUT in[2]{};
    int count = 0;
    if (downFlag) {
        in[count].type = INPUT_MOUSE;
        in[count].mi.dwFlags = downFlag;
        count++;
    }
    if (upFlag) {
        in[count].type = INPUT_MOUSE;
        in[count].mi.dwFlags = upFlag;
        count++;
    }
    if (count > 0) SendInput(count, in, sizeof(INPUT));
}

void InputProcessor::SendMouseWheel(int delta) {
    INPUT in{};
    in.type = INPUT_MOUSE;
    in.mi.mouseData = static_cast<DWORD>(delta);
    in.mi.dwFlags = MOUSEEVENTF_WHEEL;
    SendInput(1, &in, sizeof(INPUT));
}

void InputProcessor::SendKeyCombo(WORD mod1, WORD mod2, WORD key) {
    INPUT in[6]{};
    int n = 0;
    auto pushKey = [&](WORD vk, DWORD flags) {
        in[n].type = INPUT_KEYBOARD;
        in[n].ki.wVk = vk;
        in[n].ki.dwFlags = flags;
        n++;
    };
    if (mod1) pushKey(mod1, 0);
    if (mod2) pushKey(mod2, 0);
    if (key)  pushKey(key, 0);
    if (key)  pushKey(key, KEYEVENTF_KEYUP);
    if (mod2) pushKey(mod2, KEYEVENTF_KEYUP);
    if (mod1) pushKey(mod1, KEYEVENTF_KEYUP);
    if (n > 0) SendInput(n, in, sizeof(INPUT));
}

void InputProcessor::OpenOnScreenKeyboard() {
    ShellExecuteW(nullptr, L"open", L"osk.exe", nullptr, nullptr, SW_SHOWNORMAL);
}

void InputProcessor::TakeSystemScreenshot() {
    SendKeyCombo(VK_LWIN, 0, VK_SNAPSHOT);
}

static WORD MapPaddleKeyToVk(PaddleKeyAction act) {
    switch (act) {
        case PaddleKeyAction::Space:  return VK_SPACE;
        case PaddleKeyAction::LShift: return VK_LSHIFT;
        case PaddleKeyAction::LCtrl:  return VK_LCONTROL;
        case PaddleKeyAction::LAlt:   return VK_LMENU;
        case PaddleKeyAction::KeyE:   return 'E';
        case PaddleKeyAction::KeyF:   return 'F';
        case PaddleKeyAction::KeyR:   return 'R';
        case PaddleKeyAction::KeyQ:   return 'Q';
        case PaddleKeyAction::KeyC:   return 'C';
        case PaddleKeyAction::KeyV:   return 'V';
        case PaddleKeyAction::KeyG:   return 'G';
        case PaddleKeyAction::Tab:    return VK_TAB;
        case PaddleKeyAction::Escape: return VK_ESCAPE;
        case PaddleKeyAction::Key1:   return '1';
        case PaddleKeyAction::Key2:   return '2';
        case PaddleKeyAction::Key3:   return '3';
        default: return 0;
    }
}

void InputProcessor::UpdateBackPaddles(SDL_Gamepad* gamepad, const ProfileSettings& prof) {
    // Индексы лепестков в SDL3 для Steam Controller: 13=L4, 12=R4, 15=L5, 14=R5
    const int sdlBtns[4] = { 13, 12, 15, 14 };
    const PaddleKeyAction actions[4] = { prof.paddleL4, prof.paddleR4, prof.paddleL5, prof.paddleR5 };

    for (int i = 0; i < 4; ++i) {
        bool pressed = SDL_GetGamepadButton(gamepad, static_cast<SDL_GamepadButton>(sdlBtns[i]));
        WORD vk = MapPaddleKeyToVk(actions[i]);
        if (vk != 0) {
            if (pressed && !prevPaddleState_[i]) {
                INPUT in{};
                in.type = INPUT_KEYBOARD;
                in.ki.wVk = vk;
                in.ki.wScan = static_cast<WORD>(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC));
                SendInput(1, &in, sizeof(INPUT));
            } else if (!pressed && prevPaddleState_[i]) {
                INPUT in{};
                in.type = INPUT_KEYBOARD;
                in.ki.wVk = vk;
                in.ki.wScan = static_cast<WORD>(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC));
                in.ki.dwFlags = KEYEVENTF_KEYUP;
                SendInput(1, &in, sizeof(INPUT));
            }
        }
        prevPaddleState_[i] = pressed;
    }
}
