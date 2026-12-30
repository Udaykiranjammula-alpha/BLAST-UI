// BLAST UI v3.0 by Udaykiran Jammula — Native Windows Liquid Glass Desktop Shell
// License: MIT (see LICENSE and NOTICE.md).
// Built from scratch using Win32, Direct3D 11, Direct2D, DirectWrite, DirectComposition,
// DXGI Desktop Duplication, Core Audio COM, and the MIT-licensed shader/glass.hlsl
// (derived from BubuOS, Copyright (c) 2026 hellomyfriend19).

#include "glass_renderer.hpp"
#include <windowsx.h>
#include <commctrl.h>
#include <cwchar>

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "comctl32.lib")

namespace bui {

constexpr wchar_t kClsMenu[]   = L"BlastUI_MenuBar";
constexpr wchar_t kClsDock[]   = L"BlastUI_Dock";
constexpr wchar_t kClsWidget[] = L"BlastUI_Widgets";
constexpr wchar_t kClsPanel[]  = L"BlastUI_QuickPanel";
constexpr wchar_t kClsSearch[] = L"BlastUI_QuickSearch";

constexpr UINT HOTKEY_SEARCH = 101;
constexpr UINT HOTKEY_TBAR   = 102;
constexpr UINT HOTKEY_QUIT   = 103;

enum MenuCmd : UINT {
    CMD_SEARCH = 3001, CMD_PANEL, CMD_WIDGETS, CMD_TASKBAR, CMD_DARK,
    CMD_PRESET_0, CMD_PRESET_1, CMD_PRESET_2, CMD_PRESET_3,
    CMD_SETTINGS, CMD_TASKMGR, CMD_SNIP, CMD_LOCK, CMD_RELOAD, CMD_ABOUT, CMD_QUIT
};

struct DockItem {
    std::wstring label;
    std::wstring target; // exe/uri OR "#search", "#panel", "#trash"
    std::wstring iconPath;
    int iconIdx = 0;
    ID2D1Bitmap* bmp = nullptr;
    float scale = 1.0f;
    float bounce = 0.0f;
    float bounceV = 0.0f;
};

struct ShellApp {
    HINSTANCE hInst = nullptr;
    ShellGfx gfx;
    AudioControl audio;
    SysStats stats;
    HANDLE watchdog = nullptr;

    HMONITOR mon = nullptr;
    int monX = 0, monY = 0, monW = 1920, monH = 1080;
    float dpr = 1.0f;

    GlassSurface sMenu, sDock, sWidget, sPanel, sSearch;

    bool showWidgets = true;
    bool showPanel = false;
    bool showSearch = false;
    bool hideTaskbar = false;
    bool hiddenForFullscreen = false;
    int presetIdx = 0;
    bool darkMode = true;

    std::vector<DockItem> dock;
    int dockHover = -1;
    POINT dockMouse{ -1000, -1000 };
    bool dockMouseIn = false;

    // Quick Panel interactive state
    bool draggingVol = false;
    float vol = 0.65f;
    bool muted = false;

    // Quick Search state
    std::vector<SearchEntry> index;
    std::wstring query;
    std::wstring mathResult;
    std::vector<const SearchEntry*> matches;
    int searchSel = 0;

    // Widget dragging
    bool draggingWidget = false;
    POINT widgetDragOff{};
    int widgetX = 28, widgetY = 58;

    std::wstring activeTitle = L"Desktop";
    DWORD lastStatsTick = 0;
    DWORD lastTitleTick = 0;
    DWORD lastFsTick = 0;
    DWORD lastHotTick = 0;
    LARGE_INTEGER freq{}, lastTick{};

    int S(float v) const { return static_cast<int>(std::lround(v * dpr)); }
    const GlassPreset& P() const { return kPresets[presetIdx]; }

    void InitDockItems() {
        dock = {
            { L"Folders",     L"explorer.exe",           L"C:\\Windows\\explorer.exe", 0 },
            { L"Browser",     L"msedge.exe",             L"C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe", 0 },
            { L"Terminal",    L"powershell.exe",         L"C:\\Windows\\System32\\WindowsPowerShell\\v1.0\\powershell.exe", 0 },
            { L"Notepad",     L"notepad.exe",            L"C:\\Windows\\notepad.exe", 0 },
            { L"Settings",    L"ms-settings:",           L"#stock:settings", 0 },
            { L"Search",      L"#search",                L"#stock:search", 0 },
            { L"Quick Panel", L"#panel",                 L"#stock:panel", 0 },
            { L"Recycle Bin", L"shell:RecycleBinFolder", L"#stock:trash", 0 },
        };
    }

    void LoadDockIcons(ID2D1DeviceContext* dc) {
        if (!dc) return;
        for (auto& it : dock) {
            SafeRel(it.bmp);
            if (it.iconPath.rfind(L"#stock:", 0) == 0) {
                if (it.iconPath == L"#stock:trash") {
                    SHSTOCKICONINFO sii{ sizeof(sii) };
                    if (SUCCEEDED(SHGetStockIconInfo(SIID_RECYCLERFULL, SHGSI_ICON | SHGSI_LARGEICON, &sii)) && sii.hIcon) {
                        it.bmp = gfx.IconToD2DBitmap(dc, sii.hIcon, 64);
                        DestroyIcon(sii.hIcon);
                    }
                }
                // Settings/Search/Quick Panel render as crisp custom glass squircle MDL2 badges!
                continue;
            }
            HICON hi = nullptr;
            SHFILEINFOW sfi{};
            if (SHGetFileInfoW(it.iconPath.c_str(), 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_LARGEICON)) {
                hi = sfi.hIcon;
            }
            if (!hi) hi = LoadIconW(nullptr, IDI_APPLICATION);
            it.bmp = gfx.IconToD2DBitmap(dc, hi, 64);
            if (hi && hi != LoadIconW(nullptr, IDI_APPLICATION)) DestroyIcon(hi);
        }
    }

    void DrawDockIconOrBadge(ID2D1DeviceContext* dc, const DockItem& it, float ix, float iy, float sz) {
        if (it.bmp) {
            dc->DrawBitmap(it.bmp, D2D1::RectF(ix, iy, ix + sz, iy + sz));
            return;
        }
        D2D1_COLOR_F bg = D2D1::ColorF(0.18f, 0.48f, 0.90f, 0.94f);
        const wchar_t* glyph = L"\uE713";
        if (it.iconPath == L"#stock:settings") { bg = D2D1::ColorF(0.30f, 0.36f, 0.44f, 0.96f); glyph = L"\uE713"; }
        else if (it.iconPath == L"#stock:search") { bg = D2D1::ColorF(0.08f, 0.50f, 0.96f, 0.96f); glyph = L"\uE721"; }
        else if (it.iconPath == L"#stock:panel")  { bg = D2D1::ColorF(0.42f, 0.28f, 0.88f, 0.96f); glyph = L"\uE9E9"; }
        float r = sz * 0.24f;
        FillRound(dc, ix + sz * 0.06f, iy + sz * 0.06f, sz * 0.88f, sz * 0.88f, r, bg);
        StrokeRound(dc, ix + sz * 0.06f, iy + sz * 0.06f, sz * 0.88f, sz * 0.88f, r, D2D1::ColorF(1, 1, 1, 0.35f), 1.2f);
        IDWriteTextFormat* f = nullptr;
        if (gfx.dwrite && SUCCEEDED(gfx.dwrite->CreateTextFormat(L"Segoe MDL2 Assets", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
                DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, sz * 0.44f, L"en-us", &f))) {
            f->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            DrawTxt(dc, glyph, f, ix, iy, sz, sz, D2D1::ColorF(1, 1, 1, 0.98f));
            f->Release();
        }
    }

