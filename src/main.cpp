// BLAST UI by Udaykiran Jammula — Native Direct3D 11 Liquid Glass Studio (v2.0.0)
// License: MIT (see LICENSE and NOTICE.md).
// Runs the MIT-licensed shader/glass.hlsl (derived from BubuOS, Copyright (c) 2026 hellomyfriend19)
// natively on Windows using Win32, Direct3D 11, DXGI, D3DCompiler, DWM, and ComCtl32.
//
// Features:
//   - GPU-animated 60+ FPS ambient backdrop shader (Caustics / Color Bars / Editorial Grid)
//   - Multiple real-time liquid-glass elements: draggable Glass Slab + Dock Pill + Speech Bubble
//   - Smooth exponential preset morphing (Slab, Water drop, Frosted, Prism)
//   - Toggleable native Controls Drawer (Tab) with live trackbar sliders, preset buttons,
//     backdrop selector, live FPS + GPU adapter readout, Copy JSON Preset (Ctrl+C), and Reset
//   - Live glass.hlsl hot-reload (R or auto-detect on file save) with non-blocking error reporting
//   - Windows 11 dark title bar & rounded corners (DWM), Per-Monitor DPI v2
//   - Keyboard shortcuts: 1-4 presets, B backdrop, Space pause/play, Tab controls, R reload,
//     F11 fullscreen, Ctrl+C copy JSON preset, F1 About, Esc exit
//   - CLI flag --self-test: tests D3D11 device + all 4 presets + backdrop + pixel readback

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#ifndef DWMWCP_ROUND
#define DWMWCP_ROUND 2
#endif

namespace {

constexpr wchar_t kWindowClass[]   = L"BlastUIGlassStudioWnd";
constexpr wchar_t kPanelClass[]    = L"BlastUIControlsPanel";
constexpr wchar_t kWindowTitle[]   = L"BLAST UI by Udaykiran Jammula";
constexpr wchar_t kAppVersion[]    = L"2.0.0";
constexpr int     kPanelWidthBase  = 292;

enum ControlId : UINT {
    // Menu / commands
    IDM_PRESET_SLAB   = 1001,
    IDM_PRESET_DROP   = 1002,
    IDM_PRESET_FROST  = 1003,
    IDM_PRESET_PRISM  = 1004,
    IDM_BG_CAUSTICS   = 1010,
    IDM_BG_BARS       = 1011,
    IDM_BG_GRID       = 1012,
    IDM_TOGGLE_PANEL  = 1020,
    IDM_TOGGLE_ANIM   = 1021,
    IDM_TOGGLE_EXTRA  = 1022,
    IDM_TOGGLE_FULL   = 1023,
    IDM_COPY_JSON     = 1024,
    IDM_RELOAD_SHADER = 1025,
    IDM_RESET_LAYOUT  = 1026,
    IDM_ABOUT         = 1027,
    IDM_EXIT          = 1028,

    // Panel child controls
    IDC_SLIDER_REFRACT = 2001,
    IDC_SLIDER_EDGE    = 2002,
    IDC_SLIDER_BLUR    = 2003,
    IDC_SLIDER_CHROMA  = 2004,
    IDC_SLIDER_TINT    = 2005,
    IDC_SLIDER_RADIUS  = 2006,
    IDC_BTN_SLAB       = 2101,
    IDC_BTN_DROP       = 2102,
    IDC_BTN_FROST      = 2103,
    IDC_BTN_PRISM      = 2104,
    IDC_BTN_BG         = 2110,
    IDC_BTN_PAUSE      = 2111,
    IDC_BTN_COPY       = 2112,
    IDC_BTN_RESET      = 2113,
    IDC_BTN_RELOAD     = 2114,
    IDC_BTN_ABOUT      = 2115,
};

struct alignas(16) GlassParams {
    float uA[4];
    float uB[4];
    float uC[4];
    float uD[4];
    float uE[4];
    float uF[4];
    float uG[4];
    float uH[4];
    float uI[4];
    float uJ[4];
    float uK[4];
};
static_assert(sizeof(GlassParams) == 176, "GlassParams must be 176 bytes");

struct alignas(16) BackdropParams {
    float res[4];   // xy = width, height, z = time, w = mode (0 caustics, 1 bars, 2 grid)
};
static_assert(sizeof(BackdropParams) == 16, "BackdropParams must be 16 bytes");

struct GlassState {
    float w, h, radius;
    float refraction, edge, chroma, tintStrength;
    float blur;
    float shadowOp, shadowSoft;
    float tint[3];
    float fx;
};

struct Preset {
    const wchar_t* name;
    GlassState st;
};

constexpr Preset kPresets[] = {
    { L"Slab",       { 420.0f, 170.0f, 34.0f, 2.15f,  5.0f, 0.020f, 0.00f,  1.0f, 0.24f, 10.0f, {1.0f, 1.0f, 1.0f}, 8.0f } },
    { L"Water drop", { 320.0f, 210.0f, 75.0f, 6.50f, 26.0f, 0.030f, 0.00f,  0.0f, 0.26f, 12.0f, {1.0f, 1.0f, 1.0f}, 8.0f } },
    { L"Frosted",    { 460.0f, 185.0f, 24.0f, 1.40f,  9.0f, 0.015f, 0.30f, 20.0f, 0.28f, 14.0f, {1.0f, 1.0f, 1.0f}, 8.0f } },
    { L"Prism",      { 440.0f, 190.0f, 48.0f, 4.00f, 14.0f, 0.120f, 0.00f,  0.0f, 0.24f, 10.0f, {1.0f, 1.0f, 1.0f}, 8.0f } },
};

const wchar_t* kBackdropNames[] = { L"Caustics", L"Color Bars", L"Editorial Grid" };

// GPU-accelerated animated backdrop shader (runs silky 60-144 FPS with zero CPU cost)
const char* kBackdropHLSL = R"(
cbuffer BgCB : register(b0) { float4 uBg; }; // xy = size, z = time, w = mode

struct VSOut { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VSOut VSBg(uint id : SV_VertexID) {
    float2 t = float2((id << 1) & 2, id & 2);
    VSOut o;
    o.pos = float4(t * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
    o.uv = t;
    return o;
}

float3 orb(float2 uv, float2 c, float r, float3 col, float aspect) {
    float2 d = (uv - c) * float2(aspect, 1.0);
    float g = exp(-dot(d, d) / (r * r));
    return col * g;
}

float4 PSBg(VSOut i) : SV_Target {
    float2 uv = i.uv;
    float t = uBg.z;
    float aspect = uBg.x / max(uBg.y, 1.0);
    int mode = (int)round(uBg.w);

    // Base ocean-teal gradient
    float3 col = lerp(float3(0.039, 0.133, 0.220), float3(0.098, 0.373, 0.486), clamp(0.55 * uv.x + 0.45 * uv.y, 0.0, 1.0));
    col = lerp(col, float3(0.078, 0.235, 0.345), smoothstep(0.5, 1.0, uv.y) * 0.6);

    // Animated screen-space caustic light orbs
    float3 glow = 0;
    glow += orb(uv, float2(0.24 + 0.13 * sin(t * 0.38),       0.30 + 0.11 * cos(t * 0.31)),       0.46, float3(0.28, 0.78, 0.88), aspect) * 0.70;
    glow += orb(uv, float2(0.78 + 0.11 * cos(t * 0.29),       0.68 + 0.12 * sin(t * 0.34)),       0.50, float3(1.00, 0.64, 0.46), aspect) * 0.62;
    glow += orb(uv, float2(0.52 + 0.16 * sin(t * 0.25 + 1.8), 0.22 + 0.10 * cos(t * 0.41 + 0.9)), 0.40, float3(0.45, 0.65, 1.00), aspect) * 0.45;
    glow += orb(uv, float2(0.36 + 0.14 * cos(t * 0.22 + 2.4), 0.78 + 0.08 * sin(t * 0.36 + 1.1)), 0.42, float3(0.42, 0.88, 0.74), aspect) * 0.40;
    glow += orb(uv, float2(0.62 + 0.11 * sin(t * 0.44 + 3.2), 0.50 + 0.13 * cos(t * 0.28 + 2.1)), 0.30, float3(1.00, 0.84, 0.52), aspect) * 0.32;
    col = 1.0 - (1.0 - col) * (1.0 - saturate(glow));

    if (mode == 1) {
        // High-contrast color stripes to showcase dispersion & rim refraction
        float n = 9.0;
        float fx = uv.x * n;
        int idx = (int)floor(fx);
        float local = frac(fx);
        if (uv.y > 0.16 && uv.y < 0.84 && local > 0.30 && local < 0.65) {
            int m = idx & 3;
            float3 bar = (m == 0) ? float3(1.0, 1.0, 1.0)
                       : (m == 1) ? float3(1.0, 0.81, 0.36)
                       : (m == 2) ? float3(1.0, 0.44, 0.38)
                       :            float3(0.48, 0.82, 0.77);
            col = lerp(col, bar, 0.92);
        }
    } else if (mode == 2) {
        // Crisp editorial architectural grid + diagonal luminous wave
        float2 px = uv * uBg.xy;
        float gx = abs(frac(px.x / 64.0) - 0.5) * 64.0;
        float gy = abs(frac(px.y / 64.0) - 0.5) * 64.0;
        float gridLine = max(1.0 - smoothstep(0.0, 1.2, gx), 1.0 - smoothstep(0.0, 1.2, gy));
        col += gridLine * 0.14;
        float band = exp(-pow((uv.y - 0.5 - 0.18 * sin(uv.x * 5.0 + t * 0.6)) * 12.0, 2.0));
        col += band * float3(0.28, 0.52, 0.62) * 0.35;
    } else {
        // Subtle crisp light ribs for liquid-glass lens inspection
        float rib = smoothstep(0.96, 1.0, abs(sin((uv.x * 6.0 + uv.y * 0.25) * 3.14159)));
        col += rib * 0.10;
    }

    return float4(saturate(col * 0.94), 1.0);
}
)";

const char* kCopyHLSL = R"(
Texture2D<float4> gTex : register(t0);
SamplerState gLin : register(s0);
struct VSOut { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VSOut VSCopy(uint id : SV_VertexID) {
    float2 t = float2((id << 1) & 2, id & 2);
    VSOut o;
    o.pos = float4(t * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
    o.uv = t;
    return o;
}
float4 PSCopy(VSOut i) : SV_Target { return float4(gTex.Sample(gLin, i.uv).rgb, 1.0); }
)";

template <typename T>
void SafeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }

std::wstring ExeDir() {
    wchar_t buf[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring p(buf);
    auto pos = p.find_last_of(L"\\/");
    return (pos == std::wstring::npos) ? L"." : p.substr(0, pos);
}

bool ReadFileBytes(const std::wstring& path, std::vector<uint8_t>& out) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz{};
    if (!GetFileSizeEx(h, &sz) || sz.QuadPart <= 0 || sz.QuadPart > 16 * 1024 * 1024) {
        CloseHandle(h); return false;
    }
    out.resize(static_cast<size_t>(sz.QuadPart));
    DWORD read = 0;
    BOOL ok = ReadFile(h, out.data(), static_cast<DWORD>(out.size()), &read, nullptr);
    CloseHandle(h);
    return ok && read == out.size();
}

bool GetFileModTime(const std::wstring& path, FILETIME& out) {
    WIN32_FILE_ATTRIBUTE_DATA d{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &d)) return false;
    out = d.ftLastWriteTime;
    return true;
}

float Lerp(float a, float b, float t) { return a + (b - a) * t; }

void CopyTextToClipboard(HWND owner, const std::wstring& text) {
    if (!OpenClipboard(owner)) return;
    EmptyClipboard();
    size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (mem) {
        void* dst = GlobalLock(mem);
        std::memcpy(dst, text.c_str(), bytes);
        GlobalUnlock(mem);
        SetClipboardData(CF_UNICODETEXT, mem);
    }
    CloseClipboard();
}

struct App {
    HWND hwnd = nullptr;
    HWND panel = nullptr;
    HFONT uiFont = nullptr;
    HFONT uiFontBold = nullptr;
    HBRUSH panelBrush = nullptr;
    HBRUSH cardBrush = nullptr;

