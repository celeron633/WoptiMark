#include "graphics/display.h"
#include "graphics/bitmap.h"
#include "core/check.h"
#include <chrono>
#include <algorithm>
#include "graphics/renderer.h"
#include "core/events.h"
#include "core/score.h"
#include <zlib.h>
#include <cstdio>
#include <cstring>
#include <string>

using namespace std;

using Clock = std::chrono::steady_clock;
inline double elapsed(Clock::time_point t) {
    return std::chrono::duration<double>(Clock::now() - t).count();
}

static void pump(HWND w) {
    events::poll();
    MSG m;
    while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    check(IsWindow(w) && !(GetAsyncKeyState(VK_ESCAPE) & 0x8000), "Cancelled");
}
static void waitFrames(HWND w, int milliseconds) {
    DWORD start = GetTickCount();
    do {
        pump(w);
        Sleep(8);
    } while (GetTickCount() - start < DWORD(milliseconds));
}
int runDisplay(int overrideBonus, bool visible, bool desktop, bool demo, bool diagnostic) {
    using namespace retro;
    const bool live = visible && desktop;
    check(!diagnostic || !live, "Diagnostics require a test pattern");
    auto picture = sourceImage(live);
    WNDCLASSW wc{};
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpfnWndProc = DefWindowProcW;
    wc.lpszClassName = L"WoptiMarkDemo";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    check(RegisterClassW(&wc) != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS,
          "Window class failed");
    constexpr int width = W, height = H + 20;
    RECT r = {0, 0, width, height};
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN;
    AdjustWindowRect(&r, style, FALSE);
    int ww = r.right - r.left, wh = r.bottom - r.top;
    HWND w = CreateWindowExW(
        0, wc.lpszClassName, L"Windows优化大师显示卡和内存测试一：像素扫描和填充",
        style | (visible ? WS_VISIBLE : 0), (GetSystemMetrics(SM_CXSCREEN) - ww) / 2,
        (GetSystemMetrics(SM_CYSCREEN) - wh) / 2, ww, wh, nullptr, nullptr, wc.hInstance, nullptr);
    check(w != nullptr, "Window unavailable");
    struct CloseWindowOnExit {
        HWND handle;
        ~CloseWindowOnExit() {
            if (IsWindow(handle))
                DestroyWindow(handle);
        }
    } cleanup{w};
    pump(w);
    HDC dc = GetDC(w), mem = CreateCompatibleDC(dc);
    auto bi = info(width, height);
    void* raw = nullptr;
    HBITMAP bitmap = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &raw, nullptr, 0);
    check(bitmap && raw, "DIB allocation failed");
    auto old = SelectObject(mem, bitmap);
    int pixelSum = 0, loops = 0, zipSum = 0;
    struct Resources {
        HWND w;
        HDC dc, mem;
        HGDIOBJ old, bmp;
        HFONT font = nullptr;
        HPEN pen = nullptr;
        HBRUSH brush = nullptr;
        void release() {
            if (!dc)
                return;
            SelectObject(mem, old);
            DeleteObject(bmp);
            DeleteDC(mem);
            ReleaseDC(w, dc);
            dc = nullptr;
            if (font)
                DeleteObject(font);
            if (pen)
                DeleteObject(pen);
            if (brush)
                DeleteObject(brush);
        }
        ~Resources() { release(); }
    } resources{w, dc, mem, old, bitmap};
    events::send(events::Pixels, 0);
    for (int pass = 0; pass < 2; pass++) {
        DWORD t = GetTickCount();
        for (int frame = 0; frame <= 300; frame++) {
            if (frame % 10 == 0) {
                wchar_t text[96];
                swprintf_s(text, L"Windows优化大师显示卡和内存测试一: 像素扫描和填充测试 (填充帧数: %d)",
                           frame);
                SetWindowTextW(w, text);
                pump(w);
            }
            for (int y = height - 1; y > 0; --y) {
                volatile DWORD* row = (DWORD*)raw + y * width;
                for (int x = width - 1; x > 0; --x)
                    row[x] = DWORD(x) * frame * frame;
            }
            BitBlt(dc, 0, 0, width, height, mem, 0, 0, SRCCOPY);
            if (demo)
                Sleep(2);
        }
        pixelSum += GetTickCount() - t;
    }
    // The final pixel frame is the initial background of the scroll test.
    if (diagnostic && !live)
        saveTest("stripes.bmp", width, height, raw, width * 4);
    HDC g = visible ? dc : mem;
    SetTextColor(g, RGB(255, 255, 0));
    SetBkMode(g, TRANSPARENT);
    HFONT font = CreateFontW(-MulDiv(14, GetDeviceCaps(dc, LOGPIXELSY), 72), 0, 0, 0, FW_NORMAL, 0, 0, 0,
                             DEFAULT_CHARSET, 0, 0, 0, 0, L"Microsoft YaHei");
    HPEN pen = CreatePen(PS_DASHDOTDOT, 1, RGB(0, 0, 255));
    HBRUSH brush = CreateHatchBrush(HS_HORIZONTAL, RGB(255, 0, 0));
    resources.font = font;
    resources.pen = pen;
    resources.brush = brush;
    events::send(events::Curves, 0);
    auto of = SelectObject(g, font), op = SelectObject(g, pen), ob = SelectObject(g, brush);
    TEXTMETRICW tm{};
    GetTextMetricsW(g, &tm);
    int dy = tm.tmHeight, dx = 0;
    DWORD start = GetTickCount();
    do {
        ++loops;
        dx += 2;
        if (dx > 50)
            dx = -dx;
        wchar_t caption[100];
        swprintf_s(caption, L"Windows优化大师显示卡和内存测试二: 文本和曲线测试 (填充帧数: %d)", loops);
        SetWindowTextW(w, caption);
        const wchar_t msg[] = L"Windows优化大师文本和曲线测试";
        TextOutW(g, 80, height - dy, msg, _countof(msg) - 1);
        if (visible)
            ScrollWindow(w, dx, -dy, nullptr, nullptr);
        else {
            BitBlt(g, dx, -dy, width, height, g, 0, 0, SRCCOPY);
            PatBlt(g, 0, height - dy, width, dy, BLACKNESS);
            PatBlt(g, dx > 0 ? 0 : width + dx, 0, abs(dx), height, BLACKNESS);
        }
        Ellipse(g, 80, dy, width - 100, height - dy);
        UpdateWindow(w);
        if (loops % 32 == 0)
            pump(w);
        if (demo)
            waitFrames(w, loops < 3 ? 250 : 10);
        if (diagnostic && loops == 277) {
            GdiFlush();
            saveTest("curves.bmp", width, height, raw, width * 4);
        }
    } while (GetTickCount() - start <= 5000);
    SelectObject(g, of);
    SelectObject(g, op);
    SelectObject(g, ob);
    events::send(events::Capture, 0);
    SetWindowTextW(w, L"Windows优化大师显示卡和内存测试三: 抓屏、图片压缩/解压、图片输出速度测试");
    auto shot = info(SW, SH);
    SetStretchBltMode(dc, COLORONCOLOR);
    for (int i = 0; i < 16; i++) {
        DWORD t = GetTickCount();
        constexpr DWORD payload = SW * SH * 4, offset = 54;
        vector<BYTE> bmp(offset + payload);
        BITMAPFILEHEADER fh = {0x4d42, DWORD(bmp.size()), 0, 0, offset};
        memcpy(bmp.data(), &fh, sizeof fh);
        memcpy(bmp.data() + sizeof fh, &shot.bmiHeader, 40);
        auto captured = sourceImage(live);
        memcpy(bmp.data() + offset, captured.data(), payload);
        uLongf len = compressBound(bmp.size()), size = bmp.size();
        vector<BYTE> z(len);
        check(compress(z.data(), &len, bmp.data(), size) == Z_OK &&
                  uncompress(bmp.data(), &size, z.data(), len) == Z_OK,
              "ZIP error");
        memcpy(picture.data(), bmp.data() + offset, payload);
        StretchDIBits(dc, 0, 0, width, height, 0, 0, SW, SH, picture.data(), &shot, DIB_RGB_COLORS,
                      SRCCOPY);
        pump(w);
        zipSum += GetTickCount() - t;
    }
    if (visible)
        waitFrames(w, demo ? 2400 : 900);
    resources.release();
    HWND panel = CreateWindowW(L"STATIC", nullptr, WS_CHILD | WS_VISIBLE | SS_BLACKRECT, 0, 0, W, H, w,
                               nullptr, wc.hInstance, nullptr);
    HWND bar =
        CreateWindowW(L"STATIC", nullptr, WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE | SS_LEFTNOWORDWRAP, 0,
                      H, W, 20, w, nullptr, wc.hInstance, nullptr);
    check(panel && bar, "3D viewport unavailable");
    SendMessageW(bar, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    int bonus = 0;
    {
        Renderer gpu(panel, picture);
        wstring card;
        for (unsigned char c : string(gpu.adapter.Description))
            card += wchar_t(c);
        bool seen = true, smooth = false, missingLight = false;
        const bool prompt = visible && !demo && overrideBonus < 0;
        auto ask = [&](const wchar_t* message) {
            events::poll();
            bool answer =
                MessageBoxW(w, message, L"WoptiMark · Direct3D", MB_YESNO | MB_ICONQUESTION) == IDYES;
            events::poll();
            return answer;
        };
        for (int scene = 0; scene < 2; scene++) {
            auto began = Clock::now();
            double last = 0;
            int frames = 0;
            double duration = visible ? 15. : .6;
            const wchar_t* name = scene ? L"Direct3D光照映射(Lightmaps)测试" : L"Direct3D凹凸映射测试";
            SetWindowTextW(w, name);
            do {
                pump(w);
                double t = elapsed(began);
                gpu.frame(scene, float(t));
                frames++;
                if (frames == 1 || t - last >= .4) {
                    events::send(scene ? events::Lighting : events::Bump, int(100 * t / duration));
                    wchar_t title[220], status[300];
                    double fps = frames / elapsed(began);
                    swprintf_s(title, L"Windows优化大师显卡和内存测试: %s   %.2f 帧/秒 (800×553×32)",
                               name, fps);
                    swprintf_s(status, L"  %s          %.2f 帧/秒          %s        %s", name, fps,
                               scene ? (gpu.multi ? L"方式: 多层材质贴图" : L"方式: 多重渲染")
                                     : (gpu.bump ? L"硬件凹凸映射" : L"网格模拟"),
                               card.c_str());
                    SetWindowTextW(w, title);
                    SetWindowTextW(bar, status);
                    last = t;
                }
            } while (elapsed(began) < duration);
            printf("%s %.2f fps\n", scene ? "Lightmaps" : "BumpMapping", frames / elapsed(began));
            if (!demo)
                events::scoreValue(scene ? events::Light : events::Lens, frames / elapsed(began));
            if (prompt) {
                events::send(events::Confirm, scene);
                if (scene == 0) {
                    seen = ask(L"说明：您是否看到了一个移动的透镜？");
                    if (seen)
                        smooth = !ask(L"说明：在透镜移动时，您是否发现有停滞或丢帧现象？");
                } else
                    missingLight = !ask(L"说明：您是否看到了一个光影移动的旋转截屏图片？");
            }
            if (diagnostic) {
                if (!scene)
                    gpu.frame(false, .86f, "lens.bmp");
                else {
                    gpu.frame(true, 1.f, "lights.bmp");
                    gpu.frame(true, 3.6f, "rotate.bmp");
                }
            }
        }
        bonus = directPoints(gpu.bump, seen, smooth, gpu.multi, missingLight);
    }
    DestroyWindow(w);
    if (demo) {
        puts("演示结束，未计分");
        return 0;
    }
    if (overrideBonus >= 0)
        bonus = overrideBonus;
    int v = score::display(pixelSum, loops, zipSum, bonus);
    printf("像素合计 %d ms  GDI %d 次  BMP/ZIP 合计 %d ms  D3D %+d\n", pixelSum, loops, zipSum, bonus);
    events::scoreValue(events::Gpu, v);
    printf("显卡 / 内存  %d\n", max(0, v));
    return v;
}
