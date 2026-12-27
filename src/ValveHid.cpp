#include "ValveHid.h"
#include <SDL3/SDL_hidapi.h>

namespace ValveHid {

int EnableFullMode() {
    int found = 0;
    SDL_hid_device_info* devs = SDL_hid_enumerate(0x28DE, 0x0000);
    for (SDL_hid_device_info* cur = devs; cur != nullptr; cur = cur->next) {
        SDL_hid_device* handle = SDL_hid_open_path(cur->path);
        if (handle) {
            found++;
            // 1. Очищаем маппинг Lizard Mode (мышь 0x81 и клавиатура 0x85)
            unsigned char clearMouse[65] = { 0x00, 0x81, 0x00 };
            unsigned char clearKbd[65]   = { 0x00, 0x85, 0x00 };
            SDL_hid_send_feature_report(handle, clearMouse, sizeof(clearMouse));
            SDL_hid_send_feature_report(handle, clearKbd, sizeof(clearKbd));

            // 2. Включаем IMU (гироскоп + акселерометр) и ёмкостные датчики стиков (0x87)
            unsigned char cfg[65] = { 0x00, 0x87, 0x03, 0x30, 0x18, 0x00 };
            SDL_hid_send_feature_report(handle, cfg, sizeof(cfg));
            SDL_hid_close(handle);
        }
    }
    if (devs) SDL_hid_free_enumeration(devs);
    return found;
}

void SwitchToBluetooth() {
    SDL_hid_device_info* devs = SDL_hid_enumerate(0x28DE, 0x0000);
    for (SDL_hid_device_info* cur = devs; cur != nullptr; cur = cur->next) {
        SDL_hid_device* handle = SDL_hid_open_path(cur->path);
        if (handle) {
            unsigned char btCmd[65] = { 0x00, 0xB4, 0x00 };
            SDL_hid_send_feature_report(handle, btCmd, sizeof(btCmd));
            SDL_hid_close(handle);
        }
    }
    if (devs) SDL_hid_free_enumeration(devs);
}

void PowerOffController() {
    SDL_hid_device_info* devs = SDL_hid_enumerate(0x28DE, 0x0000);
    for (SDL_hid_device_info* cur = devs; cur != nullptr; cur = cur->next) {
        SDL_hid_device* handle = SDL_hid_open_path(cur->path);
        if (handle) {
            unsigned char buf[65] = { 0x00, 0x9F, 0x04, 'o', 'f', 'f', '!' };
            SDL_hid_send_feature_report(handle, buf, sizeof(buf));
            SDL_hid_close(handle);
        }
    }
    if (devs) SDL_hid_free_enumeration(devs);
}

} // namespace ValveHid
