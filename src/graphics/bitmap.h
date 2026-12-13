#pragma once
#include <windows.h>
namespace retro {
inline BITMAPINFO info(int w, int h) {
    BITMAPINFO bi{};
    auto& b = bi.bmiHeader;
    b.biSize = sizeof b;
    b.biWidth = w;
    b.biHeight = -h;
    b.biPlanes = 1;
    b.biBitCount = 32;
    return bi;
}
void saveTest(const char* name, int w, int h, const void* data, int pitch);
} // namespace retro
