// BLAST UI v4.0 by Udaykiran Jammula — Native Windows Liquid Glass Desktop Shell
// License: MIT (see LICENSE and NOTICE.md).
// Built from scratch using Win32, Direct3D 11, Direct2D, DirectWrite, DirectComposition,
// DXGI Desktop Duplication, Core Audio COM, DDC/CI Brightness, WinHTTP Weather,
// and the MIT-licensed shader/glass.hlsl (derived from BubuOS, Copyright (c) 2026 hellomyfriend19).

#include "glass_renderer.hpp"
#include <windowsx.h>
#include <commctrl.h>
#include <cwchar>
#include <unordered_map>

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "comctl32.lib")

namespace bui {

constexpr wchar_t kClsMenu[]     = L"BlastUI_MenuBar";
constexpr wchar_t kClsDock[]     = L"BlastUI_Dock";
constexpr wchar_t kClsWClock[]   = L"BlastUI_WClock";
constexpr wchar_t kClsWStatus[]  = L"BlastUI_WStatus";
constexpr wchar_t kClsWCal[]     = L"BlastUI_WCal";
constexpr wchar_t kClsWWeather[] = L"BlastUI_WWeather";
constexpr wchar_t kClsPanel[]    = L"BlastUI_QuickPanel";
constexpr wchar_t kClsSearch[]   = L"BlastUI_QuickSearch";

constexpr UINT HOTKEY_SEARCH = 101;
constexpr UINT HOTKEY_TBAR   = 102;
constexpr UINT HOTKEY_QUIT   = 103;

enum MenuCmd : UINT {
    CMD_SEARCH = 3001, CMD_PANEL, CMD_WIDGETS, CMD_W_CLOCK, CMD_W_STATUS, CMD_W_CAL, CMD_W_WEATHER,
    CMD_RESET_WIDGETS, CMD_TASKBAR, CMD_DARK, CMD_QUIET,
    CMD_PRESET_0, CMD_PRESET_1, CMD_PRESET_2, CMD_PRESET_3,
    CMD_SETTINGS, CMD_TASKMGR, CMD_SNIP, CMD_WIFI, CMD_LOCK, CMD_RELOAD,
    CMD_SHORTCUTS, CMD_ABOUT, CMD_QUIT
};

struct DockItem {
    std::wstring label;
    std::wstring target;    // exe/uri OR "#search", "#panel", "#hwnd"
    std::wstring iconPath;
    std::wstring exeMatch;  // lowercase exe name for running indicator
    HWND runningHwnd = nullptr;
    bool isRunningEntry = false;
    bool isActive = false;
    bool isFocused = false;
    ID2D1Bitmap* bmp = nullptr;
    float scale = 1.0f;
    float bounce = 0.0f;
    float bounceV = 0.0f;
};

struct WidgetWin {
    GlassSurface surf;
    bool visible = true;
    int w = 244, h = 114;
    float x = 20.f, y = 52.f;
    SpringFloat animX, animY;
    bool dragging = false;
    POINT dragOff{};
    float hoverAnim = 0.0f;
    bool mouseIn = false;
};

struct ThemePalette {
    D2D1_COLOR_F textPrimary;
    D2D1_COLOR_F textSecondary;
    D2D1_COLOR_F textMuted;
    D2D1_COLOR_F rim;
    D2D1_COLOR_F rimStrong;
    D2D1_COLOR_F hoverPill;
    D2D1_COLOR_F divider;
    D2D1_COLOR_F trackBg;
    D2D1_COLOR_F trackFill;
    D2D1_COLOR_F sheenTop;
    float dockKit;
    float menuKit;
    float panelKit;
    float tileKit;
    float bubbleKit;
    float panelStrength;
    float tileStrength;
    float menuStrength;
};

inline ThemePalette MakeTheme(bool dark) {
    if (dark) {
        return {
            D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.97f),
            D2D1::ColorF(0.86f, 0.93f, 1.00f, 0.88f),
            D2D1::ColorF(0.82f, 0.90f, 0.98f, 0.78f),
            D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.24f),
            D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.40f),
            D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.14f),
            D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.18f),
            D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.19f),
            D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.95f),
            D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.26f),
            1.0f, 2.0f, 3.0f, 7.0f, 9.0f,
            0.34f, 0.56f, 0.42f
        };
    }
    return {
        D2D1::ColorF(0.06f, 0.09f, 0.15f, 0.96f),
        D2D1::ColorF(0.14f, 0.20f, 0.30f, 0.86f),
        D2D1::ColorF(0.20f, 0.28f, 0.40f, 0.72f),
        D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.68f),
        D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.88f),
        D2D1::ColorF(0.05f, 0.12f, 0.24f, 0.11f),
        D2D1::ColorF(0.05f, 0.12f, 0.24f, 0.16f),
        D2D1::ColorF(0.05f, 0.12f, 0.24f, 0.18f),
        D2D1::ColorF(0.04f, 0.42f, 0.96f, 0.95f),
        D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.58f),
        1.3f, 4.0f, 4.0f, 6.0f, 9.3f,
        0.34f, 0.48f, 0.38f
    };
}

struct ShellApp {
    HINSTANCE hInst = nullptr;
    ShellGfx gfx;
    AudioControl audio;
    BrightnessControl bright;
    WeatherState weather;
    SysStats stats;
    NowPlayingInfo media;
    HANDLE watchdog = nullptr;

    HMONITOR mon = nullptr;
    int monX = 0, monY = 0, monW = 1920, monH = 1080;
    float dpr = 1.0f;

    GlassSurface sMenu, sDock, sPanel, sSearch;
    WidgetWin wClock, wStatus, wCal, wWeather;

    bool showWidgets = true;
    bool showPanel = false;
    bool showSearch = false;
    bool hideTaskbar = false;
    bool hiddenForFullscreen = false;
    bool darkMode = true;
    bool quietMode = false;
    bool wifiOnline = true;
    int presetIdx = 1; // Liquid glass default for v4.0

    // Animations
    SpringFloat panelAnim;
    SpringFloat searchAnim;
    float menuHoverAnim[8]{};
    int menuHoverIdx = -1;
    bool menuMouseIn = false;

    float panelTileHover[6]{};
    int panelHoverTile = -1;
    float panelMediaHover[3]{};
    int panelHoverMedia = -1;
    float panelActionHover[3]{};
    int panelHoverAction = -1;
    bool panelMouseIn = false;

    // Dock state
    std::vector<DockItem> pinnedDock;
    std::vector<RunningWindow> liveWindows;
    std::vector<DockItem> dock;
    std::unordered_map<HWND, ID2D1Bitmap*> liveIconCache;
    std::unordered_map<std::wstring, ID2D1Bitmap*> searchIconCache;
    int dockHover = -1;
    POINT dockMouse{ -1000, -1000 };
    bool dockMouseIn = false;
    int lastDockCount = -1;

    // Quick Panel interactive state
    bool draggingVol = false;
    bool draggingBright = false;
    float vol = 0.68f;
    float brightness = 0.80f;
    bool muted = false;

    // Quick Search state
    std::vector<SearchEntry> index;
    std::wstring query;
    std::wstring mathResult;
    SearchFilter searchFilter = SearchFilter::All;
    std::vector<const SearchEntry*> matches;
    int searchSel = 0;
    int searchHover = -1;
    int searchFilterHover = -1;
    float caretPhase = 0.0f;

    std::wstring activeTitle = L"BLAST UI";
    DWORD lastStatsTick = 0;
    DWORD lastTitleTick = 0;
    DWORD lastFsTick = 0;
    DWORD lastHotTick = 0;
    DWORD lastWinTick = 0;
    DWORD lastNetTick = 0;
    DWORD lastMediaTick = 0;
    LARGE_INTEGER freq{}, lastTick{};

    int S(float v) const { return static_cast<int>(std::lround(v * dpr)); }
    const GlassPreset& P() const { return kPresets[presetIdx]; }
    ThemePalette T() const { return MakeTheme(darkMode); }

    std::vector<HWND> OwnHwnds() const {
        std::vector<HWND> v;
        auto push = [&](HWND h) { if (h) v.push_back(h); };
        push(sMenu.hwnd); push(sDock.hwnd);
        push(wClock.surf.hwnd); push(wStatus.surf.hwnd); push(wCal.surf.hwnd); push(wWeather.surf.hwnd);
        push(sPanel.hwnd); push(sSearch.hwnd);
        return v;
    }

    WidgetWin* WidgetByHwnd(HWND h) {
        if (h == wClock.surf.hwnd)   return &wClock;
        if (h == wStatus.surf.hwnd)  return &wStatus;
        if (h == wCal.surf.hwnd)     return &wCal;
        if (h == wWeather.surf.hwnd) return &wWeather;
        return nullptr;
    }

    std::vector<WidgetWin*> AllWidgets() {
        return { &wClock, &wStatus, &wCal, &wWeather };
    }

    void InitDockItems() {
        pinnedDock = {
            { L"Folders",     L"explorer.exe",           L"C:\\Windows\\explorer.exe",                                              L"explorer.exe" },
            { L"Browser",     L"msedge.exe",             L"C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe",      L"msedge.exe" },
            { L"Terminal",    L"powershell.exe",         L"C:\\Windows\\System32\\WindowsPowerShell\\v1.0\\powershell.exe",         L"powershell.exe" },
            { L"Notepad",     L"notepad.exe",            L"C:\\Windows\\notepad.exe",                                               L"notepad.exe" },
            { L"Settings",    L"ms-settings:",           L"#stock:settings",                                                        L"systemsettings.exe" },
            { L"Search",      L"#search",                L"#stock:search",                                                          L"" },
            { L"Quick Panel", L"#panel",                 L"#stock:panel",                                                           L"" },
            { L"Recycle Bin", L"shell:RecycleBinFolder", L"#stock:trash",                                                           L"" },
        };
        dock = pinnedDock;
    }

    void LoadPinnedIcons(ID2D1DeviceContext* dc) {
        if (!dc) return;
        for (auto& it : pinnedDock) {
            SafeRel(it.bmp);
            if (it.iconPath.rfind(L"#stock:", 0) == 0) {
                if (it.iconPath == L"#stock:trash") {
                    SHSTOCKICONINFO sii{ sizeof(sii) };
                    if (SUCCEEDED(SHGetStockIconInfo(SIID_RECYCLERFULL, SHGSI_ICON | SHGSI_LARGEICON, &sii)) && sii.hIcon) {
                        it.bmp = gfx.IconToD2DBitmap(dc, sii.hIcon, 64);
                        DestroyIcon(sii.hIcon);
                    }
                }
                continue;
            }
            HICON hi = nullptr;
            SHFILEINFOW sfi{};
            if (SHGetFileInfoW(it.iconPath.c_str(), 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_LARGEICON)) hi = sfi.hIcon;
            if (!hi) hi = LoadIconW(nullptr, IDI_APPLICATION);
            it.bmp = gfx.IconToD2DBitmap(dc, hi, 64);
            if (hi && hi != LoadIconW(nullptr, IDI_APPLICATION)) DestroyIcon(hi);
        }
        RebuildDockList(dc);
    }

    void RebuildDockList(ID2D1DeviceContext* dc) {
        // Save bounce/scale by target+hwnd so animations stay silky across refreshes
        std::vector<DockItem> prev = dock;
        dock.clear();
        for (auto p : pinnedDock) {
            p.isActive = false;
            p.isFocused = false;
            p.runningHwnd = nullptr;
            p.isRunningEntry = false;
            for (const auto& lw : liveWindows) {
                if (!p.exeMatch.empty() && lw.exeLower == p.exeMatch) {
                    p.isActive = true;
                    if (!p.runningHwnd || lw.focused) p.runningHwnd = lw.hwnd;
                    if (lw.focused) p.isFocused = true;
                }
            }
            if (p.target == L"#search" && showSearch) p.isFocused = p.isActive = true;
            if (p.target == L"#panel" && showPanel) p.isFocused = p.isActive = true;
            for (const auto& old : prev) {
                if (!old.isRunningEntry && old.target == p.target) {
                    p.scale = old.scale; p.bounce = old.bounce; p.bounceV = old.bounceV;
                    break;
                }
            }
            dock.push_back(p);
        }

        // Remove stale live icons
        for (auto it = liveIconCache.begin(); it != liveIconCache.end(); ) {
            bool found = false;
            for (const auto& lw : liveWindows) if (lw.hwnd == it->first) { found = true; break; }
            if (!found || !IsWindow(it->first)) {
                SafeRel(it->second);
                it = liveIconCache.erase(it);
            } else {
                ++it;
            }
        }

        // Append up to 6 live running windows not already represented by a pinned icon
        int added = 0;
        for (const auto& lw : liveWindows) {
            if (added >= 6) break;
            bool covered = false;
            for (const auto& p : pinnedDock) {
                if (!p.exeMatch.empty() && lw.exeLower == p.exeMatch) { covered = true; break; }
            }
            if (covered) continue;

            DockItem di;
            di.label = lw.title;
            di.target = L"#hwnd";
            di.exeMatch = lw.exeLower;
            di.runningHwnd = lw.hwnd;
            di.isRunningEntry = true;
            di.isActive = true;
            di.isFocused = lw.focused;
            auto cit = liveIconCache.find(lw.hwnd);
            if (cit == liveIconCache.end() && dc) {
                HICON hi = ExtractWindowIcon(lw.hwnd, lw.exePath);
                if (hi) {
                    ID2D1Bitmap* b = gfx.IconToD2DBitmap(dc, hi, 64);
                    DestroyIcon(hi);
                    if (b) { liveIconCache[lw.hwnd] = b; di.bmp = b; }
                }
            } else if (cit != liveIconCache.end()) {
                di.bmp = cit->second;
            }
            for (const auto& old : prev) {
                if (old.isRunningEntry && old.runningHwnd == lw.hwnd) {
                    di.scale = old.scale; di.bounce = old.bounce; di.bounceV = old.bounceV;
                    break;
                }
            }
            dock.push_back(di);
            added++;
        }
    }

    int ComputeDockSurfaceW() const {
        int n = static_cast<int>(dock.size());
        bool hasDiv = n > static_cast<int>(pinnedDock.size());
        float base = static_cast<float>(n) * 58.f + (hasDiv ? 18.f : 0.f) + 124.f;
        return std::min(monW - S(20), S(base));
    }

    void SyncDockWindowSize() {
        int count = static_cast<int>(dock.size());
        if (count == lastDockCount || !sDock.hwnd) return;
        lastDockCount = count;
        int dw = ComputeDockSurfaceW();
        int dh = S(148);
        int dx = monX + (monW - dw) / 2;
        int dy = monY + monH - dh;
        SetWindowPos(sDock.hwnd, nullptr, dx, dy, dw, dh, SWP_NOZORDER | SWP_NOACTIVATE);
        gfx.ResizeSurface(sDock, static_cast<UINT>(dw), static_cast<UINT>(dh));
    }

