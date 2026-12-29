#include "ValveHid.h"
#include <SDL3/SDL_hidapi.h>
#include <Windows.h>
#include <hidsdi.h>
#include <vector>
#include <string>
#include <cstring>
#include <algorithm>
#include <setupapi.h>
#include <cfgmgr32.h>
#include <shlobj.h>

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

static std::vector<SDL_hid_device*> g_capHandles;
static std::vector<std::string> g_ff00Paths;
static bool g_initialized = false;
static bool g_lastLeftCap = false;
static bool g_lastRightCap = false;
static int g_batteryPercent = -1;

static uint32_t g_lastRawBtns = 0;
static uint32_t g_lastRawExtra = 0;

static void CloseAllHandles() {
    for (SDL_hid_device* h : g_capHandles) {
        if (h) SDL_hid_close(h);
    }
    g_capHandles.clear();
    g_ff00Paths.clear();
    g_initialized = false;
}

static void EnsureInitialized() {
    if (g_initialized) return;
    g_initialized = true;

    SDL_hid_device_info* devs = SDL_hid_enumerate(TritonProtocol::VID, 0x0000);
    for (SDL_hid_device_info* cur = devs; cur != nullptr; cur = cur->next) {
        if (cur->usage_page == 0xFF00 && cur->path) {
            g_ff00Paths.emplace_back(cur->path);
            if (cur->usage == 0x0001) {
                SDL_hid_device* h = SDL_hid_open_path(cur->path);
                if (h) {
                    SDL_hid_set_nonblocking(h, 1);
                    g_capHandles.push_back(h);
                }
            }
        }
    }
    if (devs) SDL_hid_free_enumeration(devs);
}


