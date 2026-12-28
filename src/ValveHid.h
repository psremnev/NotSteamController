#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <vector>
#include <cstdint>

struct ValveHidInterfaceInfo {
    uint16_t vendorId = 0;
    uint16_t productId = 0;
    uint16_t usagePage = 0;
    uint16_t usage = 0;
    int interfaceNumber = -1;
    std::string path;
    std::string productName;
};

namespace ValveHid {
    std::vector<ValveHidInterfaceInfo> EnumerateDevices();
    int EnableFullMode(SDL_Gamepad* gamepad = nullptr);
    int SendCustomFeatureReport(uint8_t cmd, uint8_t len, uint8_t b0, uint8_t b1, uint8_t b2, bool withZeroPrefix = true);
    int EnableFullMode(SDL_Gamepad* gamepad = nullptr);
    std::vector<uint8_t> ReadRawPacketSample(const std::string& path);

    void TriggerHaptic(SDL_Gamepad* gamepad, uint8_t pad, uint16_t amplitude = 300, uint16_t period = 1000, uint16_t count = 1);
    void PlayControllerTone(SDL_Gamepad* gamepad, int freqHz, int durationMs, uint16_t amplitude = 1800);
    void PollStickCapacitiveTouch(bool& outLeftTouch, bool& outRightTouch);
    void SwitchToBluetooth(SDL_Gamepad* gamepad);
    void PowerOffController(SDL_Gamepad* gamepad);
    void RestoreLizardMode(SDL_Gamepad* gamepad = nullptr);
}