    HWND sliders[6]{};
    HWND labels[6]{};
    HWND presetBtns[4]{};
    HWND btnBg = nullptr, btnPause = nullptr;
    HWND statusText = nullptr;

    UINT width = 1280, height = 740;
    bool showPanel = true;
    bool showExtra = true;
    bool animate = true;
    bool fullscreen = false;
    bool syncingUi = false;
    WINDOWPLACEMENT savedPlacement{ sizeof(WINDOWPLACEMENT) };

    ID3D11Device* dev = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    IDXGISwapChain* swap = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;

    ID3D11VertexShader *vsBg = nullptr, *vsCopy = nullptr, *vsGlass = nullptr;
    ID3D11PixelShader  *psBg = nullptr, *psCopy = nullptr, *psGlass = nullptr;
    ID3D11Buffer *cbParams = nullptr, *cbBg = nullptr;
    ID3D11SamplerState* sampler = nullptr;
    ID3D11BlendState* blendPremul = nullptr;
    ID3D11RasterizerState *rastScissor = nullptr, *rastNoScissor = nullptr;

    // Offscreen mipmapped backdrop target (so shader blur/refraction samples live animated frame!)
    ID3D11Texture2D* texBack = nullptr;
    ID3D11RenderTargetView* rtvBack = nullptr;
    ID3D11ShaderResourceView* srvBack = nullptr;
    ID3D11Texture2D* texLabel = nullptr;
    ID3D11ShaderResourceView* srvLabel = nullptr;
    ID3D11Texture2D* texSdf = nullptr;
    ID3D11ShaderResourceView* srvSdf = nullptr;

    std::wstring baseDir, shaderPath, gpuName = L"Direct3D 11", shaderStatus = L"Precompiled CSO", lastError;
    FILETIME lastShaderTime{};
    bool hasShaderTime = false;

    int presetIdx = 0;
    int bgMode = 0;
    GlassState cur = kPresets[0].st;
    GlassState tgt = kPresets[0].st;

    // Main draggable slab + extra dock pill & speech bubble
    float slabCx = 490.0f, slabCy = 350.0f;
    float pillCx = 490.0f, pillCy = 640.0f;
    float bubCx  = 780.0f, bubCy  = 210.0f;
    int dragTarget = 0; // 0 none, 1 slab, 2 bubble
    float dragOffX = 0.0f, dragOffY = 0.0f;
    float pressGlow = 0.0f, pressX = 0.0f, pressY = 0.0f;

    LARGE_INTEGER freq{}, lastTick{};
    float animTime = 0.0f;
    float fps = 60.0f;
    int frameAccum = 0;
    float fpsTimer = 0.0f;
    std::wstring toastMsg;
    float toastTimer = 0.0f;

    float DpiScale() const {
        UINT dpi = hwnd ? GetDpiForWindow(hwnd) : 96;
        return dpi > 0 ? static_cast<float>(dpi) / 96.0f : 1.0f;
    }

    int PanelWidthPx() const {
        return showPanel ? static_cast<int>(kPanelWidthBase * DpiScale()) : 0;
    }

    UINT StageWidth() const {
        int pw = PanelWidthPx();
        return (width > static_cast<UINT>(pw + 64)) ? (width - pw) : width;
    }

    void Toast(const std::wstring& msg, float secs = 2.4f) {
        toastMsg = msg;
        toastTimer = secs;
    }

    void ReleaseRT() { SafeRelease(rtv); }

    bool CreateRT() {
        ID3D11Texture2D* bb = nullptr;
        if (FAILED(swap->GetBuffer(0, IID_PPV_ARGS(&bb)))) return false;
        HRESULT hr = dev->CreateRenderTargetView(bb, nullptr, &rtv);
        SafeRelease(bb);
        return SUCCEEDED(hr);
    }

