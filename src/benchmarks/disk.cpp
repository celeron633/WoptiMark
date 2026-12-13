#include "benchmarks/disk.h"
#include "core/check.h"
#include "core/events.h"
#include "core/score.h"
#include <cstdio>
#include <memory>

using namespace std;

struct File {
    HANDLE h;
    ~File() {
        if (h != INVALID_HANDLE_VALUE)
            CloseHandle(h);
    }
};
static int ioRound(bool read, void* buf) {
    wchar_t path[MAX_PATH], name[MAX_PATH + 60];
    DWORD size = GetTempPathW(MAX_PATH, path);
    check(size > 0 && size < MAX_PATH, "TEMP unavailable");
    swprintf_s(name, L"%sWoptiMark-%lu-%lu.tmp", path, GetCurrentProcessId(), GetTickCount());
    File file{CreateFileW(name, GENERIC_READ | GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                          read ? 0x8c000080 : 0x14000080, nullptr)};
    HANDLE h = file.h;
    check(h != INVALID_HANDLE_VALUE, "Cannot create benchmark file");
    constexpr DWORD block = 65536;
    DWORD done = 0;
    check(SetFilePointer(h, (10 << 20) - block, nullptr, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
              WriteFile(h, buf, block, &done, nullptr) && done == block && FlushFileBuffers(h) &&
              SetFilePointer(h, 0, nullptr, FILE_BEGIN) == 0,
          "Disk preparation failed");
    DWORD start = GetTickCount();
    for (int i = 0; i < 160; i++) {
        BOOL ok =
            read ? ReadFile(h, buf, block, &done, nullptr) : WriteFile(h, buf, block, &done, nullptr);
        check(ok && done == block, "Incomplete I/O");
    }
    if (!read)
        check(FlushFileBuffers(h), "Flush failed");
    return GetTickCount() - start;
}
double runDisk(int rounds) {
    auto release = [](void* p) { VirtualFree(p, 0, MEM_RELEASE); };
    unique_ptr<void, decltype(release)> mem(
        VirtualAlloc(nullptr, 65536, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE), release);
    check(bool(mem), "Buffer allocation failed");
    double sum = 0;
    for (bool read : {true, false}) {
        int rates = 0, zeros = 0;
        for (int i = 0; i < rounds; i++) {
            events::send(read ? events::Reading : events::Writing, i);
            int ms = ioRound(read, mem.get());
            zeros += ms == 0;
            rates += score::rate(ms);
        }
        double v = score::disk(rates * (100 / rounds));
        printf("%s %.1f  (%d/%d 轮计时为零)\n", read ? "读取" : "写入", v, zeros, rounds);
        events::scoreValue(read ? events::Read : events::Write, v);
        sum += v;
    }
    printf("硬盘  %.1f   原始 %.2f\n", min(150., sum / 2), sum / 2);
    events::scoreValue(events::Disk, sum / 2);
    return sum / 2;
}
