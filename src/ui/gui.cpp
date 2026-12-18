#include "ui/gui.h"
#include "ui/drawing.h"
#include "ui/machines.h"
#include "core/events.h"
#include "core/results.h"
#include "core/check.h"
#include "core/reference.h"
#include "core/score.h"
#include "benchmarks/cpu.h"
#include "benchmarks/disk.h"
#include "graphics/display.h"
#include "graphics/bitmap.h"
#include <windowsx.h>
#include <intrin.h>
#include <filesystem>
#include <thread>
#include <cstring>
#include <cstdio>

using namespace std;

namespace shellui {

constexpr int W = 850, H = 568;
constexpr COLORREF navy = RGB(0, 55, 133), blue = RGB(0, 64, 193), ink = RGB(22, 38, 58);
enum Cmd {
    All = 101,
    CPU,
    GPU,
    Disk,
    Compare,
    Demo,
    Copy,
    Clear,
    Help,
    Exit,
    Pattern,
    Stop,
    Start,
    RunCPU,
    RunGPU,
    RunDisk
};
struct Button {
    int id, x, y, w, h;
    const wchar_t* name;
};
constexpr Button buttons[] = {
    {All, 15, 127, 157, 33, L"全部测试"},       {CPU, 15, 160, 157, 33, L"CPU 和内存"},
    {GPU, 15, 193, 157, 33, L"显卡和内存"},     {Disk, 15, 226, 157, 33, L"硬盘性能"},
    {Compare, 15, 306, 157, 32, L"参考机对照"}, {Demo, 15, 338, 157, 32, L"显卡怀旧演示"},
    {Copy, 15, 370, 157, 32, L"复制成绩"},      {Clear, 15, 402, 157, 32, L"清空成绩"},
    {Help, 15, 472, 157, 30, L"使用帮助"},      {Exit, 15, 502, 157, 30, L"退出程序"},
    {RunCPU, 738, 181, 85, 24, L"单项测试"},    {RunGPU, 738, 304, 85, 24, L"单项测试"},
    {RunDisk, 738, 385, 85, 24, L"单项测试"},   {Pattern, 205, 500, 248, 29, L"用测试图代替桌面截图"},
    {Start, 689, 495, 140, 36, L"开始全部测试"}};
void icon(HDC d, int x, int y, int id) {
    const COLORREF border = RGB(59, 82, 129);
    if (id == All || id == Start) {
        oval(d, x, y, 21, 21, RGB(59, 166, 24), RGB(23, 99, 10));
        oval(d, x + 3, y + 2, 15, 8, RGB(144, 224, 76), RGB(113, 210, 56));
        for (int i = 0; i < 9; i++)
            block(d, x + 7 + i, y + 5 + i * 5 / 8, 1, 11 - 2 * (i * 5 / 8), RGB(255, 255, 255));
    } else if (id == CPU || id == GPU) {
        for (int i = 2; i < 20; i += 3) {
            block(d, x + i, y, 2, 21, 0x648cae);
            block(d, x, y + i, 21, 2, 0x648cae);
        }
        grad(d, x + 2, y + 2, 17, 17, id == CPU ? RGB(98, 193, 97) : RGB(62, 167, 244), RGB(20, 78, 89));
        frame(d, x + 2, y + 2, 17, 17, border);
        grad(d, x + 6, y + 6, 9, 9, 0xfafafa, 0x949093);
        frame(d, x + 5, y + 5, 11, 11, 0x524944);
    } else if (id == Disk) {
        grad(d, x, y + 3, 22, 15, 0xfcfcfc, 0x98918a);
        frame(d, x, y + 3, 22, 15, border);
        grad(d, x + 1, y + 13, 20, 6, 0x928578, 0x393030);
        block(d, x + 15, y + 15, 4, 2, 0x50ff9c);
        oval(d, x + 4, y + 4, 13, 8, 0xdcd7cf, 0xaaa199);
        oval(d, x + 9, y + 6, 4, 4, 0x888888, 0xffffff);
    } else if (id == Compare || id == Copy || id == Clear) {
        if (id == Copy) {
            block(d, x, y + 1, 15, 17, 0xffffff);
            frame(d, x, y + 1, 15, 17, border);
            x += 4;
            y += 2;
        }
        grad(d, x + 2, y + 1, 16, 19, 0xffffff, 0xefe4d2);
        frame(d, x + 2, y + 1, 16, 19, border);
        for (int i = 0; i < 3; i++)
            block(d, x + 5, y + 5 + 4 * i, id == Compare ? 10 - i * 2 : 10, 2,
                  i == 1 ? 0x2ca937 : 0xcb7634);
        if (id == Clear)
            for (int i = 0; i < 10; i++) {
                block(d, x + 10 + i, y + 11 + i, 3, 2, 0x1822e9);
                block(d, x + 10 + i, y + 20 - i, 3, 2, 0x1822e9);
            }
    } else if (id == Demo) {
        monitorIcon(d, x + 2, y + 2);
        for (int i = 0; i < 3; i++)
            block(d, x + 6 + 3 * i, y + 5, 3, 6,
                  RGB(i == 0 ? 255 : 0, i == 1 ? 245 : 0, i == 2 ? 255 : 0));
    } else {
        oval(d, x, y, 20, 20, id == Help ? 0xe17621 : 0x1c43d7, border);
        if (id == Help) {
            SetBkMode(d, TRANSPARENT);
            SetTextColor(d, 0xffffff);
            TextOutW(d, x + 6, y + 2, L"?", 1);
        } else
            for (int i = 0; i < 9; i++) {
                block(d, x + 5 + i, y + 5 + i, 2, 2, 0xffffff);
                block(d, x + 5 + i, y + 13 - i, 2, 2, 0xffffff);
            }
    }
}
struct Fonts {
    HFONT normal, bold, captionFont, brand, number;
    Fonts() {
        auto make = [](int size, int weight, const wchar_t* name, bool italic = false) {
            return CreateFontW(-size, 0, 0, 0, weight, italic, 0, 0, DEFAULT_CHARSET, 0, 0,
                               CLEARTYPE_QUALITY, 0, name);
        };
        normal = make(14, 400, L"Microsoft YaHei UI");
        bold = make(14, 700, L"Microsoft YaHei UI");
        captionFont = make(13, 400, L"Microsoft YaHei UI");
        brand = make(33, 700, L"Trebuchet MS", true);
        number = make(24, 700, L"Tahoma");
    }
    ~Fonts() {
        for (auto f : {normal, bold, captionFont, brand, number})
            DeleteObject(f);
    }
};
void text(HDC d, HFONT f, int x, int y, int w, int h, const wstring& s, COLORREF color = ink,
          UINT align = DT_LEFT) {
    RECT box{x, y, x + w, y + h};
    auto prev = SelectObject(d, f);
    SetTextColor(d, color);
    SetBkMode(d, TRANSPARENT);
    DrawTextW(d, s.c_str(), -1, &box,
              align | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    SelectObject(d, prev);
}
wstring number(double n, int digits = 1) {
    wchar_t s[64];
    swprintf_s(s, L"%.*f", digits, n);
    return s;
}
wstring hardware() {
    int data[4]{};
    char brand[49] = {};
    __cpuid(data, 0x80000000);
    if (unsigned(data[0]) >= 0x80000004u)
        for (int i = 0; i < 3; i++) {
            __cpuid(data, 0x80000002 + i);
            memcpy(brand + 16 * i, data, 16);
        }
    MEMORYSTATUSEX m{sizeof m};
    GlobalMemoryStatusEx(&m);
    DISPLAY_DEVICEW v{sizeof v};
    for (int i = 0; EnumDisplayDevicesW(nullptr, i, &v, 0); i++)
        if (v.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE)
            break;
    wstring cpu = machines::wide(brand);
    cpu.erase(0, cpu.find_first_not_of(L" "));
    cpu.erase(cpu.find_last_not_of(L" ") + 1);
    ULONGLONG kb = 0;
    double gb = GetPhysicallyInstalledSystemMemory(&kb) ? kb / 1048576. : m.ullTotalPhys / 1073741824.;
    return cpu + L"  /  " + number(gb, 0) + L" GB  /  " + v.DeviceString;
}
struct Main {
    Fonts f;
    HWND w = nullptr;
    wstring machine = hardware(), status = L"就绪";
    int task = 0, progress = 0;
    bool pattern = false, closing = false;
    atomic<bool> stop{false};
    thread worker;
    string error;
    results::Scores scores;
    results::Values& values = scores.values;
    bool saveFailed = false;
    explicit Main(const filesystem::path& path) : scores(path) {
        if (!scores.load())
            status = L"部分成绩无法读取，重新测试后可更新";
        else if (has(events::Cpu) || has(events::Disk) || has(events::Gpu))
            status = L"已恢复上次保存的成绩";
    }
    bool has(int i) const { return !isnan(values[i]); }
    double total() const {
        return score::total(values[events::Cpu], values[events::Disk],
                            has(events::Gpu) ? int(values[events::Gpu]) : 0);
    }
    bool complete() const { return has(events::Cpu) && has(events::Disk) && has(events::Gpu); }
    wstring result(int i) const {
        if (!has(i))
            return L"—";
        double n = values[i];
        if (i == events::Cpu)
            n = min(n, 2600.);
        if (i == events::Disk)
            n = min(n, 150.);
        if (i == events::Gpu)
            n = max(0., n);
        if (i == events::Lens || i == events::Light)
            return number(n, 2) + L" 帧/秒";
        return number(n, i >= events::Cpu && i <= events::Disk ? 1 : 0);
    }
    void paintButton(HDC dc, const Button& b, bool pressed = false, bool focus = false,
                     bool disabled = false) {
        int x = b.x, y = b.y, h = b.h, width = b.w;
        bool hot = GetPropW(GetDlgItem(w, b.id), L"hover") && !disabled;
        COLORREF c = disabled ? 0x988d82 : hot ? 0xcb4500 : blue;
        if (b.id <= Exit) {
            block(dc, x, y, width, h, hot ? 0xfff6e8 : RGB(220, 233, 255));
            if (hot)
                frame(dc, x, y, width, h, 0xe3b891);
            icon(dc, x + 12, y + (h - 21) / 2, b.id);
            text(dc, b.id == All ? f.bold : f.normal, x + 43 + pressed, y + pressed, width - 45, h,
                 b.name, c);
        } else if (b.id == Pattern) {
            block(dc, x, y, width, h, 0xf1f5f7);
            block(dc, x + 2, y + 8, 14, 14, 0xffffff);
            frame(dc, x + 2, y + 8, 14, 14, 0x906943);
            if (pattern)
                text(dc, f.bold, x + 2, y, 20, h, L"√", 0x187b15);
            text(dc, f.captionFont, x + 23, y, width - 23, h, b.name, disabled ? c : ink);
        } else if (b.id == Start) {
            block(dc, x, y, width, h, 0xf1f5f7);
            grad(dc, x + 1, y + 1, width - 2, h - 2, pressed ? 0xd5bea6 : 0xffffff, 0xdcdad0);
            frame(dc, x, y, width, h, 0x80421a);
            frame(dc, x + 2, y + 2, width - 4, h - 4, hot ? 0x2897fa : 0xfacf98);
            if (task)
                block(dc, x + 15, y + 11, 14, 14, 0x253ae0);
            else
                icon(dc, x + 12, y + 7, Start);
            text(dc, f.bold, x + 40 + pressed, y + pressed, width - 42, h, task ? L"停止测试" : b.name,
                 navy);
        } else {
            block(dc, x, y, width, h, hot ? 0xffffff : 0xfbeeda);
            text(dc, f.captionFont, x, y + pressed, width, h, b.name, c, DT_CENTER);
            if (hot)
                block(dc, x + 17, y + h - 4, 51, 1, c);
        }
        if (focus) {
            RECT r{x + 3, y + 3, x + width - 3, y + h - 3};
            DrawFocusRect(dc, &r);
        }
    }
    void draw(HDC d) {
        block(d, 0, 0, W, H, 0xf1f5f7);
        grad(d, 0, 0, W, 78, RGB(42, 143, 241), RGB(12, 69, 173));
        for (int x = 0; x < W; x++) {
            int a = int(57 + 13 * sin(x * .007 + 1)), b = int(59 + 14 * sin(x * .0075 + 2));
            grad(d, x, a, 1, 78 - a, RGB(57, 145, 224), RGB(23, 78, 185));
            grad(d, x, b, 1, 78 - b, RGB(22, 108, 211), RGB(12, 58, 160));
        }
        block(d, 0, 77, W, 2, 0x16a7fa);
        logo(d, 17, 10);
        text(d, f.brand, 96, 6, 220, 40, L"WoptiMark", 0x7a3805);
        text(d, f.brand, 95, 5, 220, 40, L"WoptiMark", 0xffffff);
        text(d, f.bold, 97, 42, 300, 24, L"系统性能测试    7.79 怀旧版", 0xffffff);
        text(d, f.captionFont, 380, 8, 444, 20, L"总 体 性 能 评 估", 0xffffff, DT_RIGHT);
        text(d, f.number, 380, 26, 444, 32, complete() ? number(min(500., total())) : L"—", 0xffffff,
             DT_RIGHT);
        grad(d, 0, 79, 187, 463, RGB(117, 171, 238), RGB(71, 111, 202));
        for (int j = 0; j < 3; j++) {
            int y[] = {96, 275, 441}, bottom[] = {259, 434, 532};
            int t = y[j];
            block(d, 13, t, 161, bottom[j] - t + 2, 0xffffff);
            grad(d, 14, t + 1, 159, 29, 0xffffff, 0xf8d9b8, true);
            block(d, 14, t + 30, 159, bottom[j] - t - 29, RGB(220, 233, 255));
            text(d, f.bold, 27, t, 139, 30, j == 0 ? L"性能测试" : j == 1 ? L"常用任务" : L"程序", navy);
        }
        block(d, 203, 95, 630, 387, 0xffffff);
        frame(d, 203, 95, 630, 387, 0xbaa28a);
        monitorIcon(d, 217, 107);
        text(d, f.bold, 241, 99, 100, 30, L"当前系统", navy);
        text(d, f.captionFont, 315, 99, 508, 30, machine, ink);
        grad(d, 204, 133, 628, 23, 0xfdfdfd, 0xdad8d4);
        for (int x : {458, 576, 728})
            block(d, x, 136, 1, 16, 0xb6ada1);
        text(d, f.captionFont, 221, 132, 200, 24, L"测试项目");
        text(d, f.captionFont, 460, 132, 115, 24, L"成绩", ink, DT_CENTER);
        text(d, f.captionFont, 578, 132, 149, 24, L"性能比较", ink, DT_CENTER);
        text(d, f.captionFont, 730, 132, 100, 24, L"操作", ink, DT_CENTER);
        for (auto& b : buttons)
            if (b.id >= RunCPU) {
                int m = b.id == RunCPU ? events::Cpu : b.id == RunDisk ? events::Disk : events::Gpu;
                int y = b.y;
                block(d, 204, y, 628, 24, 0xfbeeda);
                icon(d, 217, y + 1, b.id == RunCPU ? CPU : b.id == RunGPU ? GPU : Disk);
                text(d, f.bold, 246, y, 205, 24,
                     b.id == RunCPU   ? L"CPU 和内存性能评估"
                     : b.id == RunGPU ? L"显卡和内存性能评估"
                                      : L"硬盘性能评估",
                     navy);
                text(d, f.bold, 460, y, 115, 24, has(m) ? result(m) : L"尚未评估",
                     has(m) ? navy : 0x837260, DT_CENTER);
                block(d, 595, y + 5, 115, 14, 0xffffff);
                frame(d, 595, y + 5, 115, 14, 0xc9a484);
                if (has(m)) {
                    double ratio = clamp(values[m] / (m == events::Cpu   ? 2600.
                                                      : m == events::Gpu ? 500.
                                                                         : 150.),
                                         0., 1.);
                    int n = int(113 * ratio);
                    if (n)
                        grad(d, 596, y + 6, n, 12, 0x98f3a3, 0x26c344);
                }
            }
        auto row = [&](int y, const wchar_t* label, int key) {
            block(d, 227, y, 1, 22, 0xd9d0c7);
            block(d, 227, y + 10, 13, 1, 0xd9d0c7);
            block(d, 241, y + 8, 5, 5, 0xda9c58);
            text(d, f.captionFont, 256, y, 200, 22, label);
            text(d, f.captionFont, 454, y, 128, 22, result(key), ink, DT_CENTER);
        };
        row(208, L"整数 / 浮点运算", events::Normal);
        row(230, L"单线程 Wopti π", events::Pi1);
        row(252, L"双线程 Wopti π", events::Pi2);
        row(274, L"四线程 Wopti π", events::Pi4);
        row(332, L"Direct3D 凹凸映射", events::Lens);
        row(354, L"Direct3D 光照映射", events::Light);
        row(413, L"读取速度", events::Read);
        row(435, L"写入速度", events::Write);
        text(d, f.captionFont, 218, 156, 590, 24,
             L"各项分数越大越好。显卡测试会快速变换画面，并显示桌面左上角的截图。", 0x836744);
        text(d, f.captionFont, 217, 456, 600, 24,
             L"硬盘测试将在临时目录写入约 1 GiB 数据，完成后自动删除。", 0x836744);
        grad(d, 0, 542, W, 26, 0xffffff, 0xdedbd6);
        block(d, 0, 542, W, 1, 0xaa9988);
        text(d, f.captionFont, 10, 543, 502, 24, status);
        frame(d, 527, 548, 256, 15, 0x9d8f81);
        block(d, 528, 549, 254, 13, 0xffffff);
        for (int i = 0; i < progress / 2; i++)
            grad(d, 530 + 5 * i, 551, 4, 9, 0x80ed90, 0x18b733);
        text(d, f.captionFont, 786, 543, 55, 24, to_wstring(progress) + L"%", navy, DT_CENTER);
    }
    void repaint() { InvalidateRect(w, nullptr, FALSE); }
    void controls() {
        for (auto& b : buttons) {
            auto control = GetDlgItem(w, b.id);
            EnableWindow(control, !task || b.id == Start);
            if (b.id == Start)
                SetWindowTextW(control, task ? L"停止测试" : L"开始全部测试");
            InvalidateRect(control, nullptr, FALSE);
        }
        repaint();
    }
    void update(int key, int v) {
        if (key < events::Count) {
            if (task != Demo && !scores.record(events::Metric(key), v))
                saveFailed = true;
            repaint();
            return;
        }
        int p = 0;
        switch (key) {
        case events::Math:
            status = L"整数 / 浮点运算    " + to_wstring(v + 1) + L" / 10";
            p = v * 7;
            break;
        case events::Pi:
            status = L"计算 Wopti π    " + to_wstring(1 << v) + L" 线程";
            p = 70 + 10 * v;
            break;
        case events::Reading:
        case events::Writing:
            status = wstring(key == events::Reading ? L"硬盘读取    " : L"硬盘写入    ") +
                     to_wstring(v + 1) + L" / 100";
            p = (key == events::Reading ? 0 : 50) + v / 2;
            break;
        case events::Pixels:
            status = L"像素扫描和填充";
            break;
        case events::Curves:
            status = L"文本和曲线测试";
            p = 4;
            break;
        case events::Capture:
            status = L"图片压缩、解压和放大";
            p = 17;
            break;
        case events::Bump:
            status = L"Direct3D 凹凸映射测试";
            p = 20 + v * 4 / 10;
            break;
        case events::Lighting:
            status = L"Direct3D 光照映射测试";
            p = 60 + v * 4 / 10;
            break;
        case events::Confirm:
            status = L"请在显卡测试窗口确认效果";
            p = v ? 99 : 60;
            break;
        }
        progress = task == All ? (key <= events::Pi        ? p * 27 / 100
                                  : key <= events::Writing ? 27 + p * 8 / 100
                                                           : 35 + p * 65 / 100)
                               : p;
        if (stop)
            status = L"正在停止测试…";
        repaint();
    }
    void begin(int id, bool verify = false) {
        if (task)
            return;
        task = id;
        stop = false;
        error.clear();
        saveFailed = false;
        progress = 0;
        status = L"正在准备测试…";
        for (int i = 0; i < events::Count; i++)
            if (id == All || (id == CPU && i <= events::Cpu) ||
                (id == Disk && i >= events::Read && i <= events::Disk) ||
                (id == GPU && i >= events::Lens))
                values[i] = NAN;
        controls();
        bool desktop = !pattern;
        worker = thread([this, id, verify, desktop] {
            events::owner = w;
            events::stop = &stop;
            try {
                if (id == CPU || id == All)
                    runCpu();
                if (id == Disk || id == All)
                    runDisk(verify ? 1 : 100);
                if (id == GPU || id == All || id == Demo)
                    runDisplay(-1, !verify, desktop, id == Demo);
            } catch (const exception& e) {
                error = e.what();
            }
            PostMessageW(w, events::finish, 0, 0);
        });
    }
    void done() {
        worker.join();
        scores.discardPartial();
        bool demo = task == Demo;
        task = 0;
        if (closing) {
            DestroyWindow(w);
            return;
        }
        if (stop || error == "Cancelled")
            status = L"已停止测试";
        else if (!error.empty())
            status = L"测试未完成    " + machines::wide(error);
        else {
            status = demo ? L"演示结束，成绩未改变" : L"测试完成";
            progress = 100;
        }
        controls();
        if (saveFailed)
            status += L"　部分成绩未能保存到本机";
        if (IsWindowVisible(w))
            SetForegroundWindow(w);
    }
    void copy() {
        wstring report = L"WoptiMark 7.79\r\n" + machine + L"\r\n";
        if (complete())
            report += L"综合分    " + number(min(500., total())) + L"\r\n";
        const wchar_t* labels[] = {L"整数浮点",   L"单线程 π", L"双线程 π",  L"四线程 π",
                                   L"CPU 和内存", L"读取",     L"写入",      L"硬盘",
                                   L"凹凸映射",   L"光照映射", L"显卡和内存"};
        for (int i = 0; i < events::Count; i++)
            if (has(i))
                report += wstring(labels[i]) + L"    " + result(i) + L"\r\n";
        size_t bytes = (report.size() + 1) * sizeof(wchar_t);
        HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes);
        auto p = mem ? GlobalLock(mem) : nullptr;
        bool copied = false;
        if (p) {
            memcpy(p, report.c_str(), bytes);
            GlobalUnlock(mem);
            if (OpenClipboard(w)) {
                copied = EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, mem);
                CloseClipboard();
            }
        }
        if (!copied && mem)
            GlobalFree(mem);
        status = copied ? L"成绩已复制到剪贴板" : L"剪贴板不可用";
        repaint();
    }
    static BOOL CALLBACK dismiss(HWND dialog, LPARAM) {
        wchar_t name[48] = {};
        GetClassNameW(dialog, name, 48);
        if (!wcscmp(name, L"#32770"))
            PostMessageW(dialog, WM_COMMAND, IDNO, 0);
        return TRUE;
    }
    void command(int id) {
        if (task) {
            if (id == Start) {
                stop = true;
                EnumThreadWindows(GetThreadId(worker.native_handle()), dismiss, 0);
                status = L"正在停止测试…";
                repaint();
            }
            return;
        }
        switch (id) {
        case Pattern:
            pattern = !pattern;
            InvalidateRect(GetDlgItem(w, id), nullptr, TRUE);
            break;
        case Start:
        case All:
            begin(All);
            break;
        case RunCPU:
        case CPU:
            begin(CPU);
            break;
        case RunDisk:
        case Disk:
            begin(Disk);
            break;
        case RunGPU:
        case GPU:
            begin(GPU);
            break;
        case Demo:
            begin(Demo);
            break;
        case Compare:
            EnableWindow(w, FALSE);
            try {
                machines::show();
            } catch (const exception& e) {
                status = machines::wide(e.what());
            }
            EnableWindow(w, TRUE);
            SetForegroundWindow(w);
            repaint();
            break;
        case Clear:
            if (IsWindowVisible(w) && MessageBoxW(w, L"清空本机保存的全部跑分成绩？", L"WoptiMark",
                                                  MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
                break;
            progress = 0;
            status = scores.clear() ? L"成绩已清空" : L"部分成绩无法清除，请检查文件权限";
            repaint();
            break;
        case Copy:
            copy();
            break;
        case Help:
            MessageBoxW(w,
                        L"选择全部测试，或点击项目右侧的单项测试。每项完成后自动保存，三项完成后计算总分"
                        L"。\n\n显卡测试"
                        L"默认使用桌面左上角 640×480 "
                        L"的画面，仅在内存处理。勾选测试图可避免显示桌面。请在测试窗口回答效果确认问题。"
                        L"\n\n测试时可按 Esc 停止。怀旧演示不计分。分数越高越好，分条按 CPU 2600、显卡 "
                        L"500、硬盘 150 缩放。",
                        L"WoptiMark 7.79  ·  使用帮助", MB_ICONINFORMATION);
            break;
        case Exit:
            SendMessageW(w, WM_CLOSE, 0, 0);
            break;
        }
    }
};
LRESULT CALLBACK wnd(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE)
        SetWindowLongPtrW(w, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)lp)->lpCreateParams);
    auto ptr = (Main*)GetWindowLongPtrW(w, GWLP_USERDATA);
    if (!ptr)
        return DefWindowProcW(w, msg, wp, lp);
    auto& a = *ptr;
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        auto dc = BeginPaint(w, &ps);
        auto mem = CreateCompatibleDC(dc);
        auto bmp = CreateCompatibleBitmap(dc, W, H);
        auto old = SelectObject(mem, bmp);
        a.draw(mem);
        BitBlt(dc, 0, 0, W, H, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(w, &ps);
        return 0;
    }
    case WM_DRAWITEM: {
        auto item = (DRAWITEMSTRUCT*)lp;
        for (auto b : buttons)
            if (b.id == item->CtlID) {
                int saved = SaveDC(item->hDC);
                OffsetViewportOrgEx(item->hDC, -b.x, -b.y, nullptr);
                a.paintButton(item->hDC, b, item->itemState & ODS_SELECTED, item->itemState & ODS_FOCUS,
                              item->itemState & ODS_DISABLED);
                RestoreDC(item->hDC, saved);
                return TRUE;
            }
        break;
    }
    case WM_COMMAND:
        if (HIWORD(wp) == BN_CLICKED)
            a.command(LOWORD(wp));
        return 0;
    case events::update:
        a.update(int(wp), int(lp));
        return 0;
    case events::finish:
        a.done();
        return 0;
    case WM_CLOSE:
        if (a.task) {
            a.closing = true;
            a.command(Start);
            return 0;
        }
        DestroyWindow(w);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}