    bool CreateBackdropRT(UINT w, UINT h) {
        SafeRelease(srvBack); SafeRelease(rtvBack); SafeRelease(texBack);
        if (w < 16 || h < 16) return false;
        D3D11_TEXTURE2D_DESC td{};
        td.Width = w; td.Height = h;
        td.MipLevels = 0; // full mip chain for glass blur
        td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        td.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
        if (FAILED(dev->CreateTexture2D(&td, nullptr, &texBack))) return false;
        if (FAILED(dev->CreateRenderTargetView(texBack, nullptr, &rtvBack))) return false;
        if (FAILED(dev->CreateShaderResourceView(texBack, nullptr, &srvBack))) return false;
        return true;
    }

    bool CompileFromSource(const std::wstring& path, ID3D11VertexShader** outVs, ID3D11PixelShader** outPs) {
        ID3DBlob *vsb = nullptr, *psb = nullptr, *err = nullptr;
        HRESULT hr = D3DCompileFromFile(path.c_str(), nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
                                        "VSMain", "vs_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &vsb, &err);
        if (FAILED(hr) || !vsb) {
            if (err) {
                std::string s(static_cast<const char*>(err->GetBufferPointer()), err->GetBufferSize());
                lastError = std::wstring(s.begin(), s.end());
            }
            SafeRelease(err); SafeRelease(vsb); return false;
        }
        SafeRelease(err);
        hr = D3DCompileFromFile(path.c_str(), nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
                                "PSMain", "ps_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &psb, &err);
        if (FAILED(hr) || !psb) {
            if (err) {
                std::string s(static_cast<const char*>(err->GetBufferPointer()), err->GetBufferSize());
                lastError = std::wstring(s.begin(), s.end());
            }
            SafeRelease(err); SafeRelease(vsb); SafeRelease(psb); return false;
        }
        SafeRelease(err);
        ID3D11VertexShader* nvs = nullptr; ID3D11PixelShader* nps = nullptr;
        hr = dev->CreateVertexShader(vsb->GetBufferPointer(), vsb->GetBufferSize(), nullptr, &nvs);
        if (SUCCEEDED(hr)) hr = dev->CreatePixelShader(psb->GetBufferPointer(), psb->GetBufferSize(), nullptr, &nps);
        SafeRelease(vsb); SafeRelease(psb);
        if (FAILED(hr)) { SafeRelease(nvs); SafeRelease(nps); return false; }
        *outVs = nvs; *outPs = nps;
        lastError.clear();
        return true;
    }

    bool LoadGlassShaders(bool preferSource) {
        ID3D11VertexShader* nvs = nullptr; ID3D11PixelShader* nps = nullptr;
        if (preferSource) {
            if (CompileFromSource(shaderPath, &nvs, &nps)) {
                SafeRelease(vsGlass); SafeRelease(psGlass);
                vsGlass = nvs; psGlass = nps;
                shaderStatus = L"Hot-reloaded glass.hlsl";
                Toast(L"Reloaded glass.hlsl cleanly");
                return true;
            }
            shaderStatus = L"Shader error (kept previous)";
            Toast(L"Shader compile failed — kept last working shader", 3.5f);
            return false;
        }

        const std::wstring candidates[][2] = {
            { baseDir + L"\\shaders\\glass_vs.cso", baseDir + L"\\shaders\\glass_ps.cso" },
            { baseDir + L"\\glass_vs.cso",          baseDir + L"\\glass_ps.cso" },
            { baseDir + L"\\..\\build\\glass_vs.cso", baseDir + L"\\..\\build\\glass_ps.cso" },
        };
        for (const auto& pair : candidates) {
            std::vector<uint8_t> vb, pb;
            if (ReadFileBytes(pair[0], vb) && ReadFileBytes(pair[1], pb)) {
                if (SUCCEEDED(dev->CreateVertexShader(vb.data(), vb.size(), nullptr, &nvs)) &&
                    SUCCEEDED(dev->CreatePixelShader(pb.data(), pb.size(), nullptr, &nps))) {
                    SafeRelease(vsGlass); SafeRelease(psGlass);
                    vsGlass = nvs; psGlass = nps;
                    shaderStatus = L"Precompiled DXBC (.cso)";
                    return true;
                }
                SafeRelease(nvs); SafeRelease(nps);
            }
        }
        for (const std::wstring& sp : { baseDir + L"\\glass.hlsl", baseDir + L"\\..\\shader\\glass.hlsl" }) {
            if (CompileFromSource(sp, &nvs, &nps)) {
                SafeRelease(vsGlass); SafeRelease(psGlass);
                vsGlass = nvs; psGlass = nps;
                shaderPath = sp;
                shaderStatus = L"Compiled glass.hlsl";
                return true;
            }
        }
        return false;
    }

    void CheckHotReload() {
        FILETIME ft{};
        if (!GetFileModTime(shaderPath, ft)) return;
        if (!hasShaderTime) { lastShaderTime = ft; hasShaderTime = true; return; }
        if (CompareFileTime(&ft, &lastShaderTime) != 0) {
            lastShaderTime = ft;
            LoadGlassShaders(true);
            UpdateStatusText();
        }
    }

    void BuildTextOverlayTexture(UINT w, UINT h) {
        SafeRelease(srvLabel); SafeRelease(texLabel);
        if (w < 64 || h < 64) return;
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = static_cast<LONG>(w);
        bi.bmiHeader.biHeight = -static_cast<LONG>(h);
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        HDC dc = CreateCompatibleDC(nullptr);
        HBITMAP dib = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!dib || !bits) { if (dib) DeleteObject(dib); DeleteDC(dc); return; }
        HGDIOBJ ob = SelectObject(dc, dib);
        std::memset(bits, 0, static_cast<size_t>(w) * h * 4);

        SetBkMode(dc, TRANSPARENT);
        int fs = static_cast<int>(std::fmin(w * 0.145f, h * 0.25f));
        HFONT fBig = CreateFontW(-fs, 0, 0, 0, FW_EXTRABOLD, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                 DEFAULT_PITCH, L"Segoe UI");
        HGDIOBJ of = SelectObject(dc, fBig);
        SetTextColor(dc, RGB(255, 255, 255));
        RECT tr{ 0, static_cast<LONG>(h * 0.29f), static_cast<LONG>(w), static_cast<LONG>(h * 0.56f) };
        DrawTextW(dc, L"BLAST UI", -1, &tr, DT_CENTER | DT_SINGLELINE | DT_VCENTER);

        int fsSub = std::max(15, static_cast<int>(18 * DpiScale()));
        HFONT fSub = CreateFontW(-fsSub, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                 DEFAULT_PITCH, L"Segoe UI");
        SelectObject(dc, fSub);
        RECT sr{ 0, static_cast<LONG>(h * 0.54f), static_cast<LONG>(w), static_cast<LONG>(h * 0.62f) };
        DrawTextW(dc, L"by Udaykiran Jammula  \u2022  Direct3D 11 Liquid Glass Studio", -1, &sr, DT_CENTER | DT_SINGLELINE | DT_VCENTER);
        SelectObject(dc, of);
        DeleteObject(fBig); DeleteObject(fSub);

        // Compute clean RGBA with alpha from luminance so text blends crisply over animated backdrop
        auto* p = static_cast<uint8_t*>(bits);
        std::vector<uint8_t> rgba(static_cast<size_t>(w) * h * 4);
        for (size_t i = 0; i < static_cast<size_t>(w) * h; ++i) {
            uint8_t b = p[i * 4 + 0], g = p[i * 4 + 1], r = p[i * 4 + 2];
            uint8_t a = static_cast<uint8_t>((std::max)(r, (std::max)(g, b)) * 0.90f);
            rgba[i * 4 + 0] = a; // premultiplied white
            rgba[i * 4 + 1] = a;
            rgba[i * 4 + 2] = a;
            rgba[i * 4 + 3] = a;
        }
        SelectObject(dc, ob); DeleteObject(dib); DeleteDC(dc);

        D3D11_TEXTURE2D_DESC td{};
        td.Width = w; td.Height = h; td.MipLevels = 1; td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R8G8B8A8_UNORM; td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_IMMUTABLE; td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA init{ rgba.data(), w * 4, 0 };
        if (SUCCEEDED(dev->CreateTexture2D(&td, &init, &texLabel))) {
            dev->CreateShaderResourceView(texLabel, nullptr, &srvLabel);
        }
    }

    bool InitD3D(bool headless) {
        DXGI_SWAP_CHAIN_DESC scd{};
        scd.BufferCount = 2;
        scd.BufferDesc.Width = width;
        scd.BufferDesc.Height = height;
        scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        scd.OutputWindow = hwnd;
        scd.SampleDesc.Count = 1;
        scd.Windowed = TRUE;
        scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

        const D3D_FEATURE_LEVEL fls[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0 };
        D3D_FEATURE_LEVEL got{};
        HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
                                                   fls, 3, D3D11_SDK_VERSION, &scd, &swap, &dev, &got, &ctx);
        if (FAILED(hr)) {
            hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
                                               fls, 3, D3D11_SDK_VERSION, &scd, &swap, &dev, &got, &ctx);
        }
        if (FAILED(hr) || !CreateRT()) return false;

