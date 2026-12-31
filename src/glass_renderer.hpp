#pragma once
// BLAST UI v7.0.0 by Udaykiran Jammula — Direct3D 11 + Direct2D + DirectWrite + DXGI Capture
// Uses the MIT-licensed shader/glass.hlsl (derived from BubuOS, Copyright (c) 2026 hellomyfriend19).

#include "shell_core.hpp"
#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi1_2.h>
#include <d2d1.h>
#include <d2d1_1.h>
#include <dwrite.h>
#include <dcomp.h>
#include <wincodec.h>
#include <dwmapi.h>
#include <fstream>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "dcomp.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "uuid.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "windowscodecs.lib")

#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x00000011
#endif

namespace bui {

template <typename T>
inline void SafeRel(T*& p) { if (p) { p->Release(); p = nullptr; } }

inline bool ReadBytes(const std::wstring& path, std::vector<uint8_t>& out) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz{};
    if (!GetFileSizeEx(h, &sz) || sz.QuadPart <= 0 || sz.QuadPart > 16 * 1024 * 1024) {
        CloseHandle(h); return false;
    }
    out.resize(static_cast<size_t>(sz.QuadPart));
    DWORD got = 0;
    BOOL ok = ReadFile(h, out.data(), static_cast<DWORD>(out.size()), &got, nullptr);
    CloseHandle(h);
    return ok && got == out.size();
}

struct alignas(16) GlassCB {
    float uA[4]; float uB[4]; float uC[4]; float uD[4];
    float uE[4]; float uF[4]; float uG[4]; float uH[4];
    float uI[4]; float uJ[4]; float uK[4];
};
static_assert(sizeof(GlassCB) == 176, "GlassCB must be 176 bytes");

struct GlassSurface {
    HWND hwnd = nullptr;
    UINT w = 1, h = 1;
    IDXGISwapChain1* swap = nullptr;
    ID3D11Texture2D* backbuf = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    ID2D1DeviceContext* d2dCtx = nullptr;
    ID2D1Bitmap1* d2dTarget = nullptr;
    ID2D1SolidColorBrush* solid = nullptr;
    IDCompositionTarget* compTarget = nullptr;
    IDCompositionVisual* visual = nullptr;

    ID2D1SolidColorBrush* Solid(D2D1_COLOR_F col) {
        if (!solid && d2dCtx) d2dCtx->CreateSolidColorBrush(col, &solid);
        if (solid) solid->SetColor(col);
        return solid;
    }

    void ReleaseTarget() {
        if (d2dCtx) d2dCtx->SetTarget(nullptr);
        SafeRel(d2dTarget);
        SafeRel(rtv);
        SafeRel(backbuf);
    }
    void ReleaseAll() {
        ReleaseTarget();
        SafeRel(solid);
        SafeRel(visual);
        SafeRel(compTarget);
        SafeRel(d2dCtx);
        SafeRel(swap);
    }
};

struct ShellGfx {
    ID3D11Device* dev = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    IDXGIFactory2* factory = nullptr;
    IDCompositionDevice* dcomp = nullptr;
    ID2D1Factory1* d2dFactory = nullptr;
    ID2D1Device* d2dDev = nullptr;
    IDWriteFactory* dwrite = nullptr;
    IWICImagingFactory* wic = nullptr;
    ID2D1StrokeStyle* roundCap = nullptr;

    ID3D11VertexShader* vsGlass = nullptr;
    ID3D11PixelShader*  psGlass = nullptr;
    ID3D11Buffer*       cbParams = nullptr;
    ID3D11SamplerState* sampler = nullptr;
    ID3D11BlendState*   blendPremul = nullptr;
    ID3D11RasterizerState* rastScissor = nullptr;

    // Shared desktop capture texture (real DXGI Desktop Duplication OR crisp fallback wallpaper)
    IDXGIOutputDuplication* dup = nullptr;
    ID3D11Texture2D* texDesktop = nullptr;
    ID3D11ShaderResourceView* srvDesktop = nullptr;
    ID3D11Texture2D* texSdf = nullptr;
    ID3D11ShaderResourceView* srvSdf = nullptr;
    UINT deskW = 1920, deskH = 1080;
    bool usingLiveCapture = false;
    bool dupPermanentFail = false;
    HRESULT lastDupHr = S_OK;
    DWORD lastDupRetryTick = 0;
    DWORD lastCapTick = 0;
    DWORD dupBackoffMs = 3000;
    float fontScale = 1.0f;

