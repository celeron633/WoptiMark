#pragma once
#include "graphics/capture.h"
#include <d3d9.h>
#include <wrl/client.h>
namespace retro {
constexpr int W = 800, H = 553;
class Renderer {
  public:
    Renderer(HWND win, const Pixels& p);
    void frame(bool lighting, float time, const char* diagnostic = nullptr);
    D3DADAPTER_IDENTIFIER9 adapter{};
    bool bump = false, multi = false;

  private:
    template <class T> using ComPtr = Microsoft::WRL::ComPtr<T>;
    using Tex = ComPtr<IDirect3DTexture9>;
    struct Vertex {
        float x, y, z, rhw, u, v, s, t;
    };
    ComPtr<IDirect3D9> api;
    ComPtr<IDirect3DDevice9> dev;
    Tex image, lens, light;
    void upload(Tex& tex, int w, int h, D3DFORMAT format, const void* data, int stride);
    void stage(int i, IDirect3DTexture9* tex, DWORD op, int coord, bool wrap = false);
    void quad(const Vertex* v);
    void drawLens(float t);
    void drawLight(float t);
};
} // namespace retro