    void LaunchTarget(const std::wstring& target) {
        if (target == L"#search")  { ToggleSearch(); return; }
        if (target == L"#panel")   { TogglePanel(); return; }
        if (target == L"#dark")    { darkMode = !darkMode; SetSystemDarkMode(darkMode); return; }
        if (target == L"#taskbar") { ToggleTaskbar(); return; }
        if (target == L"#widgets") { ToggleWidgets(); return; }
        if (target == L"#preset")  { presetIdx = (presetIdx + 1) % 4; return; }
        if (target == L"#reload")  { gfx.LoadShaders(true); return; }
        if (target == L"#lock")    { LockWorkStation(); return; }
        if (target == L"#about")   { ShowAbout(); return; }
        if (target == L"#quit")    { PostQuitMessage(0); return; }
        ShellExecuteW(nullptr, L"open", target.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }

    void ToggleTaskbar() {
        hideTaskbar = !hideTaskbar;
        SetTaskbarVisible(!hideTaskbar);
    }
    void ToggleWidgets() {
        showWidgets = !showWidgets;
        if (sWidget.hwnd) ShowWindow(sWidget.hwnd, showWidgets && !hiddenForFullscreen ? SW_SHOWNA : SW_HIDE);
    }
    void TogglePanel() {
        showPanel = !showPanel;
        if (sPanel.hwnd) {
            if (showPanel) {
                vol = audio.GetVolume();
                muted = audio.IsMuted();
                darkMode = IsSystemDarkMode();
                ShowWindow(sPanel.hwnd, SW_SHOW);
                SetForegroundWindow(sPanel.hwnd);
            } else {
                ShowWindow(sPanel.hwnd, SW_HIDE);
            }
        }
    }
    void ToggleSearch() {
        showSearch = !showSearch;
        if (sSearch.hwnd) {
            if (showSearch) {
                query.clear();
                UpdateSearchResults();
                ShowWindow(sSearch.hwnd, SW_SHOW);
                SetForegroundWindow(sSearch.hwnd);
            } else {
                ShowWindow(sSearch.hwnd, SW_HIDE);
            }
        }
    }

    void UpdateSearchResults() {
        mathResult.clear();
        matches.clear();
        searchSel = 0;
        if (!query.empty()) {
            math_eval::TryEval(query, mathResult);
            std::wstring q = ToLower(query);
            for (const auto& e : index) {
                if (e.key.find(q) != std::wstring::npos || ToLower(e.name).find(q) != std::wstring::npos) {
                    matches.push_back(&e);
                    if (matches.size() >= 6) break;
                }
            }
        } else {
            for (size_t i = 0; i < std::min<size_t>(6, index.size()); ++i) matches.push_back(&index[i]);
        }
    }

    void ShowAbout() {
        std::wstring msg =
            std::wstring(kAppFullName) + L"\n"
            L"Version " + kAppVersion + L" (Native Liquid Glass Desktop Shell)\n\n"
            L"GPU: " + gfx.gpuName + L"\n"
            L"Desktop Capture: " + (gfx.usingLiveCapture ? L"DXGI Desktop Duplication (live)" : L"Fallback ambient wallpaper") + L"\n"
            L"Shader: " + gfx.shaderStatus + L" (preset: " + P().name + L")\n\n"
            L"Shortcuts:\n"
            L"  Alt + Space        Quick Search & Calculator\n"
            L"  Ctrl + Alt + T     Toggle Windows Taskbar\n"
            L"  Ctrl + Alt + Shift + Q   Quit & Restore Taskbar\n\n"
            L"Built from scratch in MIT C++ / Direct3D 11 / Direct2D / DirectComposition\n"
            L"using the MIT-licensed glass.hlsl shader derived from BubuOS\n"
            L"(Copyright (c) 2026 hellomyfriend19). See LICENSE and NOTICE.md.";
        MessageBoxW(sMenu.hwnd, msg.c_str(), L"About BLAST UI", MB_OK | MB_ICONINFORMATION | MB_TOPMOST);
    }

    void ShowContextMenu(HWND owner, POINT screenPt) {
        HMENU m = CreatePopupMenu();
        AppendMenuW(m, MF_STRING, CMD_SEARCH, L"Quick Search\tAlt+Space");
        AppendMenuW(m, MF_STRING | (showPanel ? MF_CHECKED : 0), CMD_PANEL, L"Quick Panel");
        AppendMenuW(m, MF_STRING | (showWidgets ? MF_CHECKED : 0), CMD_WIDGETS, L"Desktop Widgets");
        AppendMenuW(m, MF_STRING | (hideTaskbar ? MF_CHECKED : 0), CMD_TASKBAR, L"Hide Windows Taskbar\tCtrl+Alt+T");
        AppendMenuW(m, MF_STRING | (darkMode ? MF_CHECKED : 0), CMD_DARK, L"Windows Dark Mode");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        for (int i = 0; i < 4; ++i)
            AppendMenuW(m, MF_STRING | (presetIdx == i ? MF_CHECKED : 0), CMD_PRESET_0 + i,
                        (std::wstring(L"Glass Style: ") + kPresets[i].name).c_str());
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING, CMD_SETTINGS, L"Windows Settings");
        AppendMenuW(m, MF_STRING, CMD_TASKMGR,  L"Task Manager");
        AppendMenuW(m, MF_STRING, CMD_SNIP,     L"Screenshot (Snipping Tool)");
        AppendMenuW(m, MF_STRING, CMD_RELOAD,   L"Reload glass.hlsl");
        AppendMenuW(m, MF_STRING, CMD_ABOUT,    L"About BLAST UI...");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING, CMD_QUIT,     L"Quit BLAST UI\tCtrl+Alt+Shift+Q");
        SetForegroundWindow(owner);
        TrackPopupMenu(m, TPM_RIGHTBUTTON, screenPt.x, screenPt.y, 0, owner, nullptr);
        DestroyMenu(m);
    }

