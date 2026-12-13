#include "ui/drawing.h"
#include "graphics/bitmap.h"
#include <fstream>
#include <vector>

using namespace std;

#pragma pack(push, 1)
struct Entry {
    BYTE w, h, pal, zero;
    WORD planes, bpp;
    DWORD size, offset;
};
#pragma pack(pop)
int main() {
    ofstream out("src/resources/WoptiMark.ico", ios::binary);
    WORD head[] = {0, 1, 4};
    out.write((char*)head, 6);
    int sizes[] = {64, 48, 32, 16};
    DWORD offset = 6 + 4 * sizeof(Entry);
    for (int n : sizes) {
        DWORD bytes = 40 + 4 * n * n + ((n + 31) / 32) * 4 * n;
        Entry item{BYTE(n), BYTE(n), 0, 0, 1, 32, bytes, offset};
        out.write((char*)&item, sizeof item);
        offset += bytes;
    }
    for (int n : sizes) {
        HDC dc = CreateCompatibleDC(nullptr);
        BITMAPINFO bi = retro::info(n, -n);
        void* bits = nullptr;
        auto bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        auto prev = SelectObject(dc, bmp);
        shellui::grad(dc, 0, 0, n, n, 0xff00ff, 0xff00ff);
        SetGraphicsMode(dc, GM_ADVANCED);
        float scale = n / 66.f;
        XFORM xf{scale, 0, 0, scale, 0, 0};
        SetWorldTransform(dc, &xf);
        shellui::logo(dc, 0, 5);
        GdiFlush();
        DWORD* p = (DWORD*)bits;
        int stride = (n + 31) / 32 * 4;
        vector<BYTE> mask(stride * n);
        for (int i = 0; i < n * n; i++) {
            if ((p[i] & 0xffffff) == 0xff00ff) {
                p[i] = 0;
                mask[(i / n) * stride + (i % n) / 8] |= 128 >> (i % 8);
            } else
                p[i] |= 0xff000000;
        }
        bi.bmiHeader.biHeight *= 2;
        out.write((char*)&bi.bmiHeader, 40);
        out.write((char*)p, 4 * n * n);
        out.write((char*)mask.data(), mask.size());
        SelectObject(dc, prev);
        DeleteObject(bmp);
        DeleteDC(dc);
    }
    return out.good() ? 0 : 1;
}
