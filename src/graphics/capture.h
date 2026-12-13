#pragma once
#include <windows.h>
#include <vector>
namespace retro {
constexpr int SW = 640, SH = 480;
using Pixels = std::vector<DWORD>;
Pixels sourceImage(bool desktop);
} // namespace retro