    // ---------- Shared Direct2D Drawing Helpers ----------
    void FillRound(ID2D1DeviceContext* dc, float x, float y, float w, float h, float r, D2D1_COLOR_F col) {
        ID2D1SolidColorBrush* br = nullptr;
        if (SUCCEEDED(dc->CreateSolidColorBrush(col, &br))) {
            dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), r, r), br);
            br->Release();
        }
    }
    void StrokeRound(ID2D1DeviceContext* dc, float x, float y, float w, float h, float r, D2D1_COLOR_F col, float sw = 1.0f) {
        ID2D1SolidColorBrush* br = nullptr;
        if (SUCCEEDED(dc->CreateSolidColorBrush(col, &br))) {
            dc->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), r, r), br, sw);
            br->Release();
        }
    }
    void DrawTxt(ID2D1DeviceContext* dc, const std::wstring& s, IDWriteTextFormat* fmt,
                 float x, float y, float w, float h, D2D1_COLOR_F col) {
        if (!fmt || s.empty()) return;
        ID2D1SolidColorBrush* br = nullptr;
        if (SUCCEEDED(dc->CreateSolidColorBrush(col, &br))) {
            dc->DrawTextW(s.c_str(), static_cast<UINT32>(s.size()), fmt, D2D1::RectF(x, y, x + w, y + h), br, D2D1_DRAW_TEXT_OPTIONS_CLIP);
            br->Release();
        }
    }

    // ---------- 1. Render Top Liquid-Glass Menu Bar ----------
    void RenderMenuBar(GlassSurface& s, float ox, float oy, bool present = true) {
        float W = static_cast<float>(s.w), H = static_cast<float>(s.h);
        float px = 10.f * dpr, py = 4.f * dpr, pw = W - 20.f * dpr, ph = H - 8.f * dpr;
        gfx.BeginGlassPass(s);
        gfx.DrawGlassRect(s, px, py, pw, ph, 14.f, ox, oy, dpr, P(), 0.98f, 0.24f, 10.f, 0, 0, 0, 1.0f);
        gfx.EndGlassPass();

        auto* dc = s.d2dCtx;
        dc->SetTarget(s.d2dTarget);
        dc->BeginDraw();
        // Subtle crisp glass rim
        StrokeRound(dc, px + 0.5f, py + 0.5f, pw - 1.f, ph - 1.f, 14.f * dpr, D2D1::ColorF(1, 1, 1, 0.22f), 1.f);

        // Left: Monogram + Active App + Menu links
        FillRound(dc, px + 10 * dpr, py + 5 * dpr, 20 * dpr, 20 * dpr, 6 * dpr, D2D1::ColorF(0.10f, 0.48f, 0.95f, 0.94f));
        if (gfx.fMenuBold) gfx.fMenuBold->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        DrawTxt(dc, L"B", gfx.fMenuBold, px + 10 * dpr, py + 5 * dpr, 20 * dpr, 20 * dpr, D2D1::ColorF(1, 1, 1, 1));
        if (gfx.fMenuBold) gfx.fMenuBold->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        DrawTxt(dc, activeTitle, gfx.fMenuBold, px + 38 * dpr, py, 200 * dpr, ph, D2D1::ColorF(1, 1, 1, 0.95f));
        DrawTxt(dc, L"Search",  gfx.fMenu, px + 240 * dpr, py, 56 * dpr, ph, D2D1::ColorF(0.92f, 0.96f, 1.f, 0.86f));
        DrawTxt(dc, L"Panel",   gfx.fMenu, px + 300 * dpr, py, 50 * dpr, ph, D2D1::ColorF(0.92f, 0.96f, 1.f, 0.86f));
        DrawTxt(dc, L"Widgets", gfx.fMenu, px + 354 * dpr, py, 64 * dpr, ph, D2D1::ColorF(0.92f, 0.96f, 1.f, 0.86f));
        DrawTxt(dc, L"Help",    gfx.fMenu, px + 422 * dpr, py, 44 * dpr, ph, D2D1::ColorF(0.92f, 0.96f, 1.f, 0.86f));

        // Right: System status icons + Live Clock
        SYSTEMTIME st{}; GetLocalTime(&st);
        const wchar_t* days[] = { L"Sun",L"Mon",L"Tue",L"Wed",L"Thu",L"Fri",L"Sat" };
        const wchar_t* mons[] = { L"",L"Jan",L"Feb",L"Mar",L"Apr",L"May",L"Jun",L"Jul",L"Aug",L"Sep",L"Oct",L"Nov",L"Dec" };
        wchar_t clk[64]{};
        swprintf_s(clk, L"%s %s %d  %02d:%02d", days[st.wDayOfWeek], mons[st.wMonth], st.wDay, st.wHour, st.wMinute);
        DrawTxt(dc, clk, gfx.fMenuBold, W - 168 * dpr, py, 146 * dpr, ph, D2D1::ColorF(1, 1, 1, 0.96f));

        if (stats.batteryPct >= 0) {
            wchar_t bat[32]{}; swprintf_s(bat, L"%d%%", stats.batteryPct);
            DrawTxt(dc, bat, gfx.fSmall, W - 214 * dpr, py, 44 * dpr, ph, D2D1::ColorF(0.88f, 0.95f, 1.f, 0.92f));
        }
        // Subtle MDL2 icons: Wi-Fi, Volume, Search
        DrawTxt(dc, L"\uE701", gfx.fIcon, W - 246 * dpr, py, 24 * dpr, ph, D2D1::ColorF(1, 1, 1, 0.90f));
        DrawTxt(dc, muted ? L"\uE74F" : L"\uE767", gfx.fIcon, W - 274 * dpr, py, 24 * dpr, ph, D2D1::ColorF(1, 1, 1, 0.90f));
        DrawTxt(dc, L"\uE721", gfx.fIcon, W - 302 * dpr, py, 24 * dpr, ph, D2D1::ColorF(1, 1, 1, 0.90f));

        dc->EndDraw();
        dc->SetTarget(nullptr);
        if (present) s.swap->Present(0, 0);
    }

    // ---------- 2. Render Floating Bottom Liquid-Glass Dock ----------
    void RenderDock(GlassSurface& s, float ox, float oy, bool present = true) {
        float W = static_cast<float>(s.w), H = static_cast<float>(s.h);
        int n = static_cast<int>(dock.size());
        float baseIcon = 48.f * dpr, gap = 10.f * dpr, padX = 18.f * dpr;
        float dockH = 68.f * dpr;
        float dockW = n * baseIcon + (n - 1) * gap + padX * 2;
        float dockX = (W - dockW) * 0.5f;
        float dockY = H - dockH - 12.f * dpr;

        gfx.BeginGlassPass(s);
        gfx.DrawGlassRect(s, dockX, dockY, dockW, dockH, 22.f, ox, oy, dpr, P(), 0.98f, 0.16f, -1.f, 0, 0, 0, 1.0f);
        gfx.EndGlassPass();

        auto* dc = s.d2dCtx;
        dc->SetTarget(s.d2dTarget);
        dc->BeginDraw();
        StrokeRound(dc, dockX + 0.5f, dockY + 0.5f, dockW - 1.f, dockH - 1.f, 22.f * dpr, D2D1::ColorF(1, 1, 1, 0.28f), 1.2f);

        for (int i = 0; i < n; ++i) {
            auto& it = dock[i];
            float cx = dockX + padX + i * (baseIcon + gap) + baseIcon * 0.5f;
            float sz = baseIcon * it.scale;
            float ix = cx - sz * 0.5f;
            float iy = dockY + dockH - 12.f * dpr - sz - it.bounce * dpr;

            DrawDockIconOrBadge(dc, it, ix, iy, sz);
            // Active indicator dot for Explorer & hovered item
            if (i == 0 || i == dockHover) {
                FillRound(dc, cx - 2.5f * dpr, dockY + dockH - 7.f * dpr, 5.f * dpr, 5.f * dpr, 2.5f * dpr,
                          D2D1::ColorF(1, 1, 1, i == dockHover ? 1.f : 0.72f));
            }
            // Hover tooltip pill above magnified icon
            if (i == dockHover) {
                float tw = 96.f * dpr, th = 24.f * dpr;
                float tx = cx - tw * 0.5f, ty = iy - th - 10.f * dpr;
                FillRound(dc, tx, ty, tw, th, 12.f * dpr, D2D1::ColorF(0.05f, 0.12f, 0.20f, 0.82f));
                StrokeRound(dc, tx, ty, tw, th, 12.f * dpr, D2D1::ColorF(1, 1, 1, 0.22f), 1.f);
                if (gfx.fSmall) {
                    gfx.fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
                    DrawTxt(dc, it.label, gfx.fSmall, tx, ty, tw, th, D2D1::ColorF(1, 1, 1, 0.96f));
                    gfx.fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
                }
            }
        }

        dc->EndDraw();
        dc->SetTarget(nullptr);
        if (present) s.swap->Present(0, 0);
    }

    // ---------- 3. Render Desktop Glass Widgets (Clock + System Telemetry) ----------
    void RenderWidgets(GlassSurface& s, float ox, float oy, bool present = true) {
        float W = static_cast<float>(s.w), pad = 10.f * dpr;
        float cw = W - pad * 2, h1 = 114.f * dpr, h2 = 102.f * dpr;
        float y1 = pad, y2 = y1 + h1 + 12.f * dpr;

        gfx.BeginGlassPass(s);
        gfx.DrawGlassRect(s, pad, y1, cw, h1, 22.f, ox, oy, dpr, P(), 0.98f, 0.10f, 8.f, 0, 0, 0, 3.0f);
        gfx.DrawGlassRect(s, pad, y2, cw, h2, 22.f, ox, oy, dpr, P(), 0.98f, 0.10f, 8.f, 0, 0, 0, 3.0f);
        gfx.EndGlassPass();

        SYSTEMTIME st{}; GetLocalTime(&st);
        const wchar_t* days[] = { L"Sunday",L"Monday",L"Tuesday",L"Wednesday",L"Thursday",L"Friday",L"Saturday" };
        const wchar_t* mons[] = { L"",L"January",L"February",L"March",L"April",L"May",L"June",L"July",L"August",L"September",L"October",L"November",L"December" };
        wchar_t hm[16]{}, dt[64]{};
        swprintf_s(hm, L"%02d:%02d", st.wHour, st.wMinute);
        swprintf_s(dt, L"%s, %s %d", days[st.wDayOfWeek], mons[st.wMonth], st.wDay);

        auto* dc = s.d2dCtx;
        dc->SetTarget(s.d2dTarget);
        dc->BeginDraw();
        StrokeRound(dc, pad + 0.5f, y1 + 0.5f, cw - 1, h1 - 1, 22.f * dpr, D2D1::ColorF(1, 1, 1, 0.24f), 1.f);
        DrawTxt(dc, hm, gfx.fClock, pad, y1 + 12 * dpr, cw, 58 * dpr, D2D1::ColorF(1, 1, 1, 0.97f));
        DrawTxt(dc, dt, gfx.fDate,  pad, y1 + 72 * dpr, cw, 26 * dpr, D2D1::ColorF(0.86f, 0.94f, 1.f, 0.88f));

        StrokeRound(dc, pad + 0.5f, y2 + 0.5f, cw - 1, h2 - 1, 22.f * dpr, D2D1::ColorF(1, 1, 1, 0.24f), 1.f);
        DrawTxt(dc, L"SYSTEM STATUS", gfx.fSmall, pad + 16 * dpr, y2 + 12 * dpr, cw - 32 * dpr, 18 * dpr, D2D1::ColorF(0.68f, 0.88f, 1.f, 0.88f));

        auto drawBar = [&](const wchar_t* label, int pct, float by, D2D1_COLOR_F fill) {
            wchar_t t[32]{}; swprintf_s(t, L"%s  %d%%", label, pct);
            DrawTxt(dc, t, gfx.fSmall, pad + 16 * dpr, by, 100 * dpr, 16 * dpr, D2D1::ColorF(1, 1, 1, 0.92f));
            float bx = pad + 92 * dpr, bw = cw - 110 * dpr, bh = 7 * dpr;
            FillRound(dc, bx, by + 5 * dpr, bw, bh, 3.5f * dpr, D2D1::ColorF(1, 1, 1, 0.16f));
            FillRound(dc, bx, by + 5 * dpr, bw * (std::clamp(pct, 0, 100) / 100.f), bh, 3.5f * dpr, fill);
        };
        drawBar(L"CPU", stats.cpuPct, y2 + 38 * dpr, D2D1::ColorF(0.32f, 0.82f, 0.96f, 0.95f));
        drawBar(L"RAM", stats.ramPct, y2 + 64 * dpr, D2D1::ColorF(0.45f, 0.92f, 0.72f, 0.95f));
        dc->EndDraw();
        dc->SetTarget(nullptr);
        if (present) s.swap->Present(0, 0);
    }

    // ---------- 4. Render Quick Panel (Control Center) ----------
    void RenderQuickPanel(GlassSurface& s, float ox, float oy, bool present = true) {
        float W = static_cast<float>(s.w), pad = 10.f * dpr, gap = 10.f * dpr;
        float tw = (W - pad * 2 - gap) * 0.5f, th = 58.f * dpr;
        gfx.BeginGlassPass(s);
        // Header/tiles/volume card drawn inside one crisp dark liquid-glass container (shader kit layer 3)
        gfx.DrawGlassRect(s, pad, pad, W - pad * 2, static_cast<float>(s.h) - pad * 2, 24.f, ox, oy, dpr, P(), 0.99f, 0.18f, 16.f, 0, 0, 0, 3.0f);
        gfx.EndGlassPass();

        auto* dc = s.d2dCtx;
        dc->SetTarget(s.d2dTarget);
        dc->BeginDraw();
        StrokeRound(dc, pad + 0.5f, pad + 0.5f, W - pad * 2 - 1, static_cast<float>(s.h) - pad * 2 - 1, 24.f * dpr, D2D1::ColorF(1, 1, 1, 0.25f), 1.f);

        DrawTxt(dc, L"Quick Panel", gfx.fTitle, pad + 18 * dpr, pad + 12 * dpr, 160 * dpr, 24 * dpr, D2D1::ColorF(1, 1, 1, 0.97f));
        DrawTxt(dc, L"BLAST UI", gfx.fSmall, W - pad - 80 * dpr, pad + 14 * dpr, 64 * dpr, 20 * dpr, D2D1::ColorF(0.66f, 0.86f, 1.f, 0.85f));

        auto tile = [&](int col, int row, const wchar_t* title, const wchar_t* sub, bool active) {
            float x = pad + 14 * dpr + col * (tw - 14 * dpr + gap * 0.5f);
            float y = pad + 44 * dpr + row * (th + gap);
            float w = tw - 14 * dpr;
            D2D1_COLOR_F bg = active ? D2D1::ColorF(0.06f, 0.44f, 0.96f, 0.88f) : D2D1::ColorF(1, 1, 1, 0.12f);
            FillRound(dc, x, y, w, th, 15.f * dpr, bg);
            StrokeRound(dc, x, y, w, th, 15.f * dpr, D2D1::ColorF(1, 1, 1, active ? 0.35f : 0.14f), 1.f);
            DrawTxt(dc, title, gfx.fMenuBold, x + 12 * dpr, y + 10 * dpr, w - 20 * dpr, 20 * dpr, D2D1::ColorF(1, 1, 1, 0.98f));
            DrawTxt(dc, sub,   gfx.fSmall,    x + 12 * dpr, y + 30 * dpr, w - 20 * dpr, 18 * dpr, D2D1::ColorF(0.90f, 0.95f, 1.f, 0.82f));
        };
        tile(0, 0, L"Dark Mode",   darkMode ? L"On" : L"Off",           darkMode);
        tile(1, 0, L"Taskbar",     hideTaskbar ? L"Hidden" : L"Visible", hideTaskbar);
        tile(0, 1, L"Widgets",     showWidgets ? L"Shown" : L"Hidden",   showWidgets);
        tile(1, 1, L"Glass Style", P().name,                             true);

        // Volume slider card
        float vx = pad + 14 * dpr, vy = pad + 44 * dpr + 2 * (th + gap) + 4 * dpr;
        float vw = W - pad * 2 - 28 * dpr, vh = 62 * dpr;
        FillRound(dc, vx, vy, vw, vh, 15.f * dpr, D2D1::ColorF(1, 1, 1, 0.11f));
        StrokeRound(dc, vx, vy, vw, vh, 15.f * dpr, D2D1::ColorF(1, 1, 1, 0.14f), 1.f);
        wchar_t vt[40]{}; swprintf_s(vt, muted ? L"Sound (Muted)" : L"Sound  %d%%", static_cast<int>(std::lround(vol * 100)));
        DrawTxt(dc, vt, gfx.fMenuBold, vx + 12 * dpr, vy + 8 * dpr, vw - 24 * dpr, 20 * dpr, D2D1::ColorF(1, 1, 1, 0.95f));
        float sx = vx + 12 * dpr, sy = vy + 36 * dpr, sw = vw - 24 * dpr, sh = 12 * dpr;
        FillRound(dc, sx, sy, sw, sh, 6 * dpr, D2D1::ColorF(1, 1, 1, 0.22f));
        FillRound(dc, sx, sy, std::fmax(12 * dpr, sw * vol), sh, 6 * dpr, D2D1::ColorF(1, 1, 1, muted ? 0.4f : 0.94f));

        // Bottom action strip
        float ay = vy + vh + 12 * dpr, aw = (vw - gap * 2) / 3.f, ah = 36 * dpr;
        const wchar_t* acts[3] = { L"Settings", L"Task Mgr", L"Quit" };
        for (int i = 0; i < 3; ++i) {
            float ax = vx + i * (aw + gap);
            FillRound(dc, ax, ay, aw, ah, 12.f * dpr, i == 2 ? D2D1::ColorF(0.85f, 0.24f, 0.24f, 0.78f) : D2D1::ColorF(1, 1, 1, 0.13f));
            if (gfx.fSmall) {
                gfx.fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
                DrawTxt(dc, acts[i], gfx.fSmall, ax, ay, aw, ah, D2D1::ColorF(1, 1, 1, 0.96f));
                gfx.fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
            }
        }
        dc->EndDraw();
        dc->SetTarget(nullptr);
        if (present) s.swap->Present(0, 0);
    }

    // ---------- 5. Render Quick Search (Spotlight) ----------
    void RenderSearch(GlassSurface& s, float ox, float oy, bool present = true) {
        float W = static_cast<float>(s.w), H = static_cast<float>(s.h), pad = 12.f * dpr;
        gfx.BeginGlassPass(s);
        gfx.DrawGlassRect(s, pad, pad, W - pad * 2, H - pad * 2, 24.f, ox, oy, dpr, P(), 0.99f, 0.18f, 18.f, 0, 0, 0, 3.0f);
        gfx.EndGlassPass();

        auto* dc = s.d2dCtx;
        dc->SetTarget(s.d2dTarget);
        dc->BeginDraw();
        StrokeRound(dc, pad + 0.5f, pad + 0.5f, W - pad * 2 - 1, H - pad * 2 - 1, 24.f * dpr, D2D1::ColorF(1, 1, 1, 0.28f), 1.2f);

        // Input row
        DrawTxt(dc, L"\uE721", gfx.fIcon, pad + 18 * dpr, pad + 14 * dpr, 28 * dpr, 36 * dpr, D2D1::ColorF(0.85f, 0.94f, 1.f, 0.9f));
        std::wstring disp = query.empty() ? L"Search apps, actions, or type math (e.g. 15% of 80)..." : query;
        D2D1_COLOR_F qcol = query.empty() ? D2D1::ColorF(0.82f, 0.90f, 0.96f, 0.62f) : D2D1::ColorF(1, 1, 1, 0.98f);
        DrawTxt(dc, disp, gfx.fSearch, pad + 52 * dpr, pad + 12 * dpr, W - pad * 2 - 72 * dpr, 40 * dpr, qcol);
        FillRound(dc, pad + 16 * dpr, pad + 58 * dpr, W - pad * 2 - 32 * dpr, 1.f, 0.5f, D2D1::ColorF(1, 1, 1, 0.16f));

        float ry = pad + 68 * dpr;
        if (!mathResult.empty()) {
            FillRound(dc, pad + 14 * dpr, ry, W - pad * 2 - 28 * dpr, 46 * dpr, 12.f * dpr, D2D1::ColorF(0.06f, 0.44f, 0.96f, 0.72f));
            DrawTxt(dc, L"=  " + mathResult, gfx.fSearch, pad + 28 * dpr, ry + 2 * dpr, W - pad * 2 - 56 * dpr, 42 * dpr, D2D1::ColorF(1, 1, 1, 1));
            ry += 54 * dpr;
        }
        int rowIdx = 0;
        for (const auto* e : matches) {
            if (ry + 44 * dpr > H - pad - 8 * dpr) break;
            if (rowIdx == searchSel && mathResult.empty()) {
                FillRound(dc, pad + 14 * dpr, ry, W - pad * 2 - 28 * dpr, 40 * dpr, 11.f * dpr, D2D1::ColorF(1, 1, 1, 0.16f));
            }
            DrawTxt(dc, e->name, gfx.fTitle, pad + 26 * dpr, ry + 2 * dpr, W * 0.58f, 36 * dpr, D2D1::ColorF(1, 1, 1, 0.96f));
            DrawTxt(dc, e->subtitle, gfx.fSmall, W - pad - 140 * dpr, ry + 4 * dpr, 120 * dpr, 32 * dpr, D2D1::ColorF(0.80f, 0.90f, 0.98f, 0.72f));
            ry += 42 * dpr;
            rowIdx++;
        }
        dc->EndDraw();
        dc->SetTarget(nullptr);
        if (present) s.swap->Present(0, 0);
    }

    // ---------- Export Real Preview Composite BMP (for --preview-shot) ----------
    bool SavePreviewBmp(const std::wstring& outPath) {
        UINT W = 1280, H = 720;
        dpr = 1.0f;
        gfx.EnsureDesktopTex(W, H);
        gfx.FillFallbackDesktop(0.2f);
        presetIdx = 1; // Liquid glass showcase
        query = L"15% of 80";
        UpdateSearchResults();
        stats.cpuPct = 18; stats.ramPct = 46; stats.batteryPct = 88;
        activeTitle = L"BLAST UI";

        // Create single offscreen BGRA target
        D3D11_TEXTURE2D_DESC td{};
        td.Width = W; td.Height = H; td.MipLevels = 1; td.ArraySize = 1;
        td.Format = DXGI_FORMAT_B8G8R8A8_UNORM; td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT; td.BindFlags = D3D11_BIND_RENDER_TARGET;
        ID3D11Texture2D* canvas = nullptr;
        if (FAILED(gfx.dev->CreateTexture2D(&td, nullptr, &canvas))) return false;

        GlassSurface tmp{};
        tmp.w = W; tmp.h = H; tmp.backbuf = canvas;
        gfx.dev->CreateRenderTargetView(canvas, nullptr, &tmp.rtv);
        IDXGISurface* xs = nullptr;
        canvas->QueryInterface(IID_PPV_ARGS(&xs));
        gfx.d2dDev->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &tmp.d2dCtx);
        D2D1_BITMAP_PROPERTIES1 bp = D2D1::BitmapProperties1(
            D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
        tmp.d2dCtx->CreateBitmapFromDxgiSurface(xs, &bp, &tmp.d2dTarget);
        xs->Release();
        LoadDockIcons(tmp.d2dCtx);

        // Start from fallback desktop wallpaper (CopySubresourceRegion copies mip 0 even when texDesktop has a full mip chain!)
        gfx.ctx->CopySubresourceRegion(canvas, 0, 0, 0, 0, gfx.texDesktop, 0, nullptr);

        // Composite all 5 shell components with real shader/glass.hlsl refraction!
        auto drawPanel = [&](float x, float y, float w, float h, float r, float tint, float blur, float fx = 8.f) {
            D3D11_VIEWPORT vp{ 0, 0, static_cast<float>(W), static_cast<float>(H), 0, 1 };
            gfx.ctx->RSSetViewports(1, &vp);
            gfx.ctx->OMSetRenderTargets(1, &tmp.rtv, nullptr);
            gfx.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            gfx.ctx->IASetInputLayout(nullptr);
            gfx.ctx->RSSetState(gfx.rastScissor);
            gfx.ctx->OMSetBlendState(gfx.blendPremul, nullptr, 0xFFFFFFFF);
            gfx.ctx->VSSetShader(gfx.vsGlass, nullptr, 0);
            gfx.ctx->PSSetShader(gfx.psGlass, nullptr, 0);
            gfx.ctx->PSSetConstantBuffers(0, 1, &gfx.cbParams);
            ID3D11ShaderResourceView* srvs[2] = { gfx.srvDesktop, gfx.srvSdf };
            gfx.ctx->PSSetShaderResources(0, 2, srvs);
            gfx.ctx->PSSetSamplers(0, 1, &gfx.sampler);
            gfx.DrawGlassRect(tmp, x, y, w, h, r, 0, 0, 1.f, P(), 1.f, tint, blur, 0, 0, 0, fx);
            gfx.EndGlassPass();
        };

        // Top menu bar (shader kit layer 1 = translucent liquid glass bar)
        drawPanel(12, 6, W - 24.f, 30, 14, 0.12f, 10, 1.0f);
        // Desktop widgets (left, shader kit layer 3 = dark liquid glass card with inner specular)
        drawPanel(28, 64, 240, 114, 22, 0.10f, 8, 3.0f);
        drawPanel(28, 190, 240, 102, 22, 0.10f, 8, 3.0f);
        // Calendar widget (left bottom)
        drawPanel(28, 304, 240, 148, 22, 0.10f, 8, 3.0f);
        // Quick Panel (right, shader kit layer 3 = crisp frosted liquid glass)
        drawPanel(W - 318.f, 64, 290, 304, 24, 0.18f, 16, 3.0f);
        // Quick Search (center, shader kit layer 3 = spotlight liquid glass)
        drawPanel((W - 520.f) * 0.5f, 250, 520, 212, 24, 0.18f, 18, 3.0f);
        // Bottom glass dock (shader kit layer 1 = authentic Dock liquid glass!)
        int n = static_cast<int>(dock.size());
        float dw = n * 48.f + (n - 1) * 10.f + 36.f, dh = 68.f, dx = (W - dw) * 0.5f, dy = H - dh - 14.f;
        drawPanel(dx, dy, dw, dh, 22, 0.10f, 6, 1.0f);

        // Draw crisp Direct2D typography + real Windows icons on top
        auto* dc = tmp.d2dCtx;
        dc->SetTarget(tmp.d2dTarget);
        dc->BeginDraw();

        // Menu bar text
        StrokeRound(dc, 12.5f, 6.5f, W - 25.f, 29, 14, D2D1::ColorF(1, 1, 1, 0.28f), 1.f);
        FillRound(dc, 22, 11, 20, 20, 6, D2D1::ColorF(0.10f, 0.48f, 0.95f, 0.96f));
        gfx.fMenuBold->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        DrawTxt(dc, L"B", gfx.fMenuBold, 22, 11, 20, 20, D2D1::ColorF(1, 1, 1, 1));
        gfx.fMenuBold->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        DrawTxt(dc, L"BLAST UI", gfx.fMenuBold, 50, 6, 120, 30, D2D1::ColorF(1, 1, 1, 0.96f));
        DrawTxt(dc, L"Search    Panel    Widgets    Help", gfx.fMenu, 140, 6, 260, 30, D2D1::ColorF(0.92f, 0.96f, 1.f, 0.86f));
        DrawTxt(dc, L"\uE721   \uE767   \uE701", gfx.fIcon, W - 290.f, 6, 100, 30, D2D1::ColorF(1, 1, 1, 0.92f));
        DrawTxt(dc, L"Wed Dec 30  14:40", gfx.fMenuBold, W - 172.f, 6, 148, 30, D2D1::ColorF(1, 1, 1, 0.96f));

        // Widgets text
        StrokeRound(dc, 28.5f, 64.5f, 239, 113, 22, D2D1::ColorF(1, 1, 1, 0.26f), 1.f);
        DrawTxt(dc, L"14:40", gfx.fClock, 28, 76, 240, 56, D2D1::ColorF(1, 1, 1, 0.98f));
        DrawTxt(dc, L"Wednesday, December 30", gfx.fDate, 28, 136, 240, 24, D2D1::ColorF(0.88f, 0.95f, 1.f, 0.90f));
        StrokeRound(dc, 28.5f, 190.5f, 239, 101, 22, D2D1::ColorF(1, 1, 1, 0.26f), 1.f);
        DrawTxt(dc, L"SYSTEM STATUS", gfx.fSmall, 46, 204, 200, 18, D2D1::ColorF(0.70f, 0.88f, 1.f, 0.90f));
        DrawTxt(dc, L"CPU  18%", gfx.fSmall, 46, 230, 90, 16, D2D1::ColorF(1, 1, 1, 0.94f));
        FillRound(dc, 122, 235, 126, 7, 3.5f, D2D1::ColorF(1, 1, 1, 0.16f));
        FillRound(dc, 122, 235, 126 * 0.18f, 7, 3.5f, D2D1::ColorF(0.32f, 0.82f, 0.96f, 0.95f));
        DrawTxt(dc, L"RAM  46%", gfx.fSmall, 46, 256, 90, 16, D2D1::ColorF(1, 1, 1, 0.94f));
        FillRound(dc, 122, 261, 126, 7, 3.5f, D2D1::ColorF(1, 1, 1, 0.16f));
        FillRound(dc, 122, 261, 126 * 0.46f, 7, 3.5f, D2D1::ColorF(0.45f, 0.92f, 0.72f, 0.95f));

        // Mini Calendar widget text (December 2026)
        StrokeRound(dc, 28.5f, 304.5f, 239, 147, 22, D2D1::ColorF(1, 1, 1, 0.20f), 1.f);
        DrawTxt(dc, L"DECEMBER 2026", gfx.fSmall, 46, 316, 160, 18, D2D1::ColorF(0.60f, 0.86f, 1.f, 0.95f));
        const wchar_t* dow[7] = { L"S",L"M",L"T",L"W",L"T",L"F",L"S" };
        gfx.fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        for (int c = 0; c < 7; ++c) DrawTxt(dc, dow[c], gfx.fSmall, 40 + c * 31.f, 338, 28, 16, D2D1::ColorF(0.82f, 0.90f, 0.96f, 0.70f));
        int day = 1;
        for (int r = 0; r < 5 && day <= 31; ++r) {
            for (int c = 0; c < 7 && day <= 31; ++c) {
                if (r == 0 && c < 2) continue;
                float cx = 40 + c * 31.f, cy = 357 + r * 18.f;
                if (day == 30) FillRound(dc, cx + 2, cy, 24, 17, 8.5f, D2D1::ColorF(0.06f, 0.46f, 0.98f, 0.95f));
                DrawTxt(dc, std::to_wstring(day), gfx.fSmall, cx, cy, 28, 17,
                        day == 30 ? D2D1::ColorF(1, 1, 1, 1) : D2D1::ColorF(1, 1, 1, 0.88f));
                day++;
            }
        }
        gfx.fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

        // Quick Panel text
        float qx = W - 318.f, qy = 64.f;
        StrokeRound(dc, qx + 0.5f, qy + 0.5f, 289, 303, 24, D2D1::ColorF(1, 1, 1, 0.26f), 1.f);
        DrawTxt(dc, L"Quick Panel", gfx.fTitle, qx + 18, qy + 12, 160, 24, D2D1::ColorF(1, 1, 1, 0.98f));
        DrawTxt(dc, L"v3.0", gfx.fSmall, qx + 244, qy + 15, 36, 18, D2D1::ColorF(0.75f, 0.90f, 1.f, 0.85f));
        auto qtile = [&](int c, int r, const wchar_t* t, const wchar_t* sub, bool on) {
            float tx = qx + 14 + c * 136, ty = qy + 44 + r * 66;
            FillRound(dc, tx, ty, 126, 56, 14, on ? D2D1::ColorF(0.06f, 0.44f, 0.96f, 0.88f) : D2D1::ColorF(1, 1, 1, 0.13f));
            DrawTxt(dc, t, gfx.fMenuBold, tx + 12, ty + 10, 104, 18, D2D1::ColorF(1, 1, 1, 0.98f));
            DrawTxt(dc, sub, gfx.fSmall, tx + 12, ty + 29, 104, 16, D2D1::ColorF(0.90f, 0.95f, 1.f, 0.84f));
        };
        qtile(0, 0, L"Dark Mode", L"On", true);
        qtile(1, 0, L"Taskbar", L"Hidden", true);
        qtile(0, 1, L"Widgets", L"Shown", true);
        qtile(1, 1, L"Glass Style", L"Liquid", true);
        FillRound(dc, qx + 14, qy + 182, 262, 60, 14, D2D1::ColorF(1, 1, 1, 0.12f));
        DrawTxt(dc, L"Sound  72%", gfx.fMenuBold, qx + 26, qy + 190, 160, 20, D2D1::ColorF(1, 1, 1, 0.95f));
        FillRound(dc, qx + 26, qy + 218, 238, 12, 6, D2D1::ColorF(1, 1, 1, 0.22f));
        FillRound(dc, qx + 26, qy + 218, 238 * 0.72f, 12, 6, D2D1::ColorF(1, 1, 1, 0.95f));
        for (int i = 0; i < 3; ++i) {
            const wchar_t* lbls[3] = { L"Settings", L"Task Mgr", L"Quit" };
            FillRound(dc, qx + 14 + i * 90, qy + 254, 82, 34, 11, i == 2 ? D2D1::ColorF(0.85f, 0.24f, 0.24f, 0.82f) : D2D1::ColorF(1, 1, 1, 0.14f));
            gfx.fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            DrawTxt(dc, lbls[i], gfx.fSmall, qx + 14 + i * 90, qy + 254, 82, 34, D2D1::ColorF(1, 1, 1, 0.96f));
            gfx.fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        }

        // Quick Search text
        float sx = (W - 520.f) * 0.5f, sy = 250.f;
        StrokeRound(dc, sx + 0.5f, sy + 0.5f, 519, 211, 24, D2D1::ColorF(1, 1, 1, 0.30f), 1.2f);
        DrawTxt(dc, L"\uE721", gfx.fIcon, sx + 20, sy + 14, 28, 36, D2D1::ColorF(0.86f, 0.94f, 1.f, 0.92f));
        DrawTxt(dc, L"15% of 80", gfx.fSearch, sx + 54, sy + 12, 420, 40, D2D1::ColorF(1, 1, 1, 0.98f));
        FillRound(dc, sx + 16, sy + 58, 488, 1, 0.5f, D2D1::ColorF(1, 1, 1, 0.18f));
        FillRound(dc, sx + 16, sy + 68, 488, 46, 12, D2D1::ColorF(0.06f, 0.44f, 0.96f, 0.78f));
        DrawTxt(dc, L"=  12", gfx.fSearch, sx + 30, sy + 70, 440, 42, D2D1::ColorF(1, 1, 1, 1));
        DrawTxt(dc, L"Calculator", gfx.fTitle, sx + 28, sy + 122, 300, 34, D2D1::ColorF(1, 1, 1, 0.94f));
        DrawTxt(dc, L"Windows App", gfx.fSmall, sx + 390, sy + 122, 110, 34, D2D1::ColorF(0.82f, 0.90f, 0.98f, 0.74f));
        DrawTxt(dc, L"File Explorer", gfx.fTitle, sx + 28, sy + 160, 300, 34, D2D1::ColorF(1, 1, 1, 0.90f));
        DrawTxt(dc, L"Windows App", gfx.fSmall, sx + 390, sy + 160, 110, 34, D2D1::ColorF(0.82f, 0.90f, 0.98f, 0.74f));

        // Bottom dock icons
        StrokeRound(dc, dx + 0.5f, dy + 0.5f, dw - 1, dh - 1, 22, D2D1::ColorF(1, 1, 1, 0.34f), 1.2f);
        for (int i = 0; i < n; ++i) {
            float sc = (i == 2) ? 1.26f : (i == 1 || i == 3 ? 1.12f : 1.0f);
            float sz = 48.f * sc;
            float cx = dx + 18.f + i * 58.f + 24.f;
            float ix = cx - sz * 0.5f, iy = dy + dh - 14.f - sz;
            DrawDockIconOrBadge(dc, dock[i], ix, iy, sz);
            if (i == 0 || i == 2) FillRound(dc, cx - 2.5f, dy + dh - 8.f, 5.f, 5.f, 2.5f, D2D1::ColorF(1, 1, 1, 0.95f));
        }

        dc->EndDraw();
        dc->SetTarget(nullptr);

        // Readback -> save uncompressed 32-bit top-down BMP
        td.Usage = D3D11_USAGE_STAGING; td.BindFlags = 0; td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        ID3D11Texture2D* stage = nullptr;
        bool ok = false;
        if (SUCCEEDED(gfx.dev->CreateTexture2D(&td, nullptr, &stage))) {
            gfx.ctx->CopyResource(stage, canvas);
            D3D11_MAPPED_SUBRESOURCE ms{};
            if (SUCCEEDED(gfx.ctx->Map(stage, 0, D3D11_MAP_READ, 0, &ms))) {
                BITMAPFILEHEADER bfh{}; BITMAPINFOHEADER bih{};
                bfh.bfType = 0x4D42;
                bfh.bfOffBits = sizeof(bfh) + sizeof(bih);
                bfh.bfSize = bfh.bfOffBits + W * H * 4;
                bih.biSize = sizeof(bih); bih.biWidth = static_cast<LONG>(W);
                bih.biHeight = -static_cast<LONG>(H); bih.biPlanes = 1; bih.biBitCount = 32;
                std::vector<uint8_t> out(W * H * 4);
                int nonzero = 0;
                for (UINT y = 0; y < H; ++y) {
                    const auto* src = static_cast<const uint8_t*>(ms.pData) + y * ms.RowPitch;
                    std::memcpy(out.data() + y * W * 4, src, W * 4);
                    if (y == H / 2) nonzero += src[(W / 2) * 4 + 0] + src[(W / 2) * 4 + 1] + src[(W / 2) * 4 + 2];
                }
                gfx.ctx->Unmap(stage, 0);
                if (!outPath.empty()) {
                    std::ofstream f(outPath, std::ios::binary);
                    f.write(reinterpret_cast<const char*>(&bfh), sizeof(bfh));
                    f.write(reinterpret_cast<const char*>(&bih), sizeof(bih));
                    f.write(reinterpret_cast<const char*>(out.data()), out.size());
                    ok = f.good() && nonzero > 0;
                } else {
                    ok = (nonzero > 0);
                }
            }
            SafeRel(stage);
        }
        SafeRel(tmp.d2dTarget); SafeRel(tmp.d2dCtx); SafeRel(tmp.rtv); SafeRel(canvas);
        return ok;
    }

    void Cleanup() {
        if (hideTaskbar) SetTaskbarVisible(true);
        for (auto& it : dock) SafeRel(it.bmp);
        sSearch.ReleaseAll(); sPanel.ReleaseAll(); sWidget.ReleaseAll(); sDock.ReleaseAll(); sMenu.ReleaseAll();
        audio.Release();
        gfx.Cleanup();
        if (watchdog) { TerminateProcess(watchdog, 0); CloseHandle(watchdog); watchdog = nullptr; }
    }
};