    void InitWidgetLayout(bool resetPositions = false) {
        int x0 = monX + S(20);
        int y0 = monY + S(50);
        wClock.w   = S(244); wClock.h   = S(114);
        wStatus.w  = S(244); wStatus.h  = S(106);
        wCal.w     = S(244); wCal.h     = S(162);
        wWeather.w = S(244); wWeather.h = S(92);

        wClock.x   = static_cast<float>(x0); wClock.y   = static_cast<float>(y0);
        wStatus.x  = static_cast<float>(x0); wStatus.y  = static_cast<float>(y0 + wClock.h + S(12));
        wCal.x     = static_cast<float>(x0); wCal.y     = static_cast<float>(wStatus.y + wStatus.h + S(12));
        wWeather.x = static_cast<float>(x0); wWeather.y = static_cast<float>(wCal.y + wCal.h + S(12));

        // Keep weather clear of the bottom dock on shorter screens (e.g. 720p) both on startup & reset.
        if (wWeather.y + wWeather.h > monY + monH - S(96)) {
            wWeather.x = static_cast<float>(x0 + wClock.w + S(12));
            wWeather.y = static_cast<float>(y0);
        }

        for (auto* w : AllWidgets()) {
            w->animX.Snap(w->x);
            w->animY.Snap(w->y);
            if (resetPositions && w->surf.hwnd) {
                SetWindowPos(w->surf.hwnd, nullptr, static_cast<int>(w->x), static_cast<int>(w->y), 0, 0,
                             SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            }
        }
    }

    void ApplyWidgetVisibility() {
        for (auto* w : AllWidgets()) {
            if (w->surf.hwnd) {
                bool vis = showWidgets && w->visible && !hiddenForFullscreen;
                ShowWindow(w->surf.hwnd, vis ? SW_SHOWNA : SW_HIDE);
            }
        }
    }

    void LaunchTarget(const std::wstring& target) {
        if (target == L"#search")       { ToggleSearch(); return; }
        if (target == L"#panel")        { TogglePanel(); return; }
        if (target == L"#dark")         { darkMode = !darkMode; SetSystemDarkMode(darkMode); return; }
        if (target == L"#quiet")        { quietMode = !quietMode; return; }
        if (target == L"#taskbar")      { ToggleTaskbar(); return; }
        if (target == L"#widgets")      { ToggleWidgets(); return; }
        if (target == L"#weather")      { wWeather.visible = !wWeather.visible; ApplyWidgetVisibility(); if (wWeather.visible) weather.TriggerRefresh(); return; }
        if (target == L"#resetwidgets") { InitWidgetLayout(true); return; }
        if (target == L"#preset")       { presetIdx = (presetIdx + 1) % 4; return; }
        if (target == L"#reload")       { gfx.LoadShaders(true); return; }
        if (target == L"#lock")         { LockWorkStation(); return; }
        if (target == L"#about")        { ShowAbout(); return; }
        if (target == L"#quit")         { PostQuitMessage(0); return; }
        ShellExecuteW(nullptr, L"open", target.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }

    void ActivateWindow(HWND hwnd) {
        if (!hwnd || !IsWindow(hwnd)) return;
        if (IsIconic(hwnd)) {
            ShowWindow(hwnd, SW_RESTORE);
            SetForegroundWindow(hwnd);
        } else if (GetForegroundWindow() == hwnd) {
            ShowWindow(hwnd, SW_MINIMIZE);
        } else {
            SetForegroundWindow(hwnd);
        }
    }

    void ToggleTaskbar() {
        hideTaskbar = !hideTaskbar;
        SetTaskbarVisible(!hideTaskbar);
    }
    void ToggleWidgets() {
        showWidgets = !showWidgets;
        ApplyWidgetVisibility();
    }
    void TogglePanel() {
        showPanel = !showPanel;
        if (sPanel.hwnd) {
            if (showPanel) {
                vol = audio.GetVolume();
                muted = audio.IsMuted();
                darkMode = IsSystemDarkMode();
                wifiOnline = IsNetworkConnected();
                bright.Init(mon);
                brightness = bright.level;
                media = DetectNowPlaying();
                ShowWindow(sPanel.hwnd, SW_SHOW);
                SetForegroundWindow(sPanel.hwnd);
            }
        }
    }
    void ToggleSearch() {
        showSearch = !showSearch;
        if (sSearch.hwnd) {
            if (showSearch) {
                query.clear();
                searchFilter = SearchFilter::All;
                searchHover = -1;
                caretPhase = 0.0f;
                UpdateSearchResults();
                ShowWindow(sSearch.hwnd, SW_SHOW);
                SetForegroundWindow(sSearch.hwnd);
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
                if (!EntryMatchesFilter(e, searchFilter)) continue;
                if (e.key.find(q) != std::wstring::npos || ToLower(e.name).find(q) != std::wstring::npos) {
                    matches.push_back(&e);
                    if (matches.size() >= 6) break;
                }
            }
            // When evaluating a math expression, surface helpful app/action suggestions below the answer
            if (!mathResult.empty() && matches.empty()) {
                for (const auto& e : index) {
                    if (!EntryMatchesFilter(e, searchFilter)) continue;
                    if (e.target == L"calc.exe" || e.target == L"notepad.exe" || e.target == L"explorer.exe") {
                        matches.push_back(&e);
                        if (matches.size() >= 3) break;
                    }
                }
            }
        } else {
            for (const auto& e : index) {
                if (!EntryMatchesFilter(e, searchFilter)) continue;
                matches.push_back(&e);
                if (matches.size() >= 6) break;
            }
        }
    }

    ID2D1Bitmap* GetSearchEntryIcon(ID2D1DeviceContext* dc, const SearchEntry& e) {
        if (e.kind != SearchKind::App || e.target.empty() || e.target[0] == L'#') return nullptr;
        auto it = searchIconCache.find(e.target);
        if (it != searchIconCache.end()) return it->second;
        if (!dc) return nullptr;
        SHFILEINFOW sfi{};
        ID2D1Bitmap* bmp = nullptr;
        std::wstring path = e.target;
        if (path.find(L'\\') == std::wstring::npos && path.find(L":") == std::wstring::npos) {
            wchar_t found[MAX_PATH]{};
            if (SearchPathW(nullptr, path.c_str(), nullptr, MAX_PATH, found, nullptr)) path = found;
        }
        if (SHGetFileInfoW(path.c_str(), 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_LARGEICON) && sfi.hIcon) {
            bmp = gfx.IconToD2DBitmap(dc, sfi.hIcon, 48);
            DestroyIcon(sfi.hIcon);
        }
        searchIconCache[e.target] = bmp;
        return bmp;
    }

    void ShowShortcuts() {
        MessageBoxW(sMenu.hwnd,
            L"BLAST UI v4.0 Keyboard & Mouse Shortcuts:\n\n"
            L"  Alt + Space              Quick Search & Calculator\n"
            L"  Tab (in Search)          Cycle filter (All / Apps / Actions)\n"
            L"  Ctrl + Alt + T           Toggle Windows Taskbar (with watchdog)\n"
            L"  Ctrl + Alt + Shift + Q   Quit & Restore Windows Taskbar\n\n"
            L"  Drag any Widget          Move independently (magnetic snapping!)\n"
            L"  Scroll on Menu Volume    Adjust master volume\n"
            L"  Click Running Dock Icon  Focus / Restore / Minimize window\n"
            L"  Right-click Shell        Context menu & Glass Styles",
            L"BLAST UI Shortcuts", MB_OK | MB_ICONINFORMATION | MB_TOPMOST);
    }

    void ShowAbout() {
        std::wstring msg =
            std::wstring(kAppFullName) + L"\n"
            L"Version " + kAppVersion + L" (Native Liquid Glass Desktop Shell)\n\n"
            L"GPU: " + gfx.gpuName + L"\n"
            L"Desktop Capture: " + (gfx.usingLiveCapture ? L"DXGI Desktop Duplication (live)" : L"Fallback ambient wallpaper") + L"\n"
            L"Brightness Control: " + (bright.hardwareSupported ? L"DDC/CI Hardware" : L"Display Software Fallback") + L"\n"
            L"Shader: " + gfx.shaderStatus + L" (preset: " + P().name + L")\n\n"
            L"Built 100% from scratch in MIT C++ / Direct3D 11 / Direct2D / DirectComposition\n"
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
        AppendMenuW(m, MF_STRING | (quietMode ? MF_CHECKED : 0), CMD_QUIET, L"Quiet Mode");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        for (int i = 0; i < 4; ++i)
            AppendMenuW(m, MF_STRING | (presetIdx == i ? MF_CHECKED : 0), CMD_PRESET_0 + i,
                        (std::wstring(L"Glass Style: ") + kPresets[i].name).c_str());
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING, CMD_RESET_WIDGETS, L"Reset Widget Layout");
        AppendMenuW(m, MF_STRING, CMD_SETTINGS, L"Windows Settings");
        AppendMenuW(m, MF_STRING, CMD_TASKMGR,  L"Task Manager");
        AppendMenuW(m, MF_STRING, CMD_RELOAD,   L"Reload glass.hlsl");
        AppendMenuW(m, MF_STRING, CMD_ABOUT,    L"About BLAST UI...");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING, CMD_QUIT,     L"Quit BLAST UI\tCtrl+Alt+Shift+Q");
        SetForegroundWindow(owner);
        TrackPopupMenu(m, TPM_RIGHTBUTTON, screenPt.x, screenPt.y, 0, owner, nullptr);
        DestroyMenu(m);
    }

