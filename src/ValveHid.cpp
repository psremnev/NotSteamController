#include "ValveHid.h"
#include <SDL3/SDL_hidapi.h>
#include <cstring>

namespace ValveHid {

std::vector<ValveHidInterfaceInfo> EnumerateDevices() {
    std::vector<ValveHidInterfaceInfo> list;
    SDL_hid_device_info* devs = SDL_hid_enumerate(0x28DE, 0x0000);
    for (SDL_hid_device_info* cur = devs; cur != nullptr; cur = cur->next) {
        ValveHidInterfaceInfo info;
        info.vendorId = cur->vendor_id;
        info.productId = cur->product_id;
        info.usagePage = cur->usage_page;
        info.usage = cur->usage;
        info.interfaceNumber = cur->interface_number;
        info.path = cur->path ? cur->path : "";
        if (cur->product_string) {
            char buf[256] = {0};
            wcstombs_s(nullptr, buf, sizeof(buf), cur->product_string, _TRUNCATE);
            info.productName = buf;
        }
        list.push_back(info);
    }
    if (devs) SDL_hid_free_enumeration(devs);
    return list;
}

int SendCustomFeatureReport(uint8_t cmd, uint8_t len, uint8_t b0, uint8_t b1, uint8_t b2, bool withZeroPrefix) {
    int okCount = 0;
    SDL_hid_device_info* devs = SDL_hid_enumerate(0x28DE, 0x0000);
    for (SDL_hid_device_info* cur = devs; cur != nullptr; cur = cur->next) {
        SDL_hid_device* handle = SDL_hid_open_path(cur->path);
        if (handle) {
            if (withZeroPrefix) {
                unsigned char buf[65] = { 0x00, cmd, len, b0, b1, b2 };
                if (SDL_hid_send_feature_report(handle, buf, sizeof(buf)) >= 0) okCount++;
            } else {
                unsigned char buf[64] = { cmd, len, b0, b1, b2 };
                if (SDL_hid_send_feature_report(handle, buf, sizeof(buf)) >= 0) okCount++;
            }
            SDL_hid_close(handle);
        }
    }
    if (devs) SDL_hid_free_enumeration(devs);
    return okCount;
}

int EnableFullMode() {
    int ok = 0;
    ok += SendCustomFeatureReport(0x81, 0x00, 0, 0, 0, true);
    ok += SendCustomFeatureReport(0x85, 0x00, 0, 0, 0, true);
    ok += SendCustomFeatureReport(0x87, 0x03, 0x30, 0x18, 0x00, true);

    SendCustomFeatureReport(0x81, 0x00, 0, 0, 0, false);
    SendCustomFeatureReport(0x85, 0x00, 0, 0, 0, false);
    SendCustomFeatureReport(0x87, 0x03, 0x30, 0x18, 0x00, false);
    return ok;
}

std::vector<uint8_t> ReadRawPacketSample(const std::string& path) {
    std::vector<uint8_t> out;
    if (path.empty()) return out;
    SDL_hid_device* handle = SDL_hid_open_path(path.c_str());
    if (handle) {
        unsigned char buf[64] = {0};
        int n = SDL_hid_read_timeout(handle, buf, sizeof(buf), 5);
        if (n > 0) out.assign(buf, buf + n);
        SDL_hid_close(handle);
    }
    return out;
}

void TriggerHaptic(uint8_t pad, uint16_t amplitude, uint16_t period, uint16_t count) {
    SDL_hid_device_info* devs = SDL_hid_enumerate(0x28DE, 0x0000);
    for (SDL_hid_device_info* cur = devs; cur != nullptr; cur = cur->next) {
        SDL_hid_device* handle = SDL_hid_open_path(cur->path);
        if (handle) {
            unsigned char buf65[65] = { 0 };
            buf65[0] = 0x00;
            buf65[1] = 0x8F; // ID_TRIGGER_HAPTIC_PULSE
            buf65[2] = 0x07;
            buf65[3] = pad;
            buf65[4] = static_cast<uint8_t>(amplitude & 0xFF);
            buf65[5] = static_cast<uint8_t>((amplitude >> 8) & 0xFF);
            buf65[6] = static_cast<uint8_t>(period & 0xFF);
            buf65[7] = static_cast<uint8_t>((period >> 8) & 0xFF);
            buf65[8] = static_cast<uint8_t>(count & 0xFF);
            buf65[9] = static_cast<uint8_t>((count >> 8) & 0xFF);
            SDL_hid_send_feature_report(handle, buf65, sizeof(buf65));
            SDL_hid_close(handle);
        }
    }
    if (devs) SDL_hid_free_enumeration(devs);
}

void PlayControllerTone(int freqHz, int durationMs, uint16_t amplitude) {
    if (freqHz <= 0 || durationMs <= 0) return;
    uint16_t periodUs = static_cast<uint16_t>(1000000 / freqHz);
    uint16_t cycles   = static_cast<uint16_t>((freqHz * durationMs) / 1000);
    // Подаём тональный импульс на оба актуатора (правый = 0, левый = 1)
    TriggerHaptic(0, amplitude, periodUs, cycles);
    TriggerHaptic(1, amplitude, periodUs, cycles);
}

void SwitchToBluetooth() {
    SendCustomFeatureReport(0xB4, 0x00, 0, 0, 0, true);
    SendCustomFeatureReport(0xB4, 0x00, 0, 0, 0, false);
}

void PowerOffController() {
    SDL_hid_device_info* devs = SDL_hid_enumerate(0x28DE, 0x0000);
    for (SDL_hid_device_info* cur = devs; cur != nullptr; cur = cur->next) {
        SDL_hid_device* handle = SDL_hid_open_path(cur->path);
        if (handle) {
            // 1. Стандартный 65-байтный Feature Report (USB / Dongle)
            unsigned char buf65[65] = { 0 };
            buf65[0] = 0x00;
            buf65[1] = 0x9F; // ID_TURN_OFF_CONTROLLER
            buf65[2] = 0x04;
            buf65[3] = 'o';
            buf65[4] = 'f';
            buf65[5] = 'f';
            buf65[6] = '!';
            SDL_hid_send_feature_report(handle, buf65, sizeof(buf65));

            // 2. 64-байтный пакет без нулевого префикса (Bluetooth / Puck)
            unsigned char buf64[64] = { 0 };
            buf64[0] = 0x9F;
            buf64[1] = 0x04;
            buf64[2] = 'o';
            buf64[3] = 'f';
            buf64[4] = 'f';
            buf64[5] = '!';
            SDL_hid_send_feature_report(handle, buf64, sizeof(buf64));

            // 3. Также пробуем отправить как обычный Output Report (для BLE HID)
            SDL_hid_write(handle, buf65, sizeof(buf65));

            SDL_hid_close(handle);
        }
    }
    if (devs) SDL_hid_free_enumeration(devs);
}

} // namespace ValveHid
