#include "graphics/capture.h"
#include "graphics/bitmap.h"
#include "core/check.h"
#include <cstring>

using namespace std;

namespace retro {
Pixels sourceImage(bool desktop) {
    Pixels p(SW * SH);
    if (!desktop) {
        for (int y = 0; y < SH; y++)
            for (int x = 0; x < SW; x++)
                p[y * SW + x] =
                    0xff000000 | ((x / 3) << 16) | ((y / 2) << 8) | (((x / 32 + y / 32) % 2) ? 230 : 80);
        return p;
    }
    auto bi = info(SW, SH);
    void* bits = nullptr;
    HDC screen = GetDC(nullptr), dc = CreateCompatibleDC(screen);
    auto bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    auto prev = SelectObject(dc, bmp);
    bool copied = bits && BitBlt(dc, 0, 0, SW, SH, screen, 0, 0, SRCCOPY);
    GdiFlush();
    if (copied)
        memcpy(p.data(), bits, p.size() * 4);
    SelectObject(dc, prev);
    DeleteObject(bmp);
    DeleteDC(dc);
    ReleaseDC(nullptr, screen);
    check(copied, "Desktop capture failed");
    return p;
}
} // namespace retro