    void ShowAppDropdown(HWND owner, POINT screenPt) {
        HMENU m = CreatePopupMenu();
        AppendMenuW(m, MF_STRING, CMD_ABOUT, L"About BLAST UI v4.0...");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        for (int i = 0; i < 4; ++i)
            AppendMenuW(m, MF_STRING | (presetIdx == i ? MF_CHECKED : 0), CMD_PRESET_0 + i,
                        (std::wstring(L"Glass Style: ") + kPresets[i].name).c_str());
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING | (darkMode ? MF_CHECKED : 0), CMD_DARK, L"Dark Glass Mode");
        AppendMenuW(m, MF_STRING | (quietMode ? MF_CHECKED : 0), CMD_QUIET, L"Quiet Mode");
        AppendMenuW(m, MF_STRING | (hideTaskbar ? MF_CHECKED : 0), CMD_TASKBAR, L"Hide Windows Taskbar\tCtrl+Alt+T");
        AppendMenuW(m, MF_STRING, CMD_RELOAD, L"Reload glass.hlsl");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING, CMD_SETTINGS, L"Windows Settings...");
        AppendMenuW(m, MF_STRING, CMD_QUIT, L"Quit BLAST UI\tCtrl+Alt+Shift+Q");
        SetForegroundWindow(owner);
        TrackPopupMenu(m, TPM_LEFTALIGN | TPM_TOPALIGN, screenPt.x, screenPt.y, 0, owner, nullptr);
        DestroyMenu(m);
    }

    void ShowWidgetsDropdown(HWND owner, POINT screenPt) {
        HMENU m = CreatePopupMenu();
        AppendMenuW(m, MF_STRING | (showWidgets ? MF_CHECKED : 0), CMD_WIDGETS, L"Show Desktop Widgets");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING | (wClock.visible ? MF_CHECKED : 0), CMD_W_CLOCK, L"Clock Widget");
        AppendMenuW(m, MF_STRING | (wStatus.visible ? MF_CHECKED : 0), CMD_W_STATUS, L"System Status Widget");
        AppendMenuW(m, MF_STRING | (wCal.visible ? MF_CHECKED : 0), CMD_W_CAL, L"Calendar Widget");
        AppendMenuW(m, MF_STRING | (wWeather.visible ? MF_CHECKED : 0), CMD_W_WEATHER, L"Weather Widget");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING, CMD_RESET_WIDGETS, L"Reset Widget Positions");
        SetForegroundWindow(owner);
        TrackPopupMenu(m, TPM_LEFTALIGN | TPM_TOPALIGN, screenPt.x, screenPt.y, 0, owner, nullptr);
        DestroyMenu(m);
    }

    void ShowHelpDropdown(HWND owner, POINT screenPt) {
        HMENU m = CreatePopupMenu();
        AppendMenuW(m, MF_STRING, CMD_SHORTCUTS, L"Keyboard Shortcuts...");
        AppendMenuW(m, MF_STRING, CMD_RELOAD, L"Hot-Reload glass.hlsl");
        AppendMenuW(m, MF_STRING, CMD_ABOUT, L"About BLAST UI v4.0...");
        SetForegroundWindow(owner);
        TrackPopupMenu(m, TPM_LEFTALIGN | TPM_TOPALIGN, screenPt.x, screenPt.y, 0, owner, nullptr);
        DestroyMenu(m);
    }

    // ---------- Shared Direct2D Drawing Helpers ----------
    void FillRound(ID2D1DeviceContext* dc, float x, float y, float w, float h, float r, D2D1_COLOR_F col) {
        if (w <= 0 || h <= 0) return;
        ID2D1SolidColorBrush* br = nullptr;
        if (SUCCEEDED(dc->CreateSolidColorBrush(col, &br))) {
            dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), r, r), br);
            br->Release();
        }
    }
    void StrokeRound(ID2D1DeviceContext* dc, float x, float y, float w, float h, float r, D2D1_COLOR_F col, float sw = 1.0f) {
        if (w <= 0 || h <= 0) return;
        ID2D1SolidColorBrush* br = nullptr;
        if (SUCCEEDED(dc->CreateSolidColorBrush(col, &br))) {
            dc->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), r, r), br, sw);
            br->Release();
        }
    }
    void FillSpecularTop(ID2D1DeviceContext* dc, float x, float y, float w, float h, float r, float topAlpha = 0.22f) {
        D2D1_GRADIENT_STOP stops[3] = {
            { 0.0f, D2D1::ColorF(1, 1, 1, topAlpha) },
            { 0.35f, D2D1::ColorF(1, 1, 1, topAlpha * 0.25f) },
            { 1.0f, D2D1::ColorF(1, 1, 1, 0.0f) }
        };
        ID2D1GradientStopCollection* gsc = nullptr;
        if (SUCCEEDED(dc->CreateGradientStopCollection(stops, 3, &gsc))) {
            ID2D1LinearGradientBrush* lg = nullptr;
            if (SUCCEEDED(dc->CreateLinearGradientBrush(
                    D2D1::LinearGradientBrushProperties(D2D1::Point2F(x, y), D2D1::Point2F(x, y + h)),
                    gsc, &lg))) {
                dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), r, r), lg);
                lg->Release();
            }
            gsc->Release();
        }
    }
    void FillGradientBar(ID2D1DeviceContext* dc, float x, float y, float w, float h, float r,
                         D2D1_COLOR_F c0, D2D1_COLOR_F c1) {
        if (w <= 0 || h <= 0) return;
        D2D1_GRADIENT_STOP stops[2] = { { 0.0f, c0 }, { 1.0f, c1 } };
        ID2D1GradientStopCollection* gsc = nullptr;
        if (SUCCEEDED(dc->CreateGradientStopCollection(stops, 2, &gsc))) {
            ID2D1LinearGradientBrush* lg = nullptr;
            if (SUCCEEDED(dc->CreateLinearGradientBrush(
                    D2D1::LinearGradientBrushProperties(D2D1::Point2F(x, y), D2D1::Point2F(x + w, y)),
                    gsc, &lg))) {
                dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), r, r), lg);
                lg->Release();
            }
            gsc->Release();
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
    void DrawTxtCentered(ID2D1DeviceContext* dc, const std::wstring& s, IDWriteTextFormat* fmt,
                         float x, float y, float w, float h, D2D1_COLOR_F col) {
        if (!fmt) return;
        DWRITE_TEXT_ALIGNMENT prev = fmt->GetTextAlignment();
        fmt->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        DrawTxt(dc, s, fmt, x, y, w, h, col);
        fmt->SetTextAlignment(prev);
    }

    void DrawDockIconOrBadge(ID2D1DeviceContext* dc, const DockItem& it, float ix, float iy, float sz) {
        if (it.bmp) {
            if (it.isRunningEntry && gfx.d2dFactory) {
                float pad = sz * 0.06f, bs = sz * 0.88f, r = sz * 0.22f;
                ID2D1RoundedRectangleGeometry* clip = nullptr;
                if (SUCCEEDED(gfx.d2dFactory->CreateRoundedRectangleGeometry(
                        D2D1::RoundedRect(D2D1::RectF(ix + pad, iy + pad, ix + pad + bs, iy + pad + bs), r, r), &clip))) {
                    dc->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), clip), nullptr);
                    dc->DrawBitmap(it.bmp, D2D1::RectF(ix + pad, iy + pad, ix + pad + bs, iy + pad + bs));
                    dc->PopLayer();
                    clip->Release();
                    StrokeRound(dc, ix + pad, iy + pad, bs, bs, r, D2D1::ColorF(1, 1, 1, 0.28f), 1.0f);
                    return;
                }
            }
            dc->DrawBitmap(it.bmp, D2D1::RectF(ix, iy, ix + sz, iy + sz));
            return;
        }
        D2D1_COLOR_F c0 = D2D1::ColorF(0.18f, 0.50f, 0.94f, 0.96f);
        D2D1_COLOR_F c1 = D2D1::ColorF(0.08f, 0.34f, 0.80f, 0.96f);
        const wchar_t* glyph = L"\uE71D";
        if (it.iconPath == L"#stock:settings") {
            c0 = D2D1::ColorF(0.38f, 0.44f, 0.54f, 0.96f);
            c1 = D2D1::ColorF(0.20f, 0.24f, 0.32f, 0.96f);
            glyph = L"\uE713";
        } else if (it.iconPath == L"#stock:search") {
            c0 = D2D1::ColorF(0.12f, 0.62f, 1.00f, 0.96f);
            c1 = D2D1::ColorF(0.04f, 0.38f, 0.90f, 0.96f);
            glyph = L"\uE721";
        } else if (it.iconPath == L"#stock:panel") {
            c0 = D2D1::ColorF(0.56f, 0.36f, 0.98f, 0.96f);
            c1 = D2D1::ColorF(0.30f, 0.20f, 0.78f, 0.96f);
            glyph = L"\uE9E9";
        }
        float pad = sz * 0.06f, bs = sz * 0.88f, r = sz * 0.24f;
        FillGradientBar(dc, ix + pad, iy + pad, bs, bs, r, c0, c1);
        FillSpecularTop(dc, ix + pad + 1.f, iy + pad + 1.f, bs - 2.f, bs * 0.55f, r, 0.32f);
        StrokeRound(dc, ix + pad, iy + pad, bs, bs, r, D2D1::ColorF(1, 1, 1, 0.42f), 1.2f);
        IDWriteTextFormat* f = nullptr;
        if (gfx.dwrite && SUCCEEDED(gfx.dwrite->CreateTextFormat(L"Segoe MDL2 Assets", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
                DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, sz * 0.44f, L"en-us", &f))) {
            f->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            DrawTxt(dc, glyph, f, ix, iy, sz, sz, D2D1::ColorF(1, 1, 1, 0.98f));
            f->Release();
        }
    }

    // ---------- Shared Menu Bar Geometry (used by render & hit-test) ----------
    struct MenuSlot { float x, w; };
    void GetMenuSlots(float W, MenuSlot slots[8]) const {
        float px = 10.f * dpr;
        float txW = std::clamp(gfx.MeasureTextWidth(activeTitle, gfx.fMenuBold, 160.f * dpr) + 18.f * dpr, 76.f * dpr, 160.f * dpr);
        slots[0] = { px + 8.f * dpr, 32.f * dpr + txW }; // App monogram + active title
        float cx = slots[0].x + slots[0].w + 6.f * dpr;
        slots[1] = { cx, 58.f * dpr }; cx += 60.f * dpr; // Search
        slots[2] = { cx, 50.f * dpr }; cx += 52.f * dpr; // Panel
        slots[3] = { cx, 64.f * dpr }; cx += 66.f * dpr; // Widgets
        slots[4] = { cx, 46.f * dpr };                   // Help
        slots[5] = { W - 306.f * dpr, 28.f * dpr };      // Search icon
        slots[6] = { W - 276.f * dpr, 28.f * dpr };      // Volume icon
        slots[7] = { W - 246.f * dpr, 28.f * dpr };      // Wi-Fi icon
    }

    // ---------- 1. Render Top Liquid-Glass Menu Bar ----------
    void RenderMenuBarContent(GlassSurface& s, ID2D1DeviceContext* dc, float px, float py, float pw, float ph, float W) {
        auto th = T();
        FillSpecularTop(dc, px + 1.f, py + 1.f, pw - 2.f, ph * 0.55f, 14.f * dpr, darkMode ? 0.14f : 0.40f);
        StrokeRound(dc, px + 0.5f, py + 0.5f, pw - 1.f, ph - 1.f, 14.f * dpr, th.rim, 1.0f);

        MenuSlot slots[8]{};
        GetMenuSlots(W, slots);

        // Hover pills
        for (int i = 0; i < 8; ++i) {
            if (menuHoverAnim[i] > 0.01f) {
                D2D1_COLOR_F hp = th.hoverPill;
                hp.a *= menuHoverAnim[i];
                FillRound(dc, slots[i].x, py + 3.f * dpr, slots[i].w, ph - 6.f * dpr, 8.f * dpr, hp);
            }
        }

        // Left: Monogram + Active App + Menu links
        FillGradientBar(dc, px + 11 * dpr, py + 5 * dpr, 20 * dpr, 20 * dpr, 6 * dpr,
                        D2D1::ColorF(0.10f, 0.56f, 1.00f, 0.96f), D2D1::ColorF(0.06f, 0.36f, 0.90f, 0.96f));
        DrawTxtCentered(dc, L"B", gfx.fMenuBold, px + 11 * dpr, py + 5 * dpr, 20 * dpr, 20 * dpr, D2D1::ColorF(1, 1, 1, 1));
        DrawTxt(dc, activeTitle, gfx.fMenuBold, px + 38 * dpr, py, slots[0].w - 30.f * dpr, ph, th.textPrimary);

        DrawTxtCentered(dc, L"Search",  gfx.fMenu, slots[1].x, py, slots[1].w, ph, th.textSecondary);
        DrawTxtCentered(dc, L"Panel",   gfx.fMenu, slots[2].x, py, slots[2].w, ph, th.textSecondary);
        DrawTxtCentered(dc, L"Widgets", gfx.fMenu, slots[3].x, py, slots[3].w, ph, th.textSecondary);
        DrawTxtCentered(dc, L"Help",    gfx.fMenu, slots[4].x, py, slots[4].w, ph, th.textSecondary);

        // Right: Quiet indicator + icons + Battery + Clock
        SYSTEMTIME st{}; GetLocalTime(&st);
        const wchar_t* days[] = { L"Sun",L"Mon",L"Tue",L"Wed",L"Thu",L"Fri",L"Sat" };
        const wchar_t* mons[] = { L"",L"Jan",L"Feb",L"Mar",L"Apr",L"May",L"Jun",L"Jul",L"Aug",L"Sep",L"Oct",L"Nov",L"Dec" };
        wchar_t clk[64]{};
        swprintf_s(clk, L"%s %s %d  %02d:%02d", days[st.wDayOfWeek], mons[st.wMonth], st.wDay, st.wHour, st.wMinute);
        DrawTxt(dc, clk, gfx.fMenuBold, W - 166 * dpr, py, 148 * dpr, ph, th.textPrimary);

        if (stats.batteryPct >= 0) {
            wchar_t bat[32]{}; swprintf_s(bat, L"%d%%", stats.batteryPct);
            DrawTxt(dc, bat, gfx.fSmall, W - 210 * dpr, py, 42 * dpr, ph, th.textSecondary);
        }
        DrawTxt(dc, L"\uE721", gfx.fIconSm, slots[5].x, py, slots[5].w, ph, th.textPrimary);
        DrawTxt(dc, muted ? L"\uE74F" : L"\uE767", gfx.fIconSm, slots[6].x, py, slots[6].w, ph, th.textPrimary);
        DrawTxt(dc, wifiOnline ? L"\uE701" : L"\uE871", gfx.fIconSm, slots[7].x, py, slots[7].w, ph,
                wifiOnline ? th.textPrimary : D2D1::ColorF(1.0f, 0.45f, 0.38f, 0.92f));
        if (quietMode) {
            DrawTxt(dc, L"\uE708", gfx.fIconSm, W - 332 * dpr, py, 24 * dpr, ph, D2D1::ColorF(0.66f, 0.56f, 1.0f, 0.96f));
        }
        (void)s;
    }

    void RenderMenuBar(GlassSurface& s, float ox, float oy) {
        auto th = T();
        float W = static_cast<float>(s.w), H = static_cast<float>(s.h);
        float px = 10.f * dpr, py = 4.f * dpr, pw = W - 20.f * dpr, ph = H - 8.f * dpr;
        gfx.BeginGlassPass(s);
        gfx.DrawGlassRect(s, px, py, pw, ph, 14.f, ox, oy, dpr, P(), 0.98f,
                          darkMode ? 0.22f : 0.28f, 12.f, 0, 0, 0, th.menuKit, th.menuStrength, 0.24f, 3.0f);
        gfx.EndGlassPass();

        auto* dc = s.d2dCtx;
        dc->SetTarget(s.d2dTarget);
        dc->BeginDraw();
        RenderMenuBarContent(s, dc, px, py, pw, ph, W);
        dc->EndDraw();
        dc->SetTarget(nullptr);
        s.swap->Present(0, 0);
    }

    // ---------- 2. Render Floating Bottom Liquid-Glass Dock ----------
    void ComputeDockLayout(float W, float H, float& dockX, float& dockY, float& dockW, float& dockH,
                           std::vector<float>& centers) const {
        int n = static_cast<int>(dock.size());
        int pinCount = static_cast<int>(pinnedDock.size());
        bool hasDiv = n > pinCount;
        float baseIcon = 48.f * dpr, gap = 10.f * dpr, padX = 18.f * dpr, divW = 16.f * dpr;
        dockH = 68.f * dpr;
        dockW = n * baseIcon + (n - 1) * gap + (hasDiv ? divW : 0.f) + padX * 2;
        dockX = (W - dockW) * 0.5f;
        dockY = H - dockH - 12.f * dpr;
        centers.resize(n);
        float cur = dockX + padX;
        for (int i = 0; i < n; ++i) {
            if (hasDiv && i == pinCount) cur += divW;
            centers[i] = cur + baseIcon * 0.5f;
            cur += baseIcon + gap;
        }
    }

    void RenderDock(GlassSurface& s, float ox, float oy) {
        auto th = T();
        float W = static_cast<float>(s.w), H = static_cast<float>(s.h);
        float dockX, dockY, dockW, dockH;
        std::vector<float> centers;
        ComputeDockLayout(W, H, dockX, dockY, dockW, dockH, centers);
        int n = static_cast<int>(dock.size());
        int pinCount = static_cast<int>(pinnedDock.size());
        bool hasDiv = n > pinCount;
        float baseIcon = 48.f * dpr;

        gfx.BeginGlassPass(s);
        gfx.DrawGlassRect(s, dockX, dockY, dockW, dockH, 22.f, ox, oy, dpr, P(), 0.99f,
                          darkMode ? 0.08f : 0.14f, 8.f, 0, 0, 0, th.dockKit, 0.72f, 0.28f, 6.0f);

        // Hover tooltip pill using shader/glass.hlsl speech bubble (shape = 3.0)!
        float tipX = 0, tipY = 0, tipW = 0, tipH = 26.f * dpr;
        if (dockHover >= 0 && dockHover < n) {
            const auto& hi = dock[dockHover];
            float cx = centers[dockHover];
            float sz = baseIcon * hi.scale;
            float iy = dockY + dockH - 12.f * dpr - sz - hi.bounce * dpr;
            tipW = std::max(64.f * dpr, gfx.MeasureTextWidth(hi.label, gfx.fSmall, 180.f * dpr) + 24.f * dpr);
            tipX = std::clamp(cx - tipW * 0.5f, 8.f * dpr, W - tipW - 8.f * dpr);
            tipY = std::max(4.f * dpr, iy - tipH - 14.f * dpr);
            float tailOff = (cx - (tipX + tipW * 0.5f)) / dpr;
            gfx.DrawGlassRect(s, tipX, tipY, tipW, tipH, 12.f, ox, oy, dpr, P(), 0.99f,
                              darkMode ? 0.12f : 0.22f, 10.f, 0, 0, 0, th.bubbleKit, 0.78f,
                              0.22f, 3.0f, 3.0f, tailOff, 6.0f, 1.0f);
        }
        gfx.EndGlassPass();

        auto* dc = s.d2dCtx;
        dc->SetTarget(s.d2dTarget);
        dc->BeginDraw();
        FillSpecularTop(dc, dockX + 1.f, dockY + 1.f, dockW - 2.f, dockH * 0.45f, 22.f * dpr, darkMode ? 0.14f : 0.36f);
        StrokeRound(dc, dockX + 0.5f, dockY + 0.5f, dockW - 1.f, dockH - 1.f, 22.f * dpr, th.rim, 1.2f);

        // Divider between pinned apps and live running windows
        if (hasDiv && pinCount > 0 && pinCount < n) {
            float divX = (centers[pinCount - 1] + centers[pinCount]) * 0.5f;
            FillRound(dc, divX - 0.75f * dpr, dockY + 14.f * dpr, 1.5f * dpr, dockH - 28.f * dpr, 1.f, th.divider);
        }

        for (int i = 0; i < n; ++i) {
            const auto& it = dock[i];
            float cx = centers[i];
            float sz = baseIcon * it.scale;
            float ix = cx - sz * 0.5f;
            float iy = dockY + dockH - 13.f * dpr - sz - it.bounce * dpr;

            DrawDockIconOrBadge(dc, it, ix, iy, sz);

            // Active / focused indicator pill dot
            if (it.isActive || it.isFocused || i == dockHover) {
                float dotW = it.isFocused ? 14.f * dpr : 5.f * dpr;
                float dotH = 4.5f * dpr;
                D2D1_COLOR_F dcCol = it.isFocused
                    ? D2D1::ColorF(0.32f, 0.76f, 1.0f, 1.0f)
                    : (darkMode ? D2D1::ColorF(1, 1, 1, i == dockHover ? 0.96f : 0.72f)
                                : D2D1::ColorF(0.08f, 0.18f, 0.36f, i == dockHover ? 0.96f : 0.65f));
                FillRound(dc, cx - dotW * 0.5f, dockY + dockH - 7.5f * dpr, dotW, dotH, 2.25f * dpr, dcCol);
            }
        }

        if (dockHover >= 0 && dockHover < n) {
            StrokeRound(dc, tipX + 0.5f, tipY + 0.5f, tipW - 1.f, tipH - 1.f, 12.f * dpr, th.rim, 1.0f);
            DrawTxtCentered(dc, dock[dockHover].label, gfx.fSmall, tipX, tipY, tipW, tipH, th.textPrimary);
        }

        dc->EndDraw();
        dc->SetTarget(nullptr);
        s.swap->Present(0, 0);
    }

    // ---------- 3. Render 4 Individual Liquid-Glass Desktop Widgets ----------
    void DrawWidgetShell(GlassSurface& s, float ox, float oy, float pad, float cw, float ch, float hoverGlow) {
        auto th = T();
        gfx.BeginGlassPass(s);
        gfx.DrawGlassRect(s, pad, pad, cw, ch, 22.f, ox, oy, dpr, P(), 0.98f,
                          darkMode ? 0.22f : 0.20f, 14.f, hoverGlow * 0.18f, 0, 0,
                          th.panelKit, th.panelStrength, 0.26f, 5.0f);
        gfx.EndGlassPass();
    }

    void DrawClockWidgetContent(ID2D1DeviceContext* dc, float x, float y, float w, float h, const SYSTEMTIME& st) {
        auto th = T();
        FillSpecularTop(dc, x + 1, y + 1, w - 2, h * 0.45f, 22.f * dpr, darkMode ? 0.16f : 0.42f);
        StrokeRound(dc, x + 0.5f, y + 0.5f, w - 1, h - 1, 22.f * dpr, th.rim, 1.1f);
        const wchar_t* days[] = { L"Sunday",L"Monday",L"Tuesday",L"Wednesday",L"Thursday",L"Friday",L"Saturday" };
        const wchar_t* mons[] = { L"",L"January",L"February",L"March",L"April",L"May",L"June",L"July",L"August",L"September",L"October",L"November",L"December" };
        wchar_t hm[16]{}, dt[64]{};
        swprintf_s(hm, L"%02d:%02d", st.wHour, st.wMinute);
        swprintf_s(dt, L"%s, %s %d", days[st.wDayOfWeek], mons[st.wMonth], st.wDay);
        DrawTxt(dc, hm, gfx.fClock, x, y + 12 * dpr, w, 58 * dpr, th.textPrimary);
        DrawTxt(dc, dt, gfx.fDate,  x, y + 72 * dpr, w, 26 * dpr, th.textSecondary);
    }

    void DrawStatusWidgetContent(ID2D1DeviceContext* dc, float x, float y, float w, float h) {
        auto th = T();
        FillSpecularTop(dc, x + 1, y + 1, w - 2, h * 0.45f, 22.f * dpr, darkMode ? 0.16f : 0.42f);
        StrokeRound(dc, x + 0.5f, y + 0.5f, w - 1, h - 1, 22.f * dpr, th.rim, 1.1f);
        DrawTxt(dc, L"SYSTEM STATUS", gfx.fMicro, x + 16 * dpr, y + 12 * dpr, w - 32 * dpr, 16 * dpr,
                darkMode ? D2D1::ColorF(0.64f, 0.86f, 1.0f, 0.90f) : D2D1::ColorF(0.08f, 0.34f, 0.72f, 0.90f));
        auto bar = [&](const wchar_t* label, int pct, float by, D2D1_COLOR_F c0, D2D1_COLOR_F c1) {
            wchar_t t[32]{}; swprintf_s(t, L"%s  %d%%", label, pct);
            DrawTxt(dc, t, gfx.fSmall, x + 16 * dpr, by, 84 * dpr, 16 * dpr, th.textPrimary);
            float bx = x + 94 * dpr, bw = w - 112 * dpr, bh = 7 * dpr;
            FillRound(dc, bx, by + 5 * dpr, bw, bh, 3.5f * dpr, th.trackBg);
            FillGradientBar(dc, bx, by + 5 * dpr, std::max(7 * dpr, bw * (std::clamp(pct, 0, 100) / 100.f)), bh, 3.5f * dpr, c0, c1);
        };
        bar(L"CPU", stats.cpuPct, y + 36 * dpr, D2D1::ColorF(0.24f, 0.76f, 1.00f, 0.96f), D2D1::ColorF(0.10f, 0.48f, 0.98f, 0.96f));
        bar(L"RAM", stats.ramPct, y + 60 * dpr, D2D1::ColorF(0.28f, 0.90f, 0.74f, 0.96f), D2D1::ColorF(0.12f, 0.74f, 0.56f, 0.96f));
        if (stats.batteryPct >= 0) {
            bar(L"BAT", stats.batteryPct, y + 84 * dpr, D2D1::ColorF(0.66f, 0.94f, 0.46f, 0.96f), D2D1::ColorF(0.22f, 0.80f, 0.42f, 0.96f));
        } else {
            ULONGLONG mins = GetTickCount64() / 60000ULL;
            wchar_t up[48]{};
            swprintf_s(up, L"UP  %lluh %llum", mins / 60ULL, mins % 60ULL);
            DrawTxt(dc, up, gfx.fSmall, x + 16 * dpr, y + 83 * dpr, w * 0.58f, 16 * dpr, th.textPrimary);
            DrawTxt(dc, L"AC Power", gfx.fMicro, x + w - 82 * dpr, y + 83 * dpr, 66 * dpr, 16 * dpr, th.textMuted);
        }
    }

    void DrawCalendarWidgetContent(ID2D1DeviceContext* dc, float x, float y, float w, float h, const SYSTEMTIME& st) {
        auto th = T();
        FillSpecularTop(dc, x + 1, y + 1, w - 2, h * 0.35f, 22.f * dpr, darkMode ? 0.16f : 0.42f);
        StrokeRound(dc, x + 0.5f, y + 0.5f, w - 1, h - 1, 22.f * dpr, th.rim, 1.1f);
        const wchar_t* mons[] = { L"",L"JANUARY",L"FEBRUARY",L"MARCH",L"APRIL",L"MAY",L"JUNE",
                                  L"JULY",L"AUGUST",L"SEPTEMBER",L"OCTOBER",L"NOVEMBER",L"DECEMBER" };
        wchar_t hdr[48]{};
        swprintf_s(hdr, L"%s %d", mons[st.wMonth], st.wYear);
        DrawTxt(dc, hdr, gfx.fMicro, x + 16 * dpr, y + 12 * dpr, w - 32 * dpr, 16 * dpr,
                darkMode ? D2D1::ColorF(0.60f, 0.86f, 1.0f, 0.95f) : D2D1::ColorF(0.06f, 0.38f, 0.84f, 0.95f));

        const wchar_t* dow[7] = { L"S",L"M",L"T",L"W",L"T",L"F",L"S" };
        float cellW = (w - 24.f * dpr) / 7.f;
        for (int c = 0; c < 7; ++c) {
            DrawTxtCentered(dc, dow[c], gfx.fMicro, x + 12 * dpr + c * cellW, y + 32 * dpr, cellW, 16 * dpr, th.textMuted);
        }
        int dim = DaysInMonth(st.wYear, st.wMonth);
        int startDow = DayOfWeekForDate(st.wYear, st.wMonth, 1);
        int day = 1;
        for (int r = 0; r < 6 && day <= dim; ++r) {
            for (int c = 0; c < 7 && day <= dim; ++c) {
                if (r == 0 && c < startDow) continue;
                float cx = x + 12 * dpr + c * cellW;
                float cy = y + 50 * dpr + r * 17.f * dpr;
                if (day == st.wDay) {
                    FillGradientBar(dc, cx + 2 * dpr, cy, cellW - 4 * dpr, 16 * dpr, 8 * dpr,
                                    D2D1::ColorF(0.14f, 0.58f, 1.00f, 0.96f), D2D1::ColorF(0.04f, 0.38f, 0.92f, 0.96f));
                }
                DrawTxtCentered(dc, std::to_wstring(day), gfx.fSmall, cx, cy, cellW, 16 * dpr,
                                day == st.wDay ? D2D1::ColorF(1, 1, 1, 1) : th.textPrimary);
                day++;
            }
        }
    }

    void DrawWeatherWidgetContent(ID2D1DeviceContext* dc, float x, float y, float w, float h,
                                  const std::wstring& temp, const std::wstring& cond, const std::wstring& glyph, bool ok) {
        auto th = T();
        FillSpecularTop(dc, x + 1, y + 1, w - 2, h * 0.45f, 22.f * dpr, darkMode ? 0.16f : 0.42f);
        StrokeRound(dc, x + 0.5f, y + 0.5f, w - 1, h - 1, 22.f * dpr, th.rim, 1.1f);
        DrawTxt(dc, L"WEATHER", gfx.fMicro, x + 16 * dpr, y + 10 * dpr, 100 * dpr, 16 * dpr,
                darkMode ? D2D1::ColorF(0.64f, 0.86f, 1.0f, 0.88f) : D2D1::ColorF(0.08f, 0.34f, 0.72f, 0.90f));
        DrawTxt(dc, ok ? L"Live" : L"Click to refresh", gfx.fMicro, x + w - 98 * dpr, y + 10 * dpr, 82 * dpr, 16 * dpr, th.textMuted);
        DrawTxt(dc, glyph, gfx.fIconLg, x + 16 * dpr, y + 28 * dpr, 44 * dpr, 44 * dpr,
                ok ? (darkMode ? D2D1::ColorF(1.0f, 0.84f, 0.36f, 0.96f) : D2D1::ColorF(0.90f, 0.54f, 0.04f, 0.98f)) : th.textSecondary);
        DrawTxt(dc, temp, gfx.fTemp, x + 68 * dpr, y + 24 * dpr, w - 84 * dpr, 36 * dpr, th.textPrimary);
        DrawTxt(dc, cond, gfx.fSmall, x + 70 * dpr, y + 58 * dpr, w - 86 * dpr, 18 * dpr, th.textSecondary);
    }

    void RenderWidgetWin(WidgetWin& ww, int kind) {
        if (!ww.surf.hwnd || !ww.visible) return;
        float pad = 10.f * dpr;
        float cw = static_cast<float>(ww.surf.w) - pad * 2.f;
        float ch = static_cast<float>(ww.surf.h) - pad * 2.f;
        DrawWidgetShell(ww.surf, ww.animX.val - monX, ww.animY.val - monY, pad, cw, ch, ww.hoverAnim);

        auto* dc = ww.surf.d2dCtx;
        dc->SetTarget(ww.surf.d2dTarget);
        dc->BeginDraw();
        SYSTEMTIME st{}; GetLocalTime(&st);
        if (kind == 0) DrawClockWidgetContent(dc, pad, pad, cw, ch, st);
        else if (kind == 1) DrawStatusWidgetContent(dc, pad, pad, cw, ch);
        else if (kind == 2) DrawCalendarWidgetContent(dc, pad, pad, cw, ch, st);
        else {
            std::wstring tmp, cond, gl; bool ok = false;
            weather.Snapshot(tmp, cond, gl, ok);
            DrawWeatherWidgetContent(dc, pad, pad, cw, ch, tmp, cond, gl, ok);
        }
        dc->EndDraw();
        dc->SetTarget(nullptr);
        ww.surf.swap->Present(0, 0);
    }

    // ---------- 4. Render Quick Panel (Separate Liquid-Glass Drop Tiles!) ----------
    struct PanelGeom {
        float pad, gap, innerX, innerW;
        float tileW, tileH, tileY0;
        float mediaY, mediaH;
        float brightY, volY, sliderH;
        float actY, actW, actH;
    };

    PanelGeom ComputePanelGeom(float W) const {
        PanelGeom g{};
        g.pad = 12.f * dpr;
        g.gap = 9.f * dpr;
        g.innerX = g.pad + 12.f * dpr;
        g.innerW = W - (g.pad + 12.f * dpr) * 2.f;
        g.tileW = (g.innerW - g.gap) * 0.5f;
        g.tileH = 54.f * dpr;
        g.tileY0 = g.pad + 40.f * dpr;
        g.mediaY = g.tileY0 + 3 * (g.tileH + g.gap) + 2.f * dpr;
        g.mediaH = 58.f * dpr;
        g.sliderH = 52.f * dpr;
        g.brightY = g.mediaY + g.mediaH + g.gap;
        g.volY = g.brightY + g.sliderH + g.gap;
        g.actY = g.volY + g.sliderH + g.gap;
        g.actW = (g.innerW - g.gap * 2.f) / 3.f;
        g.actH = 34.f * dpr;
        return g;
    }

    void RenderQuickPanelGlass(GlassSurface& s, float qx, float qy, float qw, float qh, float ox, float oy,
                               float opacity, const PanelGeom& pg) {
        auto th = T();
        // Outer liquid-glass container
        gfx.DrawGlassRect(s, qx, qy, qw, qh, 24.f, ox, oy, dpr, P(), opacity,
                          darkMode ? 0.22f : 0.18f, 18.f, 0, 0, 0,
                          th.panelKit, th.panelStrength, 0.30f, 8.0f);

        // 6 separate liquid-glass drop tiles!
        bool actives[6] = { wifiOnline, darkMode, quietMode, hideTaskbar, showWidgets, true };
        const float blueTint[3]   = { 0.08f, 0.48f, 1.00f };
        const float purpleTint[3] = { 0.52f, 0.32f, 0.98f };
        const float tealTint[3]   = { 0.06f, 0.72f, 0.68f };
        const float cyanTint[3]   = { 0.14f, 0.58f, 0.96f };
        const float* tints[6]     = { blueTint, blueTint, purpleTint, tealTint, blueTint, cyanTint };

        for (int i = 0; i < 6; ++i) {
            int col = i % 2, row = i / 2;
            float tx = qx + (pg.innerX - pg.pad) + col * (pg.tileW + pg.gap);
            float ty = qy + (pg.tileY0 - pg.pad) + row * (pg.tileH + pg.gap);
            bool on = actives[i];
            float hover = panelTileHover[i];
            // Active tiles use pure colored liquid-glass tint (kit 0.0) in Light Mode so kit 6.0's white fill never washes out white text.
            float tileKit = on ? (darkMode ? th.tileKit : 0.0f) : th.tileKit;
            float tileTint = on ? (darkMode ? 0.44f : 0.62f) : (darkMode ? 0.12f : 0.18f);
            float tileKitStr = on ? (darkMode ? 0.36f : 0.0f) : th.tileStrength;
            gfx.DrawGlassRect(s, tx, ty, pg.tileW, pg.tileH, 15.f, ox, oy, dpr, P(), opacity,
                              tileTint,
                              on ? 10.f : 12.f,
                              hover * 0.26f, 0, 0,
                              tileKit, tileKitStr,
                              0.20f, 3.0f, 0, 0, 0, 1.0f, on ? tints[i] : nullptr);
        }

        // Now Playing drop glass card
        float ix = qx + (pg.innerX - pg.pad);
        gfx.DrawGlassRect(s, ix, qy + (pg.mediaY - pg.pad), pg.innerW, pg.mediaH, 15.f, ox, oy, dpr, P(), opacity,
                          darkMode ? 0.12f : 0.20f, 12.f, 0, 0, 0, th.tileKit, 0.44f, 0.18f, 3.0f);
        // Brightness drop glass card
        gfx.DrawGlassRect(s, ix, qy + (pg.brightY - pg.pad), pg.innerW, pg.sliderH, 15.f, ox, oy, dpr, P(), opacity,
                          darkMode ? 0.12f : 0.20f, 12.f, 0, 0, 0, th.tileKit, 0.44f, 0.18f, 3.0f);
        // Volume drop glass card
        gfx.DrawGlassRect(s, ix, qy + (pg.volY - pg.pad), pg.innerW, pg.sliderH, 15.f, ox, oy, dpr, P(), opacity,
                          darkMode ? 0.12f : 0.20f, 12.f, 0, 0, 0, th.tileKit, 0.44f, 0.18f, 3.0f);
    }

    void RenderQuickPanelContent(ID2D1DeviceContext* dc, float qx, float qy, float qw, float qh, const PanelGeom& pg) {
        auto th = T();
        FillSpecularTop(dc, qx + 1, qy + 1, qw - 2, qh * 0.25f, 24.f * dpr, darkMode ? 0.16f : 0.42f);
        StrokeRound(dc, qx + 0.5f, qy + 0.5f, qw - 1, qh - 1, 24.f * dpr, th.rimStrong, 1.1f);

        DrawTxt(dc, L"Quick Panel", gfx.fTitle, qx + 18 * dpr, qy + 10 * dpr, 160 * dpr, 24 * dpr, th.textPrimary);
        DrawTxt(dc, L"v4.0", gfx.fMicro, qx + qw - 54 * dpr, qy + 13 * dpr, 38 * dpr, 18 * dpr, th.textMuted);

        const wchar_t* titles[6] = { L"Wi-Fi", L"Dark Mode", L"Quiet Mode", L"Taskbar", L"Widgets", L"Glass Style" };
        const wchar_t* glyphs[6] = { wifiOnline ? L"\uE701" : L"\uE871", L"\uE793", L"\uE708", L"\uE740", L"\uE74C", L"\uE790" };
        const wchar_t* subs[6] = {
            wifiOnline ? L"Connected" : L"Offline",
            darkMode ? L"On" : L"Off",
            quietMode ? L"Active" : L"Off",
            hideTaskbar ? L"Hidden" : L"Visible",
            showWidgets ? L"Shown" : L"Hidden",
            P().name
        };
        bool actives[6] = { wifiOnline, darkMode, quietMode, hideTaskbar, showWidgets, true };
        D2D1_COLOR_F badgeCols[6] = {
            D2D1::ColorF(0.14f, 0.58f, 1.00f, 0.94f),
            D2D1::ColorF(0.24f, 0.52f, 1.00f, 0.94f),
            D2D1::ColorF(0.62f, 0.40f, 1.00f, 0.94f),
            D2D1::ColorF(0.10f, 0.80f, 0.72f, 0.94f),
            D2D1::ColorF(0.18f, 0.64f, 1.00f, 0.94f),
            D2D1::ColorF(0.28f, 0.72f, 1.00f, 0.94f),
        };

        float ix = qx + (pg.innerX - pg.pad);
        for (int i = 0; i < 6; ++i) {
            int col = i % 2, row = i / 2;
            float tx = ix + col * (pg.tileW + pg.gap);
            float ty = qy + (pg.tileY0 - pg.pad) + row * (pg.tileH + pg.gap);
            bool on = actives[i];
            float hv = panelTileHover[i];
            FillSpecularTop(dc, tx + 1, ty + 1, pg.tileW - 2, pg.tileH * 0.55f, 15.f * dpr, on ? 0.28f : 0.16f);
            StrokeRound(dc, tx + 0.5f, ty + 0.5f, pg.tileW - 1, pg.tileH - 1, 15.f * dpr,
                        D2D1::ColorF(1, 1, 1, (on ? 0.36f : 0.20f) + hv * 0.24f), 1.0f);

            // Circular icon orb
            float orb = 30.f * dpr;
            D2D1_COLOR_F oc = on ? badgeCols[i] : D2D1::ColorF(1, 1, 1, darkMode ? 0.16f : 0.36f);
            FillRound(dc, tx + 10 * dpr, ty + (pg.tileH - orb) * 0.5f, orb, orb, orb * 0.5f, oc);
            DrawTxtCentered(dc, glyphs[i], gfx.fIconSm, tx + 10 * dpr, ty + (pg.tileH - orb) * 0.5f, orb, orb,
                            on ? D2D1::ColorF(1, 1, 1, 1) : th.textPrimary);

            DrawTxt(dc, titles[i], gfx.fMenuBold, tx + 46 * dpr, ty + 10 * dpr, pg.tileW - 52 * dpr, 18 * dpr,
                    on ? D2D1::ColorF(1, 1, 1, 0.98f) : th.textPrimary);
            DrawTxt(dc, subs[i], gfx.fSmall, tx + 46 * dpr, ty + 28 * dpr, pg.tileW - 52 * dpr, 16 * dpr,
                    on ? D2D1::ColorF(0.92f, 0.96f, 1.0f, 0.86f) : th.textSecondary);
        }

        // Now Playing glass card content
        float my = qy + (pg.mediaY - pg.pad);
        FillSpecularTop(dc, ix + 1, my + 1, pg.innerW - 2, pg.mediaH * 0.5f, 15.f * dpr, darkMode ? 0.18f : 0.40f);
        StrokeRound(dc, ix + 0.5f, my + 0.5f, pg.innerW - 1, pg.mediaH - 1, 15.f * dpr, th.rim, 1.0f);
        FillGradientBar(dc, ix + 10 * dpr, my + 12 * dpr, 34 * dpr, 34 * dpr, 10 * dpr,
                        D2D1::ColorF(0.98f, 0.36f, 0.52f, 0.94f), D2D1::ColorF(0.66f, 0.24f, 0.92f, 0.94f));
        DrawTxtCentered(dc, L"\uEC4F", gfx.fIcon, ix + 10 * dpr, my + 12 * dpr, 34 * dpr, 34 * dpr, D2D1::ColorF(1, 1, 1, 1));
        DrawTxt(dc, media.title, gfx.fMenuBold, ix + 52 * dpr, my + 11 * dpr, pg.innerW - 150 * dpr, 18 * dpr, th.textPrimary);
        DrawTxt(dc, media.source, gfx.fMicro, ix + 52 * dpr, my + 30 * dpr, pg.innerW - 150 * dpr, 16 * dpr, th.textSecondary);
        const wchar_t* mg[3] = { L"\uE892", L"\uE768", L"\uE893" };
        for (int i = 0; i < 3; ++i) {
            float bx = ix + pg.innerW - 94 * dpr + i * 28 * dpr;
            float by = my + 15 * dpr;
            if (panelMediaHover[i] > 0.01f) {
                D2D1_COLOR_F hc = th.hoverPill; hc.a *= (1.4f * panelMediaHover[i]);
                FillRound(dc, bx, by, 26 * dpr, 26 * dpr, 13 * dpr, hc);
            }
            DrawTxtCentered(dc, mg[i], gfx.fIconSm, bx, by, 26 * dpr, 26 * dpr, th.textPrimary);
        }

        // Slider helper (Brightness + Sound)
        auto drawSliderCard = [&](float sy, const wchar_t* glyph, const wchar_t* label, const wchar_t* badge, float val, bool dimFill) {
            FillSpecularTop(dc, ix + 1, sy + 1, pg.innerW - 2, pg.sliderH * 0.5f, 15.f * dpr, darkMode ? 0.16f : 0.36f);
            StrokeRound(dc, ix + 0.5f, sy + 0.5f, pg.innerW - 1, pg.sliderH - 1, 15.f * dpr, th.rim, 1.0f);
            DrawTxt(dc, glyph, gfx.fIconSm, ix + 10 * dpr, sy + 7 * dpr, 22 * dpr, 18 * dpr, th.textPrimary);
            DrawTxt(dc, label, gfx.fSmall, ix + 34 * dpr, sy + 7 * dpr, 160 * dpr, 18 * dpr, th.textPrimary);
            DrawTxt(dc, badge, gfx.fMicro, ix + pg.innerW - 76 * dpr, sy + 7 * dpr, 64 * dpr, 18 * dpr, th.textMuted);
            float sx = ix + 12 * dpr, trY = sy + 31 * dpr, sw = pg.innerW - 24 * dpr, sh = 12 * dpr;
            FillRound(dc, sx, trY, sw, sh, 6 * dpr, th.trackBg);
            float fw = std::max(12 * dpr, sw * std::clamp(val, 0.f, 1.f));
            D2D1_COLOR_F fc = dimFill ? D2D1::ColorF(0.60f, 0.68f, 0.78f, 0.55f) : th.trackFill;
            FillRound(dc, sx, trY, fw, sh, 6 * dpr, fc);
            // Crisp knob dot with subtle outer rim so it stays clearly visible on both white & blue fills
            float kx = sx + fw - 11.5f * dpr, ky = trY + 0.5f * dpr, ks = 11 * dpr;
            FillRound(dc, kx - 0.5f * dpr, ky - 0.5f * dpr, ks + 1 * dpr, ks + 1 * dpr, (ks + 1 * dpr) * 0.5f,
                      D2D1::ColorF(0.08f, 0.14f, 0.24f, dimFill ? 0.18f : 0.32f));
            FillRound(dc, kx, ky, ks, ks, ks * 0.5f, D2D1::ColorF(1, 1, 1, 0.98f));
        };

        wchar_t bt[40]{}, vt[40]{};
        swprintf_s(bt, L"Brightness  %d%%", static_cast<int>(std::lround(brightness * 100)));
        swprintf_s(vt, muted ? L"Sound (Muted)" : L"Sound  %d%%", static_cast<int>(std::lround(vol * 100)));
        drawSliderCard(qy + (pg.brightY - pg.pad), L"\uE706", bt, bright.hardwareSupported ? L"DDC/CI" : L"Display", brightness, false);
        drawSliderCard(qy + (pg.volY - pg.pad), muted ? L"\uE74F" : L"\uE767", vt, L"Mute", vol, muted);

        // Bottom 3 action pills
        float ay = qy + (pg.actY - pg.pad);
        const wchar_t* acts[3] = { L"Settings", L"Task Mgr", L"Quit" };
        for (int i = 0; i < 3; ++i) {
            float ax = ix + i * (pg.actW + pg.gap);
            float hv = panelActionHover[i];
            D2D1_COLOR_F abg = (i == 2)
                ? D2D1::ColorF(0.88f, 0.24f, 0.26f, 0.72f + hv * 0.20f)
                : D2D1::ColorF(darkMode ? 1.f : 0.08f, darkMode ? 1.f : 0.14f, darkMode ? 1.f : 0.24f, (darkMode ? 0.14f : 0.12f) + hv * 0.14f);
            FillRound(dc, ax, ay, pg.actW, pg.actH, 11.f * dpr, abg);
            StrokeRound(dc, ax + 0.5f, ay + 0.5f, pg.actW - 1, pg.actH - 1, 11.f * dpr, th.rim, 1.0f);
            DrawTxtCentered(dc, acts[i], gfx.fSmall, ax, ay, pg.actW, pg.actH, i == 2 ? D2D1::ColorF(1, 1, 1, 0.98f) : th.textPrimary);
        }
    }

    void RenderQuickPanel(GlassSurface& s, float ox, float oy, float anim) {
        float W = static_cast<float>(s.w), H = static_cast<float>(s.h);
        auto pg = ComputePanelGeom(W);
        float a = std::clamp(anim, 0.0f, 1.0f);
        float ySlide = (1.0f - anim) * -18.0f * dpr;
        float qx = pg.pad, qy = pg.pad + ySlide, qw = W - pg.pad * 2, qh = H - pg.pad * 2 - 12.f * dpr;

        gfx.BeginGlassPass(s);
        RenderQuickPanelGlass(s, qx, qy, qw, qh, ox, oy, a, pg);
        gfx.EndGlassPass();

        auto* dc = s.d2dCtx;
        dc->SetTarget(s.d2dTarget);
        dc->BeginDraw();
        dc->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE, D2D1::IdentityMatrix(), a), nullptr);
        RenderQuickPanelContent(dc, qx, qy, qw, qh, pg);
        dc->PopLayer();
        dc->EndDraw();
        dc->SetTarget(nullptr);
        s.swap->Present(0, 0);
    }

    // ---------- 5. Render Quick Search (Spotlight with Caret, Filters, Icons & Hover) ----------
    struct SearchGeom { float pad, filterY, filterH, rowY0, rowH; };
    SearchGeom ComputeSearchGeom() const {
        return { 12.f * dpr, 74.f * dpr, 26.f * dpr, 110.f * dpr, 40.f * dpr };
    }

    void RenderSearchContent(ID2D1DeviceContext* dc, float sx, float sy, float sw, float sh,
                             bool showCaret, const SearchGeom& sg) {
        auto th = T();
        FillSpecularTop(dc, sx + 1, sy + 1, sw - 2, sh * 0.25f, 24.f * dpr, darkMode ? 0.18f : 0.44f);
        StrokeRound(dc, sx + 0.5f, sy + 0.5f, sw - 1, sh - 1, 24.f * dpr, th.rimStrong, 1.2f);

        // Input row
        DrawTxt(dc, L"\uE721", gfx.fIcon, sx + 16 * dpr, sy + 13 * dpr, 30 * dpr, 36 * dpr, th.textSecondary);
        float textX = sx + 52 * dpr;
        std::wstring disp = query.empty() ? L"Search apps, actions, or type math (e.g. 15% of 80)..." : query;
        D2D1_COLOR_F qcol = query.empty() ? th.textMuted : th.textPrimary;
        DrawTxt(dc, disp, gfx.fSearch, textX, sy + 11 * dpr, sw - 76 * dpr, 40 * dpr, qcol);

        // Visible blinking text caret measured via DirectWrite!
        if (showCaret) {
            float caretX = textX + (query.empty() ? 0.0f : gfx.MeasureTextWidth(query, gfx.fSearch, sw - 90 * dpr)) + 1.5f * dpr;
            caretX = std::min(caretX, sx + sw - 24 * dpr);
            FillRound(dc, caretX, sy + 18 * dpr, 2.0f * dpr, 26.f * dpr, 1.0f, D2D1::ColorF(0.24f, 0.72f, 1.00f, 0.96f));
        }

        FillRound(dc, sx + 16 * dpr, sy + 56 * dpr, sw - 32 * dpr, 1.f, 0.5f, th.divider);

        // Filter pills: All / Apps / Actions
        const wchar_t* flabels[3] = { L"All", L"Apps", L"Actions" };
        float fx = sx + 16 * dpr, fy = sy + (sg.filterY - sg.pad);
        for (int i = 0; i < 3; ++i) {
            float fw = (i == 0 ? 48.f : (i == 1 ? 58.f : 72.f)) * dpr;
            bool active = static_cast<int>(searchFilter) == i;
            bool hover = (searchFilterHover == i);
            D2D1_COLOR_F pbg = active
                ? D2D1::ColorF(0.08f, 0.48f, 1.00f, 0.88f)
                : (hover ? th.hoverPill : D2D1::ColorF(darkMode ? 1.f : 0.06f, darkMode ? 1.f : 0.12f, darkMode ? 1.f : 0.24f, 0.08f));
            FillRound(dc, fx, fy, fw, sg.filterH, sg.filterH * 0.5f, pbg);
            StrokeRound(dc, fx + 0.5f, fy + 0.5f, fw - 1, sg.filterH - 1, sg.filterH * 0.5f,
                        active ? D2D1::ColorF(1, 1, 1, 0.42f) : th.rim, 1.0f);
            DrawTxtCentered(dc, flabels[i], gfx.fSmall, fx, fy, fw, sg.filterH,
                            active ? D2D1::ColorF(1, 1, 1, 1) : th.textSecondary);
            fx += fw + 8.f * dpr;
        }
        DrawTxt(dc, L"Tab to filter", gfx.fMicro, sx + sw - 96 * dpr, fy, 80 * dpr, sg.filterH, th.textMuted);

        // Results
        float ry = sy + (sg.rowY0 - sg.pad);
        if (!mathResult.empty()) {
            FillGradientBar(dc, sx + 14 * dpr, ry, sw - 28 * dpr, 46 * dpr, 13.f * dpr,
                            D2D1::ColorF(0.08f, 0.52f, 1.00f, 0.86f), D2D1::ColorF(0.10f, 0.34f, 0.90f, 0.86f));
            FillSpecularTop(dc, sx + 15 * dpr, ry + 1 * dpr, sw - 30 * dpr, 24 * dpr, 13.f * dpr, 0.24f);
            StrokeRound(dc, sx + 14.5f * dpr, ry + 0.5f, sw - 29 * dpr, 45 * dpr, 13.f * dpr, D2D1::ColorF(1, 1, 1, 0.36f), 1.0f);
            FillRound(dc, sx + 22 * dpr, ry + 9 * dpr, 28 * dpr, 28 * dpr, 8 * dpr, D2D1::ColorF(1, 1, 1, 0.20f));
            DrawTxtCentered(dc, L"=", gfx.fTitle, sx + 22 * dpr, ry + 9 * dpr, 28 * dpr, 28 * dpr, D2D1::ColorF(1, 1, 1, 1));
            DrawTxt(dc, mathResult, gfx.fSearch, sx + 60 * dpr, ry + 2 * dpr, sw - 190 * dpr, 42 * dpr, D2D1::ColorF(1, 1, 1, 1));
            DrawTxt(dc, L"Copy result", gfx.fMicro, sx + sw - 110 * dpr, ry + 2 * dpr, 86 * dpr, 42 * dpr, D2D1::ColorF(0.88f, 0.95f, 1.0f, 0.86f));
            ry += 52 * dpr;
        }

        int rowIdx = 0;
        for (const auto* e : matches) {
            if (ry + sg.rowH > sy + sh - 30 * dpr) break;
            bool selected = (rowIdx == searchSel && mathResult.empty());
            bool hovered = (rowIdx == searchHover);
            if (selected || hovered) {
                D2D1_COLOR_F rbg = selected ? D2D1::ColorF(darkMode ? 1.f : 0.06f, darkMode ? 1.f : 0.14f, darkMode ? 1.f : 0.32f, 0.18f)
                                            : th.hoverPill;
                FillRound(dc, sx + 14 * dpr, ry, sw - 28 * dpr, sg.rowH - 2 * dpr, 11.f * dpr, rbg);
                if (selected) StrokeRound(dc, sx + 14.5f * dpr, ry + 0.5f, sw - 29 * dpr, sg.rowH - 3 * dpr, 11.f * dpr, th.rim, 1.0f);
            }
            // Icon or color-coded badge
            float bx = sx + 22 * dpr, by = ry + 6 * dpr, bsz = 26 * dpr;
            ID2D1Bitmap* ibmp = GetSearchEntryIcon(dc, *e);
            if (ibmp) {
                dc->DrawBitmap(ibmp, D2D1::RectF(bx, by, bx + bsz, by + bsz));
            } else {
                D2D1_COLOR_F bc = (e->kind == SearchKind::Action) ? D2D1::ColorF(0.46f, 0.30f, 0.96f, 0.90f)
                                : (e->kind == SearchKind::System) ? D2D1::ColorF(0.28f, 0.38f, 0.52f, 0.90f)
                                                                  : D2D1::ColorF(0.08f, 0.48f, 0.94f, 0.90f);
                FillRound(dc, bx, by, bsz, bsz, 7.f * dpr, bc);
                DrawTxtCentered(dc, e->glyph, gfx.fIconSm, bx, by, bsz, bsz, D2D1::ColorF(1, 1, 1, 0.98f));
            }
            DrawTxt(dc, e->name, gfx.fTitle, sx + 58 * dpr, ry, sw * 0.55f, sg.rowH - 2 * dpr, th.textPrimary);
            // Kind badge pill on right
            DrawTxt(dc, e->subtitle, gfx.fMicro, sx + sw - 134 * dpr, ry, 110 * dpr, sg.rowH - 2 * dpr, th.textMuted);
            ry += sg.rowH;
            rowIdx++;
        }

        // Bottom hint strip
        DrawTxtCentered(dc, L"\u2191\u2193 Navigate  \u00B7  Enter Launch  \u00B7  Tab Filter  \u00B7  Esc Close",
                        gfx.fMicro, sx + 14 * dpr, sy + sh - 26 * dpr, sw - 28 * dpr, 20 * dpr, th.textMuted);
    }

    void RenderSearch(GlassSurface& s, float ox, float oy, float anim) {
        auto th = T();
        auto sg = ComputeSearchGeom();
        float W = static_cast<float>(s.w), H = static_cast<float>(s.h);
        float a = std::clamp(anim, 0.0f, 1.0f);
        float ySlide = (1.0f - anim) * 16.0f * dpr;
        float sx = sg.pad, sy = sg.pad + ySlide, sw = W - sg.pad * 2, sh = H - sg.pad * 2 - 12.f * dpr;

        gfx.BeginGlassPass(s);
        gfx.DrawGlassRect(s, sx, sy, sw, sh, 24.f, ox, oy, dpr, P(), a,
                          darkMode ? 0.28f : 0.18f, 20.f, 0, 0, 0,
                          th.panelKit, th.panelStrength, 0.34f, 8.0f);
        gfx.EndGlassPass();

        auto* dc = s.d2dCtx;
        dc->SetTarget(s.d2dTarget);
        dc->BeginDraw();
        dc->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE, D2D1::IdentityMatrix(), a), nullptr);
        bool caretOn = std::fmod(caretPhase, 1.0f) < 0.54f;
        RenderSearchContent(dc, sx, sy, sw, sh, caretOn, sg);
        dc->PopLayer();
        dc->EndDraw();
        dc->SetTarget(nullptr);
        s.swap->Present(0, 0);
    }

    // ---------- Export Real Preview Composite BMP (for --preview-shot / --preview-shot-light) ----------
    bool SavePreviewBmp(const std::wstring& outPath, bool lightTheme = false) {
        UINT W = 1280, H = 720;
        dpr = 1.0f;
        darkMode = !lightTheme;
        quietMode = false;
        wifiOnline = true;
        hideTaskbar = false;
        showWidgets = true;
        presetIdx = 1; // Liquid
        gfx.EnsureDesktopTex(W, H);
        gfx.FillFallbackDesktop(0.28f);
        index = BuildSearchIndex();
        query = L"15% of 80";
        searchFilter = SearchFilter::All;
        UpdateSearchResults();
        stats.cpuPct = 21; stats.ramPct = 44; stats.batteryPct = 89;
        media = { L"Midnight Echoes", L"Spotify", true };
        vol = 0.72f; brightness = 0.84f;
        activeTitle = L"BLAST UI";
        menuHoverAnim[2] = 0.85f; // Highlight "Panel" pill
        panelTileHover[0] = 0.6f; // Subtle hover glow on Wi-Fi tile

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
        LoadPinnedIcons(tmp.d2dCtx);
        // Simulate 1 live running window entry after divider with real Calculator icon
        DockItem simLive;
        simLive.label = L"Calculator";
        simLive.target = L"#hwnd";
        simLive.isRunningEntry = true;
        simLive.isActive = true;
        simLive.isFocused = false;
        SHFILEINFOW csfi{};
        if (SHGetFileInfoW(L"C:\\Windows\\System32\\calc.exe", 0, &csfi, sizeof(csfi), SHGFI_ICON | SHGFI_LARGEICON) && csfi.hIcon) {
            simLive.bmp = gfx.IconToD2DBitmap(tmp.d2dCtx, csfi.hIcon, 64);
            DestroyIcon(csfi.hIcon);
        }
        dock = pinnedDock;
        dock[0].isActive = true;
        dock[2].isActive = true; dock[2].isFocused = true;
        dock.push_back(simLive);

        // Start from fallback desktop wallpaper
        gfx.ctx->CopySubresourceRegion(canvas, 0, 0, 0, 0, gfx.texDesktop, 0, nullptr);

        auto th = T();
        gfx.BindGlassPipeline(tmp);

        // 1. Top Menu Bar
        float mpx = 12, mpy = 6, mpw = W - 24.f, mph = 30;
        gfx.DrawGlassRect(tmp, mpx, mpy, mpw, mph, 14.f, 0, 0, 1.f, P(), 0.99f, 0.22f, 12.f, 0, 0, 0, th.menuKit, th.menuStrength, 0.24f, 3.0f);

        // 2. Four Individual Desktop Widgets (left column)
        gfx.DrawGlassRect(tmp, 26,  56, 240, 110, 22.f, 0, 0, 1.f, P(), 0.99f, 0.22f, 14.f, 0, 0, 0, th.panelKit, th.panelStrength, 0.26f, 5.0f);
        gfx.DrawGlassRect(tmp, 26, 178, 240, 110, 22.f, 0, 0, 1.f, P(), 0.99f, 0.22f, 14.f, 0, 0, 0, th.panelKit, th.panelStrength, 0.26f, 5.0f);
        gfx.DrawGlassRect(tmp, 26, 300, 240, 158, 22.f, 0, 0, 1.f, P(), 0.99f, 0.22f, 14.f, 0, 0, 0, th.panelKit, th.panelStrength, 0.26f, 5.0f);
        gfx.DrawGlassRect(tmp, 26, 470, 240,  86, 22.f, 0, 0, 1.f, P(), 0.99f, 0.22f, 14.f, 0, 0, 0, th.panelKit, th.panelStrength, 0.26f, 5.0f);

        // 3. Quick Panel with separate floating liquid-glass drop tiles (right) — exact height for 12px bottom padding
        float qpw = 316.f, qph = 468.f, qpx = W - qpw - 26.f, qpy = 56.f;
        auto pg = ComputePanelGeom(qpw + 24.f);
        RenderQuickPanelGlass(tmp, qpx, qpy, qpw, qph, 0, 0, 1.0f, pg);

        // 4. Quick Search (center)
        float srw = 540.f, srh = 308.f, srx = (W - srw) * 0.5f - 28.f, sry = 186.f;
        auto sg = ComputeSearchGeom();
        gfx.DrawGlassRect(tmp, srx, sry, srw, srh, 24.f, 0, 0, 1.f, P(), 0.99f, 0.28f, 20.f, 0, 0, 0, th.panelKit, th.panelStrength, 0.34f, 8.0f);

        // 5. Floating Glass Dock + Speech Bubble Tooltip
        float dw = dock.size() * 48.f + (dock.size() - 1) * 10.f + 16.f + 36.f;
        float dh = 68.f, dx = (W - dw) * 0.5f, dy = H - dh - 14.f;
        gfx.DrawGlassRect(tmp, dx, dy, dw, dh, 22.f, 0, 0, 1.f, P(), 0.99f, 0.08f, 8.f, 0, 0, 0, th.dockKit, 0.72f, 0.28f, 6.0f);
        float tipW = 86.f, tipH = 26.f;
        float termCx = dx + 18.f + 2 * 58.f + 24.f;
        float tipX = termCx - tipW * 0.5f, tipY = dy - tipH - 22.f;
        gfx.DrawGlassRect(tmp, tipX, tipY, tipW, tipH, 12.f, 0, 0, 1.f, P(), 0.99f, 0.12f, 10.f, 0, 0, 0, th.bubbleKit, 0.78f, 0.22f, 3.0f, 3.0f, 0.f, 6.0f, 1.0f);
        gfx.EndGlassPass();

        // Draw Direct2D crisp typography & icons on top
        auto* dc = tmp.d2dCtx;
        dc->SetTarget(tmp.d2dTarget);
        dc->BeginDraw();

        RenderMenuBarContent(tmp, dc, mpx, mpy, mpw, mph, static_cast<float>(W));

        SYSTEMTIME st{}; GetLocalTime(&st);
        DrawClockWidgetContent(dc,    26,  56, 240, 110, st);
        DrawStatusWidgetContent(dc,   26, 178, 240, 110);
        DrawCalendarWidgetContent(dc, 26, 300, 240, 158, st);
        DrawWeatherWidgetContent(dc,  26, 470, 240,  86, L"24\u00B0C", L"Clear sky", L"\uE706", true);

        RenderQuickPanelContent(dc, qpx, qpy, qpw, qph, pg);
        RenderSearchContent(dc, srx, sry, srw, srh, true, sg);

        // Dock contents
        FillSpecularTop(dc, dx + 1, dy + 1, dw - 2, dh * 0.45f, 22.f, 0.14f);
        StrokeRound(dc, dx + 0.5f, dy + 0.5f, dw - 1, dh - 1, 22.f, th.rim, 1.2f);
        int pinN = static_cast<int>(pinnedDock.size());
        float cur = dx + 18.f;
        for (int i = 0; i < static_cast<int>(dock.size()); ++i) {
            if (i == pinN) {
                FillRound(dc, cur + 3.f, dy + 14.f, 1.5f, dh - 28.f, 1.f, th.divider);
                cur += 16.f;
            }
            float sc = (i == 2) ? 1.24f : (i == 1 || i == 3 ? 1.10f : 1.0f);
            float sz = 48.f * sc;
            float cx = cur + 24.f;
            DrawDockIconOrBadge(dc, dock[i], cx - sz * 0.5f, dy + dh - 13.f - sz, sz);
            if (dock[i].isActive || dock[i].isFocused) {
                float dotW = dock[i].isFocused ? 14.f : 5.f;
                D2D1_COLOR_F dcCol = dock[i].isFocused
                    ? D2D1::ColorF(0.32f, 0.76f, 1.0f, 1.0f)
                    : (darkMode ? D2D1::ColorF(1, 1, 1, 0.80f) : D2D1::ColorF(0.08f, 0.18f, 0.36f, 0.68f));
                FillRound(dc, cx - dotW * 0.5f, dy + dh - 7.5f, dotW, 4.5f, 2.25f, dcCol);
            }
            cur += 58.f;
        }
        StrokeRound(dc, tipX + 0.5f, tipY + 0.5f, tipW - 1, tipH - 1, 12.f, th.rim, 1.0f);
        DrawTxtCentered(dc, L"Terminal", gfx.fSmall, tipX, tipY, tipW, tipH, th.textPrimary);

        dc->EndDraw();
        dc->SetTarget(nullptr);
        SafeRel(simLive.bmp);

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
        for (auto& it : pinnedDock) SafeRel(it.bmp);
        for (auto& kv : liveIconCache) SafeRel(kv.second);
        liveIconCache.clear();
        for (auto& kv : searchIconCache) SafeRel(kv.second);
        searchIconCache.clear();
        sSearch.ReleaseAll(); sPanel.ReleaseAll();
        wWeather.surf.ReleaseAll(); wCal.surf.ReleaseAll(); wStatus.surf.ReleaseAll(); wClock.surf.ReleaseAll();
        sDock.ReleaseAll(); sMenu.ReleaseAll();
        bright.Release();
        audio.Release();
        gfx.Cleanup();
        if (watchdog) { TerminateProcess(watchdog, 0); CloseHandle(watchdog); watchdog = nullptr; }
    }
};

