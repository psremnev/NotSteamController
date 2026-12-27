#pragma once
#include <Windows.h>
#include <vector>
#include <cmath>

inline HICON CreateControllerAppIcon(int size = 32) {
    BITMAPV5HEADER bi{};
    bi.bV5Size = sizeof(BITMAPV5HEADER);
    bi.bV5Width = size;
    bi.bV5Height = -size; // top-down
    bi.bV5Planes = 1;
    bi.bV5BitCount = 32;
    bi.bV5Compression = BI_BITFIELDS;
    bi.bV5RedMask   = 0x00FF0000;
    bi.bV5GreenMask = 0x0000FF00;
    bi.bV5BlueMask  = 0x000000FF;
    bi.bV5AlphaMask = 0xFF000000;

    HDC hdc = GetDC(nullptr);
    void* bits = nullptr;
    HBITMAP hColor = CreateDIBSection(hdc, reinterpret_cast<BITMAPINFO*>(&bi), DIB_RGB_COLORS, &bits, nullptr, 0);
    ReleaseDC(nullptr, hdc);

    if (!hColor || !bits) return LoadIcon(nullptr, IDI_APPLICATION);

    DWORD* pixels = static_cast<DWORD*>(bits);
    float half = size * 0.5f;

    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            float nx = (x - half + 0.5f) / half; // [-1..1]
            float ny = (y - half + 0.5f) / half; // [-1..1]

            // Скруглённый квадрат-подложка (тёмно-синий градиент Steam/Deck)
            float ax = std::abs(nx);
            float ay = std::abs(ny);
            float corner = 0.55f;
            float distBox = std::hypot(std::max(ax - corner, 0.0f), std::max(ay - corner, 0.0f)) - (0.92f - corner);

            if (distBox <= 0.0f) {
                BYTE r = static_cast<BYTE>(28 + (1.0f - ny) * 14);
                BYTE g = static_cast<BYTE>(42 + (1.0f - ny) * 24);
                BYTE b = static_cast<BYTE>(68 + (1.0f - ny) * 38);
                DWORD color = (0xFFu << 24) | (r << 16) | (g << 8) | b;

                // Два светящихся голубых трекпада Steam Controller
                float leftPad  = std::hypot(nx + 0.40f, ny + 0.02f);
                float rightPad = std::hypot(nx - 0.40f, ny + 0.02f);

                if (leftPad < 0.27f || rightPad < 0.27f) {
                    color = 0xFF38BDF8; // Яркий голубой акцент
                } else if (leftPad < 0.31f || rightPad < 0.31f) {
                    color = 0xFF0284C7; // Ободок трекпада
                }

                // Центральная кнопка Steam/Guide
                float centerBtn = std::hypot(nx, ny - 0.12f);
                if (centerBtn < 0.11f) {
                    color = 0xFFF8FAFC;
                }

                pixels[y * size + x] = color;
            } else {
                pixels[y * size + x] = 0x00000000;
            }
        }
    }

    HBITMAP hMask = CreateBitmap(size, size, 1, 1, nullptr);
    ICONINFO ii{};
    ii.fIcon = TRUE;
    ii.hbmColor = hColor;
    ii.hbmMask = hMask;

    HICON hIcon = CreateIconIndirect(&ii);
    DeleteObject(hColor);
    DeleteObject(hMask);
    return hIcon ? hIcon : LoadIcon(nullptr, IDI_APPLICATION);
}
