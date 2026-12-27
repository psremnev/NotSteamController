#pragma once
#include <Windows.h>
#include <cmath>
#include <algorithm>

inline HICON CreateControllerAppIcon(int size = 64) {
    BITMAPV5HEADER bi{};
    bi.bV5Size = sizeof(BITMAPV5HEADER);
    bi.bV5Width = size;
    bi.bV5Height = -size;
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

    auto distSeg = [](float px, float py, float ax, float ay, float bx, float by) {
        float vx = bx - ax, vy = by - ay;
        float wx = px - ax, wy = py - ay;
        float t = std::clamp((wx * vx + wy * vy) / (vx * vx + vy * vy), 0.0f, 1.0f);
        return std::hypot(px - (ax + t * vx), py - (ay + t * vy));
    };

    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            float nx = (x - half + 0.5f) / half;
            float ny = (y - half + 0.5f) / half;
            float r = std::hypot(nx, ny);

            if (r <= 0.94f) {
                float t = std::clamp((ny + 0.94f) / 1.88f, 0.0f, 1.0f);
                BYTE red   = static_cast<BYTE>(18 + t * 12);
                BYTE green = static_cast<BYTE>(32 + t * 118);
                BYTE blue  = static_cast<BYTE>(58 + t * 185);
                DWORD col = (0xFFu << 24) | (red << 16) | (green << 8) | blue;

                // Элементы кривошипа Steam
                float c1x = 0.24f, c1y = -0.22f;
                float c2x = -0.10f, c2y = 0.30f;
                float c3x = -0.78f, c3y = 0.02f;

                float d1 = std::hypot(nx - c1x, ny - c1y);
                float d2 = std::hypot(nx - c2x, ny - c2y);
                float arm1 = distSeg(nx, ny, c1x, c1y, c2x, c2y);
                float arm2 = distSeg(nx, ny, c2x, c2y, c3x, c3y);

                bool isWhite = (d1 <= 0.33f && d1 >= 0.17f) || (d1 <= 0.10f) ||
                               (d2 <= 0.22f && d2 >= 0.11f) || (arm1 <= 0.085f) || (arm2 <= 0.075f);
                if (isWhite) col = 0xFFFFFFFF;

                // Красное кольцо и диагональная перечёркивающая линия (NotSteam)
                float slash = distSeg(nx, ny, -0.62f, -0.62f, 0.62f, 0.62f);
                if (slash <= 0.095f || (r >= 0.80f && r <= 0.94f)) {
                    col = 0xFFEF4444; // Яркий красный акцент
                }

                pixels[y * size + x] = col;
            } else {
                pixels[y * size + x] = 0x00000000;
            }
        }
    }

    HBITMAP hMask = CreateBitmap(size, size, 1, 1, nullptr);
    ICONINFO ii{ TRUE, 0, 0, hMask, hColor };
    HICON hIcon = CreateIconIndirect(&ii);
    DeleteObject(hColor);
    DeleteObject(hMask);
    return hIcon ? hIcon : LoadIcon(nullptr, IDI_APPLICATION);
}
