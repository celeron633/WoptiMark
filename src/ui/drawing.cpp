#include "ui/drawing.h"
#include <algorithm>
#include <cmath>

using namespace std;

namespace shellui {
void block(HDC dc, int x, int y, int w, int h, COLORREF color) {
    RECT rect{x, y, x + w, y + h};
    SetDCBrushColor(dc, color);
    FillRect(dc, &rect, (HBRUSH)GetStockObject(DC_BRUSH));
}
void monitorIcon(HDC dc, int x, int y) {
    block(dc, x + 3, y + 14, 10, 2, 0x949494);
    block(dc, x + 6, y + 11, 4, 3, 0x808080);
    block(dc, x, y, 16, 12, 0x818181);
    block(dc, x + 1, y + 1, 14, 10, 0xd7d7d7);
    for (int i = 0; i < 8; i++)
        block(dc, x + 2, y + 2 + i, 12, 1, RGB(170 - 17 * i, 222 - 10 * i, 250 - 6 * i));
    block(dc, x + 11, y + 10, 2, 1, RGB(24, 160, 16));
}
COLORREF mix(COLORREF a, COLORREF b, int i, int n) {
    return RGB(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * i / n,
               GetGValue(a) + (GetGValue(b) - GetGValue(a)) * i / n,
               GetBValue(a) + (GetBValue(b) - GetBValue(a)) * i / n);
}
void grad(HDC d, int x, int y, int w, int h, COLORREF a, COLORREF b, bool horiz) {
    int n = horiz ? w : h;
    for (int i = 0; i < n; i++)
        block(d, x + (horiz ? i : 0), y + (horiz ? 0 : i), horiz ? 1 : w, horiz ? h : 1,
              mix(a, b, i, max(n - 1, 1)));
}
void frame(HDC dc, int x, int y, int w, int h, COLORREF c) {
    RECT r{x, y, x + w, y + h};
    SetDCBrushColor(dc, c);
    FrameRect(dc, &r, (HBRUSH)GetStockObject(DC_BRUSH));
}
void oval(HDC d, int x, int y, int w, int h, COLORREF c, COLORREF edge) {
    auto b = SelectObject(d, GetStockObject(DC_BRUSH)), p = SelectObject(d, GetStockObject(DC_PEN));
    SetDCBrushColor(d, c);
    SetDCPenColor(d, edge);
    Ellipse(d, x, y, x + w, y + h);
    SelectObject(d, p);
    SelectObject(d, b);
}
void logo(HDC d, int x, int y) {
    grad(d, x + 12, y + 47, 33, 7, 0xffffff, 0x938575);
    frame(d, x + 12, y + 47, 33, 7, 0x69553d);
    grad(d, x + 21, y + 40, 15, 10, 0x736a5d, 0xeae2d2);
    grad(d, x, y, 57, 44, 0xffffff, 0x998571);
    frame(d, x, y, 57, 44, 0x623912);
    frame(d, x + 4, y + 4, 49, 34, 0x504030);
    grad(d, x + 5, y + 5, 47, 32, RGB(0, 99, 218), RGB(152, 236, 255));
    for (int i = 0; i < 47; i++) {
        int h = int(8 + 4 * sin(i * .1f));
        grad(d, x + 5 + i, y + 37 - h, 1, h, RGB(198, 245, 63), RGB(29, 142, 27));
    }
    block(d, x + 46, y + 40, 5, 2, 0x28f131);
    oval(d, x + 34, y + 24, 31, 31, 0xf9fbfa, 0x624427);
    oval(d, x + 36, y + 26, 27, 27, 0xf7f4e8, 0xbeafa1);
    for (int i = 0; i <= 12; i++) {
        double a = (i - 6) * .31;
        block(d, x + 49 + int(10 * sin(a)), y + 39 - int(10 * cos(a)), 2, 2,
              i < 9 ? 0xa77718 : 0x192bce);
    }
    for (int i = 0; i < 9; i++)
        block(d, x + 48 + i, y + 39 - i, 2, 2, 0x1526dc);
    oval(d, x + 46, y + 37, 7, 7, 0x867666, 0x463520);
}
} // namespace shellui
