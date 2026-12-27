#pragma once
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
    int EnableFullMode();
    int SendCustomFeatureReport(uint8_t cmd, uint8_t len, uint8_t b0, uint8_t b1, uint8_t b2, bool withZeroPrefix = true);
    std::vector<uint8_t> ReadRawPacketSample(const std::string& path);
    // pad: 0 = правый трекпад, 1 = левый трекпад
    void TriggerHaptic(uint8_t pad, uint16_t amplitude = 300, uint16_t period = 1000, uint16_t count = 1);
    void PlayControllerTone(int freqHz, int durationMs, uint16_t amplitude = 1500);
    void PollStickCapacitiveTouch(bool& outLeftTouch, bool& outRightTouch);
    void SwitchToBluetooth();
    void PowerOffController();
}
