#include "benchmarks/cpu.h"
#include "core/check.h"
#include "core/events.h"
#include "core/score.h"
#include <algorithm>
#include <cstdio>
#include <numeric>
#include <thread>
#include <vector>

using namespace std;

// Keep the x87 work and the timer call inside each pass.
static int normal() {
    DWORD start = GetTickCount(), now;
    __int64 count = 0;
    double tmp;
    do {
        ++count;
        __asm {
            fild count
            fldpi
            fdivp st(1), st(0)
            fstp tmp
            fld tmp
            fldln2
            fxch st(1)
            fyl2x
            fstp st(0)
        }
        now = GetTickCount();
    } while (now - start < 1000 && now >= start);
    return int(count / 100000);
}

// A second IDIV is intentional. The Delphi worker did not reuse the quotient.
template <bool checked> int spigot(int digits, string* sample = nullptr) {
    DWORD start = GetTickCount();
    int len = digits * 10 / 3;
    vector<int> a(len, 2);
    int* arr = a.data();
    string out(digits + 1, ' ');
    int pos = 0, nines = 0, last = 0;
    for (int j = 0; j < digits; ++j) {
        int q;
        // Match the two Delphi builds. The inline path checks each access.
        if constexpr (checked) {
            __asm {
                mov ecx,len
                dec ecx
                lea esi,[ecx*2+1]
                xor ebx,ebx
            nextChecked:
                mov eax,arr
                test eax,eax
                jz badIndex
                cmp ecx,len
                jae badIndex
                mov eax,[eax+ecx*4]
                add eax,eax
                lea eax,[eax+eax*4]
                lea edx,[ecx+1]
                imul edx,ebx
                add eax,edx
                mov ebx,eax
                cdq
                idiv esi
                mov eax,arr
                test eax,eax
                jz badIndex
                cmp ecx,len
                jae badIndex
                mov [eax+ecx*4],edx
                mov eax,ebx
                cdq
                idiv esi
                mov ebx,eax
                sub esi,2
                dec ecx
                cmp ecx,-1
                jne nextChecked
                mov q,ebx
                jmp checkedDone
            badIndex:
                mov q,-1
            checkedDone:
            }
            check(q >= 0, "Pi bounds");
        } else {
            __asm {
                mov ecx,len
                dec ecx
                lea esi,[ecx*2+1]
                xor ebx,ebx
            nextWorker:
                mov eax,arr
                mov eax,[eax+ecx*4]
                add eax,eax
                lea eax,[eax+eax*4]
                lea edx,[ecx+1]
                imul edx,ebx
                add eax,edx
                mov ebx,eax
                cdq
                idiv esi
                mov eax,arr
                mov [eax+ecx*4],edx
                mov eax,ebx
                cdq
                idiv esi
                mov ebx,eax
                sub esi,2
                dec ecx
                cmp ecx,-1
                jne nextWorker
                mov q,ebx
            }
        }
        arr[0] = q % 10;
        q /= 10;
        if (q == 9) {
            ++nines;
            continue;
        }
        out[pos++] = char('0' + last + (q == 10));
        while (nines > 0) {
            out[pos++] = q == 10 ? '0' : '9';
            --nines;
        }
        last = q == 10 ? 0 : q;
    }
    int elapsed = GetTickCount() - start;
    if (sample)
        *sample = out.substr(1, pos - 1);
    return elapsed;
}
double runCpu() {
    int best = 0;
    printf("整数浮点  ");
    fflush(stdout);
    for (int i = 0; i < 10; i++) {
        events::send(events::Math, i);
        int v = normal();
        best = max(best, v);
        events::scoreValue(events::Normal, best);
        printf("%d ", v);
        fflush(stdout);
    }
    printf("最高 %d\n", best);
    int points[3], idx = 0;
    for (int n : {1, 2, 4}) {
        events::send(events::Pi, idx);
        vector<int> times(n);
        if (n == 1)
            times[0] = spigot<true>(10000);
        else {
            vector<thread> workers;
            for (int i = 0; i < n; i++)
                workers.emplace_back([&, i] { times[i] = spigot<false>(10000); });
            for (auto& t : workers)
                t.join();
        }
        int ms = accumulate(times.begin(), times.end(), 0) / n;
        int p = score::pi(ms);
        points[idx++] = p;
        events::scoreValue(events::Metric(events::Pi1 + idx - 1), p);
        printf("Wopti π × %d  ", n);
        for (int t : times)
            printf("%d ms  ", t);
        printf("均值 %d ms   %d 分\n", ms, p);
        fflush(stdout);
    }
    double v = score::cpu(best, points[0], points[1], points[2]);
    printf("CPU / 内存  %.1f   原始 %.1f\n", min(2600., v), v);
    events::scoreValue(events::Cpu, v);
    return v;
}

std::string piSample(bool checked) {
    std::string digits;
    if (checked)
        spigot<true>(100, &digits);
    else
        spigot<false>(100, &digits);
    return digits;
}
