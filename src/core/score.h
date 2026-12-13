#pragma once
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace score {
inline int pi(int ms) {
    if (ms <= 0)
        throw std::runtime_error("Pi timer invalid");
    return std::min(300, int(std::nearbyint((10000.0 / ms) * 100)));
}
inline double cpu(int normal, int a, int b, int c) {
    return 6 * normal + .5 * a + 2 * b + 1.5 * c;
}
inline int rate(int ms) {
    return ms ? int(std::nearbyint(((10 << 20) / ms) / 1.024)) : 0;
}
inline double disk(int sum) {
    return std::round(sum / 10000.0) / 10;
}
inline int tens(int n) {
    return int(std::nearbyint(n / 10.0)) * 10;
}
inline int display(int pixelSum, int loops, int zipSum, int bonus) {
    int base = (2000 - tens(pixelSum / 20) - tens(zipSum / 16) + tens(loops / 5)) / 10;
    return bonus < 1 ? base * 2 / 3 : base + bonus;
}
inline double total(double cpu, double disk, int display) {
    return (display > 0 ? cpu / 10 * 1.5 + display / 500.0 : cpu - 1.1) + disk / 2;
}
} // namespace score
