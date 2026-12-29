#pragma once
#include <SDL3/SDL.h>
#include <cstdint>
#include <string>
#include <vector>

namespace TritonProtocol {
    constexpr uint16_t VID = 0x28DE;
    constexpr uint16_t PID_PUCK = 0x1304;
    constexpr uint16_t PID_TRITON = 0x1303;

    constexpr uint8_t REPORT_ID_FEATURE = 0x01;
    constexpr uint8_t CMD_SET_SETTINGS  = 0x87;
    constexpr uint8_t CMD_SET_MODE      = 0x8D;
    constexpr uint8_t CMD_POWER_OFF     = 0x9F;
    constexpr uint8_t CMD_DONGLE_CFG    = 0xB1;
    constexpr uint8_t CMD_DONGLE_STATE  = 0xB4;

    constexpr uint32_t RIGHT_JOYSTICK_TOUCH = 0x00100000;
    constexpr uint32_t LEFT_JOYSTICK_TOUCH  = 0x01000000;
}

struct ValveHidInterfaceInfo {
    uint16_t vendorId = 0;
    uint16_t productId = 0;
    uint16_t usagePage = 0;
    uint16_t usage = 0;
    int interfaceNumber = -1;
    std::string productName;
    std::string path;
};

namespace ValveHid {
    int GetBatteryPercent(); // Возвращает 0..100 или -1, если данные недоступны
    std::vector<ValveHidInterfaceInfo> EnumerateDevices();
    bool EnableFullMode(SDL_Gamepad* gamepad = nullptr);
    bool RestartValveUsbTree();
    void RestoreLizardMode();

    void TriggerHaptic(SDL_Gamepad* gamepad, uint8_t pad, uint16_t periodUs = 900, uint16_t count = 1);
    void PlayControllerTone(SDL_Gamepad* gamepad, int freqHz, int durationMs);
    void PollStickCapacitiveTouch(bool& outLeftTouch, bool& outRightTouch);
    void PowerOffController(SDL_Gamepad* gamepad);
}
