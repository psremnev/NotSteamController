#include "ValveHid.h"
#include <SDL3/SDL_hidapi.h>
#include <Windows.h>
#include <hidsdi.h>
#include <vector>
#include <string>
#include <cstring>
#include <algorithm>

#include <fstream>
#include <chrono>
#include <cstdio>

namespace ValveHid {

#pragma pack(push, 1)
struct TritonHapticPulsePacket {
    uint8_t report_id;    // 0x81 = ID_OUT_REPORT_HAPTIC_PULSE
    uint8_t side;         // 0x01 = Left, 0x02 = Right, 0x03 = Both
    uint16_t on_us;
    uint16_t off_us;
    uint16_t repeat_count;
};

struct TritonLfoTonePacket {
    uint8_t report_id;    // 0x83 = ID_OUT_REPORT_HAPTIC_LFO_TONE
    uint8_t side;         // 0x01 = Left, 0x02 = Right, 0x03 = Both
    int8_t gain_db;
    uint16_t frequency;
    uint16_t duration_ms;
    uint16_t lfo_freq;
    uint8_t lfo_depth;
};
#pragma pack(pop)

static std::vector<SDL_hid_device*> g_valveHandles;
static std::vector<std::string> g_allFf00Paths;
static bool g_handlesInitialized = false;
static bool g_lastLeftCap = false;
static bool g_lastRightCap = false;

static void EnsureValveHandles() {
    if (g_handlesInitialized) return;
    g_handlesInitialized = true;

    SDL_hid_device_info* devs = SDL_hid_enumerate(0x28DE, 0x0000);
    for (SDL_hid_device_info* cur = devs; cur != nullptr; cur = cur->next) {
        if (cur->usage_page == 0xFF00 && cur->path) {
            g_allFf00Paths.emplace_back(cur->path);
            if (cur->usage == 0x0001) {
                SDL_hid_device* h = SDL_hid_open_path(cur->path);
                if (h) {
                    SDL_hid_set_nonblocking(h, 1);
                    g_valveHandles.push_back(h);
                }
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

static int SendValveFeatureReport(SDL_Gamepad* gamepad, uint8_t cmd, uint8_t len, const uint8_t* payload) {
    EnsureValveHandles();

    unsigned char buf65[65] = { 0 };
    buf65[0] = TritonProtocol::REPORT_ID_FEATURE; // 0x01
    buf65[1] = cmd;
    buf65[2] = len;
    if (payload && len > 0) {
        std::memcpy(&buf65[3], payload, std::min<uint8_t>(len, 62));
    }

    int sent = 0;
    for (const auto& path : g_allFf00Paths) {
        HANDLE h = CreateFileA(path.c_str(), GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) {
            h = CreateFileA(path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        }
        if (h != INVALID_HANDLE_VALUE) {
            if (HidD_SetFeature(h, buf65, 65)) sent++;
            CloseHandle(h);
        }
    }

    if (gamepad) {
        SDL_SendGamepadEffect(gamepad, buf65, 65);
    }
    return sent;
}

int SendCustomFeatureReport(uint8_t cmd, uint8_t len, uint8_t b0, uint8_t b1, uint8_t b2, bool) {
    uint8_t payload[3] = { b0, b1, b2 };
    return SendValveFeatureReport(nullptr, cmd, len, payload);
}

static LizardDebugStats g_dbgStats{};

LizardDebugStats GetDebugStats() {
    g_dbgStats.openHandlesCount = static_cast<int>(g_valveHandles.size());
    g_dbgStats.ff00PathsCount = static_cast<int>(g_allFf00Paths.size());
    return g_dbgStats;
}

void LogDebug(const std::string& msg) {
    char path[MAX_PATH] = { 0 };
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string logPath(path);
    size_t pos = logPath.find_last_of("\\/");
    logPath = (pos != std::string::npos) ? logPath.substr(0, pos + 1) + "triton_debug.log" : "triton_debug.log";

    std::ofstream out(logPath, std::ios::app);
    if (!out.is_open()) return;

    SYSTEMTIME st{};
    GetLocalTime(&st);
    char ts[64];
    std::snprintf(ts, sizeof(ts), "[%02d:%02d:%02d.%03d] ", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    out << ts << msg << "\n";
}

static int SendValveFeatureReport(SDL_Gamepad* gamepad, uint8_t cmd, uint8_t len, const uint8_t* payload) {
    EnsureValveHandles();

    unsigned char buf65[65] = { 0 };
    buf65[0] = TritonProtocol::REPORT_ID_FEATURE; // 0x01
    buf65[1] = cmd;
    buf65[2] = len;
    if (payload && len > 0) {
        std::memcpy(&buf65[3], payload, std::min<uint8_t>(len, 62));
    }

    int sent = 0;
    for (const auto& path : g_allFf00Paths) {
        HANDLE h = CreateFileA(path.c_str(), GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) {
            h = CreateFileA(path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        }
        if (h != INVALID_HANDLE_VALUE) {
            if (HidD_SetFeature(h, buf65, 65)) sent++;
            CloseHandle(h);
        }
    }

    if (gamepad) {
        if (SDL_SendGamepadEffect(gamepad, buf65, 65)) {
            g_dbgStats.sdlEffectOk++;
        }
    }
    return sent;
}

int EnableFullMode(SDL_Gamepad* gamepad) {
    g_dbgStats.fullModeCalls++;

    for (SDL_hid_device* h : g_valveHandles) {
        if (h) SDL_hid_close(h);
    }
    g_valveHandles.clear();
    g_allFf00Paths.clear();
    g_handlesInitialized = false;

    EnsureValveHandles();

    const uint8_t dongleCfg[3] = { 0x00, 0x00, 0x00 };
    g_dbgStats.lastDongleSent = SendValveFeatureReport(gamepad, 0xB1, 3, dongleCfg);

    const uint8_t tritonCfg[9] = {
        0x09, 0x00, 0x00,
        0x07, 0x07, 0x00,
        0x08, 0x07, 0x00
    };
    g_dbgStats.lastTritonSent = SendValveFeatureReport(gamepad, 0x87, 9, tritonCfg);

    LogDebug("EnableFullMode() | calls=" + std::to_string(g_dbgStats.fullModeCalls) +
             " ff00Paths=" + std::to_string(g_allFf00Paths.size()) +
             " openHID=" + std::to_string(g_valveHandles.size()) +
             " 0xB1=" + std::to_string(g_dbgStats.lastDongleSent) +
             " 0x87=" + std::to_string(g_dbgStats.lastTritonSent) +
             " sdlEffect=" + std::to_string(g_dbgStats.sdlEffectOk));

    return g_dbgStats.lastTritonSent;
}

void RestoreLizardMode(SDL_Gamepad* gamepad) {
    (void)gamepad;
    LogDebug("RestoreLizardMode() | closing " + std::to_string(g_valveHandles.size()) + " handles");
    for (SDL_hid_device* h : g_valveHandles) {
        if (h) SDL_hid_close(h);
    }
    g_valveHandles.clear();
    g_allFf00Paths.clear();
    g_handlesInitialized = false;
}

void TriggerHaptic(SDL_Gamepad* gamepad, uint8_t pad, uint16_t amplitude, uint16_t period, uint16_t count) {
    (void)amplitude;
    if (!gamepad) return;
    TritonHapticPulsePacket pkt{};
    pkt.report_id    = 0x81; // ID_OUT_REPORT_HAPTIC_PULSE
    pkt.side         = (pad == 1) ? 0x01 : ((pad == 0) ? 0x02 : 0x03);
    pkt.on_us        = (period > 0) ? period : 900;
    pkt.off_us       = 1800;
    pkt.repeat_count = (count > 0) ? count : 1;
    SDL_SendGamepadEffect(gamepad, &pkt, sizeof(pkt));
}

void PlayControllerTone(SDL_Gamepad* gamepad, int freqHz, int durationMs, uint16_t) {
    if (!gamepad || freqHz <= 0 || durationMs <= 0) return;
    TritonLfoTonePacket pkt{};
    pkt.report_id   = 0x83; // ID_OUT_REPORT_HAPTIC_LFO_TONE
    pkt.side        = 0x03;
    pkt.gain_db     = 3;
    pkt.frequency   = static_cast<uint16_t>(freqHz);
    pkt.duration_ms = static_cast<uint16_t>(durationMs);
    pkt.lfo_freq    = 0;
    pkt.lfo_depth   = 0;
    SDL_SendGamepadEffect(gamepad, &pkt, sizeof(pkt));
}

void PollStickCapacitiveTouch(bool& outLeftTouch, bool& outRightTouch, uint32_t* outRawButtons) {
    EnsureValveHandles();

    unsigned char buf[64] = {0};
    for (SDL_hid_device* h : g_valveHandles) {
        if (!h) continue;
        int n = 0;
        while ((n = SDL_hid_read(h, buf, sizeof(buf))) > 0) {
            if (n >= 6) {
                uint32_t btns = static_cast<uint32_t>(buf[2]) |
                                (static_cast<uint32_t>(buf[3]) << 8) |
                                (static_cast<uint32_t>(buf[4]) << 16) |
                                (static_cast<uint32_t>(buf[5]) << 24);
                g_lastRightCap = (btns & TritonProtocol::RIGHT_JOYSTICK_TOUCH) != 0;
                g_lastLeftCap  = (btns & TritonProtocol::LEFT_JOYSTICK_TOUCH) != 0;
                if (outRawButtons) *outRawButtons = btns;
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

void PowerOffController(SDL_Gamepad* gamepad) {
    const uint8_t offPayload[4] = { 'o', 'f', 'f', '!' };
    SendValveFeatureReport(gamepad, 0x9F, 4, offPayload);
}

} // namespace ValveHid
