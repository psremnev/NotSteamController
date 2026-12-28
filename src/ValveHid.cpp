#include "ValveHid.h"
#include <SDL3/SDL_hidapi.h>
#include <vector>
#include <string>
#include <cstring>
#include <algorithm>

namespace ValveHid {

static std::vector<SDL_hid_device*> g_valveHandles;
static bool g_handlesInitialized = false;
static bool g_lastLeftCap = false;
static bool g_lastRightCap = false;

static void EnsureValveHandles() {
    if (g_handlesInitialized) return;
    g_handlesInitialized = true;

    SDL_hid_device_info* devs = SDL_hid_enumerate(0x28DE, 0x0000);
    for (SDL_hid_device_info* cur = devs; cur != nullptr; cur = cur->next) {
        // Открываем все рабочие слоты контроллера (UsagePage 0xFF00, Usage 0x0001: IF 2, 3, 4, 5)
        if (cur->usage_page == 0xFF00 && cur->usage == 0x0001) {
            SDL_hid_device* h = SDL_hid_open_path(cur->path);
            if (h) {
                SDL_hid_set_nonblocking(h, 1);
                g_valveHandles.push_back(h);
            }
        }
    }
    if (devs) SDL_hid_free_enumeration(devs);
}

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

static int SendValveCommand(SDL_Gamepad* gamepad, uint8_t cmd, uint8_t len, const uint8_t* payload) {
    EnsureValveHandles();

    unsigned char buf65[65] = { 0 };
    buf65[0] = 0x00;
    buf65[1] = cmd;
    buf65[2] = len;
    if (payload && len > 0) {
        std::memcpy(&buf65[3], payload, std::min<uint8_t>(len, 62));
    }

    int sent = 0;
    for (SDL_hid_device* h : g_valveHandles) {
        if (!h) continue;
        if (SDL_hid_send_feature_report(h, buf65, sizeof(buf65)) >= 0) {
            sent++;
        } else if (SDL_hid_send_feature_report(h, buf65 + 1, 64) >= 0) {
            sent++;
        }
    }

    if (gamepad) {
        SDL_SendGamepadEffect(gamepad, buf65 + 1, 64);
    }
    return sent;
}

int SendCustomFeatureReport(uint8_t cmd, uint8_t len, uint8_t b0, uint8_t b1, uint8_t b2, bool) {
    uint8_t payload[3] = { b0, b1, b2 };
    return SendValveCommand(nullptr, cmd, len, payload);
}

int EnableFullMode(SDL_Gamepad* gamepad) {
    g_handlesInitialized = false;
    for (SDL_hid_device* h : g_valveHandles) {
        if (h) SDL_hid_close(h);
    }
    g_valveHandles.clear();

    int ok = 0;
    ok += SendValveCommand(gamepad, 0x81, 0, nullptr);
    ok += SendValveCommand(gamepad, 0x85, 0, nullptr);
    const uint8_t cfg[3] = { 0x30, 0x18, 0x00 };
    ok += SendValveCommand(gamepad, 0x87, 3, cfg);
    return ok;
}

void RestoreLizardMode(SDL_Gamepad* gamepad) {
    // 0x8E — команда Valve для возврата стандартного Lizard Mode (мышь + клавиатура на прошивке)
    SendValveCommand(gamepad, 0x8E, 0, nullptr);

    for (SDL_hid_device* h : g_valveHandles) {
        if (h) SDL_hid_close(h);
    }
    g_valveHandles.clear();
    g_handlesInitialized = false;
}

void TriggerHaptic(SDL_Gamepad* gamepad, uint8_t pad, uint16_t amplitude, uint16_t period, uint16_t count) {
    uint8_t payload[7] = {
        pad,
        static_cast<uint8_t>(amplitude & 0xFF),
        static_cast<uint8_t>((amplitude >> 8) & 0xFF),
        static_cast<uint8_t>(period & 0xFF),
        static_cast<uint8_t>((period >> 8) & 0xFF),
        static_cast<uint8_t>(count & 0xFF),
        static_cast<uint8_t>((count >> 8) & 0xFF)
    };
    SendValveCommand(gamepad, 0x8F, 7, payload);
}

void PlayControllerTone(SDL_Gamepad* gamepad, int freqHz, int durationMs, uint16_t amplitude) {
    if (freqHz <= 0 || durationMs <= 0) return;
    uint16_t periodUs = static_cast<uint16_t>(1000000 / freqHz);
    uint16_t cycles   = static_cast<uint16_t>((freqHz * durationMs) / 1000);
    TriggerHaptic(gamepad, 0, amplitude, periodUs, cycles);
    TriggerHaptic(gamepad, 1, amplitude, periodUs, cycles);
}

void PollStickCapacitiveTouch(bool& outLeftTouch, bool& outRightTouch) {
    EnsureValveHandles();

    unsigned char buf[64] = {0};
    for (SDL_hid_device* h : g_valveHandles) {
        if (!h) continue;
        int n = 0;
        while ((n = SDL_hid_read(h, buf, sizeof(buf))) > 0) {
            if (n >= 6) {
                g_lastRightCap = (buf[4] & 0x10) != 0;
                g_lastLeftCap  = (buf[5] & 0x01) != 0;
            }
        }
    }

    outLeftTouch = g_lastLeftCap;
    outRightTouch = g_lastRightCap;
}

std::vector<uint8_t> ReadRawPacketSample(const std::string& path) {
    std::vector<uint8_t> out;
    if (path.empty()) return out;
    SDL_hid_device* handle = SDL_hid_open_path(path.c_str());
    if (handle) {
        unsigned char buf[64] = {0};
        int n = SDL_hid_read_timeout(handle, buf, sizeof(buf), 2);
        if (n > 0) out.assign(buf, buf + n);
        SDL_hid_close(handle);
    }
    return out;
}

void SwitchToBluetooth(SDL_Gamepad* gamepad) {
    SendValveCommand(gamepad, 0xB4, 0, nullptr);
}

void PowerOffController(SDL_Gamepad* gamepad) {
    const uint8_t offPayload[4] = { 'o', 'f', 'f', '!' };
    SendValveCommand(gamepad, 0x9F, 4, offPayload);
}

} // namespace ValveHid