        // Read real GPU adapter name
        IDXGIDevice* dxgiDev = nullptr;
        if (SUCCEEDED(dev->QueryInterface(IID_PPV_ARGS(&dxgiDev)))) {
            IDXGIAdapter* ad = nullptr;
            if (SUCCEEDED(dxgiDev->GetAdapter(&ad))) {
                DXGI_ADAPTER_DESC desc{};
                if (SUCCEEDED(ad->GetDesc(&desc))) gpuName = desc.Description;
                SafeRelease(ad);
            }
            SafeRelease(dxgiDev);
        }

        // Compile internal backdrop & copy shaders
        ID3DBlob *vb = nullptr, *pb = nullptr, *err = nullptr;
        auto compileInline = [&](const char* src, const char* vsEntry, const char* psEntry,
                                 ID3D11VertexShader** ovs, ID3D11PixelShader** ops) -> bool {
            if (FAILED(D3DCompile(src, std::strlen(src), "inline", nullptr, nullptr, vsEntry, "vs_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &vb, &err))) {
                SafeRelease(err); return false;
            }
            SafeRelease(err);
            if (FAILED(D3DCompile(src, std::strlen(src), "inline", nullptr, nullptr, psEntry, "ps_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &pb, &err))) {
                SafeRelease(err); SafeRelease(vb); return false;
            }
            SafeRelease(err);
            bool ok = SUCCEEDED(dev->CreateVertexShader(vb->GetBufferPointer(), vb->GetBufferSize(), nullptr, ovs)) &&
                      SUCCEEDED(dev->CreatePixelShader(pb->GetBufferPointer(), pb->GetBufferSize(), nullptr, ops));
            SafeRelease(vb); SafeRelease(pb);
            return ok;
        };
        if (!compileInline(kBackdropHLSL, "VSBg", "PSBg", &vsBg, &psBg)) return false;
        if (!compileInline(kCopyHLSL, "VSCopy", "PSCopy", &vsCopy, &psCopy)) return false;

        // Constant buffers
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = sizeof(GlassParams); bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER; bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(dev->CreateBuffer(&bd, nullptr, &cbParams))) return false;
        bd.ByteWidth = sizeof(BackdropParams);
        if (FAILED(dev->CreateBuffer(&bd, nullptr, &cbBg))) return false;

        // Sampler & blend & rasterizers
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
        rd.FillMode = D3D11_FILL_SOLID; rd.CullMode = D3D11_CULL_NONE;
        dev->CreateRasterizerState(&rd, &rastNoScissor);
        rd.ScissorEnable = TRUE;
        dev->CreateRasterizerState(&rd, &rastScissor);

        // Dummy 1x1 SDF on t1
        float z[2] = { 0.0f, 0.0f };
        D3D11_TEXTURE2D_DESC td{};
        td.Width = td.Height = 1; td.MipLevels = 1; td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R32G32_FLOAT; td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_IMMUTABLE; td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA init{ z, sizeof(z), 0 };
        dev->CreateTexture2D(&td, &init, &texSdf);
        dev->CreateShaderResourceView(texSdf, nullptr, &srvSdf);

        baseDir = ExeDir();
        shaderPath = baseDir + L"\\glass.hlsl";
        if (!GetFileModTime(shaderPath, lastShaderTime)) shaderPath = baseDir + L"\\..\\shader\\glass.hlsl";
        hasShaderTime = GetFileModTime(shaderPath, lastShaderTime);
        if (!LoadGlassShaders(false)) return false;

        UINT sw = headless ? width : StageWidth();
        CreateBackdropRT(sw, height);
        BuildTextOverlayTexture(sw, height);
        ResetLayout();

        QueryPerformanceFrequency(&freq);
        QueryPerformanceCounter(&lastTick);
        return true;
    }

    void ResetLayout() {
        float sw = static_cast<float>(StageWidth());
        float sh = static_cast<float>(height);
        float d = DpiScale();
        slabCx = sw * 0.50f;
        slabCy = sh * 0.45f;
        pillCx = sw * 0.50f;
        pillCy = sh - 62.0f * d;
        bubCx  = sw * 0.72f;
        bubCy  = sh * 0.25f;
    }

    void ApplyPreset(int idx) {
        presetIdx = std::clamp(idx, 0, 3);
        tgt = kPresets[presetIdx].st;
        SyncControlsFromTarget();
        Toast(std::wstring(L"Preset: ") + kPresets[presetIdx].name);
    }

    void DrawGlassPiece(float cx, float cy, float gw, float gh, float radius,
                        float refract, float edge, float chroma, float tintStr,
                        float blur, float shOp, float shSoft, float fx,
                        float shape, float bubbleTailY, float glow, float gx, float gy) {
        float sw = static_cast<float>(StageWidth());
        float sh = static_cast<float>(height);
        float d = DpiScale();
        float margin = 90.0f * d;
        float l = std::fmax(0.0f, cx - gw * 0.5f - margin);
        float t = std::fmax(0.0f, cy - gh * 0.5f - margin);
        float r = std::fmin(sw, cx + gw * 0.5f + margin);
        float b = std::fmin(sh, cy + gh * 0.5f + margin);
        if (r <= l || b <= t) return;

        GlassParams gp{};
        gp.uA[0] = sw; gp.uA[1] = sh; gp.uA[2] = cx; gp.uA[3] = cy;
        gp.uB[0] = gw; gp.uB[1] = gh;
        gp.uC[0] = sw; gp.uC[1] = sh; gp.uC[2] = d;  gp.uC[3] = animTime;
        gp.uD[0] = refract; gp.uD[1] = edge; gp.uD[2] = chroma; gp.uD[3] = tintStr;
        gp.uE[0] = 0.0f; gp.uE[1] = radius; gp.uE[2] = shOp; gp.uE[3] = shSoft;
        gp.uF[0] = 1.0f; gp.uF[1] = 1.0f; gp.uF[2] = 1.0f; gp.uF[3] = 1.0f;
        gp.uG[0] = l; gp.uG[1] = t; gp.uG[2] = r; gp.uG[3] = b;
        gp.uH[0] = 0.0f; gp.uH[1] = 4.0f; gp.uH[2] = margin; gp.uH[3] = 1.0f;
        gp.uI[0] = shape; gp.uI[1] = 1.0f; gp.uI[2] = blur; gp.uI[3] = 0.0f;
        if (shape > 2.5f) {
            gp.uJ[0] = 0.0f; gp.uJ[1] = bubbleTailY; gp.uJ[2] = 1.0f; gp.uJ[3] = 0.0f;
        } else {
            gp.uJ[0] = glow; gp.uJ[1] = gx; gp.uJ[2] = gy; gp.uJ[3] = std::fmax(gw, 60.0f);
        }
        gp.uK[0] = fx; gp.uK[1] = 1.0f; gp.uK[2] = 1.0f; gp.uK[3] = 0.0f;

        D3D11_MAPPED_SUBRESOURCE ms{};
        if (SUCCEEDED(ctx->Map(cbParams, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
            std::memcpy(ms.pData, &gp, sizeof(gp));
            ctx->Unmap(cbParams, 0);
        }
        D3D11_RECT sc{ static_cast<LONG>(l), static_cast<LONG>(t), static_cast<LONG>(r), static_cast<LONG>(b) };
        ctx->RSSetScissorRects(1, &sc);
        ctx->Draw(3, 0);
    }

    void Render(bool present = true) {
        if (!ctx || !rtv || !rtvBack || !srvBack || !vsGlass || !psGlass) return;

        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        float dt = static_cast<float>(now.QuadPart - lastTick.QuadPart) / static_cast<float>(freq.QuadPart);
        lastTick = now;
        dt = std::clamp(dt, 0.0f, 0.05f);
        if (animate) animTime += dt;

        // FPS counter
        frameAccum++;
        fpsTimer += dt;
        if (fpsTimer >= 0.5f) {
            fps = static_cast<float>(frameAccum) / fpsTimer;
            frameAccum = 0; fpsTimer = 0.0f;
            UpdateStatusText();
        }
        if (toastTimer > 0.0f) toastTimer = std::fmax(0.0f, toastTimer - dt);

        // Smooth exponential morphing of glass parameters
        float k = 1.0f - expf(-dt * 12.0f);
        cur.w            = Lerp(cur.w,            tgt.w,            k);
        cur.h            = Lerp(cur.h,            tgt.h,            k);
        cur.radius       = Lerp(cur.radius,       tgt.radius,       k);
        cur.refraction   = Lerp(cur.refraction,   tgt.refraction,   k);
        cur.edge         = Lerp(cur.edge,         tgt.edge,         k);
        cur.chroma       = Lerp(cur.chroma,       tgt.chroma,       k);
        cur.tintStrength = Lerp(cur.tintStrength, tgt.tintStrength, k);
        cur.blur         = Lerp(cur.blur,         tgt.blur,         k);
        cur.shadowOp     = Lerp(cur.shadowOp,     tgt.shadowOp,     k);
        cur.shadowSoft   = Lerp(cur.shadowSoft,   tgt.shadowSoft,   k);

        UINT sw = StageWidth();
        float fsw = static_cast<float>(sw), fsh = static_cast<float>(height), d = DpiScale();

        // Pass 1: render animated GPU backdrop into mipmapped offscreen RT
        D3D11_VIEWPORT vp{ 0, 0, fsw, fsh, 0.0f, 1.0f };
        ctx->RSSetViewports(1, &vp);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->IASetInputLayout(nullptr);
        ctx->OMSetRenderTargets(1, &rtvBack, nullptr);
        ctx->RSSetState(rastNoScissor);
        ctx->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);

        BackdropParams bp{ { fsw, fsh, animTime, static_cast<float>(bgMode) } };
        D3D11_MAPPED_SUBRESOURCE ms{};
        if (SUCCEEDED(ctx->Map(cbBg, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
            std::memcpy(ms.pData, &bp, sizeof(bp));
            ctx->Unmap(cbBg, 0);
        }
        ctx->VSSetShader(vsBg, nullptr, 0);
        ctx->PSSetShader(psBg, nullptr, 0);
        ctx->PSSetConstantBuffers(0, 1, &cbBg);
        ctx->Draw(3, 0);

        // Blend editorial "BLAST UI" text into backdrop so glass visibly refracts the typography!
        if (srvLabel) {
            ctx->OMSetBlendState(blendPremul, nullptr, 0xFFFFFFFF);
            ctx->VSSetShader(vsCopy, nullptr, 0);
            ctx->PSSetShader(psCopy, nullptr, 0);
            ctx->PSSetShaderResources(0, 1, &srvLabel);
            ctx->PSSetSamplers(0, 1, &sampler);
            ctx->Draw(3, 0);
        }

        // Unbind SRV & generate mipmaps for cheap wide Gaussian blur
        ID3D11ShaderResourceView* nullSrvs[2] = { nullptr, nullptr };
        ctx->PSSetShaderResources(0, 2, nullSrvs);
        ctx->GenerateMips(srvBack);

        // Pass 2: copy backdrop to swapchain backbuffer
        ctx->OMSetRenderTargets(1, &rtv, nullptr);
        ctx->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);
        ctx->VSSetShader(vsCopy, nullptr, 0);
        ctx->PSSetShader(psCopy, nullptr, 0);
        ctx->PSSetShaderResources(0, 1, &srvBack);
        ctx->PSSetSamplers(0, 1, &sampler);
        ctx->Draw(3, 0);

        // Pass 3: render live liquid-glass elements via MIT shader/glass.hlsl
        ctx->RSSetState(rastScissor);
        ctx->OMSetBlendState(blendPremul, nullptr, 0xFFFFFFFF);
        ctx->VSSetShader(vsGlass, nullptr, 0);
        ctx->PSSetShader(psGlass, nullptr, 0);
        ctx->PSSetConstantBuffers(0, 1, &cbParams);
        ID3D11ShaderResourceView* srvs[2] = { srvBack, srvSdf };
        ctx->PSSetShaderResources(0, 2, srvs);
        ctx->PSSetSamplers(0, 1, &sampler);

        // Extra decorative dock pill & speech bubble showcase multiple shader modes simultaneously
        if (showExtra) {
            pillCx = fsw * 0.50f;
            pillCy = fsh - 56.0f * d;
            DrawGlassPiece(pillCx, pillCy, std::fmin(fsw - 60.0f * d, 430.0f * d), 56.0f * d, 28.0f,
                           1.9f, 6.0f, 0.02f, 0.08f, 4.0f, 0.22f, 10.0f, 1.3f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            DrawGlassPiece(bubCx, bubCy, 138.0f * d, 38.0f * d, 19.0f,
                           1.1f, 5.0f, 0.03f, 0.0f, 4.0f, 0.16f, 6.0f, 9.3f, 3.0f, 7.5f, 0.0f, 0.0f, 0.0f);
        }

        // Main interactive liquid-glass lens slab
        DrawGlassPiece(slabCx, slabCy, cur.w * d, cur.h * d, cur.radius,
                       cur.refraction, cur.edge, cur.chroma, cur.tintStrength, cur.blur,
                       cur.shadowOp, cur.shadowSoft, cur.fx, 0.0f, 0.0f,
                       pressGlow, pressX, pressY);

        ctx->PSSetShaderResources(0, 2, nullSrvs);
        if (present) swap->Present(1, 0);
    }

    std::wstring BuildPresetJson() const {
        wchar_t buf[512]{};
        swprintf_s(buf,
            L"{\r\n  \"app\": \"BLAST UI\",\r\n  \"developer\": \"Udaykiran Jammula\",\r\n  \"preset\": \"%s\",\r\n"
            L"  \"refraction\": %.2f,\r\n  \"edgeThickness\": %.2f,\r\n  \"backgroundBlur\": %.2f,\r\n"
            L"  \"colourSplit\": %.3f,\r\n  \"whiteTint\": %.2f,\r\n  \"cornerRadius\": %.0f\r\n}",
            kPresets[presetIdx].name, tgt.refraction, tgt.edge, tgt.blur,
            tgt.chroma, tgt.tintStrength, tgt.radius);
        return buf;
    }

    void UpdateStatusText() {
        if (!statusText) return;
        wchar_t buf[512]{};
        swprintf_s(buf, L"FPS: %.0f  \u2022  %s\r\nGPU: %s\r\n%s",
                   fps, shaderStatus.c_str(), gpuName.c_str(),
                   toastTimer > 0.0f ? toastMsg.c_str() : L"Keys: 1-4 Presets | B Backdrop | Tab Panel | F11 Fullscreen");
        SetWindowTextW(statusText, buf);
    }

    void SyncControlsFromTarget() {
        if (!panel) return;
        syncingUi = true;
        auto setS = [&](int idx, int val, const wchar_t* fmt, float display) {
            SendMessageW(sliders[idx], TBM_SETPOS, TRUE, val);
            wchar_t b[64]{}; swprintf_s(b, fmt, display);
            SetWindowTextW(labels[idx], b);
        };
        setS(0, static_cast<int>(std::lround(tgt.refraction * 20.0f)),   L"Refraction: %.2f",      tgt.refraction);
        setS(1, static_cast<int>(std::lround(tgt.edge * 2.0f)),          L"Edge thickness: %.1f",  tgt.edge);
        setS(2, static_cast<int>(std::lround(tgt.blur * 2.0f)),          L"Background blur: %.1f", tgt.blur);
        setS(3, static_cast<int>(std::lround(tgt.chroma * 500.0f)),      L"Colour split: %.3f",    tgt.chroma);
        setS(4, static_cast<int>(std::lround(tgt.tintStrength * 100.f)), L"White tint: %.2f",      tgt.tintStrength);
        setS(5, static_cast<int>(std::lround(tgt.radius)),               L"Corner radius: %.0f",   tgt.radius);
        if (btnBg) {
            std::wstring bt = L"Backdrop: "; bt += kBackdropNames[bgMode];
            SetWindowTextW(btnBg, bt.c_str());
        }
        if (btnPause) SetWindowTextW(btnPause, animate ? L"Pause Motion" : L"Play Motion");
        syncingUi = false;
    }

    void ShowAbout() {
        std::wstring msg =
            L"BLAST UI by Udaykiran Jammula\n"
            L"Version " + std::wstring(kAppVersion) + L" (Native Direct3D 11 Liquid Glass Studio)\n\n"
            L"GPU: " + gpuName + L"\n"
            L"Shader status: " + shaderStatus + L"\n"
            L"Active preset: " + std::wstring(kPresets[presetIdx].name) + L"\n"
            L"Backdrop: " + std::wstring(kBackdropNames[bgMode]) + L"\n\n"
            L"Built from the MIT-licensed liquid-glass HLSL shader derived from BubuOS\n"
            L"(Copyright (c) 2026 hellomyfriend19). See LICENSE and NOTICE.md.\n\n"
            L"Note: This executable is an original MIT-licensed D3D11 Liquid Glass Studio,\n"
            L"not the closed-source BubuOS Windows taskbar-replacement shell.";
        MessageBoxW(hwnd, msg.c_str(), L"About BLAST UI", MB_OK | MB_ICONINFORMATION);
    }

    void ToggleFullscreen() {
        if (!fullscreen) {
            GetWindowPlacement(hwnd, &savedPlacement);
            MONITORINFO mi{ sizeof(mi) };
            GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY), &mi);
            SetWindowLongPtrW(hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
            SetWindowPos(hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
                         mi.rcMonitor.right - mi.rcMonitor.left,
                         mi.rcMonitor.bottom - mi.rcMonitor.top,
                         SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
            fullscreen = true;
        } else {
            SetWindowLongPtrW(hwnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
            SetWindowPlacement(hwnd, &savedPlacement);
            SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
            fullscreen = false;
        }
    }

    void LayoutPanel() {
        if (!panel) return;
        if (!showPanel) { ShowWindow(panel, SW_HIDE); return; }
        int pw = PanelWidthPx();
        SetWindowPos(panel, nullptr, width - pw, 0, pw, height, SWP_NOZORDER | SWP_SHOWWINDOW);
    }

    bool CreatePanel(HINSTANCE hInst) {
        panelBrush = CreateSolidBrush(RGB(12, 28, 44));
        cardBrush  = CreateSolidBrush(RGB(18, 40, 62));

        float d = DpiScale();
        auto S = [&](int v) { return static_cast<int>(v * d); };
        uiFont     = CreateFontW(-S(14), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
        uiFontBold = CreateFontW(-S(15), 0, 0, 0, FW_BOLD,   FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");

        WNDCLASSEXW pc{ sizeof(pc) };
        pc.lpfnWndProc = PanelProc;
        pc.hInstance = hInst;
        pc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        pc.hbrBackground = panelBrush;
        pc.lpszClassName = kPanelClass;
        RegisterClassExW(&pc);

        panel = CreateWindowExW(0, kPanelClass, L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
                                width - PanelWidthPx(), 0, PanelWidthPx(), height, hwnd, nullptr, hInst, nullptr);
        if (!panel) return false;

        auto makeCtrl = [&](const wchar_t* cls, const wchar_t* txt, DWORD style, int x, int y, int w, int h, UINT id, HFONT f) {
            HWND c = CreateWindowExW(0, cls, txt, WS_CHILD | WS_VISIBLE | style, S(x), S(y), S(w), S(h),
                                     panel, reinterpret_cast<HMENU>(static_cast<uintptr_t>(id)), hInst, nullptr);
            SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(f), TRUE);
            return c;
        };

        int y = 16;
        makeCtrl(L"STATIC", L"BLAST UI STUDIO", SS_LEFT, 18, y, 256, 22, 0, uiFontBold); y += 22;
        makeCtrl(L"STATIC", L"by Udaykiran Jammula \u2022 v2.0", SS_LEFT, 18, y, 256, 18, 0, uiFont); y += 28;
        makeCtrl(L"STATIC", L"PRESETS (KEYS 1-4)", SS_LEFT, 18, y, 256, 18, 0, uiFontBold); y += 22;

        presetBtns[0] = makeCtrl(L"BUTTON", L"1. Slab",       BS_PUSHBUTTON,  18, y, 124, 30, IDC_BTN_SLAB,  uiFont);
        presetBtns[1] = makeCtrl(L"BUTTON", L"2. Water drop", BS_PUSHBUTTON, 150, y, 124, 30, IDC_BTN_DROP,  uiFont); y += 36;
        presetBtns[2] = makeCtrl(L"BUTTON", L"3. Frosted",    BS_PUSHBUTTON,  18, y, 124, 30, IDC_BTN_FROST, uiFont);
        presetBtns[3] = makeCtrl(L"BUTTON", L"4. Prism",      BS_PUSHBUTTON, 150, y, 124, 30, IDC_BTN_PRISM, uiFont); y += 44;

        makeCtrl(L"STATIC", L"SHADER PARAMETERS", SS_LEFT, 18, y, 256, 18, 0, uiFontBold); y += 24;

        struct SliderDef { UINT id; int lo, hi; };
        const SliderDef defs[6] = {
            { IDC_SLIDER_REFRACT, 0, 160 },
            { IDC_SLIDER_EDGE,    2,  80 },
            { IDC_SLIDER_BLUR,    0,  60 },
            { IDC_SLIDER_CHROMA,  0,  60 },
            { IDC_SLIDER_TINT,    0, 100 },
            { IDC_SLIDER_RADIUS,  0,  75 },
        };
        for (int i = 0; i < 6; ++i) {
            labels[i]  = makeCtrl(L"STATIC", L"", SS_LEFT, 18, y, 256, 18, 0, uiFont); y += 18;
            sliders[i] = makeCtrl(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS, 14, y, 264, 24, defs[i].id, uiFont);
            SendMessageW(sliders[i], TBM_SETRANGE, TRUE, MAKELPARAM(defs[i].lo, defs[i].hi));
            y += 32;
        }
        y += 6;
        btnBg    = makeCtrl(L"BUTTON", L"Backdrop: Caustics", BS_PUSHBUTTON, 18, y, 256, 30, IDC_BTN_BG, uiFont); y += 36;
        btnPause = makeCtrl(L"BUTTON", L"Pause Motion",       BS_PUSHBUTTON, 18, y, 124, 30, IDC_BTN_PAUSE, uiFont);
        makeCtrl(L"BUTTON", L"Copy JSON",   BS_PUSHBUTTON, 150, y, 124, 30, IDC_BTN_COPY,   uiFont); y += 36;
        makeCtrl(L"BUTTON", L"Reload HLSL", BS_PUSHBUTTON,  18, y, 124, 30, IDC_BTN_RELOAD, uiFont);
        makeCtrl(L"BUTTON", L"Reset View",  BS_PUSHBUTTON, 150, y, 124, 30, IDC_BTN_RESET,  uiFont); y += 36;
        makeCtrl(L"BUTTON", L"About BLAST UI (F1)", BS_PUSHBUTTON, 18, y, 256, 30, IDC_BTN_ABOUT, uiFont); y += 44;

        statusText = makeCtrl(L"STATIC", L"Initializing...", SS_LEFT, 18, y, 256, 92, 0, uiFont);
        SyncControlsFromTarget();
        UpdateStatusText();
        return true;
    }

    static LRESULT CALLBACK PanelProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

    bool RunSelfTest() {
        for (int p = 0; p < 4; ++p) {
            presetIdx = p;
            cur = tgt = kPresets[p].st;
            bgMode = p % 3;
            Render(false);
        }
        ID3D11Texture2D* bb = nullptr;
        if (FAILED(swap->GetBuffer(0, IID_PPV_ARGS(&bb)))) return false;
        D3D11_TEXTURE2D_DESC td{}; bb->GetDesc(&td);
        td.Usage = D3D11_USAGE_STAGING; td.BindFlags = 0; td.CPUAccessFlags = D3D11_CPU_ACCESS_READ; td.MiscFlags = 0;
        ID3D11Texture2D* stage = nullptr;
        if (FAILED(dev->CreateTexture2D(&td, nullptr, &stage))) { SafeRelease(bb); return false; }
        ctx->CopyResource(stage, bb);
        SafeRelease(bb);
        D3D11_MAPPED_SUBRESOURCE ms{};
        bool ok = false;
        if (SUCCEEDED(ctx->Map(stage, 0, D3D11_MAP_READ, 0, &ms))) {
            auto* row = static_cast<uint8_t*>(ms.pData) + static_cast<size_t>(height / 2) * ms.RowPitch;
            UINT sx = StageWidth() / 2;
            uint8_t r = row[sx * 4 + 0], g = row[sx * 4 + 1], b = row[sx * 4 + 2], a = row[sx * 4 + 3];
            ok = (a == 255) && (r + g + b > 20);
            ctx->Unmap(stage, 0);
        }
        SafeRelease(stage);
        return ok;
    }

    void Cleanup() {
        SafeRelease(srvSdf); SafeRelease(texSdf);
        SafeRelease(srvLabel); SafeRelease(texLabel);
        SafeRelease(srvBack); SafeRelease(rtvBack); SafeRelease(texBack);
        SafeRelease(rastScissor); SafeRelease(rastNoScissor);
        SafeRelease(blendPremul); SafeRelease(sampler);
        SafeRelease(cbBg); SafeRelease(cbParams);
        SafeRelease(psGlass); SafeRelease(vsGlass);
        SafeRelease(psCopy); SafeRelease(vsCopy);
        SafeRelease(psBg); SafeRelease(vsBg);
        SafeRelease(rtv); SafeRelease(swap);
        SafeRelease(ctx); SafeRelease(dev);
        if (uiFont) { DeleteObject(uiFont); uiFont = nullptr; }
        if (uiFontBold) { DeleteObject(uiFontBold); uiFontBold = nullptr; }
        if (panelBrush) { DeleteObject(panelBrush); panelBrush = nullptr; }
        if (cardBrush) { DeleteObject(cardBrush); cardBrush = nullptr; }
    }
};

App gApp;

LRESULT CALLBACK App::PanelProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CTLCOLORSTATIC: {
        HDC hdc = reinterpret_cast<HDC>(wp);
        SetTextColor(hdc, RGB(224, 240, 250));
        SetBkColor(hdc, RGB(12, 28, 44));
        return reinterpret_cast<LRESULT>(gApp.panelBrush);
    }
    case WM_HSCROLL:
        if (!gApp.syncingUi) {
            HWND s = reinterpret_cast<HWND>(lp);
            int pos = static_cast<int>(SendMessageW(s, TBM_GETPOS, 0, 0));
            if (s == gApp.sliders[0]) gApp.tgt.refraction   = pos / 20.0f;
            if (s == gApp.sliders[1]) gApp.tgt.edge         = pos / 2.0f;
            if (s == gApp.sliders[2]) gApp.tgt.blur         = pos / 2.0f;
            if (s == gApp.sliders[3]) gApp.tgt.chroma       = pos / 500.0f;
            if (s == gApp.sliders[4]) gApp.tgt.tintStrength = pos / 100.0f;
            if (s == gApp.sliders[5]) gApp.tgt.radius       = static_cast<float>(pos);
            gApp.SyncControlsFromTarget();
        }
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_BTN_SLAB:   gApp.ApplyPreset(0); break;
        case IDC_BTN_DROP:   gApp.ApplyPreset(1); break;
        case IDC_BTN_FROST:  gApp.ApplyPreset(2); break;
        case IDC_BTN_PRISM:  gApp.ApplyPreset(3); break;
        case IDC_BTN_BG:     gApp.bgMode = (gApp.bgMode + 1) % 3; gApp.SyncControlsFromTarget(); break;
        case IDC_BTN_PAUSE:  gApp.animate = !gApp.animate; gApp.SyncControlsFromTarget(); break;
        case IDC_BTN_COPY:   CopyTextToClipboard(gApp.hwnd, gApp.BuildPresetJson()); gApp.Toast(L"Preset JSON copied!"); gApp.UpdateStatusText(); break;
        case IDC_BTN_RELOAD: gApp.LoadGlassShaders(true); gApp.UpdateStatusText(); break;
        case IDC_BTN_RESET:  gApp.ResetLayout(); gApp.ApplyPreset(0); break;
        case IDC_BTN_ABOUT:  gApp.ShowAbout(); break;
        }
        SetFocus(gApp.hwnd);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_SIZE: {
        UINT nw = LOWORD(lp), nh = HIWORD(lp);
        if (gApp.swap && nw >= 64 && nh >= 64 && wp != SIZE_MINIMIZED) {
            gApp.width = nw; gApp.height = nh;
            gApp.LayoutPanel();
            gApp.ReleaseRT();
            gApp.swap->ResizeBuffers(0, nw, nh, DXGI_FORMAT_UNKNOWN, 0);
            gApp.CreateRT();
            UINT sw = gApp.StageWidth();
            gApp.CreateBackdropRT(sw, nh);
            gApp.BuildTextOverlayTexture(sw, nh);
            gApp.slabCx = std::clamp(gApp.slabCx, 60.0f, static_cast<float>(sw) - 60.0f);
            gApp.slabCy = std::clamp(gApp.slabCy, 60.0f, static_cast<float>(nh) - 60.0f);
            gApp.bubCx  = std::clamp(gApp.bubCx,  60.0f, static_cast<float>(sw) - 60.0f);
            gApp.bubCy  = std::clamp(gApp.bubCy,  40.0f, static_cast<float>(nh) - 80.0f);
        }
        return 0;
    }
    case WM_LBUTTONDOWN: {
        float x = static_cast<float>(GET_X_LPARAM(lp));
        float y = static_cast<float>(GET_Y_LPARAM(lp));
        float d = gApp.DpiScale();
        if (gApp.showExtra && std::fabs(x - gApp.bubCx) < 75.0f * d && std::fabs(y - gApp.bubCy) < 28.0f * d) {
            gApp.dragTarget = 2;
            gApp.dragOffX = gApp.bubCx - x;
            gApp.dragOffY = gApp.bubCy - y;
        } else {
            gApp.dragTarget = 1;
            gApp.dragOffX = gApp.slabCx - x;
            gApp.dragOffY = gApp.slabCy - y;
            gApp.pressGlow = 0.85f;
            gApp.pressX = x - gApp.slabCx;
            gApp.pressY = y - gApp.slabCy;
        }
        SetCapture(hwnd);
        return 0;
    }
    case WM_MOUSEMOVE:
        if (gApp.dragTarget != 0) {
            float x = static_cast<float>(GET_X_LPARAM(lp));
            float y = static_cast<float>(GET_Y_LPARAM(lp));
            if (gApp.dragTarget == 2) {
                gApp.bubCx = x + gApp.dragOffX;
                gApp.bubCy = y + gApp.dragOffY;
            } else {
                gApp.slabCx = x + gApp.dragOffX;
                gApp.slabCy = y + gApp.dragOffY;
                gApp.pressX = x - gApp.slabCx;
                gApp.pressY = y - gApp.slabCy;
            }
        }
        return 0;
    case WM_LBUTTONUP:
        if (gApp.dragTarget != 0) {
            gApp.dragTarget = 0;
            gApp.pressGlow = 0.0f;
            ReleaseCapture();
        }
        return 0;
    case WM_KEYDOWN:
        if (wp >= '1' && wp <= '4') gApp.ApplyPreset(static_cast<int>(wp - '1'));
        else if (wp == 'B') { gApp.bgMode = (gApp.bgMode + 1) % 3; gApp.SyncControlsFromTarget(); }
        else if (wp == VK_SPACE) { gApp.animate = !gApp.animate; gApp.SyncControlsFromTarget(); }
        else if (wp == VK_TAB) {
            gApp.showPanel = !gApp.showPanel;
            gApp.LayoutPanel();
            UINT sw = gApp.StageWidth();
            gApp.CreateBackdropRT(sw, gApp.height);
            gApp.BuildTextOverlayTexture(sw, gApp.height);
            gApp.ResetLayout();
        } else if (wp == 'R') { gApp.LoadGlassShaders(true); gApp.UpdateStatusText(); }
        else if (wp == 'C' && (GetKeyState(VK_CONTROL) & 0x8000)) { CopyTextToClipboard(hwnd, gApp.BuildPresetJson()); gApp.Toast(L"Preset JSON copied!"); gApp.UpdateStatusText(); }
        else if (wp == VK_F1) gApp.ShowAbout();
        else if (wp == VK_F11) gApp.ToggleFullscreen();
        else if (wp == VK_ESCAPE) { if (gApp.fullscreen) gApp.ToggleFullscreen(); else PostQuitMessage(0); }
        return 0;
    case WM_RBUTTONUP: {
        POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ClientToScreen(hwnd, &pt);
        HMENU m = CreatePopupMenu();
        for (int i = 0; i < 4; ++i)
            AppendMenuW(m, MF_STRING | (gApp.presetIdx == i ? MF_CHECKED : 0), IDM_PRESET_SLAB + i,
                        (std::wstring(L"Preset: ") + kPresets[i].name + L"\t" + std::to_wstring(i + 1)).c_str());
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        for (int i = 0; i < 3; ++i)
            AppendMenuW(m, MF_STRING | (gApp.bgMode == i ? MF_CHECKED : 0), IDM_BG_CAUSTICS + i,
                        (std::wstring(L"Backdrop: ") + kBackdropNames[i]).c_str());
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING | (gApp.showPanel ? MF_CHECKED : 0), IDM_TOGGLE_PANEL, L"Controls Panel\tTab");
        AppendMenuW(m, MF_STRING | (gApp.animate ? MF_CHECKED : 0), IDM_TOGGLE_ANIM, L"Ambient Motion\tSpace");
        AppendMenuW(m, MF_STRING | (gApp.showExtra ? MF_CHECKED : 0), IDM_TOGGLE_EXTRA, L"Show Dock Pill & Bubble");
        AppendMenuW(m, MF_STRING | (gApp.fullscreen ? MF_CHECKED : 0), IDM_TOGGLE_FULL, L"Fullscreen\tF11");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING, IDM_COPY_JSON, L"Copy Preset JSON\tCtrl+C");
        AppendMenuW(m, MF_STRING, IDM_RELOAD_SHADER, L"Reload glass.hlsl\tR");
        AppendMenuW(m, MF_STRING, IDM_RESET_LAYOUT, L"Reset Layout");
        AppendMenuW(m, MF_STRING, IDM_ABOUT, L"About BLAST UI...\tF1");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING, IDM_EXIT, L"Exit\tEsc");
        TrackPopupMenu(m, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
        DestroyMenu(m);
        return 0;
    }
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDM_PRESET_SLAB: case IDM_PRESET_DROP: case IDM_PRESET_FROST: case IDM_PRESET_PRISM:
            gApp.ApplyPreset(LOWORD(wp) - IDM_PRESET_SLAB); break;
        case IDM_BG_CAUSTICS: case IDM_BG_BARS: case IDM_BG_GRID:
            gApp.bgMode = LOWORD(wp) - IDM_BG_CAUSTICS; gApp.SyncControlsFromTarget(); break;
        case IDM_TOGGLE_PANEL:
            gApp.showPanel = !gApp.showPanel; gApp.LayoutPanel();
            gApp.CreateBackdropRT(gApp.StageWidth(), gApp.height);
            gApp.BuildTextOverlayTexture(gApp.StageWidth(), gApp.height);
            gApp.ResetLayout();
            break;
        case IDM_TOGGLE_ANIM: gApp.animate = !gApp.animate; gApp.SyncControlsFromTarget(); break;
        case IDM_TOGGLE_EXTRA: gApp.showExtra = !gApp.showExtra; break;
        case IDM_TOGGLE_FULL: gApp.ToggleFullscreen(); break;
        case IDM_COPY_JSON: CopyTextToClipboard(hwnd, gApp.BuildPresetJson()); gApp.Toast(L"Preset JSON copied!"); gApp.UpdateStatusText(); break;
        case IDM_RELOAD_SHADER: gApp.LoadGlassShaders(true); gApp.UpdateStatusText(); break;
        case IDM_RESET_LAYOUT: gApp.ResetLayout(); break;
        case IDM_ABOUT: gApp.ShowAbout(); break;
        case IDM_EXIT: PostQuitMessage(0); break;
        }
        return 0;
    case WM_TIMER:
        gApp.CheckHotReload();
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR cmdLine, int showCmd) {
    bool selfTest = cmdLine && std::wcsstr(cmdLine, L"--self-test") != nullptr;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    INITCOMMONCONTROLSEX icc{ sizeof(icc), ICC_BAR_CLASSES };
    InitCommonControlsEx(&icc);

    WNDCLASSEXW wc{ sizeof(wc) };
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(1));
    wc.hIconSm = wc.hIcon;
    wc.lpszClassName = kWindowClass;
    RegisterClassExW(&wc);

    RECT rc{ 0, 0, static_cast<LONG>(gApp.width), static_cast<LONG>(gApp.height) };
    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    AdjustWindowRect(&rc, style, FALSE);

    gApp.hwnd = CreateWindowExW(0, kWindowClass, kWindowTitle, style,
                                CW_USEDEFAULT, CW_USEDEFAULT,
                                rc.right - rc.left, rc.bottom - rc.top,
                                nullptr, nullptr, hInst, nullptr);
    if (!gApp.hwnd) return 1;

    // Immersive dark title bar & rounded corners on Windows 10/11
    BOOL dark = TRUE;
    DwmSetWindowAttribute(gApp.hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
    DWORD corner = DWMWCP_ROUND;
    DwmSetWindowAttribute(gApp.hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(corner));

    if (!gApp.InitD3D(selfTest)) {
        if (!selfTest) MessageBoxW(gApp.hwnd, L"Failed to initialize Direct3D 11 or load glass shader.", kWindowTitle, MB_OK | MB_ICONERROR);
        gApp.Cleanup();
        return 2;
    }

    if (selfTest) {
        bool ok = gApp.RunSelfTest();
        gApp.Cleanup();
        DestroyWindow(gApp.hwnd);
        return ok ? 0 : 3;
    }

    gApp.CreatePanel(hInst);
    ShowWindow(gApp.hwnd, showCmd);
    UpdateWindow(gApp.hwnd);
    SetTimer(gApp.hwnd, 1, 500, nullptr);

    MSG msg{};
    while (msg.message != WM_QUIT) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) break;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (msg.message != WM_QUIT) gApp.Render();
    }

    KillTimer(gApp.hwnd, 1);
    gApp.Cleanup();
    return 0;
}
