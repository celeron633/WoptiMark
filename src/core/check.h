#pragma once
#include <stdexcept>
inline void check(bool ok, const char* why) {
    if (!ok)
        throw std::runtime_error(why);
}
