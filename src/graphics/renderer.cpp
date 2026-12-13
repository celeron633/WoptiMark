#include "graphics/renderer.h"
#include "graphics/bitmap.h"
#include "core/check.h"
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace retro {
static void ok(HRESULT hr) {
    if (FAILED(hr)) {
        char s[64];
        sprintf_s(s, "Direct3D HRESULT %08lx", hr);
        throw std::runtime_error(s);
    }
}
Renderer::Renderer(HWND win, const Pixels& p) {
    api.Attach(Direct3DCreate9(D3D_SDK_VERSION));
    check(api != nullptr, "Direct3D 9 unavailable");
    ok(api->GetAdapterIdentifier(0, 0, &adapter));
    D3DPRESENT_PARAMETERS pp{};
    pp.Windowed = TRUE;
    pp.hDeviceWindow = win;
    pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp.BackBufferWidth = W;
    pp.BackBufferHeight = H;
    pp.BackBufferFormat = D3DFMT_X8R8G8B8;
    pp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    if (FAILED(api->CreateDevice(0, D3DDEVTYPE_HAL, win,
                                 D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &pp,
                                 &dev)))
        ok(api->CreateDevice(0, D3DDEVTYPE_HAL, win,
                             D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &pp, &dev));
    D3DCAPS9 caps{};
    ok(dev->GetDeviceCaps(&caps));
    multi = caps.MaxSimultaneousTextures > 1 && caps.MaxTextureBlendStages > 1;
    bump = multi && (caps.TextureOpCaps & D3DTEXOPCAPS_BUMPENVMAP) &&
           SUCCEEDED(api->CheckDeviceFormat(0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, 0, D3DRTYPE_TEXTURE,
                                            D3DFMT_V8U8));
    ok(dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE));
    ok(dev->SetRenderState(D3DRS_LIGHTING, FALSE));
    ok(dev->SetRenderState(D3DRS_ZENABLE, FALSE));
    for (int i = 0; i < 2; i++) {
        dev->SetSamplerState(i, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(i, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        dev->SetTextureStageState(i, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        dev->SetTextureStageState(i, D3DTSS_COLORARG2, D3DTA_CURRENT);
        dev->SetTextureStageState(i, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    }
    upload(image, SW, SH, D3DFMT_X8R8G8B8, p.data(), SW * 4);
    // 00605940: forward differences on a hemisphere, signed V8U8.
    if (bump) {
        std::vector<signed char> uv(256 * 256 * 2);
        auto z = [](int x, int y) {
            x = std::min(x, 255) - 128;
            y = std::min(y, 255) - 128;
            return sqrtf(float(std::max(0, 16384 - x * x - y * y)));
        };
        for (int y = 0; y < 256; y++)
            for (int x = 0; x < 256; x++)
                for (int k = 0; k < 2; k++) {
                    float dz = z(x, y) - z(x + (k == 0), y + (k == 1));
                    uv[(y * 256 + x) * 2 + k] =
                        (signed char)std::nearbyint(std::atan(dz) * 128 / 3.14159265);
                }
        upload(lens, 256, 256, D3DFMT_V8U8, uv.data(), 512);
        dev->SetTextureStageState(0, D3DTSS_BUMPENVMAT00, 0x3e4ccccd);
        dev->SetTextureStageState(0, D3DTSS_BUMPENVMAT11, 0x3e4ccccd);
    }
    static const DWORD map[] = {
#include "../resources/lightmap.inc"
    };
    static_assert(_countof(map) == 128 * 128);
    upload(light, 128, 128, D3DFMT_X8R8G8B8, map, 512);
}
void Renderer::upload(Tex& tex, int w, int h, D3DFORMAT format, const void* data, int stride) {
    ok(dev->CreateTexture(w, h, 1, 0, format, D3DPOOL_MANAGED, &tex, nullptr));
    D3DLOCKED_RECT r;
    ok(tex->LockRect(0, &r, nullptr, 0));
    for (int i = 0; i < h; i++)
        memcpy((BYTE*)r.pBits + i * r.Pitch, (const BYTE*)data + i * stride, stride);
    ok(tex->UnlockRect(0));
}
void Renderer::stage(int i, IDirect3DTexture9* tex, DWORD op, int coord, bool wrap) {
    ok(dev->SetTexture(i, tex));
    dev->SetTextureStageState(i, D3DTSS_TEXCOORDINDEX, coord);
    dev->SetTextureStageState(i, D3DTSS_COLOROP, op);
    dev->SetSamplerState(i, D3DSAMP_ADDRESSU, wrap ? D3DTADDRESS_WRAP : D3DTADDRESS_CLAMP);
    dev->SetSamplerState(i, D3DSAMP_ADDRESSV, wrap ? D3DTADDRESS_WRAP : D3DTADDRESS_CLAMP);
}
void Renderer::quad(const Vertex* v) {
    ok(dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(Vertex)));
}
void Renderer::drawLens(float t) {
    ok(dev->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX2));
    Vertex v[4];
    for (int i = 0; i < 4; i++) {
        float u = float(i & 1), y = float(i >> 1);
        v[i] = {W * u - .5f, H * y - .5f, 0, 1, u, y, u, y};
    }
    stage(0, image.Get(), D3DTOP_SELECTARG1, 0);
    stage(1, nullptr, D3DTOP_DISABLE, 1);
    quad(v);
    // 00606780.  Two seconds per traverse cycle, independent vertical phase.
    const float cx = W * .5f + W * .214f * (2 * fabsf(fmodf(t, 2) - 1) - 1);
    const float cy = H * .5f - H * .31f * (2 * fabsf(sinf(t)) - 1);
    const float radius = H * .153f;
    if (bump) {
        for (auto& a : v) {
            float x = cx + (2 * a.u - 1) * radius, y = cy + (2 * a.v - 1) * radius;
            a.x = x - .5f;
            a.y = y - .5f;
            a.s = x / W;
            a.t = y / H;
        }
        stage(0, lens.Get(), D3DTOP_BUMPENVMAP, 0);
        stage(1, image.Get(), D3DTOP_SELECTARG1, 1);
        quad(v);
    } else {
        // Older adapters without V8U8 can still draw a refractive mesh.
        constexpr int N = 64;
        Vertex strip[2 * (N + 1)];
        for (int j = 0; j < N; j++) {
            for (int k = 0; k < 2 * (N + 1); k++) {
                float x = 2.f * (k / 2) / N - 1, y = 2.f * (j + k % 2) / N - 1;
                float px = cx + radius * x, py = cy + radius * y;
                float gain = .4f * sqrtf(std::max(0.f, 1 - x * x - y * y));
                strip[k] = {
                    px - .5f, py - .5f, 0, 1, (px - radius * x * gain) / W, (py - radius * y * gain) / H,
                    0,        0};
            }
            ok(dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2 * N, strip, sizeof(Vertex)));
        }
    }
}
void Renderer::drawLight(float t) {
    // 00604F5C: a radius-two camera, vertical FOV pi/4, aspect one.
    // Start near the front face as in the recording.
    struct Point {
        float x, y, z, u, v, s, t;
    };
    Point v[4];
    float a = t / 3.f, shift = fmodf(t * .5f, 1.f);
    for (int i = 0; i < 4; i++) {
        float u = float(i & 1), y = float(i >> 1), x = 2 * u - 1;
        v[i] = {x * cosf(a), 1 - 2 * y, 2 + x * sinf(a), u, y, u + shift, y};
    }
    D3DMATRIX projection{};
    projection._11 = projection._22 = 2.41421356f;
    projection._33 = 10.f / 9.5f;
    projection._34 = 1;
    projection._43 = -5.f / 9.5f;
    ok(dev->SetTransform(D3DTS_PROJECTION, &projection));
    ok(dev->SetFVF(D3DFVF_XYZ | D3DFVF_TEX2));
    stage(0, image.Get(), D3DTOP_SELECTARG1, 0);
    if (multi)
        stage(1, light.Get(), D3DTOP_MODULATE, 1, true);
    else
        stage(1, nullptr, D3DTOP_DISABLE, 1);
    ok(dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(Point)));
    if (!multi) {
        stage(0, light.Get(), D3DTOP_SELECTARG1, 1, true);
        dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ZERO);
        dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_SRCCOLOR);
        ok(dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(Point)));
        dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    }
}
void Renderer::frame(bool lighting, float time, const char* diagnostic) {
    ok(dev->Clear(0, nullptr, D3DCLEAR_TARGET, 0xff000080, 1, 0));
    ok(dev->BeginScene());
    if (lighting)
        drawLight(time);
    else
        drawLens(time);
    ok(dev->EndScene());
    if (diagnostic) {
        ComPtr<IDirect3DSurface9> back, copy;
        ok(dev->GetRenderTarget(0, &back));
        ok(dev->CreateOffscreenPlainSurface(W, H, D3DFMT_X8R8G8B8, D3DPOOL_SYSTEMMEM, &copy, nullptr));
        ok(dev->GetRenderTargetData(back.Get(), copy.Get()));
        D3DLOCKED_RECT r;
        ok(copy->LockRect(&r, nullptr, D3DLOCK_READONLY));
        saveTest(diagnostic, W, H, r.pBits, r.Pitch);
        copy->UnlockRect();
    }
    ok(dev->Present(nullptr, nullptr, nullptr, nullptr));
}
} // namespace retro
