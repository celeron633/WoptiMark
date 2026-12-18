#pragma once
#include <windows.h>
#include <atomic>
#include <stdexcept>
#include <cmath>
#include <functional>

namespace events {
constexpr UINT update = WM_APP + 1, finish = WM_APP + 2;
enum Metric { Normal, Pi1, Pi2, Pi4, Cpu, Read, Write, Disk, Lens, Light, Gpu, Count };
enum Stage { Math = 100, Pi, Reading, Writing, Pixels, Curves, Capture, Bump, Lighting, Confirm };
inline thread_local std::function<void(Metric, int)> onScore;
inline thread_local HWND owner = nullptr;
inline thread_local std::atomic<bool>* stop = nullptr;
inline void poll() {
    if (stop && stop->load())
        throw std::runtime_error("Cancelled");
}
inline void send(int type, int value) {
    poll();
    if (owner)
        PostMessageW(owner, update, type, value);
}
inline void scoreValue(Metric key, double value) {
    int hundredths = int(std::lround(value * 100));
    send(key, hundredths);
    if (onScore)
        onScore(key, hundredths);
}
} // namespace events
