#pragma once

namespace ValveHid {
    // Возвращает количество найденных HID-интерфейсов Valve (VID 0x28DE)
    int EnableFullMode();
    void SwitchToBluetooth();
    void PowerOffController();
}