ShellApp g;

// ---------- Window Procedures ----------
LRESULT CALLBACK MenuProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_MOUSEMOVE: {
        float x = static_cast<float>(GET_X_LPARAM(lp));
        if (!g.menuMouseIn) {
            g.menuMouseIn = true;
            TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
        }
        ShellApp::MenuSlot slots[8]{};
        g.GetMenuSlots(static_cast<float>(g.sMenu.w), slots);
        g.menuHoverIdx = -1;
        for (int i = 0; i < 8; ++i) {
            if (x >= slots[i].x && x <= slots[i].x + slots[i].w) { g.menuHoverIdx = i; break; }
        }
        return 0;
    }
    case WM_MOUSELEAVE: g.menuMouseIn = false; g.menuHoverIdx = -1; return 0;
    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wp);
        g.vol = std::clamp(g.vol + (delta > 0 ? 0.04f : -0.04f), 0.f, 1.f);
        g.audio.SetVolume(g.vol);
        return 0;
    }
    case WM_LBUTTONUP: {
        float x = static_cast<float>(GET_X_LPARAM(lp));
        ShellApp::MenuSlot slots[8]{};
        g.GetMenuSlots(static_cast<float>(g.sMenu.w), slots);
        auto ptAt = [&](float sx) { POINT p{ static_cast<LONG>(sx), static_cast<LONG>(g.sMenu.h - 2) }; ClientToScreen(hwnd, &p); return p; };
        if (x >= slots[0].x && x <= slots[0].x + slots[0].w) g.ShowAppDropdown(hwnd, ptAt(slots[0].x));
        else if (x >= slots[1].x && x <= slots[1].x + slots[1].w) g.ToggleSearch();
        else if (x >= slots[2].x && x <= slots[2].x + slots[2].w) g.TogglePanel();
        else if (x >= slots[3].x && x <= slots[3].x + slots[3].w) g.ShowWidgetsDropdown(hwnd, ptAt(slots[3].x));
        else if (x >= slots[4].x && x <= slots[4].x + slots[4].w) g.ShowHelpDropdown(hwnd, ptAt(slots[4].x));
        else if (x >= slots[5].x && x <= slots[5].x + slots[5].w) g.ToggleSearch();
        else if (x >= slots[6].x && x <= slots[6].x + slots[6].w) { g.audio.ToggleMute(); g.muted = g.audio.IsMuted(); }
        else if (x >= slots[7].x) g.TogglePanel();
        else if (g.quietMode && x >= static_cast<float>(g.sMenu.w) - 332.f * g.dpr && x < slots[5].x) { g.quietMode = false; }
        return 0;
    }
    case WM_RBUTTONUP: { POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) }; ClientToScreen(hwnd, &pt); g.ShowContextMenu(hwnd, pt); return 0; }
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case CMD_SEARCH:        g.ToggleSearch(); break;
        case CMD_PANEL:         g.TogglePanel(); break;
        case CMD_WIDGETS:       g.ToggleWidgets(); break;
        case CMD_W_CLOCK:       g.wClock.visible = !g.wClock.visible; g.ApplyWidgetVisibility(); break;
        case CMD_W_STATUS:      g.wStatus.visible = !g.wStatus.visible; g.ApplyWidgetVisibility(); break;
        case CMD_W_CAL:         g.wCal.visible = !g.wCal.visible; g.ApplyWidgetVisibility(); break;
        case CMD_W_WEATHER:     g.wWeather.visible = !g.wWeather.visible; g.ApplyWidgetVisibility(); if (g.wWeather.visible) g.weather.TriggerRefresh(); break;
        case CMD_RESET_WIDGETS: g.InitWidgetLayout(true); break;
        case CMD_TASKBAR:       g.ToggleTaskbar(); break;
        case CMD_DARK:          g.darkMode = !g.darkMode; SetSystemDarkMode(g.darkMode); break;
        case CMD_QUIET:         g.quietMode = !g.quietMode; break;
        case CMD_PRESET_0: case CMD_PRESET_1: case CMD_PRESET_2: case CMD_PRESET_3: g.presetIdx = LOWORD(wp) - CMD_PRESET_0; break;
        case CMD_SETTINGS:      g.LaunchTarget(L"ms-settings:"); break;
        case CMD_TASKMGR:       g.LaunchTarget(L"taskmgr.exe"); break;
        case CMD_SNIP:          g.LaunchTarget(L"ms-screenclip:"); break;
        case CMD_WIFI:          g.LaunchTarget(L"ms-settings:network-wifi"); break;
        case CMD_LOCK:          g.LaunchTarget(L"#lock"); break;
        case CMD_RELOAD:        g.gfx.LoadShaders(true); break;
        case CMD_SHORTCUTS:     g.ShowShortcuts(); break;
        case CMD_ABOUT:         g.ShowAbout(); break;
        case CMD_QUIT:          PostQuitMessage(0); break;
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
            auto& item = g.dock[g.dockHover];
            item.bounceV = 230.f;
            if (item.isRunningEntry && item.runningHwnd) {
                g.ActivateWindow(item.runningHwnd);
            } else if (item.runningHwnd && !item.isFocused && item.target[0] != L'#') {
                g.ActivateWindow(item.runningHwnd);
            } else {
                g.LaunchTarget(item.target);
            }
        }
        return 0;
    case WM_RBUTTONUP: { POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) }; ClientToScreen(hwnd, &pt); g.ShowContextMenu(g.sMenu.hwnd, pt); return 0; }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT CALLBACK WidgetProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    WidgetWin* ww = g.WidgetByHwnd(hwnd);
    if (!ww) return DefWindowProcW(hwnd, msg, wp, lp);
    switch (msg) {
    case WM_LBUTTONDOWN:
        ww->dragging = true;
        ww->dragOff = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        SetCapture(hwnd);
        return 0;
    case WM_MOUSEMOVE:
        if (!ww->mouseIn) {
            ww->mouseIn = true;
            TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
        }
        if (ww->dragging) {
            POINT pt{}; GetCursorPos(&pt);
            ww->x = static_cast<float>(pt.x - ww->dragOff.x);
            ww->y = static_cast<float>(pt.y - ww->dragOff.y);
            ww->animX.Snap(ww->x);
            ww->animY.Snap(ww->y);
            SetWindowPos(hwnd, nullptr, static_cast<int>(ww->x), static_cast<int>(ww->y), 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
        return 0;
    case WM_MOUSELEAVE: ww->mouseIn = false; return 0;
    case WM_LBUTTONUP:
        if (ww->dragging) {
            ww->dragging = false;
            ReleaseCapture();
            // Magnetic snap to screen edges & neighboring widgets!
            RECT bounds{ g.monX, g.monY, g.monX + g.monW, g.monY + g.monH };
            std::vector<WidgetRect> others;
            for (auto* o : g.AllWidgets()) {
                if (o == ww || !o->visible) continue;
                others.push_back({ static_cast<int>(o->x), static_cast<int>(o->y), o->w, o->h });
            }
            POINT snapped = SnapWidgetPos(static_cast<int>(ww->x), static_cast<int>(ww->y), ww->w, ww->h,
                                          bounds, g.S(46), g.S(92), others, g.S(18));
            ww->x = static_cast<float>(snapped.x);
            ww->y = static_cast<float>(snapped.y);
            if (ww == &g.wWeather && std::abs(GET_X_LPARAM(lp) - ww->dragOff.x) < 4 && std::abs(GET_Y_LPARAM(lp) - ww->dragOff.y) < 4) {
                g.weather.TriggerRefresh();
            }
        }
        return 0;
    case WM_RBUTTONUP: { POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) }; ClientToScreen(hwnd, &pt); g.ShowContextMenu(g.sMenu.hwnd, pt); return 0; }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT CALLBACK PanelProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto pg = g.ComputePanelGeom(static_cast<float>(g.sPanel.w));
    auto handleVol = [&](int mx) {
        float sx = pg.innerX + 12 * g.dpr, sw = pg.innerW - 24 * g.dpr;
        g.vol = std::clamp((mx - sx) / sw, 0.f, 1.f);
        g.audio.SetVolume(g.vol);
        if (g.muted && g.vol > 0.01f) { g.audio.ToggleMute(); g.muted = false; }
    };
    auto handleBright = [&](int mx) {
        float sx = pg.innerX + 12 * g.dpr, sw = pg.innerW - 24 * g.dpr;
        g.brightness = std::clamp((mx - sx) / sw, 0.05f, 1.f);
        g.bright.SetLevel(g.brightness);
    };
    auto hitActionPill = [&](float x, float y) -> int {
        if (y < pg.actY || y > pg.actY + pg.actH) return -1;
        for (int i = 0; i < 3; ++i) {
            float ax = pg.innerX + i * (pg.actW + pg.gap);
            if (x >= ax && x <= ax + pg.actW) return i;
        }
        return -1;
    };
    switch (msg) {
    case WM_MOUSEMOVE: {
        if (!g.showPanel) return 0;
        float x = static_cast<float>(GET_X_LPARAM(lp)), y = static_cast<float>(GET_Y_LPARAM(lp));
        if (!g.panelMouseIn) {
            g.panelMouseIn = true;
            TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
        }
        if (g.draggingVol) { handleVol(static_cast<int>(x)); return 0; }
        if (g.draggingBright) { handleBright(static_cast<int>(x)); return 0; }
        g.panelHoverTile = -1;
        g.panelHoverMedia = -1;
        g.panelHoverAction = -1;
        for (int i = 0; i < 6; ++i) {
            int col = i % 2, row = i / 2;
            float tx = pg.innerX + col * (pg.tileW + pg.gap);
            float ty = pg.tileY0 + row * (pg.tileH + pg.gap);
            if (x >= tx && x <= tx + pg.tileW && y >= ty && y <= ty + pg.tileH) { g.panelHoverTile = i; break; }
        }
        if (y >= pg.mediaY && y <= pg.mediaY + pg.mediaH) {
            for (int i = 0; i < 3; ++i) {
                float bx = pg.innerX + pg.innerW - 94 * g.dpr + i * 28 * g.dpr;
                if (x >= bx && x <= bx + 26 * g.dpr) { g.panelHoverMedia = i; break; }
            }
        }
        g.panelHoverAction = hitActionPill(x, y);
        return 0;
    }
    case WM_MOUSELEAVE: g.panelMouseIn = false; g.panelHoverTile = g.panelHoverMedia = g.panelHoverAction = -1; return 0;
    case WM_LBUTTONDOWN: {
        if (!g.showPanel) return 0;
        float x = static_cast<float>(GET_X_LPARAM(lp)), y = static_cast<float>(GET_Y_LPARAM(lp));
        if (x >= pg.innerX && x <= pg.innerX + pg.innerW) {
            if (y >= pg.brightY + 22 * g.dpr && y <= pg.brightY + pg.sliderH) {
                g.draggingBright = true; SetCapture(hwnd); handleBright(static_cast<int>(x));
            } else if (y >= pg.volY + 22 * g.dpr && y <= pg.volY + pg.sliderH) {
                g.draggingVol = true; SetCapture(hwnd); handleVol(static_cast<int>(x));
            }
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        if (g.draggingVol) { g.draggingVol = false; ReleaseCapture(); return 0; }
        if (g.draggingBright) { g.draggingBright = false; ReleaseCapture(); return 0; }
        if (!g.showPanel) return 0;
        float x = static_cast<float>(GET_X_LPARAM(lp)), y = static_cast<float>(GET_Y_LPARAM(lp));
        // Volume mute header click
        if (x >= pg.innerX && x <= pg.innerX + pg.innerW && y >= pg.volY && y <= pg.volY + 22 * g.dpr) {
            g.audio.ToggleMute(); g.muted = g.audio.IsMuted(); return 0;
        }
        // Tiles
        for (int i = 0; i < 6; ++i) {
            int col = i % 2, row = i / 2;
            float tx = pg.innerX + col * (pg.tileW + pg.gap);
            float ty = pg.tileY0 + row * (pg.tileH + pg.gap);
            if (x >= tx && x <= tx + pg.tileW && y >= ty && y <= ty + pg.tileH) {
                switch (i) {
                case 0: g.LaunchTarget(L"ms-settings:network-wifi"); break;
                case 1: g.darkMode = !g.darkMode; SetSystemDarkMode(g.darkMode); break;
                case 2: g.quietMode = !g.quietMode; break;
                case 3: g.ToggleTaskbar(); break;
                case 4: g.ToggleWidgets(); break;
                case 5: g.presetIdx = (g.presetIdx + 1) % 4; break;
                }
                return 0;
            }
        }
        // Media buttons
        if (y >= pg.mediaY && y <= pg.mediaY + pg.mediaH) {
            for (int i = 0; i < 3; ++i) {
                float bx = pg.innerX + pg.innerW - 94 * g.dpr + i * 28 * g.dpr;
                if (x >= bx && x <= bx + 26 * g.dpr) {
                    if (i == 0) SendMediaKey(VK_MEDIA_PREV_TRACK);
                    else if (i == 1) SendMediaKey(VK_MEDIA_PLAY_PAUSE);
                    else SendMediaKey(VK_MEDIA_NEXT_TRACK);
                    return 0;
                }
            }
        }
        // Actions
        int actIdx = hitActionPill(x, y);
        if (actIdx == 0) g.LaunchTarget(L"ms-settings:");
        else if (actIdx == 1) g.LaunchTarget(L"taskmgr.exe");
        else if (actIdx == 2) PostQuitMessage(0);
        return 0;
    }
    case WM_KEYDOWN: if (wp == VK_ESCAPE) g.TogglePanel(); return 0;
    case WM_ACTIVATE: if (LOWORD(wp) == WA_INACTIVE && g.showPanel) g.showPanel = false; return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT CALLBACK SearchProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto sg = g.ComputeSearchGeom();
    auto copyMath = [&]() {
        if (OpenClipboard(hwnd)) {
            EmptyClipboard();
            HGLOBAL m = GlobalAlloc(GMEM_MOVEABLE, (g.mathResult.size() + 1) * sizeof(wchar_t));
            if (m) {
                std::memcpy(GlobalLock(m), g.mathResult.c_str(), (g.mathResult.size() + 1) * sizeof(wchar_t));
                GlobalUnlock(m);
                SetClipboardData(CF_UNICODETEXT, m);
            }
            CloseClipboard();
        }
        g.ToggleSearch();
    };
    switch (msg) {
    case WM_MOUSEMOVE: {
        if (!g.showSearch) return 0;
        TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&tme);
        float x = static_cast<float>(GET_X_LPARAM(lp)), y = static_cast<float>(GET_Y_LPARAM(lp));
        g.searchFilterHover = -1;
        g.searchHover = -1;
        if (y >= sg.filterY && y <= sg.filterY + sg.filterH) {
            float fx = sg.pad + 16 * g.dpr;
            for (int i = 0; i < 3; ++i) {
                float fw = (i == 0 ? 48.f : (i == 1 ? 58.f : 72.f)) * g.dpr;
                if (x >= fx && x <= fx + fw) { g.searchFilterHover = i; break; }
                fx += fw + 8.f * g.dpr;
            }
        }
        float ry = sg.rowY0;
        if (!g.mathResult.empty()) ry += 52 * g.dpr;
        if (y >= ry && y < static_cast<float>(g.sSearch.h) - 38 * g.dpr) {
            int idx = static_cast<int>((y - ry) / sg.rowH);
            if (idx >= 0 && idx < static_cast<int>(g.matches.size())) g.searchHover = idx;
        }
        return 0;
    }
    case WM_MOUSELEAVE: g.searchFilterHover = -1; g.searchHover = -1; return 0;
    case WM_LBUTTONUP: {
        if (!g.showSearch) return 0;
        float x = static_cast<float>(GET_X_LPARAM(lp)), y = static_cast<float>(GET_Y_LPARAM(lp));
        if (y >= sg.filterY && y <= sg.filterY + sg.filterH) {
            float fx = sg.pad + 16 * g.dpr;
            for (int i = 0; i < 3; ++i) {
                float fw = (i == 0 ? 48.f : (i == 1 ? 58.f : 72.f)) * g.dpr;
                if (x >= fx && x <= fx + fw) {
                    g.searchFilter = static_cast<SearchFilter>(i);
                    g.UpdateSearchResults();
                    return 0;
                }
                fx += fw + 8.f * g.dpr;
            }
        }
        float ry = sg.rowY0;
        if (!g.mathResult.empty()) {
            if (y >= ry && y <= ry + 46 * g.dpr) { copyMath(); return 0; }
            ry += 52 * g.dpr;
        }
        if (y >= ry && y < static_cast<float>(g.sSearch.h) - 38 * g.dpr) {
            int idx = static_cast<int>((y - ry) / sg.rowH);
            if (idx >= 0 && idx < static_cast<int>(g.matches.size())) {
                std::wstring t = g.matches[idx]->target;
                g.ToggleSearch();
                g.LaunchTarget(t);
            }
        }
        return 0;
    }
    case WM_CHAR:
        if (!g.showSearch) return 0;
        if (wp == VK_BACK) { if (!g.query.empty()) g.query.pop_back(); g.UpdateSearchResults(); g.caretPhase = 0.0f; }
        else if (wp == VK_RETURN) {
            if (!g.mathResult.empty()) copyMath();
            else if (g.searchSel >= 0 && g.searchSel < static_cast<int>(g.matches.size())) {
                std::wstring t = g.matches[g.searchSel]->target;
                g.ToggleSearch();
                g.LaunchTarget(t);
            }
        } else if (wp == VK_TAB) {
            g.searchFilter = static_cast<SearchFilter>((static_cast<int>(g.searchFilter) + 1) % 3);
            g.UpdateSearchResults();
        } else if (wp >= 32) {
            g.query.push_back(static_cast<wchar_t>(wp));
            g.UpdateSearchResults();
            g.caretPhase = 0.0f;
        }
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) g.ToggleSearch();
        else if (wp == VK_DOWN && !g.matches.empty()) g.searchSel = (g.searchSel + 1) % static_cast<int>(g.matches.size());
        else if (wp == VK_UP && !g.matches.empty()) g.searchSel = (g.searchSel - 1 + static_cast<int>(g.matches.size())) % static_cast<int>(g.matches.size());
        return 0;
    case WM_ACTIVATE: if (LOWORD(wp) == WA_INACTIVE && g.showSearch) g.showSearch = false; return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

} // namespace bui

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR cmdLine, int) {
    using namespace bui;

    if (cmdLine && std::wcsstr(cmdLine, L"--watchdog")) {
        const wchar_t* p = std::wcsstr(cmdLine, L"--watchdog") + 10;
        DWORD pid = static_cast<DWORD>(wcstoul(p, nullptr, 10));
        return RunWatchdog(pid);
    }

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    g.hInst = hInst;
    g.InitDockItems();

    // Comprehensive automated self-test
    if (cmdLine && std::wcsstr(cmdLine, L"--self-test")) {
        bool coreOk = RunCoreSelfTests();
        bool gfxOk = g.gfx.Init(1280, 720) && g.SavePreviewBmp(L"");
        g.Cleanup();
        CoUninitialize();
        return (coreOk && gfxOk) ? 0 : 2;
    }

    // Preview screenshot export (--preview-shot or --preview-shot-light)
    if (cmdLine && std::wcsstr(cmdLine, L"--preview-shot-light")) {
        const wchar_t* p = std::wcsstr(cmdLine, L"--preview-shot-light") + 20;
        while (*p == L' ' || *p == L'"') ++p;
        std::wstring out = p;
        while (!out.empty() && (out.back() == L'"' || out.back() == L' ')) out.pop_back();
        bool ok = g.gfx.Init(1280, 720) && g.SavePreviewBmp(out, true);
        g.Cleanup();
        CoUninitialize();
        return ok ? 0 : 3;
    }
    if (cmdLine && std::wcsstr(cmdLine, L"--preview-shot")) {
        const wchar_t* p = std::wcsstr(cmdLine, L"--preview-shot") + 14;
        while (*p == L' ' || *p == L'"') ++p;
        std::wstring out = p;
        while (!out.empty() && (out.back() == L'"' || out.back() == L' ')) out.pop_back();
        bool ok = g.gfx.Init(1280, 720) && g.SavePreviewBmp(out, false);
        g.Cleanup();
        CoUninitialize();
        return ok ? 0 : 3;
    }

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
    g.wifiOnline = IsNetworkConnected();
    g.vol = g.audio.GetVolume();
    g.muted = g.audio.IsMuted();
    g.bright.Init(g.mon);
    g.brightness = g.bright.level;
    g.stats.Sample();
    g.media = DetectNowPlaying();
    g.weather.TriggerRefresh();
    g.InitWidgetLayout(false);

    auto reg = [&](const wchar_t* cls, WNDPROC proc) {
        WNDCLASSEXW wc{ sizeof(wc) };
        wc.lpfnWndProc = proc; wc.hInstance = hInst;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = cls;
        RegisterClassExW(&wc);
    };
    reg(kClsMenu, MenuProc);
    reg(kClsDock, DockProc);
    reg(kClsWClock, WidgetProc);
    reg(kClsWStatus, WidgetProc);
    reg(kClsWCal, WidgetProc);
    reg(kClsWWeather, WidgetProc);
    reg(kClsPanel, PanelProc);
    reg(kClsSearch, SearchProc);

    DWORD exBar = WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    DWORD exWid = WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    DWORD exPop = WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOPMOST | WS_EX_TOOLWINDOW;

    HWND hMenu = CreateWindowExW(exBar, kClsMenu, L"BLAST UI Menu Bar", WS_POPUP | WS_VISIBLE,
                                 g.monX, g.monY, g.monW, g.S(38), nullptr, nullptr, hInst, nullptr);
    g.gfx.CreateSurface(g.sMenu, hMenu, static_cast<UINT>(g.monW), static_cast<UINT>(g.S(38)));

    int dockW = g.ComputeDockSurfaceW(), dockH = g.S(148);
    int dockX = g.monX + (g.monW - dockW) / 2, dockY = g.monY + g.monH - dockH;
    HWND hDock = CreateWindowExW(exBar, kClsDock, L"BLAST UI Dock", WS_POPUP | WS_VISIBLE,
                                 dockX, dockY, dockW, dockH, nullptr, nullptr, hInst, nullptr);
    g.gfx.CreateSurface(g.sDock, hDock, static_cast<UINT>(dockW), static_cast<UINT>(dockH));
    g.LoadPinnedIcons(g.sDock.d2dCtx);

    auto mkWidget = [&](WidgetWin& ww, const wchar_t* cls, const wchar_t* title) {
        HWND hw = CreateWindowExW(exWid, cls, title, WS_POPUP | WS_VISIBLE,
                                  static_cast<int>(ww.x), static_cast<int>(ww.y), ww.w, ww.h, nullptr, nullptr, hInst, nullptr);
        g.gfx.CreateSurface(ww.surf, hw, static_cast<UINT>(ww.w), static_cast<UINT>(ww.h));
    };
    mkWidget(g.wClock,   kClsWClock,   L"BLAST UI Clock");
    mkWidget(g.wStatus,  kClsWStatus,  L"BLAST UI Status");
    mkWidget(g.wCal,     kClsWCal,     L"BLAST UI Calendar");
    mkWidget(g.wWeather, kClsWWeather, L"BLAST UI Weather");

    int panW = g.S(340), panH = g.S(504);
    HWND hPan = CreateWindowExW(exPop, kClsPanel, L"BLAST UI Quick Panel", WS_POPUP,
                                g.monX + g.monW - panW - g.S(12), g.monY + g.S(44), panW, panH, nullptr, nullptr, hInst, nullptr);
    g.gfx.CreateSurface(g.sPanel, hPan, static_cast<UINT>(panW), static_cast<UINT>(panH));

    int srW = g.S(580), srH = g.S(388);
    HWND hSr = CreateWindowExW(exPop, kClsSearch, L"BLAST UI Quick Search", WS_POPUP,
                               g.monX + (g.monW - srW) / 2, g.monY + g.monH / 5, srW, srH, nullptr, nullptr, hInst, nullptr);
    g.gfx.CreateSurface(g.sSearch, hSr, static_cast<UINT>(srW), static_cast<UINT>(srH));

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
        g.caretPhase += dt * 1.15f;

        DWORD tick = GetTickCount();
        auto own = g.OwnHwnds();
        if (tick - g.lastStatsTick > 1500) { g.stats.Sample(); g.lastStatsTick = tick; }
        if (tick - g.lastTitleTick > 250)  { g.activeTitle = ActiveWindowTitle(own); g.lastTitleTick = tick; }
        if (tick - g.lastHotTick > 500)    { g.gfx.CheckHotReload(); g.lastHotTick = tick; }
        if (tick - g.lastNetTick > 5000)   { g.wifiOnline = IsNetworkConnected(); g.lastNetTick = tick; }
        if (tick - g.lastMediaTick > 2000) { g.media = DetectNowPlaying(); g.lastMediaTick = tick; }
        if (tick - g.lastWinTick > 700) {
            g.liveWindows = EnumerateRunningWindows(own, 10);
            g.RebuildDockList(g.sDock.d2dCtx);
            g.SyncDockWindowSize();
            g.lastWinTick = tick;
        }
        if (tick - g.lastFsTick > 400) {
            bool fs = IsFullscreenAppActive(g.mon, own);
            if (fs != g.hiddenForFullscreen) {
                g.hiddenForFullscreen = fs;
                int c = fs ? SW_HIDE : SW_SHOWNA;
                ShowWindow(hMenu, c); ShowWindow(hDock, c);
                g.ApplyWidgetVisibility();
            }
            g.lastFsTick = tick;
        }

        // Smooth spring animations
        g.panelAnim.Step(g.showPanel ? 1.0f : 0.0f, 340.0f, 24.0f, dt);
        g.searchAnim.Step(g.showSearch ? 1.0f : 0.0f, 360.0f, 26.0f, dt);
        if (!g.showPanel && g.panelAnim.val < 0.01f && IsWindowVisible(hPan)) ShowWindow(hPan, SW_HIDE);
        if (!g.showSearch && g.searchAnim.val < 0.01f && IsWindowVisible(hSr)) ShowWindow(hSr, SW_HIDE);

        for (int i = 0; i < 8; ++i) g.menuHoverAnim[i] = ExpLerp(g.menuHoverAnim[i], (g.menuHoverIdx == i) ? 1.0f : 0.0f, 18.0f, dt);
        for (int i = 0; i < 6; ++i) g.panelTileHover[i] = ExpLerp(g.panelTileHover[i], (g.panelHoverTile == i) ? 1.0f : 0.0f, 18.0f, dt);
        for (int i = 0; i < 3; ++i) g.panelMediaHover[i] = ExpLerp(g.panelMediaHover[i], (g.panelHoverMedia == i) ? 1.0f : 0.0f, 18.0f, dt);
        for (int i = 0; i < 3; ++i) g.panelActionHover[i] = ExpLerp(g.panelActionHover[i], (g.panelHoverAction == i) ? 1.0f : 0.0f, 18.0f, dt);

        // Animate widget snap settling & hover glow
        for (auto* ww : g.AllWidgets()) {
            ww->hoverAnim = ExpLerp(ww->hoverAnim, ww->mouseIn ? 1.0f : 0.0f, 14.0f, dt);
            if (!ww->dragging && ww->surf.hwnd) {
                float ox = ww->animX.val, oy = ww->animY.val;
                ww->animX.Step(ww->x, 300.0f, 26.0f, dt);
                ww->animY.Step(ww->y, 300.0f, 26.0f, dt);
                if (std::fabs(ww->animX.val - ox) > 0.2f || std::fabs(ww->animY.val - oy) > 0.2f) {
                    SetWindowPos(ww->surf.hwnd, nullptr, static_cast<int>(std::lround(ww->animX.val)),
                                 static_cast<int>(std::lround(ww->animY.val)), 0, 0,
                                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
                }
            }
        }

        if (!g.hiddenForFullscreen) {
            g.gfx.CaptureDesktop();

            // Animate dock magnification & spring bounce
            float dX, dY, dW, dH;
            std::vector<float> centers;
            g.ComputeDockLayout(static_cast<float>(g.sDock.w), static_cast<float>(g.sDock.h), dX, dY, dW, dH, centers);
            int n = static_cast<int>(g.dock.size());
            int hovered = -1;
            float baseIcon = 48.f * g.dpr, gap = 10.f * g.dpr;
            for (int i = 0; i < n; ++i) {
                float cx = centers[i];
                float tgt = 1.0f;
                if (g.dockMouseIn && g.dockMouse.y > static_cast<int>(g.sDock.h) - g.S(96)) {
                    float dist = std::fabs(static_cast<float>(g.dockMouse.x) - cx) / (76.f * g.dpr);
                    if (dist < 1.0f) {
                        tgt = 1.0f + 0.34f * (0.5f + 0.5f * cosf(dist * 3.1415926f));
                        if (std::fabs(static_cast<float>(g.dockMouse.x) - cx) < (baseIcon + gap) * 0.5f) hovered = i;
                    }
                }
                g.dock[i].scale = ExpLerp(g.dock[i].scale, tgt, 16.0f, dt);
                if (g.dock[i].bounce > 0.f || g.dock[i].bounceV != 0.f) {
                    g.dock[i].bounce += g.dock[i].bounceV * dt;
                    g.dock[i].bounceV -= 920.f * dt;
                    if (g.dock[i].bounce <= 0.f) { g.dock[i].bounce = 0.f; g.dock[i].bounceV = 0.f; }
                }
            }
            g.dockHover = hovered;

            RECT drc{}; GetWindowRect(hDock, &drc);
            g.RenderMenuBar(g.sMenu, static_cast<float>(0), static_cast<float>(0));
            g.RenderDock(g.sDock, static_cast<float>(drc.left - g.monX), static_cast<float>(drc.top - g.monY));
            if (g.showWidgets) {
                g.RenderWidgetWin(g.wClock,   0);
                g.RenderWidgetWin(g.wStatus,  1);
                g.RenderWidgetWin(g.wCal,     2);
                g.RenderWidgetWin(g.wWeather, 3);
            }
            if (g.panelAnim.val > 0.01f) {
                RECT prc{}; GetWindowRect(hPan, &prc);
                g.RenderQuickPanel(g.sPanel, static_cast<float>(prc.left - g.monX), static_cast<float>(prc.top - g.monY), g.panelAnim.val);
            }
            if (g.searchAnim.val > 0.01f) {
                RECT src{}; GetWindowRect(hSr, &src);
                g.RenderSearch(g.sSearch, static_cast<float>(src.left - g.monX), static_cast<float>(src.top - g.monY), g.searchAnim.val);
            }
            g.gfx.dcomp->Commit();
        }
        Sleep(14);
    }

    UnregisterHotKey(hMenu, HOTKEY_SEARCH);
    UnregisterHotKey(hMenu, HOTKEY_TBAR);
    UnregisterHotKey(hMenu, HOTKEY_QUIT);
    g.Cleanup();
    CoUninitialize();
    return 0;
}