ShellApp g;

// ---------- Window Procedures ----------
LRESULT CALLBACK MenuProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_LBUTTONUP: {
        float x = static_cast<float>(GET_X_LPARAM(lp));
        float px = 10.f * g.dpr;
        if (x > px + 236 * g.dpr && x < px + 298 * g.dpr) g.ToggleSearch();
        else if (x > px + 298 * g.dpr && x < px + 352 * g.dpr) g.TogglePanel();
        else if (x > px + 352 * g.dpr && x < px + 418 * g.dpr) g.ToggleWidgets();
        else if (x > px + 418 * g.dpr && x < px + 468 * g.dpr) g.ShowAbout();
        else if (x > g.sMenu.w - 306 * g.dpr && x < g.sMenu.w - 276 * g.dpr) g.ToggleSearch();
        else if (x > g.sMenu.w - 276 * g.dpr) g.TogglePanel();
        return 0;
    }
    case WM_RBUTTONUP: { POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) }; ClientToScreen(hwnd, &pt); g.ShowContextMenu(hwnd, pt); return 0; }
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case CMD_SEARCH:   g.ToggleSearch(); break;
        case CMD_PANEL:    g.TogglePanel(); break;
        case CMD_WIDGETS:  g.ToggleWidgets(); break;
        case CMD_TASKBAR:  g.ToggleTaskbar(); break;
        case CMD_DARK:     g.darkMode = !g.darkMode; SetSystemDarkMode(g.darkMode); break;
        case CMD_PRESET_0: case CMD_PRESET_1: case CMD_PRESET_2: case CMD_PRESET_3: g.presetIdx = LOWORD(wp) - CMD_PRESET_0; break;
        case CMD_SETTINGS: g.LaunchTarget(L"ms-settings:"); break;
        case CMD_TASKMGR:  g.LaunchTarget(L"taskmgr.exe"); break;
        case CMD_SNIP:     g.LaunchTarget(L"ms-screenclip:"); break;
        case CMD_RELOAD:   g.gfx.LoadShaders(true); break;
        case CMD_ABOUT:    g.ShowAbout(); break;
        case CMD_QUIT:     PostQuitMessage(0); break;
        }
        return 0;
    case WM_HOTKEY:
        if (wp == HOTKEY_SEARCH) g.ToggleSearch();
        else if (wp == HOTKEY_TBAR) g.ToggleTaskbar();
        else if (wp == HOTKEY_QUIT) PostQuitMessage(0);
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT CALLBACK DockProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_MOUSEMOVE: {
        g.dockMouse = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        if (!g.dockMouseIn) {
            g.dockMouseIn = true;
            TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
        }
        return 0;
    }
    case WM_MOUSELEAVE: g.dockMouseIn = false; g.dockHover = -1; return 0;
    case WM_LBUTTONUP:
        if (g.dockHover >= 0 && g.dockHover < static_cast<int>(g.dock.size())) {
            g.dock[g.dockHover].bounceV = 220.f;
            g.LaunchTarget(g.dock[g.dockHover].target);
        }
        return 0;
    case WM_RBUTTONUP: { POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) }; ClientToScreen(hwnd, &pt); g.ShowContextMenu(g.sMenu.hwnd, pt); return 0; }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT CALLBACK WidgetProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_LBUTTONDOWN:
        g.draggingWidget = true;
        g.widgetDragOff = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        SetCapture(hwnd);
        return 0;
    case WM_MOUSEMOVE:
        if (g.draggingWidget) {
            POINT pt{}; GetCursorPos(&pt);
            g.widgetX = pt.x - g.widgetDragOff.x;
            g.widgetY = pt.y - g.widgetDragOff.y;
            SetWindowPos(hwnd, nullptr, g.widgetX, g.widgetY, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
        return 0;
    case WM_LBUTTONUP: if (g.draggingWidget) { g.draggingWidget = false; ReleaseCapture(); } return 0;
    case WM_RBUTTONUP: { POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) }; ClientToScreen(hwnd, &pt); g.ShowContextMenu(g.sMenu.hwnd, pt); return 0; }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT CALLBACK PanelProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto handleVol = [&](int mx) {
        float pad = 10.f * g.dpr, sx = pad + 26 * g.dpr, sw = g.sPanel.w - pad * 2 - 52 * g.dpr;
        g.vol = std::clamp((mx - sx) / sw, 0.f, 1.f);
        g.audio.SetVolume(g.vol);
    };
    switch (msg) {
    case WM_LBUTTONDOWN: {
        float x = static_cast<float>(GET_X_LPARAM(lp)), y = static_cast<float>(GET_Y_LPARAM(lp));
        float pad = 10.f * g.dpr, gap = 10.f * g.dpr, th = 58.f * g.dpr;
        float vy = pad + 44 * g.dpr + 2 * (th + gap) + 4 * g.dpr;
        if (y >= vy && y <= vy + 62 * g.dpr) {
            g.draggingVol = true; SetCapture(hwnd); handleVol(static_cast<int>(x));
        }
        return 0;
    }
    case WM_MOUSEMOVE: if (g.draggingVol) handleVol(GET_X_LPARAM(lp)); return 0;
    case WM_LBUTTONUP: {
        if (g.draggingVol) { g.draggingVol = false; ReleaseCapture(); return 0; }
        float x = static_cast<float>(GET_X_LPARAM(lp)), y = static_cast<float>(GET_Y_LPARAM(lp));
        float pad = 10.f * g.dpr, gap = 10.f * g.dpr, th = 58.f * g.dpr;
        float tw = (g.sPanel.w - pad * 2 - gap) * 0.5f;
        int col = (x > pad + tw) ? 1 : 0;
        if (y >= pad + 44 * g.dpr && y <= pad + 44 * g.dpr + th) {
            if (col == 0) { g.darkMode = !g.darkMode; SetSystemDarkMode(g.darkMode); }
            else g.ToggleTaskbar();
        } else if (y >= pad + 44 * g.dpr + th + gap && y <= pad + 44 * g.dpr + 2 * th + gap) {
            if (col == 0) g.ToggleWidgets();
            else g.presetIdx = (g.presetIdx + 1) % 4;
        } else if (y >= g.sPanel.h - pad - 50 * g.dpr) {
            float vx = pad + 14 * g.dpr, vw = g.sPanel.w - pad * 2 - 28 * g.dpr;
            int idx = static_cast<int>((x - vx) / (vw / 3.f));
            if (idx == 0) g.LaunchTarget(L"ms-settings:");
            else if (idx == 1) g.LaunchTarget(L"taskmgr.exe");
            else if (idx == 2) PostQuitMessage(0);
        }
        return 0;
    }
    case WM_KEYDOWN: if (wp == VK_ESCAPE) g.TogglePanel(); return 0;
    case WM_ACTIVATE: if (LOWORD(wp) == WA_INACTIVE && g.showPanel) { g.showPanel = false; ShowWindow(hwnd, SW_HIDE); } return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT CALLBACK SearchProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CHAR:
        if (wp == VK_BACK) { if (!g.query.empty()) g.query.pop_back(); g.UpdateSearchResults(); }
        else if (wp == VK_RETURN) {
            if (!g.mathResult.empty()) {
                if (OpenClipboard(hwnd)) {
                    EmptyClipboard();
                    HGLOBAL m = GlobalAlloc(GMEM_MOVEABLE, (g.mathResult.size() + 1) * sizeof(wchar_t));
                    if (m) { std::memcpy(GlobalLock(m), g.mathResult.c_str(), (g.mathResult.size() + 1) * sizeof(wchar_t)); GlobalUnlock(m); SetClipboardData(CF_UNICODETEXT, m); }
                    CloseClipboard();
                }
                g.ToggleSearch();
            } else if (g.searchSel >= 0 && g.searchSel < static_cast<int>(g.matches.size())) {
                std::wstring t = g.matches[g.searchSel]->target;
                g.ToggleSearch();
                g.LaunchTarget(t);
            }
        } else if (wp >= 32) {
            g.query.push_back(static_cast<wchar_t>(wp));
            g.UpdateSearchResults();
        }
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) g.ToggleSearch();
        else if (wp == VK_DOWN && !g.matches.empty()) g.searchSel = (g.searchSel + 1) % static_cast<int>(g.matches.size());
        else if (wp == VK_UP && !g.matches.empty()) g.searchSel = (g.searchSel - 1 + static_cast<int>(g.matches.size())) % static_cast<int>(g.matches.size());
        return 0;
    case WM_ACTIVATE: if (LOWORD(wp) == WA_INACTIVE && g.showSearch) { g.showSearch = false; ShowWindow(hwnd, SW_HIDE); } return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

} // namespace bui

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR cmdLine, int) {
    using namespace bui;

    // 1. Watchdog subprocess: guarantees Shell_TrayWnd is ALWAYS restored if parent crashes/exits
    if (cmdLine && std::wcsstr(cmdLine, L"--watchdog")) {
        const wchar_t* p = std::wcsstr(cmdLine, L"--watchdog") + 10;
        DWORD pid = static_cast<DWORD>(wcstoul(p, nullptr, 10));
        return RunWatchdog(pid);
    }

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    g.hInst = hInst;
    g.InitDockItems();

    // 2. Automated self-test mode
    if (cmdLine && std::wcsstr(cmdLine, L"--self-test")) {
        std::wstring m;
        bool mathOk = math_eval::TryEval(L"15% of 80", m) && m == L"12" &&
                      math_eval::TryEval(L"(12+8)*3", m) && m == L"60" &&
                      math_eval::TryEval(L"sqrt(144)", m) && m == L"12";
        bool gfxOk = g.gfx.Init(1280, 720) && g.SavePreviewBmp(L"");
        g.Cleanup();
        CoUninitialize();
        return (mathOk && gfxOk) ? 0 : 2;
    }

    // 3. Preview screenshot mode (--preview-shot path.bmp)
    if (cmdLine && std::wcsstr(cmdLine, L"--preview-shot")) {
        const wchar_t* p = std::wcsstr(cmdLine, L"--preview-shot") + 14;
        while (*p == L' ' || *p == L'"') ++p;
        std::wstring out = p;
        while (!out.empty() && (out.back() == L'"' || out.back() == L' ')) out.pop_back();
        bool ok = g.gfx.Init(1280, 720) && g.SavePreviewBmp(out);
        g.Cleanup();
        CoUninitialize();
        return ok ? 0 : 3;
    }

    // 4. Primary monitor geometry
    g.mon = MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi{ sizeof(mi) };
    GetMonitorInfoW(g.mon, &mi);
    g.monX = mi.rcMonitor.left; g.monY = mi.rcMonitor.top;
    g.monW = mi.rcMonitor.right - mi.rcMonitor.left;
    g.monH = mi.rcMonitor.bottom - mi.rcMonitor.top;
    HDC sdc = GetDC(nullptr);
    g.dpr = GetDeviceCaps(sdc, LOGPIXELSX) / 96.0f;
    ReleaseDC(nullptr, sdc);

    if (!g.gfx.Init(static_cast<UINT>(g.monW), static_cast<UINT>(g.monH))) {
        MessageBoxW(nullptr, L"BLAST UI could not initialize Direct3D 11 or load glass.hlsl.", kAppFullName, MB_OK | MB_ICONERROR);
        CoUninitialize();
        return 1;
    }
    g.watchdog = SpawnTaskbarWatchdog();
    g.index = BuildSearchIndex();
    g.darkMode = IsSystemDarkMode();
    g.vol = g.audio.GetVolume();
    g.muted = g.audio.IsMuted();
    g.stats.Sample();

    auto reg = [&](const wchar_t* cls, WNDPROC proc) {
        WNDCLASSEXW wc{ sizeof(wc) };
        wc.lpfnWndProc = proc; wc.hInstance = hInst;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = cls;
        RegisterClassExW(&wc);
    };
    reg(kClsMenu, MenuProc);
    reg(kClsDock, DockProc);
    reg(kClsWidget, WidgetProc);
    reg(kClsPanel, PanelProc);
    reg(kClsSearch, SearchProc);

    DWORD exBar = WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    DWORD exPop = WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOPMOST | WS_EX_TOOLWINDOW;

    HWND hMenu = CreateWindowExW(exBar, kClsMenu, L"BLAST UI Menu Bar", WS_POPUP | WS_VISIBLE,
                                 g.monX, g.monY, g.monW, g.S(38), nullptr, nullptr, hInst, nullptr);
    g.gfx.CreateSurface(g.sMenu, hMenu, static_cast<UINT>(g.monW), static_cast<UINT>(g.S(38)));

    int dockW = g.S(static_cast<float>(g.dock.size()) * 58.f + 120.f), dockH = g.S(136);
    int dockX = g.monX + (g.monW - dockW) / 2, dockY = g.monY + g.monH - dockH;
    HWND hDock = CreateWindowExW(exBar, kClsDock, L"BLAST UI Dock", WS_POPUP | WS_VISIBLE,
                                 dockX, dockY, dockW, dockH, nullptr, nullptr, hInst, nullptr);
    g.gfx.CreateSurface(g.sDock, hDock, static_cast<UINT>(dockW), static_cast<UINT>(dockH));
    g.LoadDockIcons(g.sDock.d2dCtx);

    g.widgetX = g.monX + g.S(20); g.widgetY = g.monY + g.S(50);
    int widW = g.S(260), widH = g.S(248);
    HWND hWid = CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                kClsWidget, L"BLAST UI Widgets", WS_POPUP | WS_VISIBLE,
                                g.widgetX, g.widgetY, widW, widH, nullptr, nullptr, hInst, nullptr);
    g.gfx.CreateSurface(g.sWidget, hWid, static_cast<UINT>(widW), static_cast<UINT>(widH));

    int panW = g.S(310), panH = g.S(328);
    HWND hPan = CreateWindowExW(exPop, kClsPanel, L"BLAST UI Quick Panel", WS_POPUP,
                                g.monX + g.monW - panW - g.S(12), g.monY + g.S(44), panW, panH, nullptr, nullptr, hInst, nullptr);
    g.gfx.CreateSurface(g.sPanel, hPan, static_cast<UINT>(panW), static_cast<UINT>(panH));

    int srW = g.S(560), srH = g.S(350);
    HWND hSr = CreateWindowExW(exPop, kClsSearch, L"BLAST UI Quick Search", WS_POPUP,
                               g.monX + (g.monW - srW) / 2, g.monY + g.monH / 4, srW, srH, nullptr, nullptr, hInst, nullptr);
    g.gfx.CreateSurface(g.sSearch, hSr, static_cast<UINT>(srW), static_cast<UINT>(srH));

    // Register global shortcuts
    RegisterHotKey(hMenu, HOTKEY_SEARCH, MOD_ALT, VK_SPACE);
    RegisterHotKey(hMenu, HOTKEY_TBAR,   MOD_CONTROL | MOD_ALT, 'T');
    RegisterHotKey(hMenu, HOTKEY_QUIT,   MOD_CONTROL | MOD_ALT | MOD_SHIFT, 'Q');

    QueryPerformanceFrequency(&g.freq);
    QueryPerformanceCounter(&g.lastTick);

    MSG msg{};
    while (msg.message != WM_QUIT) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) break;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (msg.message == WM_QUIT) break;

        LARGE_INTEGER now{}; QueryPerformanceCounter(&now);
        float dt = std::clamp(static_cast<float>(now.QuadPart - g.lastTick.QuadPart) / static_cast<float>(g.freq.QuadPart), 0.f, 0.05f);
        g.lastTick = now;

        DWORD tick = GetTickCount();
        if (tick - g.lastStatsTick > 1500) { g.stats.Sample(); g.lastStatsTick = tick; }
        if (tick - g.lastTitleTick > 250)  { g.activeTitle = ActiveWindowTitle(hMenu, hDock, hWid); g.lastTitleTick = tick; }
        if (tick - g.lastHotTick > 500)    { g.gfx.CheckHotReload(); g.lastHotTick = tick; }
        if (tick - g.lastFsTick > 400) {
            bool fs = IsFullscreenAppActive(g.mon, hMenu, hDock);
            if (fs != g.hiddenForFullscreen) {
                g.hiddenForFullscreen = fs;
                int c = fs ? SW_HIDE : SW_SHOWNA;
                ShowWindow(hMenu, c); ShowWindow(hDock, c);
                if (g.showWidgets) ShowWindow(hWid, c);
            }
            g.lastFsTick = tick;
        }

        if (!g.hiddenForFullscreen) {
            g.gfx.CaptureDesktop();

            // Animate dock magnification & bounce
            int n = static_cast<int>(g.dock.size());
            float baseIcon = 48.f * g.dpr, gap = 10.f * g.dpr, padX = 18.f * g.dpr;
            float innerW = n * baseIcon + (n - 1) * gap + padX * 2;
            float innerX = (g.sDock.w - innerW) * 0.5f;
            int hovered = -1;
            for (int i = 0; i < n; ++i) {
                float cx = innerX + padX + i * (baseIcon + gap) + baseIcon * 0.5f;
                float tgt = 1.0f;
                if (g.dockMouseIn && g.dockMouse.y > static_cast<int>(g.sDock.h) - g.S(92)) {
                    float dist = std::fabs(static_cast<float>(g.dockMouse.x) - cx) / (76.f * g.dpr);
                    if (dist < 1.0f) {
                        tgt = 1.0f + 0.34f * (0.5f + 0.5f * cosf(dist * 3.14159f));
                        if (std::fabs(static_cast<float>(g.dockMouse.x) - cx) < (baseIcon + gap) * 0.5f) hovered = i;
                    }
                }
                g.dock[i].scale += (tgt - g.dock[i].scale) * (1.f - expf(-dt * 16.f));
                if (g.dock[i].bounce > 0.f || g.dock[i].bounceV != 0.f) {
                    g.dock[i].bounce += g.dock[i].bounceV * dt;
                    g.dock[i].bounceV -= 920.f * dt;
                    if (g.dock[i].bounce <= 0.f) { g.dock[i].bounce = 0.f; g.dock[i].bounceV = 0.f; }
                }
            }
            g.dockHover = hovered;

            g.RenderMenuBar(g.sMenu, static_cast<float>(g.monX), static_cast<float>(g.monY));
            g.RenderDock(g.sDock, static_cast<float>(dockX), static_cast<float>(dockY));
            if (g.showWidgets) g.RenderWidgets(g.sWidget, static_cast<float>(g.widgetX), static_cast<float>(g.widgetY));
            if (g.showPanel)   g.RenderQuickPanel(g.sPanel, static_cast<float>(g.monX + g.monW - panW - g.S(12)), static_cast<float>(g.monY + g.S(44)));
            if (g.showSearch)  g.RenderSearch(g.sSearch, static_cast<float>(g.monX + (g.monW - srW) / 2), static_cast<float>(g.monY + g.monH / 4));
            g.gfx.dcomp->Commit();
        }
        Sleep(14); // ~60 FPS light on CPU/battery
    }

    UnregisterHotKey(hMenu, HOTKEY_SEARCH);
    UnregisterHotKey(hMenu, HOTKEY_TBAR);
    UnregisterHotKey(hMenu, HOTKEY_QUIT);
    g.Cleanup();
    CoUninitialize();
    return 0;
}
