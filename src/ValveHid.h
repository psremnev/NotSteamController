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
    void SwitchToBluetooth();
    void PowerOffController();
}
