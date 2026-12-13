#include "graphics/display.h"
#include <windows.h>

using namespace std;

// Direct3D 8 interface, limited to adapter capabilities. No vendor DLLs.
int directPoints(bool hardware, bool firstYes, bool firstFollowupNo, bool multi, bool secondNo) {
    int points = firstYes ? (hardware ? 5 : 0) + (firstFollowupNo ? 5 : 0) : 0;
    return points + (multi ? 10 : 0) - (secondNo ? 10 : 0);
}
int d3dBonus() {
    auto mod = LoadLibraryExW(L"d3d8.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!mod)
        return 0;
    using Create = void*(WINAPI*)(UINT);
    auto create = reinterpret_cast<Create>(GetProcAddress(mod, "Direct3DCreate8"));
    void* obj = create ? create(220) : nullptr;
    int result = 0;
    if (obj) {
        auto vt = *reinterpret_cast<void***>(obj);
        using GetCaps = HRESULT(WINAPI*)(void*, UINT, int, DWORD*);
        using Release = ULONG(WINAPI*)(void*);
        DWORD caps[128] = {};
        if (SUCCEEDED(reinterpret_cast<GetCaps>(vt[13])(obj, 0, 1, caps))) {
            result =
                directPoints((caps[0x90 / 4] & 0x200000) != 0, true, false, caps[0x98 / 4] > 1, false);
        }
        reinterpret_cast<Release>(vt[2])(obj);
    }
    FreeLibrary(mod);
    return result;
}
