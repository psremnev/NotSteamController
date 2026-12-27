#include "ValveHid.h"
#include <SDL3/SDL_hidapi.h>
#include <Windows.h>
#include <hidsdi.h>
#include <hidpi.h>
#include <vector>
#include <string>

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

int EnableFullMode() {
    RefreshPathsIfNeeded(true);
    int ok = 0;
    ok += SendCustomFeatureReport(0x81, 0x00, 0, 0, 0, true);
    ok += SendCustomFeatureReport(0x85, 0x00, 0, 0, 0, true);
    ok += SendCustomFeatureReport(0x87, 0x03, 0x30, 0x18, 0x00, true);
    return ok;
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

void TriggerHaptic(uint8_t pad, uint16_t amplitude, uint16_t period, uint16_t count) {
    unsigned char buf65[65] = { 0 };
    buf65[0] = 0x00;
    buf65[1] = 0x8F;
    buf65[2] = 0x07;
    buf65[3] = pad;
    buf65[4] = static_cast<uint8_t>(amplitude & 0xFF);
    buf65[5] = static_cast<uint8_t>((amplitude >> 8) & 0xFF);
    buf65[6] = static_cast<uint8_t>(period & 0xFF);
    buf65[7] = static_cast<uint8_t>((period >> 8) & 0xFF);
    buf65[8] = static_cast<uint8_t>(count & 0xFF);
    buf65[9] = static_cast<uint8_t>((count >> 8) & 0xFF);
    SendWinHidFeature(buf65, sizeof(buf65));
}

void PlayControllerTone(int freqHz, int durationMs, uint16_t amplitude) {
    if (freqHz <= 0 || durationMs <= 0) return;
    uint16_t periodUs = static_cast<uint16_t>(1000000 / freqHz);
    uint16_t cycles   = static_cast<uint16_t>((freqHz * durationMs) / 1000);
    TriggerHaptic(0, amplitude, periodUs, cycles);
    TriggerHaptic(1, amplitude, periodUs, cycles);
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

void SwitchToBluetooth() {
    SendCustomFeatureReport(0xB4, 0x00, 0, 0, 0, true);
}

void PowerOffController() {
    unsigned char buf65[65] = { 0x00, 0x9F, 0x04, 'o', 'f', 'f', '!' };
    SendWinHidFeature(buf65, sizeof(buf65));
}

} // namespace ValveHid