std::vector<ValveHidInterfaceInfo> EnumerateDevices() {
    std::vector<ValveHidInterfaceInfo> list;
    SDL_hid_device_info* devs = SDL_hid_enumerate(TritonProtocol::VID, 0x0000);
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

static bool SendFeatureReport(SDL_Gamepad* gamepad, uint8_t cmd, uint8_t len, const uint8_t* payload) {
    EnsureInitialized();

    unsigned char buf65[65] = { 0 };
    buf65[0] = TritonProtocol::REPORT_ID_FEATURE;
    buf65[1] = cmd;
    buf65[2] = len;
    if (payload && len > 0) {
        std::memcpy(&buf65[3], payload, std::min<uint8_t>(len, 62));
    }

    for (const auto& path : g_ff00Paths) {
        HANDLE h = CreateFileA(path.c_str(), GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) {
            h = CreateFileA(path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        }
        if (h != INVALID_HANDLE_VALUE) {
            HidD_SetFeature(h, buf65, 65);
            CloseHandle(h);
        }
    }

    if (gamepad) {
        return SDL_SendGamepadEffect(gamepad, buf65, 64);
    }
    return false;
}

bool RestartValveUsbTree() {
    if (!IsUserAnAdmin()) return false;

    HDEVINFO devInfo = SetupDiGetClassDevsW(nullptr, L"USB", nullptr, DIGCF_PRESENT | DIGCF_ALLCLASSES);
    if (devInfo == INVALID_HANDLE_VALUE) return false;

    bool restarted = false;
    SP_DEVINFO_DATA devData{};
    devData.cbSize = sizeof(SP_DEVINFO_DATA);

    for (DWORD i = 0; SetupDiEnumDeviceInfo(devInfo, i, &devData); ++i) {
        wchar_t hwId[1024] = { 0 };
        if (!SetupDiGetDeviceRegistryPropertyW(devInfo, &devData, SPDRP_HARDWAREID, nullptr,
            reinterpret_cast<PBYTE>(hwId), sizeof(hwId), nullptr)) {
            continue;
        }

        // Ищем составное USB-устройство донгла или проводного геймпада Valve (VID_28DE)
        // Пропускаем дочерние интерфейсы (&MI_), перезапускаем именно корневой USB-узел!
        std::wstring idStr(hwId);
        if (idStr.find(L"VID_28DE") != std::wstring::npos && idStr.find(L"&MI_") == std::wstring::npos) {
            SP_PROPCHANGE_PARAMS params{};
            params.ClassInstallHeader.cbSize = sizeof(SP_CLASSINSTALL_HEADER);
            params.ClassInstallHeader.InstallFunction = DIF_PROPERTYCHANGE;
            params.StateChange = DICS_PROPCHANGE;
            params.Scope = DICS_FLAG_CONFIGSPECIFIC;
            params.HwProfile = 0;

            if (SetupDiSetClassInstallParamsW(devInfo, &devData, &params.ClassInstallHeader, sizeof(params))) {
                if (SetupDiCallClassInstaller(DIF_PROPERTYCHANGE, devInfo, &devData)) {
                    restarted = true;
                }
            }
        }
    }

    SetupDiDestroyDeviceInfoList(devInfo);
    return restarted;
}

bool EnableFullMode(SDL_Gamepad* gamepad) {
    CloseAllHandles();
    EnsureInitialized();

    // 1. Очищаем аппаратные привязки Lizard Mode (ID_CLEAR_DIGITAL_MAPPINGS = 0x81)
    SendFeatureReport(gamepad, 0x81, 0, nullptr);

    // 2. Будим статус донгла и переводим контроллер в активный режим (0xB4 и 0x8D)
    SendFeatureReport(gamepad, TritonProtocol::CMD_DONGLE_STATE, 0, nullptr);
    const uint8_t normalMode[1] = { 0x00 };
    SendFeatureReport(gamepad, TritonProtocol::CMD_SET_MODE, 1, normalMode);

    // 3. Отключаем аппаратную мышь на донгле Puck (0xB1)
    const uint8_t dongleCfg[3] = { 0x00, 0x00, 0x00 };
    SendFeatureReport(gamepad, TritonProtocol::CMD_DONGLE_CFG, 3, dongleCfg);

    // 4. Отключаем Lizard Mode и привязку трекпадов к мыши (0x87)
    const uint8_t tritonCfg[9] = {
        0x09, 0x00, 0x00, // SETTING_LIZARD_MODE = LIZARD_MODE_OFF (0)
        0x07, 0x07, 0x00, // SETTING_LEFT_TRACKPAD_MODE = TRACKPAD_NONE (7)
        0x08, 0x07, 0x00  // SETTING_RIGHT_TRACKPAD_MODE = TRACKPAD_NONE (7)
    };
    return SendFeatureReport(gamepad, TritonProtocol::CMD_SET_SETTINGS, 9, tritonCfg);
}

void RestoreLizardMode() {
    // Watchdog прошивки Triton автоматически возвращает Lizard Mode после закрытия дескрипторов
    CloseAllHandles();
}

void TriggerHaptic(SDL_Gamepad* gamepad, uint8_t pad, uint16_t periodUs, uint16_t count) {
    if (!gamepad) return;
    TritonHapticPulsePacket pkt{};
    pkt.report_id    = 0x81;
    pkt.side         = (pad == 1) ? 0x01 : ((pad == 0) ? 0x02 : 0x03);
    pkt.on_us        = (periodUs > 0) ? periodUs : 220;
    pkt.off_us       = 800;
    pkt.repeat_count = (count > 0) ? count : 1;
    SDL_SendGamepadEffect(gamepad, &pkt, sizeof(pkt));
}

void PlayControllerTone(SDL_Gamepad* gamepad, int freqHz, int durationMs) {
    if (!gamepad || freqHz <= 0 || durationMs <= 0) return;

    static bool toggleSide = false;
    toggleSide = !toggleSide;

    TritonLfoTonePacket pkt{};
    pkt.report_id   = 0x83;
    pkt.side        = toggleSide ? 0x01 : 0x02; // Стерео-чередование левого и правого привода убирает резонанс корпуса
    pkt.gain_db     = -13;                      // Комфортная мягкая громкость
    pkt.frequency   = static_cast<uint16_t>(freqHz);
    pkt.duration_ms = static_cast<uint16_t>(durationMs);
    pkt.lfo_freq    = 5;                        // Лёгкое вибрато 5 Гц для бархатистого тембра
    pkt.lfo_depth   = 3;                        // Минимальная глубина модуляции без искажения ноты
    SDL_SendGamepadEffect(gamepad, &pkt, sizeof(pkt));
}

void PollStickCapacitiveTouch(bool& outLeftTouch, bool& outRightTouch) {
    EnsureInitialized();

    unsigned char buf[64] = {0};
    for (SDL_hid_device* h : g_capHandles) {
        if (!h) continue;
        int n = 0;
        while ((n = SDL_hid_read(h, buf, sizeof(buf))) > 0) {
            if (n >= 6) {
                uint16_t mv = static_cast<uint16_t>(buf[14]) | (static_cast<uint16_t>(buf[15]) << 8);
                if (mv >= 2000 && mv <= 4500) {
                    // Переводим напряжение Li-Ion (3200..4150 мВ) в проценты
                    int pct = ((static_cast<int>(mv) - 3200) * 100) / (4150 - 3200);
                    g_batteryPercent = std::clamp(pct, 0, 100);
                }
                uint32_t btns = static_cast<uint32_t>(buf[2]) |
                                (static_cast<uint32_t>(buf[3]) << 8) |
                                (static_cast<uint32_t>(buf[4]) << 16) |
                                (static_cast<uint32_t>(buf[5]) << 24);
                g_lastRightCap = (btns & TritonProtocol::RIGHT_JOYSTICK_TOUCH) != 0;
                g_lastLeftCap = (btns & TritonProtocol::LEFT_JOYSTICK_TOUCH) != 0;

                g_lastRawBtns = btns;
                if (n >= 10) {
                    g_lastRawExtra = static_cast<uint32_t>(buf[6]) |
                                     (static_cast<uint32_t>(buf[7]) << 8) |
                                     (static_cast<uint32_t>(buf[8]) << 16) |
                                     (static_cast<uint32_t>(buf[9]) << 24);
                }
            }
        }
    }

    outLeftTouch = g_lastLeftCap;
    outRightTouch = g_lastRightCap;
}

int GetBatteryPercent() {
    return g_batteryPercent;
}

void PowerOffController(SDL_Gamepad* gamepad) {
    const uint8_t offPayload[4] = { 'o', 'f', 'f', '!' };
    SendFeatureReport(gamepad, TritonProtocol::CMD_POWER_OFF, 4, offPayload);
}
} // namespace ValveHid
