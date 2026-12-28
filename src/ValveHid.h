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

struct LizardDebugStats {
        int fullModeCalls = 0;
        int lastDongleSent = 0;
        int lastTritonSent = 0;
        int sdlEffectOk = 0;
        int openHandlesCount = 0;
        int ff00PathsCount = 0;
};
LizardDebugStats GetDebugStats();

namespace TritonProtocol {
    constexpr uint8_t REPORT_ID_FEATURE = 0x01;
    // Официальные битовые маски из SDL_hidapi_steam_triton.c (32-битное слово кнопок: байты 2..5)
    constexpr uint32_t LBUTTON_A             = 0x00000001;
    constexpr uint32_t LBUTTON_B             = 0x00000002;
    constexpr uint32_t LBUTTON_X             = 0x00000004;
    constexpr uint32_t LBUTTON_Y             = 0x00000008;
    constexpr uint32_t LBUTTON_R             = 0x00000200; // RB
    constexpr uint32_t LBUTTON_DPAD_DOWN     = 0x00000400;
    constexpr uint32_t LBUTTON_DPAD_RIGHT    = 0x00000800;
    constexpr uint32_t LBUTTON_DPAD_LEFT     = 0x00001000;
    constexpr uint32_t LBUTTON_DPAD_UP       = 0x00002000;
    constexpr uint32_t LBUTTON_STEAM         = 0x00010000;
    constexpr uint32_t LBUTTON_L             = 0x00080000; // LB
    constexpr uint32_t RIGHT_JOYSTICK_TOUCH  = 0x00100000;
    constexpr uint32_t LEFT_JOYSTICK_TOUCH   = 0x01000000;
}

namespace ValveHid {
    std::vector<ValveHidInterfaceInfo> EnumerateDevices();
    int EnableFullMode(SDL_Gamepad* gamepad = nullptr);
    void RestoreLizardMode(SDL_Gamepad* gamepad = nullptr);
    int SendCustomFeatureReport(uint8_t cmd, uint8_t len, uint8_t b0, uint8_t b1, uint8_t b2, bool withZeroPrefix = true);
    std::vector<uint8_t> ReadRawPacketSample(const std::string& path);

    void TriggerHaptic(SDL_Gamepad* gamepad, uint8_t pad, uint16_t amplitude = 300, uint16_t period = 1000, uint16_t count = 1);
    void PlayControllerTone(SDL_Gamepad* gamepad, int freqHz, int durationMs, uint16_t amplitude = 1800);
    void PollStickCapacitiveTouch(bool& outLeftTouch, bool& outRightTouch, uint32_t* outRawButtons = nullptr);
    void PowerOffController(SDL_Gamepad* gamepad);
    void LogDebug(const std::string& msg);
}
