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

// Отключаем Lizard Mode и включаем гироскоп + ёмкостные датчики на прошивке Valve
void InputProcessor::EnableValveFullMode() {
    SDL_hid_device_info* devs = SDL_hid_enumerate(0x28DE, 0x0000);
    for (SDL_hid_device_info* cur = devs; cur != nullptr; cur = cur->next) {
        SDL_hid_device* handle = SDL_hid_open_path(cur->path);
        if (handle) {
            // 1. Отключаем аппаратную эмуляцию мыши (0x81) и клавиатуры (0x85)
            unsigned char clearMouse[65] = { 0x00, 0x81, 0x00 };
            unsigned char clearKbd[65]   = { 0x00, 0x85, 0x00 };
            SDL_hid_send_feature_report(handle, clearMouse, sizeof(clearMouse));
            SDL_hid_send_feature_report(handle, clearKbd, sizeof(clearKbd));

            // 2. Включаем IMU (гироскоп + акселерометр) и ёмкостные датчики стиков (0x87)
            unsigned char cfg[65] = { 0x00, 0x87, 0x03, 0x30, 0x18, 0x00 };
            SDL_hid_send_feature_report(handle, cfg, sizeof(cfg));
            SDL_hid_close(handle);
        }
    }
    if (devs) SDL_hid_free_enumeration(devs);
}

void InputProcessor::SwitchControllerToBluetooth() {
    if (config.soundFeedback) { Beep(800, 70); Beep(1100, 90); }
    SDL_hid_device_info* devs = SDL_hid_enumerate(0x28DE, 0x0000);
    for (SDL_hid_device_info* cur = devs; cur != nullptr; cur = cur->next) {
        SDL_hid_device* handle = SDL_hid_open_path(cur->path);
        if (handle) {
            // Команда перехода в режим Bluetooth / смены беспроводного режима (0xB4)
            unsigned char btCmd[65] = { 0x00, 0xB4, 0x00 };
            SDL_hid_send_feature_report(handle, btCmd, sizeof(btCmd));
            SDL_hid_close(handle);
        }
    }
    if (devs) SDL_hid_free_enumeration(devs);
}

void InputProcessor::PowerOffController() {
    if (config.soundFeedback) { Beep(750, 70); Beep(450, 110); }
    SDL_hid_device_info* devs = SDL_hid_enumerate(0x28DE, 0x0000);
    for (SDL_hid_device_info* cur = devs; cur != nullptr; cur = cur->next) {
        SDL_hid_device* handle = SDL_hid_open_path(cur->path);
        if (handle) {
            unsigned char buf[65] = { 0x00, 0x9F, 0x04, 'o', 'f', 'f', '!' };
            SDL_hid_send_feature_report(handle, buf, sizeof(buf));
            SDL_hid_close(handle);
        }
    }
    if (devs) SDL_hid_free_enumeration(devs);
}

void InputProcessor::ResetIdleTimer() { lastActivityTime_ = std::chrono::steady_clock::now(); }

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
