#include "ValveHid.h"
#include <SDL3/SDL_hidapi.h>
#include <Windows.h>
#include <hidsdi.h>
#include <hidpi.h>
#include <vector>
#include <string>
#include <algorithm>

namespace ValveHid {

static std::vector<std::string> g_valvePaths;
static bool g_pathsCached = false;
static SDL_hid_device* g_inputReadHandle = nullptr;
static bool g_lastLeftCap = false;
static bool g_lastRightCap = false;

static void RefreshPathsIfNeeded(bool force = false) {
    if (g_pathsCached && !force) return;
    g_valvePaths.clear();
    SDL_hid_device_info* devs = SDL_hid_enumerate(0x28DE, 0x0000);
    for (SDL_hid_device_info* cur = devs; cur != nullptr; cur = cur->next) {
        if (cur->path) g_valvePaths.emplace_back(cur->path);
    }
    if (devs) SDL_hid_free_enumeration(devs);
    g_pathsCached = true;
}

std::vector<ValveHidInterfaceInfo> EnumerateDevices() {
    RefreshPathsIfNeeded(true);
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

static int SendWinHidFeature(const unsigned char* data65, ULONG) {
    RefreshPathsIfNeeded(false);
    int sent = 0;
    for (const auto& path : g_valvePaths) {
        HANDLE h = CreateFileA(path.c_str(), GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) {
            h = CreateFileA(path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        }
        if (h != INVALID_HANDLE_VALUE) {
            PHIDP_PREPARSED_DATA preparsed = nullptr;
            if (HidD_GetPreparsedData(h, &preparsed)) {
                HIDP_CAPS caps{};
                if (HidP_GetCaps(preparsed, &caps) == HIDP_STATUS_SUCCESS) {
                    if (caps.FeatureReportByteLength == 65) {
                        if (HidD_SetFeature(h, const_cast<unsigned char*>(data65), 65)) sent++;
                    } else if (caps.FeatureReportByteLength == 64) {
                        if (HidD_SetFeature(h, const_cast<unsigned char*>(data65 + 1), 64)) sent++;
                    }
                    if (caps.OutputReportByteLength == 65) {
                        DWORD written = 0;
                        WriteFile(h, data65, 65, &written, nullptr);
                    }
                }
                HidD_FreePreparsedData(preparsed);
            }
            CloseHandle(h);
        }
    }
    return sent;
}

int SendCustomFeatureReport(uint8_t cmd, uint8_t len, uint8_t b0, uint8_t b1, uint8_t b2, bool withZeroPrefix) {
    if (withZeroPrefix) {
        unsigned char buf[65] = { 0x00, cmd, len, b0, b1, b2 };
        return SendWinHidFeature(buf, sizeof(buf));
    } else {
        unsigned char buf[64] = { cmd, len, b0, b1, b2 };
        return SendWinHidFeature(buf, sizeof(buf));
    }
}

int EnableFullMode(SDL_Gamepad* gamepad) {
    RefreshPathsIfNeeded(true);
    if (gamepad) {
        uint8_t p81[64] = { 0x81, 0x00 };
        uint8_t p85[64] = { 0x85, 0x00 };
        uint8_t p87[64] = { 0x87, 0x03, 0x30, 0x18, 0x00 };
        SDL_SendGamepadEffect(gamepad, p81, sizeof(p81));
        SDL_SendGamepadEffect(gamepad, p85, sizeof(p85));
        SDL_SendGamepadEffect(gamepad, p87, sizeof(p87));
    }
    int ok = 0;
    ok += SendCustomFeatureReport(0x81, 0x00, 0, 0, 0, true);
    ok += SendCustomFeatureReport(0x85, 0x00, 0, 0, 0, true);
    ok += SendCustomFeatureReport(0x87, 0x03, 0x30, 0x18, 0x00, true);
    return ok;
}

static void SendValveCommand(SDL_Gamepad* gamepad, uint8_t cmd, uint8_t len, const uint8_t* payload) {
    if (gamepad) {
        uint8_t pkt[64] = { 0 };
        pkt[0] = cmd;
        pkt[1] = len;
        if (payload && len > 0) {
            std::memcpy(&pkt[2], payload, std::min<uint8_t>(len, 62));
        }
        SDL_SendGamepadEffect(gamepad, pkt, sizeof(pkt));
    }

    unsigned char buf65[65] = { 0 };
    buf65[0] = 0x00;
    buf65[1] = cmd;
    buf65[2] = len;
    if (payload && len > 0) {
        std::memcpy(&buf65[3], payload, std::min<uint8_t>(len, 62));
    }
    SendWinHidFeature(buf65, sizeof(buf65));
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
    if (!g_inputReadHandle) {
        SDL_hid_device_info* devs = SDL_hid_enumerate(0x28DE, 0x0000);
        for (SDL_hid_device_info* cur = devs; cur != nullptr; cur = cur->next) {
            if (cur->usage_page == 0xFF00 || cur->interface_number == 2) {
                g_inputReadHandle = SDL_hid_open_path(cur->path);
                if (g_inputReadHandle) {
                    SDL_hid_set_nonblocking(g_inputReadHandle, 1);
                    break;
                }
            }
        }
        if (devs) SDL_hid_free_enumeration(devs);
    }

    if (g_inputReadHandle) {
        unsigned char buf[64] = {0};
        int n = 0;
        while ((n = SDL_hid_read(g_inputReadHandle, buf, sizeof(buf))) > 0) {
            if (n >= 6) {
                // По реальному дампу Steam Controller 2026 (PID 0x1304):
                // buf[4] (5-е число): бит 0x10 = касание правого стика
                // buf[5] (6-е число): бит 0x01 = касание левого стика
                g_lastRightCap = (buf[4] & 0x10) != 0;
                g_lastLeftCap  = (buf[5] & 0x01) != 0;
            }
        }
        if (n < 0) {
            SDL_hid_close(g_inputReadHandle);
            g_inputReadHandle = nullptr;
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
