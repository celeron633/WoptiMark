#include "ui/machines.h"
#include "ui/drawing.h"
#include "core/reference.h"
#include "core/check.h"
#include "graphics/bitmap.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace std;

namespace machines {
using shellui::block;
using shellui::monitorIcon;
struct List {
    vector<Row> rows = load();
    int selected = 0, open = -1, hover = -1;
    bool keyboard = false;
    static constexpr int width = 802, top = 38, line = 24, detail = 130;
    int height() const { return top + int(rows.size()) * line + 42 + (open >= 0 ? detail : 0); }
    int y(int i) const { return top + i * line + ((open >= 0 && open < i) ? detail : 0); }
    int hit(int py) const {
        for (int i = 0; i < int(rows.size()); i++)
            if (py >= y(i) && py < y(i) + line)
                return i;
        return -1;
    }
    void draw(HDC dc) {
        block(dc, 0, 0, width, height(), RGB(255, 255, 255));
        block(dc, 0, 0, width, 31, RGB(235, 235, 235));
        HFONT font =
            CreateFontW(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, L"Tahoma");
        auto prev = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        auto text = [&](int x, int py, int end, const wstring& s, COLORREF c = RGB(0, 0, 0)) {
            RECT box{x, py, end, py + line};
            SetTextColor(dc, c);
            DrawTextW(dc, s.c_str(), -1, &box,
                      DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        };
        text(16, 3, 355, L"参考机型");
        text(514, 3, 572, L"总分");
        text(583, 3, width, L"总体性能评估");
        const COLORREF colors[] = {RGB(72, 237, 80),   RGB(34, 239, 99),   RGB(26, 239, 109),
                                   RGB(0, 238, 127),   RGB(253, 240, 141), RGB(250, 240, 139),
                                   RGB(238, 241, 129), RGB(168, 239, 164), RGB(164, 239, 167)};
        for (int i = 0; i < int(rows.size()); ++i) {
            const auto& r = rows[i];
            int a = y(i);
            if (i == hover || (keyboard && selected == i))
                block(dc, 0, a, width, line, RGB(225, 241, 254));
            block(dc, 13, a + 6, 12, 12, 0x999999);
            block(dc, 14, a + 7, 10, 10, 0xfafafa);
            block(dc, 16, a + 11, 6, 2, 0x835533);
            if (i != open)
                block(dc, 18, a + 9, 2, 6, 0x835533);
            monitorIcon(dc, 35, a + 4);
            text(60, a, 505, wide(r[0]));
            text(514, a, 573, wide(r[1]));
            int length = int(lround(stod(r[1]) * .52));
            block(dc, 583, a + 3, length, 18, RGB(95, 125, 249));
            if (length > 2)
                block(dc, 584, a + 4, length - 2, 16, colors[i]);
            if (i != open)
                continue;
            a += line;
            block(dc, 39, a, width - 51, detail - 4, RGB(246, 250, 255));
            block(dc, 39, a, 1, detail - 4, RGB(164, 191, 224));
            auto item = [&](int j, const wchar_t* label, int index, int score) {
                int py = a + 3 + line * j;
                text(60, py, 166, label, RGB(37, 78, 128));
                text(167, py, 672, wide(r[index]));
                if (score >= 0)
                    text(684, py, 780, wide(r[score]) + L" 分");
            };
            item(0, L"CPU 和内存", 2, 3);
            text(167, a + 3 + line, 785,
                 L"整数浮点  " + wide(r[10]) + L"     单线程 π  " + wide(r[11]) + L"     双线程 π  " +
                     wide(r[12]) + L"     四线程 π  " + wide(r[13]));
            item(2, L"显卡和内存", 4, 5);
            item(3, L"硬盘", 6, 7);
            item(4, L"主板", 14, -1);
            text(509, a + 3 + line * 4, 780, L"读取  " + wide(r[8]) + L"      写入  " + wide(r[9]));
        }
        text(34, height() - 35, width - 6,
             L"备注：各项分数越大越好；评估结果仅反映系统的常规运行性能，并不简单等同于3D游戏速度。");
        SelectObject(dc, prev);
        DeleteObject(font);
    }
    void resize(HWND w) {
        RECT r{0, 0, width, height()};
        AdjustWindowRect(&r, GetWindowLongW(w, GWL_STYLE), FALSE);
        RECT pos, area;
        GetWindowRect(w, &pos);
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
        int h = r.bottom - r.top;
        SetWindowPos(w, nullptr, pos.left, max(area.top, min(pos.top, area.bottom - h)),
                     r.right - r.left, h, SWP_NOZORDER | SWP_NOACTIVATE);
        InvalidateRect(w, nullptr, FALSE);
    }
    static LRESULT CALLBACK wnd(HWND w, UINT msg, WPARAM key, LPARAM l) {
        if (msg == WM_NCCREATE)
            SetWindowLongPtrW(w, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l)->lpCreateParams);
        auto self = (List*)GetWindowLongPtrW(w, GWLP_USERDATA);
        if (!self)
            return DefWindowProcW(w, msg, key, l);
        auto& v = *self;
        switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            auto dc = BeginPaint(w, &ps);
            auto mem = CreateCompatibleDC(dc);
            auto bmp = CreateCompatibleBitmap(dc, width, v.height());
            auto old = SelectObject(mem, bmp);
            v.draw(mem);
            BitBlt(dc, 0, 0, width, v.height(), mem, 0, 0, SRCCOPY);
            SelectObject(mem, old);
            DeleteObject(bmp);
            DeleteDC(mem);
            EndPaint(w, &ps);
            return 0;
        }
        case WM_MOUSEMOVE:
        case WM_MOUSELEAVE: {
            int i = msg == WM_MOUSELEAVE ? -1 : v.hit(short(HIWORD(l)));
            if (i >= 0) {
                SetCursor(LoadCursor(nullptr, IDC_HAND));
                TRACKMOUSEEVENT tm{sizeof tm, TME_LEAVE, w, 0};
                TrackMouseEvent(&tm);
            }
            if (v.hover != i) {
                v.hover = i;
                InvalidateRect(w, nullptr, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONDOWN: {
            int i = v.hit(short(HIWORD(l)));
            if (i < 0)
                return 0;
            v.keyboard = false;
            v.selected = i;
            v.open = v.open == i ? -1 : i;
            v.hover = -1;
            v.resize(w);
            return 0;
        }
        case WM_KEYDOWN:
            if (key == VK_ESCAPE) {
                DestroyWindow(w);
                return 0;
            }
            v.keyboard = true;
            v.hover = -1;
            if (key == VK_UP)
                v.selected = max(0, v.selected - 1);
            if (key == VK_DOWN)
                v.selected = min(int(v.rows.size()) - 1, v.selected + 1);
            if (key == VK_LEFT)
                v.open = -1;
            if (key == VK_RIGHT)
                v.open = v.selected;
            if (key == VK_RETURN || key == VK_SPACE)
                v.open = v.open == v.selected ? -1 : v.selected;
            v.resize(w);
            return 0;
        }
        return DefWindowProcW(w, msg, key, l);
    }
    void show(bool verify = false) {
        WNDCLASSW wc{};
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpfnWndProc = wnd;
        wc.lpszClassName = L"WoptiReference";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        check(RegisterClassW(&wc) != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS,
              "Reference window class");
        HWND w = CreateWindowW(wc.lpszClassName, L"WoptiMark  7.79   ·   参考机对照",
                               WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                               (GetSystemMetrics(SM_CXSCREEN) - width) / 2,
                               (GetSystemMetrics(SM_CYSCREEN) - height() - detail) / 2, width, height(),
                               nullptr, nullptr, wc.hInstance, this);
        check(w != nullptr, "Reference window");
        resize(w);
        if (verify) {
            for (int i = 0; i < int(rows.size()); i++) {
                SendMessageW(w, WM_LBUTTONDOWN, 0, MAKELPARAM(19, y(i) + 10));
                check(open == i && hit(y(i) + line + 1) == -1, "Row expansion");
                SendMessageW(w, WM_KEYDOWN, VK_LEFT, 0);
                check(open == -1, "Row collapse");
            }
            SendMessageW(w, WM_KEYDOWN, VK_RIGHT, 0);
            auto bi = retro::info(width, height());
            void* raw = nullptr;
            auto mem = CreateCompatibleDC(nullptr);
            auto bmp = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &raw, nullptr, 0);
            check(bmp && raw, "Preview bitmap");
            auto old = SelectObject(mem, bmp);
            draw(mem);
            GdiFlush();
            retro::saveTest("reference.bmp", width, height(), raw, width * 4);
            SelectObject(mem, old);
            DeleteObject(bmp);
            DeleteDC(mem);
            SendMessageW(w, WM_KEYDOWN, VK_ESCAPE, 0);
            check(!IsWindow(w), "Close");
            puts("Reference UI PASS");
            return;
        }
        ShowWindow(w, SW_SHOW);
        UpdateWindow(w);
        MSG m;
        while (IsWindow(w) && GetMessageW(&m, nullptr, 0, 0) > 0) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
};

void show(bool verify) {
    List{}.show(verify);
}
} // namespace machines
