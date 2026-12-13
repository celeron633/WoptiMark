#include "graphics/bitmap.h"
#include "core/check.h"
#include <fstream>

using namespace std;

namespace retro {
void saveTest(const char* name, int w, int h, const void* data, int pitch) {
    auto bi = info(w, h);
    BITMAPFILEHEADER fh = {0x4d42, DWORD(54 + w * h * 4), 0, 0, 54};
    ofstream out(name, ios::binary);
    out.write((char*)&fh, 14);
    out.write((char*)&bi.bmiHeader, 40);
    for (int y = 0; y < h; ++y)
        out.write((const char*)data + y * pitch, w * 4);
    check(out.good(), "Cannot write diagnostic frame");
}
} // namespace retro