WNDPROC buttonProc;
LRESULT CALLBACK hover(HWND b, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_MOUSEMOVE && !GetPropW(b, L"hover")) {
        SetPropW(b, L"hover", (HANDLE)1);
        TRACKMOUSEEVENT event{sizeof event, TME_LEAVE, b, 0};
        TrackMouseEvent(&event);
        InvalidateRect(b, nullptr, FALSE);
    }
    if (msg == WM_MOUSELEAVE) {
        RemovePropW(b, L"hover");
        InvalidateRect(b, nullptr, FALSE);
    }
    if (msg == WM_SETCURSOR) {
        SetCursor(LoadCursor(nullptr, IDC_HAND));
        return TRUE;
    }
    return CallWindowProcW(buttonProc, b, msg, wp, lp);
}
void snapshot(Main& a, const char* name) {
    auto bi = retro::info(W, H);
    void* raw = nullptr;
    auto mem = CreateCompatibleDC(nullptr);
    auto bmp = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &raw, nullptr, 0);
    check(bmp && raw, "UI preview");
    auto old = SelectObject(mem, bmp);
    a.draw(mem);
    for (auto& b : buttons) {
        int saved = SaveDC(mem);
        SetWindowOrgEx(mem, -b.x, -b.y, nullptr);
        SendDlgItemMessageW(a.w, b.id, WM_PRINTCLIENT, (WPARAM)mem, PRF_CLIENT);
        RestoreDC(mem, saved);
    }
    GdiFlush();
    retro::saveTest(name, W, H, raw, W * 4);
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
}
int run(bool verify) {
    const auto path = verify ? filesystem::temp_directory_path() /
                                   (L"WoptiMark-gui-" + to_wstring(GetCurrentProcessId()) + L"-" +
                                    to_wstring(GetTickCount64()))
                             : results::userDirectory();
    Main a(path);
    WNDCLASSW wc{};
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpfnWndProc = wnd;
    wc.lpszClassName = L"WoptiMarkHome";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(wc.hInstance, MAKEINTRESOURCEW(1));
    check(RegisterClassW(&wc) != 0, "Main class");
    RECT r{0, 0, W, H};
    DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    AdjustWindowRect(&r, style, FALSE);
    int width = r.right - r.left, height = r.bottom - r.top;
    HWND w = CreateWindowW(wc.lpszClassName, L"WoptiMark 7.79  -  系统性能测试", style,
                           (GetSystemMetrics(SM_CXSCREEN) - width) / 2,
                           (GetSystemMetrics(SM_CYSCREEN) - height) / 2, width, height, nullptr, nullptr,
                           wc.hInstance, &a);
    check(w != nullptr, "Main window");
    a.w = w;
    for (auto& b : buttons) {
        HWND ctl = CreateWindowW(L"BUTTON", b.name, BS_OWNERDRAW | WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                 b.x, b.y, b.w, b.h, w, (HMENU)b.id, wc.hInstance, nullptr);
        check(ctl != nullptr, "Button creation");
        buttonProc = (WNDPROC)SetWindowLongPtrW(ctl, GWLP_WNDPROC, (LONG_PTR)hover);
    }
    MSG m{};
    if (verify) {
        machines::show(true);
        machines::show(true);
        snapshot(a, "home.bmp");
        auto wait = [&]() {
            while (a.task && GetMessageW(&m, nullptr, 0, 0) > 0) {
                TranslateMessage(&m);
                DispatchMessageW(&m);
            }
        };
        SendDlgItemMessageW(w, Pattern, BM_CLICK, 0, 0);
        check(a.pattern, "Pattern");
        a.begin(CPU, true);
        a.command(Start);
        wait();
        check(!a.has(events::Cpu), "Cancel");
        a.begin(All, true);
        wait();
        check(a.complete() && a.progress == 100 && a.error.empty(), "All");
        snapshot(a, "results.bmp");
        Main restored(path);
        check(restored.complete() && restored.values == a.values && restored.total() == a.total(),
              "Restore scores");
        a.begin(CPU, true);
        a.command(Start);
        wait();
        check(a.values == restored.values, "Cancel retains scores");
        SendDlgItemMessageW(w, Clear, BM_CLICK, 0, 0);
        Main cleared(path);
        check(!a.complete() && !cleared.has(events::Cpu) && !cleared.has(events::Disk) &&
                  !cleared.has(events::Gpu),
              "Clear saved scores");
        filesystem::remove(path);
        DestroyWindow(w);
        puts("GUI PASS");
        return 0;
    }
    ShowWindow(w, SW_SHOW);
    UpdateWindow(w);
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE && a.task) {
            a.command(Start);
            continue;
        }
        if (m.message == WM_KEYDOWN && m.wParam == VK_RETURN && GetParent(GetFocus()) == w) {
            SendMessageW(GetFocus(), BM_CLICK, 0, 0);
            continue;
        }
        if (!IsDialogMessageW(w, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    if (a.worker.joinable()) {
        a.stop = true;
        a.worker.join();
    }
    return 0;
}
} // namespace shellui