    // Shared DirectWrite fonts
    IDWriteTextFormat *fMenu = nullptr, *fMenuBold = nullptr, *fClock = nullptr, *fClockSm = nullptr,
                      *fDate = nullptr, *fTitle = nullptr, *fBody = nullptr,
                      *fSmall = nullptr, *fMicro = nullptr, *fDetail = nullptr,
                      *fSearch = nullptr, *fTemp = nullptr, *fIcon = nullptr,
                      *fIconSm = nullptr, *fIconLg = nullptr, *fStatNum = nullptr,
                      *fKey = nullptr, *fSearchVal = nullptr;

    std::wstring shaderPath, shaderStatus = L"DXBC CSO", gpuName = L"Direct3D 11";
    FILETIME lastShaderTime{};
    bool hasShaderTime = false;

    void ReleaseFonts() {
        SafeRel(fSearchVal); SafeRel(fKey); SafeRel(fStatNum);
        SafeRel(fIconLg); SafeRel(fIconSm); SafeRel(fIcon); SafeRel(fTemp);
        SafeRel(fSearch); SafeRel(fDetail); SafeRel(fMicro); SafeRel(fSmall); SafeRel(fBody);
        SafeRel(fTitle); SafeRel(fDate); SafeRel(fClockSm); SafeRel(fClock); SafeRel(fMenuBold); SafeRel(fMenu);
    }

    void CreateFonts(float scale) {
        if (!dwrite) return;
        float s = std::clamp(scale, 0.75f, 3.0f);
        fontScale = s;
        ReleaseFonts();
        auto mkFont = [&](IDWriteTextFormat** fmt, float sz, DWRITE_FONT_WEIGHT wt,
                          DWRITE_TEXT_ALIGNMENT ha = DWRITE_TEXT_ALIGNMENT_LEADING,
                          const wchar_t* family = L"Segoe UI") {
            dwrite->CreateTextFormat(family, nullptr, wt, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, sz * s, L"en-us", fmt);
            if (*fmt) {
                (*fmt)->SetTextAlignment(ha);
                (*fmt)->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                (*fmt)->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
            }
        };
        mkFont(&fMenu,      13.0f, DWRITE_FONT_WEIGHT_MEDIUM);
        mkFont(&fMenuBold,  13.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD);
        mkFont(&fClock,     46.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD,  DWRITE_TEXT_ALIGNMENT_CENTER);
        mkFont(&fClockSm,   29.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD,  DWRITE_TEXT_ALIGNMENT_CENTER);
        mkFont(&fTemp,      32.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD,  DWRITE_TEXT_ALIGNMENT_LEADING);
        mkFont(&fDate,      12.2f, DWRITE_FONT_WEIGHT_SEMI_BOLD,  DWRITE_TEXT_ALIGNMENT_CENTER);
        mkFont(&fTitle,     14.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD);
        mkFont(&fBody,      12.5f, DWRITE_FONT_WEIGHT_NORMAL);
        mkFont(&fSmall,     11.4f, DWRITE_FONT_WEIGHT_MEDIUM);
        mkFont(&fMicro,      9.8f, DWRITE_FONT_WEIGHT_BOLD);
        mkFont(&fDetail,    10.2f, DWRITE_FONT_WEIGHT_SEMI_BOLD,  DWRITE_TEXT_ALIGNMENT_LEADING);
        mkFont(&fKey,        9.8f, DWRITE_FONT_WEIGHT_SEMI_BOLD,  DWRITE_TEXT_ALIGNMENT_CENTER);
        mkFont(&fStatNum,   12.8f, DWRITE_FONT_WEIGHT_BOLD,       DWRITE_TEXT_ALIGNMENT_CENTER);
        mkFont(&fSearch,    18.5f, DWRITE_FONT_WEIGHT_NORMAL);
        mkFont(&fSearchVal, 22.0f, DWRITE_FONT_WEIGHT_BOLD);
        mkFont(&fIcon,      14.5f, DWRITE_FONT_WEIGHT_NORMAL,     DWRITE_TEXT_ALIGNMENT_CENTER, L"Segoe MDL2 Assets");
        mkFont(&fIconSm,    11.5f, DWRITE_FONT_WEIGHT_NORMAL,     DWRITE_TEXT_ALIGNMENT_CENTER, L"Segoe MDL2 Assets");
        mkFont(&fIconLg,    26.0f, DWRITE_FONT_WEIGHT_NORMAL,     DWRITE_TEXT_ALIGNMENT_CENTER, L"Segoe MDL2 Assets");
    }

