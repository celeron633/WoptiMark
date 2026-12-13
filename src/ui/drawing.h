#pragma once
#include <windows.h>
namespace shellui {
void block(HDC dc, int x, int y, int w, int h, COLORREF color);
void monitorIcon(HDC dc, int x, int y);
void grad(HDC d, int x, int y, int w, int h, COLORREF a, COLORREF b, bool horiz = false);
void frame(HDC dc, int x, int y, int w, int h, COLORREF c);
void oval(HDC d, int x, int y, int w, int h, COLORREF c, COLORREF edge);
void logo(HDC d, int x, int y);
} // namespace shellui