    bool Init(UINT monW, UINT monH, float initialDpr = 1.0f) {
        deskW = std::max(monW, 320u);
        deskH = std::max(monH, 240u);

        UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
        D3D_FEATURE_LEVEL fls[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1 };
        D3D_FEATURE_LEVEL got{};
        HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, fls, 2,
                                       D3D11_SDK_VERSION, &dev, &got, &ctx);
        if (FAILED(hr)) {
            hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags, fls, 2,
                                   D3D11_SDK_VERSION, &dev, &got, &ctx);
        }
        if (FAILED(hr)) return false;

        IDXGIDevice* dxgiDev = nullptr;
        if (FAILED(dev->QueryInterface(IID_PPV_ARGS(&dxgiDev)))) return false;
        IDXGIAdapter* ad = nullptr;
        if (SUCCEEDED(dxgiDev->GetAdapter(&ad))) {
            DXGI_ADAPTER_DESC desc{};
            if (SUCCEEDED(ad->GetDesc(&desc))) gpuName = desc.Description;
            ad->GetParent(IID_PPV_ARGS(&factory));
            ad->Release();
        }
        TryInitDuplication();

        if (FAILED(DCompositionCreateDevice(dxgiDev, IID_PPV_ARGS(&dcomp)))) { dxgiDev->Release(); return false; }
        D2D1_FACTORY_OPTIONS opts{};
        if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), &opts, reinterpret_cast<void**>(&d2dFactory)))) {
            dxgiDev->Release(); return false;
        }
        if (FAILED(d2dFactory->CreateDevice(dxgiDev, &d2dDev))) { dxgiDev->Release(); return false; }
        dxgiDev->Release();

        D2D1_STROKE_STYLE_PROPERTIES ssp = D2D1::StrokeStyleProperties(
            D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND);
        d2dFactory->CreateStrokeStyle(&ssp, nullptr, 0, &roundCap);

        if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(&dwrite)))) return false;
        CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic));

        CreateFonts(initialDpr);

        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = sizeof(GlassCB); bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER; bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(dev->CreateBuffer(&bd, nullptr, &cbParams))) return false;

        D3D11_SAMPLER_DESC sd{};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        if (FAILED(dev->CreateSamplerState(&sd, &sampler))) return false;

        D3D11_BLEND_DESC bld{};
        bld.RenderTarget[0].BlendEnable = TRUE;
        bld.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
        bld.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
        bld.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
        bld.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
        bld.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
        bld.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
        bld.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        if (FAILED(dev->CreateBlendState(&bld, &blendPremul))) return false;

        D3D11_RASTERIZER_DESC rd{};
        rd.FillMode = D3D11_FILL_SOLID; rd.CullMode = D3D11_CULL_NONE; rd.ScissorEnable = TRUE;
        if (FAILED(dev->CreateRasterizerState(&rd, &rastScissor))) return false;

        float zero[2] = { 0.0f, 0.0f };
        D3D11_TEXTURE2D_DESC td{};
        td.Width = td.Height = 1; td.MipLevels = 1; td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R32G32_FLOAT; td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_IMMUTABLE; td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA init{ zero, sizeof(zero), 0 };
        dev->CreateTexture2D(&td, &init, &texSdf);
        dev->CreateShaderResourceView(texSdf, nullptr, &srvSdf);

        EnsureDesktopTex(deskW, deskH);
        FillFallbackDesktop(0.0f);

        std::wstring dir = ExeDir();
        shaderPath = dir + L"\\glass.hlsl";
        WIN32_FILE_ATTRIBUTE_DATA fa{};
        if (!GetFileAttributesExW(shaderPath.c_str(), GetFileExInfoStandard, &fa)) {
            shaderPath = dir + L"\\..\\shader\\glass.hlsl";
        }
        hasShaderTime = GetFileAttributesExW(shaderPath.c_str(), GetFileExInfoStandard, &fa) != 0;
        if (hasShaderTime) lastShaderTime = fa.ftLastWriteTime;
        return LoadShaders(false);
    }

    bool EnsureDesktopTex(UINT w, UINT h) {
        if (texDesktop && w == deskW && h == deskH) return true;
        SafeRel(srvDesktop); SafeRel(texDesktop);
        deskW = w; deskH = h;
        D3D11_TEXTURE2D_DESC td{};
        td.Width = w; td.Height = h;
        td.MipLevels = 0;
        td.ArraySize = 1;
        td.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
        td.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
        if (FAILED(dev->CreateTexture2D(&td, nullptr, &texDesktop))) return false;
        return SUCCEEDED(dev->CreateShaderResourceView(texDesktop, nullptr, &srvDesktop));
    }

    // Rich liquid-glass wallpaper (macOS Tahoe-inspired luminous azure/indigo/coral silk waves)
    void FillFallbackDesktop(float phase) {
        if (!texDesktop) return;
        UINT w = deskW, h = deskH;
        std::vector<uint8_t> buf(static_cast<size_t>(w) * h * 4);
        float aspect = static_cast<float>(w) / std::max(1u, h);
        for (UINT y = 0; y < h; ++y) {
            float ny = static_cast<float>(y) / std::max(1u, h - 1);
            for (UINT x = 0; x < w; ++x) {
                float nx = static_cast<float>(x) / std::max(1u, w - 1);
                float t = 0.45f * nx + 0.55f * ny;
                // Deeper oceanic sapphire-indigo base so smoked dark glass & luminous light glass both shine
                float r = 6.f  + (20.f  - 6.f)  * t;
                float g = 18.f + (46.f  - 18.f) * t;
                float b = 56.f + (116.f - 56.f) * t;
                auto orb = [&](float cx, float cy, float rad, float cr, float cg, float cb, float s) {
                    float dx = (nx - cx) * aspect, dy = ny - cy;
                    float e = expf(-(dx * dx + dy * dy) / (rad * rad)) * s;
                    r += cr * e; g += cg * e; b += cb * e;
                };
                orb(0.10f + 0.02f * sinf(phase * 0.4f), 0.16f, 0.46f,  26, 170, 255, 0.80f);
                orb(0.88f - 0.02f * cosf(phase * 0.3f), 0.24f, 0.48f, 142,  72, 245, 0.72f);
                orb(0.76f, 0.84f, 0.50f, 232,  96, 148, 0.70f);
                orb(0.24f, 0.88f, 0.46f,  24, 206, 186, 0.68f);
                orb(0.50f, 0.44f, 0.38f,  46, 114, 238, 0.44f);
                // Crisp silk ribbons so refraction bending & chromatic rim shine unmistakably through every glass panel
                float wave1 = 0.46f + 0.13f * sinf(nx * 5.2f + phase) + 0.035f * cosf(nx * 11.0f);
                float rib1 = expf(-powf((ny - wave1) * 16.0f, 2.0f)) * 0.38f;
                float wave2 = 0.62f - 0.10f * cosf(nx * 4.6f - phase * 0.8f);
                float rib2 = expf(-powf((ny - wave2) * 20.0f, 2.0f)) * 0.28f;
                float wave3 = 0.28f + 0.07f * sinf(nx * 3.8f - phase * 0.5f);
                float rib3 = expf(-powf((ny - wave3) * 22.0f, 2.0f)) * 0.20f;
                r += 225.f * rib1 + 98.f * rib2 + 108.f * rib3;
                g += 232.f * rib1 + 198.f * rib2 + 216.f * rib3;
                b += 255.f * rib1 + 255.f * rib2 + 255.f * rib3;
                // Subtle diagonal glass caustic filaments
                float diag = sinf((nx * 20.0f + ny * 10.0f) + phase) * 0.5f + 0.5f;
                float sheen = powf(diag, 12.0f) * 15.0f;
                r += sheen * 0.68f; g += sheen * 0.90f; b += sheen;
                // Cinema-grade vignette around edges
                float vx = nx - 0.5f, vy = ny - 0.5f;
                float vig = 1.0f - 0.22f * (vx * vx + vy * vy) * 2.2f;
                r *= vig; g *= vig; b *= vig;
                size_t idx = (static_cast<size_t>(y) * w + x) * 4;
                buf[idx + 0] = static_cast<uint8_t>(std::clamp(b, 0.f, 255.f));
                buf[idx + 1] = static_cast<uint8_t>(std::clamp(g, 0.f, 255.f));
                buf[idx + 2] = static_cast<uint8_t>(std::clamp(r, 0.f, 255.f));
                buf[idx + 3] = 255;
            }
        }
        ctx->UpdateSubresource(texDesktop, 0, nullptr, buf.data(), w * 4, 0);
        ctx->GenerateMips(srvDesktop);
    }

    void TryInitDuplication() {
        if (dup || !dev || dupPermanentFail) return;
        IDXGIDevice* dxgiDev = nullptr;
        if (FAILED(dev->QueryInterface(IID_PPV_ARGS(&dxgiDev)))) return;
        IDXGIAdapter* ad = nullptr;
        HRESULT hr = E_FAIL;
        if (SUCCEEDED(dxgiDev->GetAdapter(&ad))) {
            IDXGIOutput* out = nullptr;
            if (SUCCEEDED(ad->EnumOutputs(0, &out))) {
                IDXGIOutput1* out1 = nullptr;
                if (SUCCEEDED(out->QueryInterface(IID_PPV_ARGS(&out1)))) {
                    hr = out1->DuplicateOutput(dev, &dup);
                    if (SUCCEEDED(hr)) {
                        usingLiveCapture = true;
                        dupBackoffMs = 3000;
                        lastDupHr = S_OK;
                    } else {
                        lastDupHr = hr;
                        if (hr == DXGI_ERROR_UNSUPPORTED || hr == E_ACCESSDENIED || hr == E_NOTIMPL) {
                            dupPermanentFail = true;
                        } else {
                            dupBackoffMs = std::min<DWORD>(dupBackoffMs * 2, 60000);
                        }
                    }
                    out1->Release();
                }
                out->Release();
            } else {
                dupPermanentFail = true;
                lastDupHr = DXGI_ERROR_NOT_FOUND;
            }
            ad->Release();
        }
        dxgiDev->Release();
    }

    // Returns true ONLY when a new desktop image frame was acquired and mipmaps regenerated.
    // Ignores cursor-only metadata frames (LastPresentTime == 0) to avoid idle GPU/CPU burn.
    bool CaptureDesktop(DWORD minIntervalMs = 0) {
        if (!texDesktop) return false;
        DWORD now = GetTickCount();
        if (!dup) {
            if (dupPermanentFail) return false;
            if (now - lastDupRetryTick > dupBackoffMs) {
                lastDupRetryTick = now;
                TryInitDuplication();
            }
            if (!dup) return false;
        }
        if (minIntervalMs > 0 && (now - lastCapTick) < minIntervalMs) return false;
        lastCapTick = now;
        DXGI_OUTDUPL_FRAME_INFO fi{};
        IDXGIResource* res = nullptr;
        HRESULT hr = dup->AcquireNextFrame(0, &fi, &res);
        if (hr == DXGI_ERROR_WAIT_TIMEOUT) return false;
        if (hr == DXGI_ERROR_ACCESS_LOST || FAILED(hr)) {
            lastDupHr = hr;
            SafeRel(dup);
            usingLiveCapture = false;
            if (hr == DXGI_ERROR_UNSUPPORTED || hr == E_ACCESSDENIED) {
                dupPermanentFail = true;
            }
            lastDupRetryTick = now;
            return false;
        }
        bool updated = false;
        // Per DXGI docs, LastPresentTime != 0 iff desktop image content actually changed
        // (cursor-only pointer moves keep LastPresentTime == 0 and must not trigger GenerateMips).
        if (fi.LastPresentTime.QuadPart != 0) {
            ID3D11Texture2D* frame = nullptr;
            if (SUCCEEDED(res->QueryInterface(IID_PPV_ARGS(&frame)))) {
                D3D11_TEXTURE2D_DESC fd{};
                frame->GetDesc(&fd);
                EnsureDesktopTex(fd.Width, fd.Height);
                ctx->CopySubresourceRegion(texDesktop, 0, 0, 0, 0, frame, 0, nullptr);
                ctx->GenerateMips(srvDesktop);
                frame->Release();
                updated = true;
            }
        }
        res->Release();
        dup->ReleaseFrame();
        return updated;
    }

    bool LoadShaders(bool preferSource) {
        auto compileSrc = [&](const std::wstring& path) -> bool {
            ID3DBlob *vb = nullptr, *pb = nullptr, *err = nullptr;
            if (FAILED(D3DCompileFromFile(path.c_str(), nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
                                          "VSMain", "vs_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &vb, &err))) {
                SafeRel(err); return false;
            }
            SafeRel(err);
            if (FAILED(D3DCompileFromFile(path.c_str(), nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
                                          "PSMain", "ps_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &pb, &err))) {
                SafeRel(err); SafeRel(vb); return false;
            }
            SafeRel(err);
            ID3D11VertexShader* nvs = nullptr; ID3D11PixelShader* nps = nullptr;
            bool ok = SUCCEEDED(dev->CreateVertexShader(vb->GetBufferPointer(), vb->GetBufferSize(), nullptr, &nvs)) &&
                      SUCCEEDED(dev->CreatePixelShader(pb->GetBufferPointer(), pb->GetBufferSize(), nullptr, &nps));
            SafeRel(vb); SafeRel(pb);
            if (!ok) { SafeRel(nvs); SafeRel(nps); return false; }
            SafeRel(vsGlass); SafeRel(psGlass);
            vsGlass = nvs; psGlass = nps;
            shaderStatus = L"Hot-reloaded glass.hlsl";
            return true;
        };

        if (preferSource) return compileSrc(shaderPath);

        std::wstring dir = ExeDir();
        const std::wstring pairs[][2] = {
            { dir + L"\\shaders\\glass_vs.cso",    dir + L"\\shaders\\glass_ps.cso" },
            { dir + L"\\glass_vs.cso",             dir + L"\\glass_ps.cso" },
            { dir + L"\\..\\build\\glass_vs.cso",  dir + L"\\..\\build\\glass_ps.cso" },
        };
        for (const auto& p : pairs) {
            std::vector<uint8_t> vb, pb;
            if (ReadBytes(p[0], vb) && ReadBytes(p[1], pb)) {
                ID3D11VertexShader* nvs = nullptr; ID3D11PixelShader* nps = nullptr;
                if (SUCCEEDED(dev->CreateVertexShader(vb.data(), vb.size(), nullptr, &nvs)) &&
                    SUCCEEDED(dev->CreatePixelShader(pb.data(), pb.size(), nullptr, &nps))) {
                    SafeRel(vsGlass); SafeRel(psGlass);
                    vsGlass = nvs; psGlass = nps;
                    shaderStatus = L"Precompiled DXBC";
                    return true;
                }
                SafeRel(nvs); SafeRel(nps);
            }
        }
        return compileSrc(shaderPath);
    }

    bool CheckHotReload(bool* outAttempted = nullptr) {
        if (outAttempted) *outAttempted = false;
        WIN32_FILE_ATTRIBUTE_DATA fa{};
        if (!GetFileAttributesExW(shaderPath.c_str(), GetFileExInfoStandard, &fa)) return false;
        if (!hasShaderTime) { lastShaderTime = fa.ftLastWriteTime; hasShaderTime = true; return false; }
        if (CompareFileTime(&fa.ftLastWriteTime, &lastShaderTime) != 0) {
            lastShaderTime = fa.ftLastWriteTime;
            if (outAttempted) *outAttempted = true;
            return LoadShaders(true);
        }
        return false;
    }

    bool CreateSurface(GlassSurface& s, HWND hwnd, UINT w, UINT h) {
        s.hwnd = hwnd; s.w = std::max(w, 1u); s.h = std::max(h, 1u);
        DXGI_SWAP_CHAIN_DESC1 scd{};
        scd.Width = s.w; scd.Height = s.h;
        scd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        scd.BufferCount = 2;
        scd.SampleDesc.Count = 1;
        scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        scd.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
        if (FAILED(factory->CreateSwapChainForComposition(dev, &scd, nullptr, &s.swap))) return false;
        if (FAILED(d2dDev->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &s.d2dCtx))) return false;
        if (FAILED(dcomp->CreateTargetForHwnd(hwnd, TRUE, &s.compTarget))) return false;
        if (FAILED(dcomp->CreateVisual(&s.visual))) return false;
        s.visual->SetContent(s.swap);
        s.compTarget->SetRoot(s.visual);
        dcomp->Commit();
        SetWindowDisplayAffinity(hwnd, WDA_EXCLUDEFROMCAPTURE);
        return BindSurfaceTarget(s);
    }

    bool BindSurfaceTarget(GlassSurface& s) {
        s.ReleaseTarget();
        if (FAILED(s.swap->GetBuffer(0, IID_PPV_ARGS(&s.backbuf)))) return false;
        if (FAILED(dev->CreateRenderTargetView(s.backbuf, nullptr, &s.rtv))) return false;
        IDXGISurface* dxgiS = nullptr;
        if (FAILED(s.backbuf->QueryInterface(IID_PPV_ARGS(&dxgiS)))) return false;
        D2D1_BITMAP_PROPERTIES1 bp = D2D1::BitmapProperties1(
            D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
        HRESULT hr = s.d2dCtx->CreateBitmapFromDxgiSurface(dxgiS, &bp, &s.d2dTarget);
        dxgiS->Release();
        return SUCCEEDED(hr);
    }

    bool ResizeSurface(GlassSurface& s, UINT w, UINT h) {
        w = std::max(w, 1u); h = std::max(h, 1u);
        if (s.w == w && s.h == h) return true;
        s.w = w; s.h = h;
        s.ReleaseTarget();
        if (FAILED(s.swap->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, 0))) return false;
        return BindSurfaceTarget(s);
    }

    void BeginGlassPass(GlassSurface& s) {
        const float zero[4] = { 0, 0, 0, 0 };
        ctx->ClearRenderTargetView(s.rtv, zero);
        BindGlassPipeline(s);
    }

    void BindGlassPipeline(GlassSurface& s) {
        D3D11_VIEWPORT vp{ 0, 0, static_cast<float>(s.w), static_cast<float>(s.h), 0, 1 };
        ctx->RSSetViewports(1, &vp);
        ctx->OMSetRenderTargets(1, &s.rtv, nullptr);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->IASetInputLayout(nullptr);
        ctx->RSSetState(rastScissor);
        ctx->OMSetBlendState(blendPremul, nullptr, 0xFFFFFFFF);
        ctx->VSSetShader(vsGlass, nullptr, 0);
        ctx->PSSetShader(psGlass, nullptr, 0);
        ctx->PSSetConstantBuffers(0, 1, &cbParams);
        ID3D11ShaderResourceView* srvs[2] = { srvDesktop, srvSdf };
        ctx->PSSetShaderResources(0, 2, srvs);
        ctx->PSSetSamplers(0, 1, &sampler);
    }

    // Draw one liquid-glass panel inside surface `s`, sampling real desktop behind screen origin (ox, oy).
    // `kitStrength` (uK.z) controls how strongly the kit layer fill/inner highlights apply (0.35..0.55 = lush translucent liquid glass).
    void DrawGlassRect(GlassSurface& s, float x, float y, float w, float h, float radius,
                       float ox, float oy, float dpr, const GlassPreset& p,
                       float opacity = 1.0f, float overrideTint = -1.0f, float overrideBlur = -1.0f,
                       float pressGlow = 0.0f, float px = 0.0f, float py = 0.0f,
                       float fx = 8.0f, float kitStrength = 1.0f,
                       float shadowOpacity = 0.28f, float shadowOffY = 5.0f,
                       float shape = 0.0f, float tailX = 0.0f, float tailH = 0.0f, float tailDir = 1.0f,
                       const float* overrideColor = nullptr) {
        float m = 24.0f * dpr;
        float l = std::fmax(0.0f, x - m), t = std::fmax(0.0f, y - m);
        float r = std::fmin(static_cast<float>(s.w), x + w + m);
        float b = std::fmin(static_cast<float>(s.h), y + h + m + tailH * dpr);
        if (r <= l || b <= t) return;

        GlassCB g{};
        g.uA[0] = static_cast<float>(s.w); g.uA[1] = static_cast<float>(s.h);
        g.uA[2] = x + w * 0.5f;            g.uA[3] = y + h * 0.5f;
        g.uB[0] = w;                       g.uB[1] = h;
        g.uB[2] = ox;                      g.uB[3] = oy;
        g.uC[0] = static_cast<float>(deskW); g.uC[1] = static_cast<float>(deskH);
        g.uC[2] = dpr;                       g.uC[3] = 0.0f;
        g.uD[0] = p.refraction; g.uD[1] = p.edge; g.uD[2] = p.chroma;
        g.uD[3] = overrideTint >= 0.0f ? overrideTint : p.tintStrength;
        g.uE[0] = 0.014f; g.uE[1] = radius; g.uE[2] = shadowOpacity; g.uE[3] = 12.0f;
        if (overrideColor) {
            g.uF[0] = overrideColor[0]; g.uF[1] = overrideColor[1]; g.uF[2] = overrideColor[2];
        } else {
            g.uF[0] = p.tint[0]; g.uF[1] = p.tint[1]; g.uF[2] = p.tint[2];
        }
        g.uF[3] = opacity;
        g.uG[0] = l; g.uG[1] = t; g.uG[2] = r; g.uG[3] = b;
        // uH.z is multiplied by dpr inside glass.hlsl, so pass logical px (not m).
        g.uH[0] = 0.0f; g.uH[1] = shadowOffY; g.uH[2] = 24.0f; g.uH[3] = 1.0f;
        g.uI[0] = shape; g.uI[1] = 1.0f; g.uI[2] = overrideBlur >= 0.0f ? overrideBlur : p.blur; g.uI[3] = 0.0f;
        if (shape > 2.5f) {
            g.uJ[0] = tailX; g.uJ[1] = tailH; g.uJ[2] = tailDir; g.uJ[3] = 0.0f;
        } else {
            g.uJ[0] = pressGlow; g.uJ[1] = px; g.uJ[2] = py; g.uJ[3] = std::fmax(w, 60.0f);
        }
        g.uK[0] = fx; g.uK[1] = 1.0f; g.uK[2] = kitStrength; g.uK[3] = 0.0f;

        D3D11_MAPPED_SUBRESOURCE ms{};
        if (SUCCEEDED(ctx->Map(cbParams, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
            std::memcpy(ms.pData, &g, sizeof(g));
            ctx->Unmap(cbParams, 0);
        }
        D3D11_RECT sc{ static_cast<LONG>(l), static_cast<LONG>(t), static_cast<LONG>(r), static_cast<LONG>(b) };
        ctx->RSSetScissorRects(1, &sc);
        ctx->Draw(3, 0);
    }

    void EndGlassPass() {
        ID3D11ShaderResourceView* nulls[2] = { nullptr, nullptr };
        ctx->PSSetShaderResources(0, 2, nulls);
    }

    float MeasureTextWidth(const std::wstring& text, IDWriteTextFormat* fmt, float maxW = 600.0f) const {
        if (!dwrite || !fmt || text.empty()) return 0.0f;
        IDWriteTextLayout* layout = nullptr;
        float w = 0.0f;
        if (SUCCEEDED(dwrite->CreateTextLayout(text.c_str(), static_cast<UINT32>(text.size()), fmt, maxW, 64.0f, &layout))) {
            DWRITE_TEXT_METRICS tm{};
            if (SUCCEEDED(layout->GetMetrics(&tm))) w = tm.widthIncludingTrailingWhitespace;
            layout->Release();
        }
        return w;
    }

    ID2D1Bitmap* IconToD2DBitmap(ID2D1DeviceContext* dc, HICON hIcon, UINT size = 64) {
        if (!wic || !dc || !hIcon) return nullptr;
        IWICBitmap* wb = nullptr;
        if (FAILED(wic->CreateBitmapFromHICON(hIcon, &wb))) return nullptr;
        IWICBitmapScaler* scaler = nullptr;
        IWICFormatConverter* conv = nullptr;
        ID2D1Bitmap* bmp = nullptr;
        if (SUCCEEDED(wic->CreateBitmapScaler(&scaler)) &&
            SUCCEEDED(scaler->Initialize(wb, size, size, WICBitmapInterpolationModeFant)) &&
            SUCCEEDED(wic->CreateFormatConverter(&conv)) &&
            SUCCEEDED(conv->Initialize(scaler, GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom))) {
            dc->CreateBitmapFromWicBitmap(conv, nullptr, &bmp);
        }
        SafeRel(conv); SafeRel(scaler); SafeRel(wb);
        return bmp;
    }

    bool SaveBgraAsPng(const std::wstring& path, UINT w, UINT h, const uint8_t* bgra) const {
        if (!wic || !bgra || w == 0 || h == 0) return false;
        IWICStream* stream = nullptr;
        IWICBitmapEncoder* enc = nullptr;
        IWICBitmapFrameEncode* frame = nullptr;
        bool ok = false;
        if (SUCCEEDED(wic->CreateStream(&stream)) &&
            SUCCEEDED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) &&
            SUCCEEDED(wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc)) &&
            SUCCEEDED(enc->Initialize(stream, WICBitmapEncoderNoCache)) &&
            SUCCEEDED(enc->CreateNewFrame(&frame, nullptr)) &&
            SUCCEEDED(frame->Initialize(nullptr)) &&
            SUCCEEDED(frame->SetSize(w, h))) {
            WICPixelFormatGUID pf = GUID_WICPixelFormat32bppBGRA;
            if (SUCCEEDED(frame->SetPixelFormat(&pf)) &&
                SUCCEEDED(frame->WritePixels(h, w * 4, w * h * 4, const_cast<BYTE*>(bgra))) &&
                SUCCEEDED(frame->Commit()) &&
                SUCCEEDED(enc->Commit())) {
                ok = true;
            }
        }
        SafeRel(frame); SafeRel(enc); SafeRel(stream);
        return ok;
    }

    void Cleanup() {
        ReleaseFonts();
        SafeRel(roundCap);
        SafeRel(srvSdf); SafeRel(texSdf);
        SafeRel(srvDesktop); SafeRel(texDesktop);
        SafeRel(dup);
        SafeRel(rastScissor); SafeRel(blendPremul); SafeRel(sampler); SafeRel(cbParams);
        SafeRel(psGlass); SafeRel(vsGlass);
        SafeRel(wic); SafeRel(dwrite); SafeRel(d2dDev); SafeRel(d2dFactory);
        SafeRel(dcomp); SafeRel(factory);
        SafeRel(ctx); SafeRel(dev);
    }
};

} // namespace bui
