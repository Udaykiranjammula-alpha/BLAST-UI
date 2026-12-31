// BLAST UI v6.0.0 by Udaykiran Jammula — Native Windows Liquid Glass Desktop Shell
// License: MIT (see LICENSE and NOTICE.md).
// Built from scratch using Win32, Direct3D 11, Direct2D, DirectWrite, DirectComposition,
// DXGI Desktop Duplication, Core Audio COM, DDC/CI Brightness, WinHTTP Weather,
// persistent INI settings, System Tray, Glass Toast Banner,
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
constexpr wchar_t kClsToast[]    = L"BlastUI_Toast";

constexpr UINT WM_TRAYICON   = WM_APP + 1;
constexpr UINT HOTKEY_SEARCH = 101;
constexpr UINT HOTKEY_TBAR   = 102;
constexpr UINT HOTKEY_QUIT   = 103;

enum MenuCmd : UINT {
    CMD_SEARCH = 3001, CMD_PANEL, CMD_WIDGETS, CMD_W_CLOCK, CMD_W_STATUS, CMD_W_CAL, CMD_W_WEATHER,
    CMD_RESET_WIDGETS, CMD_TASKBAR, CMD_SHOW_TASKBAR, CMD_DARK, CMD_QUIET,
    CMD_PRESET_0, CMD_PRESET_1, CMD_PRESET_2, CMD_PRESET_3,
    CMD_SETTINGS, CMD_TASKMGR, CMD_SNIP, CMD_WIFI, CMD_LOCK, CMD_RELOAD,
    CMD_WEATHER_REFRESH, CMD_SHORTCUTS, CMD_ABOUT, CMD_QUIT,
    CMD_DOCK_OPEN, CMD_DOCK_FOCUS, CMD_DOCK_MINIMIZE, CMD_DOCK_CLOSE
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

constexpr float kDarkGlassTint[3] = { 0.045f, 0.070f, 0.140f };
constexpr float kDarkCardTint[3]  = { 0.030f, 0.050f, 0.105f };

inline ThemePalette MakeTheme(bool dark) {
    if (dark) {
        return {
            D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.98f),
            D2D1::ColorF(0.86f, 0.92f, 0.99f, 0.88f),
            D2D1::ColorF(0.76f, 0.85f, 0.96f, 0.78f),
            D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.24f),
            D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.42f),
            D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.16f),
            D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.18f),
            D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.20f),
            D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.96f),
            D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.18f),
            1.0f, 2.0f, 3.0f, 7.0f, 9.0f,
            0.10f, 0.0f, 0.14f
        };
    }
    return {
        D2D1::ColorF(0.05f, 0.08f, 0.15f, 0.97f),
        D2D1::ColorF(0.12f, 0.18f, 0.28f, 0.88f),
        D2D1::ColorF(0.18f, 0.26f, 0.38f, 0.76f),
        D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.72f),
        D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.92f),
        D2D1::ColorF(0.05f, 0.12f, 0.24f, 0.11f),
        D2D1::ColorF(0.05f, 0.12f, 0.24f, 0.16f),
        D2D1::ColorF(0.05f, 0.12f, 0.24f, 0.21f),
        D2D1::ColorF(0.06f, 0.48f, 1.00f, 0.96f),
        D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.56f),
        1.3f, 4.0f, 4.0f, 6.0f, 9.3f,
        0.24f, 0.34f, 0.28f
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

    GlassSurface sMenu, sDock, sPanel, sSearch, sToast;
    WidgetWin wClock, wStatus, wCal, wWeather;

    // System tray & settings
    NOTIFYICONDATAW nid{};
    bool trayAdded = false;
    UINT wmTaskbarCreated = 0;
    std::wstring settingsPath;

    // Glass toast overlay state
    SpringFloat toastAnim;
    float toastTimer = 0.0f;
    std::wstring toastText;
    std::wstring toastGlyph = L"\uE946";
    bool toastIsError = false;

    // Dock right-click target state
    HWND dockCtxHwnd = nullptr;
    std::wstring dockCtxTarget;
    std::wstring dockCtxLabel;

    // Idle-aware per-surface dirty tracking
    enum DirtyMask : uint32_t {
        DIRTY_NONE    = 0,
        DIRTY_MENU    = 1u << 0,
        DIRTY_DOCK    = 1u << 1,
        DIRTY_CLOCK   = 1u << 2,
        DIRTY_STATUS  = 1u << 3,
        DIRTY_CAL     = 1u << 4,
        DIRTY_WEATHER = 1u << 5,
        DIRTY_PANEL   = 1u << 6,
        DIRTY_SEARCH  = 1u << 7,
        DIRTY_TOAST   = 1u << 8,
        DIRTY_WIDGETS = DIRTY_CLOCK | DIRTY_STATUS | DIRTY_CAL | DIRTY_WEATHER,
        DIRTY_ALL     = 0x1FFu
    };
    bool isLiveShell = false;
    uint32_t dirtyMask = DIRTY_ALL;
    DWORD lastPanelDeactivateTick = 0;
    WORD lastClockMinute = 65535;
    bool lastCaretOn = true;
    bool lastWeatherFetching = false;

    bool showWidgets = true;
    bool showPanel = false;
    bool showSearch = false;
    bool hideTaskbar = false;
    bool hiddenForFullscreen = false;
    bool darkMode = true;
    bool quietMode = false;
    bool wifiOnline = true;
    int presetIdx = 1; // Liquid glass default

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
    struct DcCache {
        ID2D1SolidColorBrush* solid = nullptr;
        ID2D1GradientStopCollection* rimStops[4]{}; // [dark*2 + strong]
        ID2D1LinearGradientBrush* rimBrushes[4]{};
        ID2D1GradientStopCollection* specStops = nullptr;
        ID2D1LinearGradientBrush* specBrush = nullptr;
        void Release() {
            SafeRel(solid);
            SafeRel(specBrush);
            SafeRel(specStops);
            for (auto& br : rimBrushes) SafeRel(br);
            for (auto& gsc : rimStops) SafeRel(gsc);
        }
    };
    std::unordered_map<ID2D1DeviceContext*, DcCache> dcCaches;
    int dockHover = -1;
    float mediaProgress = 0.38f;
    bool mediaPaused = false;
    POINT dockMouse{ -1000, -1000 };
    bool dockMouseIn = false;
    int lastDockCount = -1;

    DcCache* GetDcCache(ID2D1DeviceContext* dc) {
        if (!dc) return nullptr;
        return &dcCaches[dc];
    }

    ID2D1SolidColorBrush* GetSolidBrush(ID2D1DeviceContext* dc, D2D1_COLOR_F col) {
        if (!dc) return nullptr;
        auto& c = dcCaches[dc];
        if (!c.solid) {
            if (FAILED(dc->CreateSolidColorBrush(col, &c.solid))) return nullptr;
            return c.solid;
        }
        c.solid->SetColor(col);
        return c.solid;
    }

    ID2D1LinearGradientBrush* GetRimBrush(ID2D1DeviceContext* dc, bool dark, bool strong,
                                          D2D1_POINT_2F p0, D2D1_POINT_2F p1) {
        if (!dc) return nullptr;
        auto& c = dcCaches[dc];
        int key = (dark ? 2 : 0) + (strong ? 1 : 0);
        if (!c.rimStops[key]) {
            float topA = dark ? (strong ? 0.58f : 0.42f) : (strong ? 0.94f : 0.84f);
            float midA = dark ? 0.10f : 0.30f;
            float botA = dark ? (strong ? 0.34f : 0.24f) : (strong ? 0.66f : 0.50f);
            D2D1_GRADIENT_STOP stops[4] = {
                { 0.00f, D2D1::ColorF(1.00f, 1.00f, 1.00f, topA) },
                { 0.36f, D2D1::ColorF(0.92f, 0.96f, 1.00f, midA) },
                { 0.70f, D2D1::ColorF(0.66f, 0.88f, 1.00f, midA * 1.15f) },
                { 1.00f, dark ? D2D1::ColorF(0.72f, 0.88f, 1.00f, botA)
                              : D2D1::ColorF(1.00f, 1.00f, 1.00f, botA) }
            };
            if (FAILED(dc->CreateGradientStopCollection(stops, 4, &c.rimStops[key]))) return nullptr;
        }
        if (!c.rimBrushes[key]) {
            if (FAILED(dc->CreateLinearGradientBrush(
                    D2D1::LinearGradientBrushProperties(p0, p1), c.rimStops[key], &c.rimBrushes[key]))) {
                return nullptr;
            }
            return c.rimBrushes[key];
        }
        c.rimBrushes[key]->SetStartPoint(p0);
        c.rimBrushes[key]->SetEndPoint(p1);
        return c.rimBrushes[key];
    }

    ID2D1LinearGradientBrush* GetSpecBrush(ID2D1DeviceContext* dc, D2D1_POINT_2F p0, D2D1_POINT_2F p1, float topAlpha) {
        if (!dc) return nullptr;
        auto& c = dcCaches[dc];
        if (!c.specStops) {
            D2D1_GRADIENT_STOP stops[3] = {
                { 0.0f,  D2D1::ColorF(1, 1, 1, 1.0f) },
                { 0.32f, D2D1::ColorF(1, 1, 1, 0.22f) },
                { 1.0f,  D2D1::ColorF(1, 1, 1, 0.0f) }
            };
            if (FAILED(dc->CreateGradientStopCollection(stops, 3, &c.specStops))) return nullptr;
        }
        if (!c.specBrush) {
            if (FAILED(dc->CreateLinearGradientBrush(
                    D2D1::LinearGradientBrushProperties(p0, p1), c.specStops, &c.specBrush))) {
                return nullptr;
            }
        } else {
            c.specBrush->SetStartPoint(p0);
            c.specBrush->SetEndPoint(p1);
        }
        c.specBrush->SetOpacity(topAlpha);
        return c.specBrush;
    }

    // Quick Panel interactive state
    bool draggingVol = false;
    bool draggingBright = false;
    float vol = 0.68f;
    float brightness = 0.80f;
    bool muted = false;

    // Quick Search state
    std::vector<SearchEntry> index;
    std::vector<SearchEntry> liveSearchEntries;
    std::wstring query;
    bool querySelectedAll = false;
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
        push(sPanel.hwnd); push(sSearch.hwnd); push(sToast.hwnd);
        return v;
    }

    void MarkDirty(uint32_t mask = DIRTY_ALL) { dirtyMask |= mask; }

    // Cross-process click-through helper: Win32 requires WS_EX_LAYERED | WS_EX_TRANSPARENT to route
    // mouse clicks & WindowFromPoint across processes through transparent air (HTTRANSPARENT alone
    // only works within the same thread, and WS_EX_TRANSPARENT alone is ignored by hit-testing).
    // With WS_EX_NOREDIRECTIONBITMAP + DirectComposition, WS_EX_LAYERED preserves full visuals & shadows.
    static void SetClickThrough(HWND hwnd, bool passThrough) {
        if (!hwnd) return;
        LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        LONG_PTR want = passThrough ? (ex | WS_EX_LAYERED | WS_EX_TRANSPARENT)
                                    : ((ex | WS_EX_LAYERED) & ~WS_EX_TRANSPARENT);
        if (want != ex) SetWindowLongPtrW(hwnd, GWL_EXSTYLE, want);
    }

    bool IsPointOnDockInteractive(POINT screenPt) const {
        if (!sDock.hwnd || !IsWindowVisible(sDock.hwnd)) return false;
        RECT rc{}; if (!GetWindowRect(sDock.hwnd, &rc)) return false;
        if (!PtInRect(&rc, screenPt)) return false;
        float px = static_cast<float>(screenPt.x - rc.left);
        float py = static_cast<float>(screenPt.y - rc.top);
        float W = static_cast<float>(sDock.w), H = static_cast<float>(sDock.h);
        float dockX, dockY, dockW, dockH;
        std::vector<float> centers;
        ComputeDockLayout(W, H, dockX, dockY, dockW, dockH, centers);
        if (PointInRoundRect(px, py, dockX, dockY, dockW, dockH, 24.f * dpr)) return true;
        float baseIcon = 48.f * dpr;
        for (int i = 0; i < static_cast<int>(dock.size()); ++i) {
            const auto& it = dock[i];
            float sz = baseIcon * it.scale;
            float lift = (it.scale - 1.0f) * 18.f * dpr;
            float ix = centers[i] - sz * 0.5f;
            float iy = dockY + dockH - 15.f * dpr - sz - lift - it.bounce * dpr;
            if (px >= ix && px <= ix + sz && py >= iy && py <= iy + sz) return true;
        }
        if (dockHover >= 0) {
            float tipX, tipY, tipW, tipH, tailOff;
            GetDockTooltipRect(W, H, tipX, tipY, tipW, tipH, tailOff);
            if (PointInRoundRect(px, py, tipX, tipY, tipW, tipH, 12.f * dpr)) return true;
        }
        return false;
    }

    bool IsPointOnWidgetCard(const WidgetWin& ww, POINT screenPt) const {
        if (!ww.surf.hwnd || !IsWindowVisible(ww.surf.hwnd)) return false;
        RECT rc{}; if (!GetWindowRect(ww.surf.hwnd, &rc)) return false;
        if (!PtInRect(&rc, screenPt)) return false;
        float px = static_cast<float>(screenPt.x - rc.left);
        float py = static_cast<float>(screenPt.y - rc.top);
        float pad = kWidgetPadLogical * dpr;
        float cw = static_cast<float>(ww.surf.w) - pad * 2.f;
        float ch = static_cast<float>(ww.surf.h) - pad * 2.f;
        return PointInRoundRect(px, py, pad, pad, cw, ch, 24.f * dpr);
    }

    bool IsPointOnPopupCard(const GlassSurface& s, bool open, float animVal, float pad, float ySlideDir, float rad, POINT screenPt) const {
        if (!open || animVal < 0.05f || !s.hwnd || !IsWindowVisible(s.hwnd)) return false;
        RECT rc{}; if (!GetWindowRect(s.hwnd, &rc)) return false;
        if (!PtInRect(&rc, screenPt)) return false;
        float px = static_cast<float>(screenPt.x - rc.left);
        float py = static_cast<float>(screenPt.y - rc.top);
        float ySlide = (1.0f - animVal) * ySlideDir * dpr;
        float qw = static_cast<float>(s.w) - pad * 2.f;
        float qh = static_cast<float>(s.h) - pad * 2.f - 12.f * dpr;
        return PointInRoundRect(px, py, pad, pad + ySlide, qw, qh, rad * dpr);
    }

    void SyncClickThroughRegions() {
        POINT cur{}; GetCursorPos(&cur);
        if (sDock.hwnd) {
            SetClickThrough(sDock.hwnd, !IsPointOnDockInteractive(cur));
        }
        for (auto* ww : AllWidgets()) {
            if (!ww->surf.hwnd) continue;
            bool pass = !ww->dragging && !IsPointOnWidgetCard(*ww, cur);
            SetClickThrough(ww->surf.hwnd, pass);
        }
        if (sPanel.hwnd) {
            bool pass = !(draggingVol || draggingBright) &&
                        !IsPointOnPopupCard(sPanel, showPanel, panelAnim.val, kPanelPadLogical * dpr, -18.0f, 26.0f, cur);
            SetClickThrough(sPanel.hwnd, pass);
        }
        if (sSearch.hwnd) {
            bool pass = !IsPointOnPopupCard(sSearch, showSearch, searchAnim.val, kSearchPadLogical * dpr, 16.0f, 26.0f, cur);
            SetClickThrough(sSearch.hwnd, pass);
        }
    }

    void ShowToast(const std::wstring& text, const wchar_t* glyph = L"\uE946", bool isError = false, float duration = 2.2f) {
        toastText = text;
        toastGlyph = glyph ? glyph : L"\uE946";
        toastIsError = isError;
        toastTimer = duration;
        MarkDirty(DIRTY_TOAST);
        if (sToast.hwnd && !hiddenForFullscreen) {
            int tw = std::clamp(S(std::max(190.0f, gfx.MeasureTextWidth(toastText, gfx.fMenuBold, 420.0f * dpr) / std::max(0.5f, dpr) + 66.0f)), S(190.0f), S(480.0f));
            int th = S(58.0f);
            int tx = monX + (monW - tw) / 2;
            int ty = monY + S(44.0f);
            SetWindowPos(sToast.hwnd, HWND_TOPMOST, tx, ty, tw, th, SWP_NOACTIVATE | SWP_SHOWWINDOW);
            gfx.ResizeSurface(sToast, static_cast<UINT>(tw), static_cast<UINT>(th));
        }
    }

    void SaveCurrentSettings() {
        if (!isLiveShell) return;
        if (settingsPath.empty()) settingsPath = GetSettingsPath();
        ShellSettings s{};
        s.showWidgets = showWidgets;
        s.darkMode = darkMode;
        s.quietMode = quietMode;
        s.presetIdx = presetIdx;
        auto widgets = AllWidgets();
        for (int i = 0; i < 4; ++i) {
            s.wVisible[i] = widgets[i]->visible;
            s.hasWidgetPos[i] = true;
            s.wx[i] = static_cast<int>(std::lround(widgets[i]->x));
            s.wy[i] = static_cast<int>(std::lround(widgets[i]->y));
        }
        SaveSettingsIni(settingsPath, s);
    }

    void LoadAndApplySettings() {
        if (settingsPath.empty()) settingsPath = GetSettingsPath();
        ShellSettings s{};
        if (!LoadSettingsIni(settingsPath, s)) return;
        showWidgets = s.showWidgets;
        quietMode = s.quietMode;
        presetIdx = std::clamp(s.presetIdx, 0, 3);
        if (s.hasDarkMode) darkMode = s.darkMode;
        auto widgets = AllWidgets();
        for (int i = 0; i < 4; ++i) {
            widgets[i]->visible = s.wVisible[i];
            if (s.hasWidgetPos[i]) {
                int cx = std::clamp<int>(s.wx[i], monX + 2, std::max<int>(monX + 2, monX + monW - widgets[i]->w - 2));
                int cy = std::clamp<int>(s.wy[i], monY + S(36), std::max<int>(monY + S(36), monY + monH - widgets[i]->h - 2));
                widgets[i]->x = static_cast<float>(cx);
                widgets[i]->y = static_cast<float>(cy);
                widgets[i]->animX.Snap(widgets[i]->x);
                widgets[i]->animY.Snap(widgets[i]->y);
            }
        }
    }

    void AddTrayIcon(HWND hwnd) {
        if (!hwnd) return;
        ZeroMemory(&nid, sizeof(nid));
        nid.cbSize = sizeof(nid);
        nid.hWnd = hwnd;
        nid.uID = 1;
        nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
        nid.uCallbackMessage = WM_TRAYICON;
        nid.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(1));
        if (!nid.hIcon) nid.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
        wcscpy_s(nid.szTip, L"BLAST UI v6.0.0 — Liquid Glass Desktop Shell");
        trayAdded = Shell_NotifyIconW(NIM_ADD, &nid) != FALSE;
    }

    void RemoveTrayIcon() {
        if (trayAdded) {
            Shell_NotifyIconW(NIM_DELETE, &nid);
            trayAdded = false;
        }
    }

    void ShowTrayMenu(HWND owner) {
        POINT pt{}; GetCursorPos(&pt);
        HMENU m = CreatePopupMenu();
        AppendMenuW(m, MF_STRING, CMD_SEARCH, L"Quick Search\tAlt+Space");
        AppendMenuW(m, MF_STRING | (showPanel ? MF_CHECKED : 0), CMD_PANEL, L"Quick Panel");
        AppendMenuW(m, MF_STRING | (showWidgets ? MF_CHECKED : 0), CMD_WIDGETS, L"Toggle Widgets");
        AppendMenuW(m, MF_STRING, CMD_RESET_WIDGETS, L"Reset Layout");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        HMENU styles = CreatePopupMenu();
        for (int i = 0; i < 4; ++i) {
            AppendMenuW(styles, MF_STRING | (presetIdx == i ? MF_CHECKED : 0), CMD_PRESET_0 + i, kPresets[i].name);
        }
        AppendMenuW(m, MF_POPUP, reinterpret_cast<UINT_PTR>(styles), L"Glass Styles");
        AppendMenuW(m, MF_STRING, CMD_RELOAD, L"Reload glass.hlsl");
        AppendMenuW(m, MF_STRING, CMD_SHOW_TASKBAR, L"Show Taskbar");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING, CMD_ABOUT, L"About BLAST UI...");
        AppendMenuW(m, MF_STRING, CMD_QUIT, L"Quit BLAST UI\tCtrl+Alt+Shift+Q");
        SetForegroundWindow(owner);
        TrackPopupMenu(m, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, owner, nullptr);
        PostMessageW(owner, WM_NULL, 0, 0);
        DestroyMenu(m);
    }

    void ShowDockIconMenu(HWND owner, POINT screenPt, int idx) {
        if (idx < 0 || idx >= static_cast<int>(dock.size())) {
            ShowContextMenu(owner, screenPt);
            return;
        }
        const auto& it = dock[idx];
        dockCtxHwnd = it.runningHwnd;
        dockCtxTarget = it.target;
        dockCtxLabel = it.label;

        if (!it.runningHwnd || !IsWindow(it.runningHwnd)) {
            if (!it.target.empty()) {
                HMENU m = CreatePopupMenu();
                AppendMenuW(m, MF_STRING, CMD_DOCK_OPEN, (L"Open " + it.label).c_str());
                AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
                AppendMenuW(m, MF_STRING, CMD_SEARCH, L"Quick Search\tAlt+Space");
                AppendMenuW(m, MF_STRING | (showPanel ? MF_CHECKED : 0), CMD_PANEL, L"Quick Panel");
                AppendMenuW(m, MF_STRING | (showWidgets ? MF_CHECKED : 0), CMD_WIDGETS, L"Desktop Widgets");
                AppendMenuW(m, MF_STRING, CMD_RESET_WIDGETS, L"Reset Widget Layout");
                AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
                AppendMenuW(m, MF_STRING, CMD_QUIT, L"Quit BLAST UI");
                SetForegroundWindow(owner);
                TrackPopupMenu(m, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, screenPt.x, screenPt.y, 0, owner, nullptr);
                PostMessageW(owner, WM_NULL, 0, 0);
                DestroyMenu(m);
                return;
            }
            ShowContextMenu(owner, screenPt);
            return;
        }

        bool isMin = IsIconic(it.runningHwnd) != FALSE;
        HMENU m = CreatePopupMenu();
        AppendMenuW(m, MF_STRING, CMD_DOCK_FOCUS, isMin ? L"Restore Window" : L"Focus Window");
        if (!isMin) AppendMenuW(m, MF_STRING, CMD_DOCK_MINIMIZE, L"Minimize Window");
        if (!it.target.empty() && it.target[0] != L'#') {
            AppendMenuW(m, MF_STRING, CMD_DOCK_OPEN, (L"Open New " + it.label).c_str());
        }
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_STRING, CMD_DOCK_CLOSE, L"Close Window");
        SetForegroundWindow(owner);
        TrackPopupMenu(m, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, screenPt.x, screenPt.y, 0, owner, nullptr);
        PostMessageW(owner, WM_NULL, 0, 0);
        DestroyMenu(m);
    }

    WidgetWin* WidgetByHwnd(HWND h) {
        if (h == wClock.surf.hwnd)   return &wClock;
        if (h == wStatus.surf.hwnd)  return &wStatus;
        if (h == wCal.surf.hwnd)     return &wCal;
        if (h == wWeather.surf.hwnd) return &wWeather;
        return nullptr;
    }

    uint32_t WidgetDirtyBit(const WidgetWin* w) const {
        if (w == &wClock)   return DIRTY_CLOCK;
        if (w == &wStatus)  return DIRTY_STATUS;
        if (w == &wCal)     return DIRTY_CAL;
        if (w == &wWeather) return DIRTY_WEATHER;
        return DIRTY_WIDGETS;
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
                bool match = (!p.exeMatch.empty() && lw.exeLower == p.exeMatch) ||
                             MatchesPinnedUwpTitle(lw.exeLower, lw.title, p.exeMatch);
                if (match) {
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
                if ((!p.exeMatch.empty() && lw.exeLower == p.exeMatch) ||
                    MatchesPinnedUwpTitle(lw.exeLower, lw.title, p.exeMatch)) { covered = true; break; }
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
        float base = static_cast<float>(n) * 58.f + (hasDiv ? 18.f : 0.f) + kDockPadXLogical * 2.f + 88.f;
        return std::min(monW - S(20), S(base));
    }

    void SyncDockWindowSize() {
        int count = static_cast<int>(dock.size());
        if (count == lastDockCount || !sDock.hwnd) return;
        lastDockCount = count;
        int dw = ComputeDockSurfaceW();
        int dh = S(kDockSurfaceHLogical);
        int dx = monX + (monW - dw) / 2;
        int dy = monY + monH - dh;
        SetWindowPos(sDock.hwnd, nullptr, dx, dy, dw, dh, SWP_NOZORDER | SWP_NOACTIVATE);
        gfx.ResizeSurface(sDock, static_cast<UINT>(dw), static_cast<UINT>(dh));
        MarkDirty();
    }

    void InitWidgetLayout(bool resetPositions = false) {
        float pad = kWidgetPadLogical;
        float gap = kWidgetGapLogical;
        float cardX = 22.0f;
        float c0Y = 50.0f;
        float c1Y = c0Y + kWidgetClockH + gap;
        float c2Y = c1Y + kWidgetStatusH + gap;
        float c3Y = c2Y + kWidgetCalH + gap;

        wClock.w   = S(kWidgetClockW   + pad * 2.0f); wClock.h   = S(kWidgetClockH   + pad * 2.0f);
        wStatus.w  = S(kWidgetStatusW  + pad * 2.0f); wStatus.h  = S(kWidgetStatusH  + pad * 2.0f);
        wCal.w     = S(kWidgetCalW     + pad * 2.0f); wCal.h     = S(kWidgetCalH     + pad * 2.0f);
        wWeather.w = S(kWidgetWeatherW + pad * 2.0f); wWeather.h = S(kWidgetWeatherH + pad * 2.0f);

        wClock.x   = static_cast<float>(monX + S(cardX - pad)); wClock.y   = static_cast<float>(monY + S(c0Y - pad));
        wStatus.x  = static_cast<float>(monX + S(cardX - pad)); wStatus.y  = static_cast<float>(monY + S(c1Y - pad));
        wCal.x     = static_cast<float>(monX + S(cardX - pad)); wCal.y     = static_cast<float>(monY + S(c2Y - pad));
        wWeather.x = static_cast<float>(monX + S(cardX - pad)); wWeather.y = static_cast<float>(monY + S(c3Y - pad));

        // Keep weather card clear of the bottom dock on shorter screens (e.g. <720p) both on startup & reset.
        if (monY + S(c3Y + kWidgetWeatherH) > monY + monH - S(kDockPillHLogical + 22.0f)) {
            wWeather.x = static_cast<float>(monX + S(cardX + kWidgetClockW + gap - pad));
            wWeather.y = static_cast<float>(monY + S(c0Y - pad));
        }

        for (auto* w : AllWidgets()) {
            w->animX.Snap(w->x);
            w->animY.Snap(w->y);
            if (resetPositions && w->surf.hwnd) {
                SetWindowPos(w->surf.hwnd, nullptr, static_cast<int>(w->x), static_cast<int>(w->y), w->w, w->h,
                             SWP_NOZORDER | SWP_NOACTIVATE);
                gfx.ResizeSurface(w->surf, static_cast<UINT>(w->w), static_cast<UINT>(w->h));
            }
        }
        MarkDirty();
    }

    void ApplyWidgetVisibility() {
        for (auto* w : AllWidgets()) {
            if (w->surf.hwnd) {
                bool vis = showWidgets && w->visible && !hiddenForFullscreen;
                ShowWindow(w->surf.hwnd, vis ? SW_SHOWNA : SW_HIDE);
            }
        }
        MarkDirty();
    }

    void SetPreset(int idx) {
        presetIdx = std::clamp(idx, 0, 3);
        SaveCurrentSettings();
        ShowToast(std::wstring(L"Glass Style: ") + P().name, L"\uE790");
    }

    void ToggleDarkMode() {
        darkMode = !darkMode;
        SetSystemDarkMode(darkMode);
        SaveCurrentSettings();
        ShowToast(darkMode ? L"Dark Mode On" : L"Light Mode On", darkMode ? L"\uE708" : L"\uE706");
    }

    void ToggleQuietMode() {
        quietMode = !quietMode;
        SaveCurrentSettings();
        ShowToast(quietMode ? L"Quiet Mode On" : L"Quiet Mode Off", L"\uE708");
    }

    void ReloadShaderWithToast() {
        bool ok = gfx.LoadShaders(true);
        if (ok) ShowToast(L"Reloaded glass.hlsl", L"\uE72C", false);
        else    ShowToast(L"glass.hlsl compile error (kept previous)", L"\uE783", true, 3.2f);
    }

    void LaunchTarget(const std::wstring& target, HWND windowHwnd = nullptr) {
        if (windowHwnd) {
            ActivateWindow(windowHwnd);
            return;
        }
        if (target.rfind(L"#hwnd:", 0) == 0) {
            unsigned long long raw = wcstoull(target.c_str() + 6, nullptr, 16);
            ActivateWindow(reinterpret_cast<HWND>(static_cast<uintptr_t>(raw)));
            return;
        }
        if (target == L"#search")       { ToggleSearch(); return; }
        if (target == L"#panel")        { TogglePanel(); return; }
        if (target == L"#dark")         { ToggleDarkMode(); return; }
        if (target == L"#quiet")        { ToggleQuietMode(); return; }
        if (target == L"#taskbar")      { ToggleTaskbar(); return; }
        if (target == L"#widgets")      { ToggleWidgets(); return; }
        if (target == L"#weather")      { wWeather.visible = !wWeather.visible; ApplyWidgetVisibility(); SaveCurrentSettings(); if (wWeather.visible) { weather.TriggerRefresh(); ShowToast(L"Refreshing weather...", L"\uE753"); } return; }
        if (target == L"#resetwidgets") { InitWidgetLayout(true); SaveCurrentSettings(); ShowToast(L"Widget layout reset", L"\uE72C"); return; }
        if (target == L"#preset")       { SetPreset((presetIdx + 1) % 4); return; }
        if (target == L"#reload")       { ReloadShaderWithToast(); return; }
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
        ShowToast(hideTaskbar ? L"Taskbar Hidden (Ctrl+Alt+T)" : L"Taskbar Shown", L"\uE740");
        MarkDirty();
    }
    void ToggleWidgets() {
        showWidgets = !showWidgets;
        ApplyWidgetVisibility();
        SaveCurrentSettings();
        ShowToast(showWidgets ? L"Desktop Widgets Shown" : L"Desktop Widgets Hidden", L"\uE74C");
    }
    void TogglePanel() {
        showPanel = !showPanel;
        MarkDirty(DIRTY_PANEL | DIRTY_DOCK | DIRTY_MENU);
        if (sPanel.hwnd) {
            if (showPanel) {
                vol = audio.GetVolume();
                muted = audio.IsMuted();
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
        MarkDirty(DIRTY_SEARCH | DIRTY_DOCK | DIRTY_MENU);
        if (sSearch.hwnd) {
            if (showSearch) {
                query.clear();
                querySelectedAll = false;
                searchFilter = SearchFilter::All;
                searchHover = -1;
                caretPhase = 0.0f;
                // Snapshot live open windows consistently with the main loop (10 max)
                // and rebuild dock icon cache so newly opened windows display real icons immediately.
                liveWindows = EnumerateRunningWindows(OwnHwnds(), 10);
                RebuildDockList(sDock.d2dCtx);
                SyncDockWindowSize();
                liveSearchEntries.clear();
                for (const auto& lw : liveWindows) {
                    wchar_t hbuf[32]{};
                    swprintf_s(hbuf, L"#hwnd:%llx", static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(lw.hwnd)));
                    SearchEntry se{};
                    se.name = lw.title;
                    se.subtitle = L"Switch to window";
                    se.target = hbuf;
                    se.key = ToLower(lw.title + L" " + lw.exeLower + L" window switch");
                    se.kind = SearchKind::Window;
                    se.glyph = L"\uE737";
                    se.windowHwnd = lw.hwnd;
                    liveSearchEntries.push_back(std::move(se));
                }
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
        MarkDirty(DIRTY_SEARCH);
        std::wstring qTrim = TrimWhitespace(query);
        if (!qTrim.empty()) {
            math_eval::TryEval(qTrim, mathResult);
            std::wstring q = ToLower(qTrim);
            struct Scored { const SearchEntry* e; int score; };
            std::vector<Scored> scored;
            auto consider = [&](const SearchEntry& e) {
                if (!EntryMatchesFilter(e, searchFilter)) return;
                int sc = ScoreSearchMatch(q, e);
                if (sc > 0) scored.push_back({ &e, sc });
            };
            for (const auto& e : liveSearchEntries) consider(e);
            for (const auto& e : index) consider(e);
            std::stable_sort(scored.begin(), scored.end(), [](const Scored& a, const Scored& b) {
                if (a.score != b.score) return a.score > b.score;
                return ToLower(a.e->name) < ToLower(b.e->name);
            });
            for (const auto& sc : scored) {
                matches.push_back(sc.e);
                if (matches.size() >= 6) break;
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
            for (const auto& e : liveSearchEntries) {
                if (!EntryMatchesFilter(e, searchFilter)) continue;
                matches.push_back(&e);
                if (matches.size() >= 2) break;
            }
            for (const auto& e : index) {
                if (!EntryMatchesFilter(e, searchFilter)) continue;
                matches.push_back(&e);
                if (matches.size() >= 6) break;
            }
        }
    }

    ID2D1Bitmap* GetSearchEntryIcon(ID2D1DeviceContext* dc, const SearchEntry& e) {
        if (e.kind == SearchKind::Window && e.windowHwnd) {
            auto cit = liveIconCache.find(e.windowHwnd);
            if (cit != liveIconCache.end()) return cit->second;
            return nullptr;
        }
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
            L"BLAST UI v6.0.0 Keyboard & Mouse Shortcuts:\n\n"
            L"  Alt + Space              Quick Search, Windows & Calculator\n"
            L"  Tab (in Search)          Cycle filter (All / Apps / Actions)\n"
            L"  Ctrl+A / C / V           Select all / Copy / Paste in Search\n"
            L"  Ctrl + Backspace         Delete previous word in Search\n"
            L"  Ctrl + Alt + T           Toggle Windows Taskbar (with watchdog)\n"
            L"  Ctrl + Alt + Shift + Q   Quit & Restore Windows Taskbar\n\n"
            L"  Drag any Widget          Move independently (magnetic snapping!)\n"
            L"  Scroll on Menu Volume    Adjust master volume\n"
            L"  Click Running Dock Icon  Focus / Restore / Minimize window\n"
            L"  Right-click Dock Icon    Focus / Minimize / Open New / Close\n"
            L"  System Tray Icon         Quick Panel, Styles, Reload, Show Taskbar",
            L"BLAST UI Shortcuts", MB_OK | MB_ICONINFORMATION | MB_TOPMOST);
    }

    void ShowAbout() {
        wchar_t dupBuf[128]{};
        if (gfx.usingLiveCapture) swprintf_s(dupBuf, L"DXGI Desktop Duplication (live)");
        else if (gfx.dupPermanentFail) swprintf_s(dupBuf, L"Fallback wallpaper (DXGI 0x%08lX)", static_cast<unsigned long>(gfx.lastDupHr));
        else swprintf_s(dupBuf, L"Fallback ambient wallpaper");
        std::wstring msg =
            std::wstring(kAppFullName) + L"\n"
            L"Version " + kAppVersion + L" (Native Liquid Glass Desktop Shell)\n\n"
            L"GPU: " + gfx.gpuName + L"\n"
            L"Desktop Capture: " + dupBuf + L"\n"
            L"Brightness Control: " + (bright.hardwareSupported ? L"DDC/CI Hardware" : L"Display Software Fallback") + L"\n"
            L"Shader: " + gfx.shaderStatus + L" (preset: " + P().name + L")\n"
            L"Settings: " + (settingsPath.empty() ? GetSettingsPath() : settingsPath) + L"\n\n"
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
        AppendMenuW(m, MF_STRING, CMD_ABOUT, L"About BLAST UI v6.0...");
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
        AppendMenuW(m, MF_STRING, CMD_ABOUT, L"About BLAST UI v6.0...");
        SetForegroundWindow(owner);
        TrackPopupMenu(m, TPM_LEFTALIGN | TPM_TOPALIGN, screenPt.x, screenPt.y, 0, owner, nullptr);
        DestroyMenu(m);
    }

    // ---------- Shared Direct2D Drawing Helpers (Zero-churn cached solid brush!) ----------
    void FillRound(ID2D1DeviceContext* dc, float x, float y, float w, float h, float r, D2D1_COLOR_F col) {
        if (w <= 0 || h <= 0) return;
        if (auto* br = GetSolidBrush(dc, col)) {
            dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), r, r), br);
        }
    }
    void StrokeRound(ID2D1DeviceContext* dc, float x, float y, float w, float h, float r, D2D1_COLOR_F col, float sw = 1.0f) {
        if (w <= 0 || h <= 0) return;
        if (auto* br = GetSolidBrush(dc, col)) {
            dc->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), r, r), br, sw);
        }
    }
    // Signature directional Liquid Glass rim: delicate dark outer bezel + bright top-left specular + cyan/violet caustic bottom-right!
    void StrokeGlassRim(ID2D1DeviceContext* dc, float x, float y, float w, float h, float r, float sw = 1.25f, bool strong = false) {
        if (w <= 0 || h <= 0) return;
        // Subtle outer micro-bezel gives crisp physical edge separation in both Dark & Light Mode
        if (auto* obr = GetSolidBrush(dc, darkMode ? D2D1::ColorF(0.00f, 0.01f, 0.04f, strong ? 0.42f : 0.28f)
                                                   : D2D1::ColorF(0.05f, 0.12f, 0.26f, strong ? 0.16f : 0.11f))) {
            dc->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x - 0.5f, y - 0.5f, x + w + 0.5f, y + h + 0.5f), r + 0.5f, r + 0.5f), obr, 0.9f);
        }
        if (auto* lg = GetRimBrush(dc, darkMode, strong, D2D1::Point2F(x, y), D2D1::Point2F(x + w, y + h))) {
            dc->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), r, r), lg, sw);
        }
    }
    void FillSpecularTop(ID2D1DeviceContext* dc, float x, float y, float w, float h, float r, float topAlpha = 0.22f) {
        if (w <= 0 || h <= 0 || topAlpha <= 0.001f) return;
        if (auto* lg = GetSpecBrush(dc, D2D1::Point2F(x, y), D2D1::Point2F(x, y + h), topAlpha)) {
            dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), r, r), lg);
        }
    }
    void FillGradientBar(ID2D1DeviceContext* dc, float x, float y, float w, float h, float r,
                         D2D1_COLOR_F c0, D2D1_COLOR_F c1, bool diag = false) {
        if (w <= 0 || h <= 0) return;
        D2D1_GRADIENT_STOP stops[2] = { { 0.0f, c0 }, { 1.0f, c1 } };
        ID2D1GradientStopCollection* gsc = nullptr;
        if (SUCCEEDED(dc->CreateGradientStopCollection(stops, 2, &gsc))) {
            ID2D1LinearGradientBrush* lg = nullptr;
            D2D1_POINT_2F p1 = diag ? D2D1::Point2F(x + w, y + h) : D2D1::Point2F(x + w, y);
            if (SUCCEEDED(dc->CreateLinearGradientBrush(
                    D2D1::LinearGradientBrushProperties(D2D1::Point2F(x, y), p1),
                    gsc, &lg))) {
                dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), r, r), lg);
                lg->Release();
            }
            gsc->Release();
        }
    }
    void FillRadialGlow(ID2D1DeviceContext* dc, float cx, float cy, float rx, float ry, D2D1_COLOR_F c0, D2D1_COLOR_F c1) {
        D2D1_GRADIENT_STOP stops[2] = { { 0.0f, c0 }, { 1.0f, c1 } };
        ID2D1GradientStopCollection* gsc = nullptr;
        if (SUCCEEDED(dc->CreateGradientStopCollection(stops, 2, &gsc))) {
            ID2D1RadialGradientBrush* rg = nullptr;
            if (SUCCEEDED(dc->CreateRadialGradientBrush(
                    D2D1::RadialGradientBrushProperties(D2D1::Point2F(cx, cy), D2D1::Point2F(0, 0), rx, ry),
                    gsc, &rg))) {
                dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), rx, ry), rg);
                rg->Release();
            }
            gsc->Release();
        }
    }
    void DrawTxt(ID2D1DeviceContext* dc, const std::wstring& s, IDWriteTextFormat* fmt,
                 float x, float y, float w, float h, D2D1_COLOR_F col) {
        if (!fmt || s.empty()) return;
        if (auto* br = GetSolidBrush(dc, col)) {
            dc->DrawTextW(s.c_str(), static_cast<UINT32>(s.size()), fmt, D2D1::RectF(x, y, x + w, y + h), br, D2D1_DRAW_TEXT_OPTIONS_CLIP);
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
    void DrawKeycap(ID2D1DeviceContext* dc, const std::wstring& txt, float x, float y, float w, float h, const ThemePalette& th) {
        FillRound(dc, x, y, w, h, 4.5f * dpr, D2D1::ColorF(darkMode ? 1.f : 0.06f, darkMode ? 1.f : 0.14f, darkMode ? 1.f : 0.28f, darkMode ? 0.16f : 0.12f));
        StrokeRound(dc, x + 0.5f, y + 0.5f, w - 1.f, h - 1.f, 4.5f * dpr, th.rim, 0.8f);
        DrawTxtCentered(dc, txt, gfx.fKey, x, y, w, h, th.textPrimary);
    }
    void DrawBatteryGlyph(ID2D1DeviceContext* dc, float x, float y, int pct, bool charging, const ThemePalette& th) {
        float bw = 20.f * dpr, bh = 10.5f * dpr;
        StrokeRound(dc, x, y, bw, bh, 2.8f * dpr, th.textSecondary, 1.15f);
        // Terminal nub
        FillRound(dc, x + bw + 1.f * dpr, y + 3.f * dpr, 2.0f * dpr, 4.5f * dpr, 1.0f * dpr, th.textSecondary);
        int p = ClampBatteryPct(pct);
        float maxFw = bw - 4.0f * dpr;
        float fw = std::max(2.0f * dpr, maxFw * (static_cast<float>(p) / 100.0f));
        D2D1_COLOR_F fcol = charging ? D2D1::ColorF(0.24f, 0.90f, 0.54f, 0.98f)
                          : (p <= 20) ? D2D1::ColorF(1.00f, 0.34f, 0.34f, 0.98f)
                          : (p <= 40) ? D2D1::ColorF(1.00f, 0.78f, 0.24f, 0.98f)
                                      : th.textPrimary;
        FillRound(dc, x + 2.0f * dpr, y + 2.0f * dpr, fw, bh - 4.0f * dpr, 1.4f * dpr, fcol);
    }
    void DrawArcGauge(ID2D1DeviceContext* dc, float cx, float cy, float rad, float sw,
                      int pct, D2D1_COLOR_F c0, D2D1_COLOR_F c1,
                      const std::wstring& valStr, const std::wstring& lblStr, const ThemePalette& th) {
        // Subtle inner disc keeps gauge readout crisp over bright wallpaper highlights
        if (auto* dbr = GetSolidBrush(dc, darkMode ? D2D1::ColorF(0.02f, 0.04f, 0.10f, 0.36f)
                                                   : D2D1::ColorF(1.00f, 1.00f, 1.00f, 0.24f))) {
            dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), rad - sw * 0.45f, rad - sw * 0.45f), dbr);
        }
        // Track ring
        if (auto* tbr = GetSolidBrush(dc, th.trackBg)) {
            dc->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), rad, rad), tbr, sw);
        }
        float sweep = GaugeSweepDeg(pct);
        if (sweep > 1.0f && gfx.d2dFactory) {
            constexpr float kPi = 3.14159265f;
            float a0 = -kPi * 0.5f;
            float a1 = a0 + sweep * (kPi / 180.0f);
            D2D1_POINT_2F p0{ cx + rad * cosf(a0), cy + rad * sinf(a0) };
            D2D1_POINT_2F p1{ cx + rad * cosf(a1), cy + rad * sinf(a1) };
            ID2D1PathGeometry* geo = nullptr;
            if (SUCCEEDED(gfx.d2dFactory->CreatePathGeometry(&geo))) {
                ID2D1GeometrySink* sink = nullptr;
                if (SUCCEEDED(geo->Open(&sink))) {
                    sink->BeginFigure(p0, D2D1_FIGURE_BEGIN_HOLLOW);
                    D2D1_ARC_SIZE arcSz = sweep > 180.0f ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL;
                    sink->AddArc(D2D1::ArcSegment(p1, D2D1::SizeF(rad, rad), 0.0f, D2D1_SWEEP_DIRECTION_CLOCKWISE, arcSz));
                    sink->EndFigure(D2D1_FIGURE_END_OPEN);
                    sink->Close();
                    sink->Release();
                    D2D1_GRADIENT_STOP stops[2] = { { 0.0f, c0 }, { 1.0f, c1 } };
                    ID2D1GradientStopCollection* gsc = nullptr;
                    if (SUCCEEDED(dc->CreateGradientStopCollection(stops, 2, &gsc))) {
                        ID2D1LinearGradientBrush* lg = nullptr;
                        if (SUCCEEDED(dc->CreateLinearGradientBrush(
                                D2D1::LinearGradientBrushProperties(D2D1::Point2F(cx - rad, cy - rad), D2D1::Point2F(cx + rad, cy + rad)),
                                gsc, &lg))) {
                            dc->DrawGeometry(geo, lg, sw, gfx.roundCap);
                            lg->Release();
                        }
                        gsc->Release();
                    }
                }
                geo->Release();
            }
        }
        DrawTxtCentered(dc, valStr, gfx.fStatNum, cx - rad, cy - 10 * dpr, rad * 2.f, 20 * dpr, th.textPrimary);
        auto wb = GetWidgetContentBounds(dpr);
        float lblY = cy + (wb.statusLblTop - wb.statusGaugeCy);
        DrawTxtCentered(dc, lblStr, gfx.fMicro, cx - rad - 8 * dpr, lblY, (rad + 8 * dpr) * 2.f, wb.statusLblH, th.textMuted);
    }

    void DrawDockIconOrBadge(ID2D1DeviceContext* dc, const DockItem& it, float ix, float iy, float sz) {
        // Subtle grounded ambient shadow underneath every dock icon
        FillRadialGlow(dc, ix + sz * 0.5f, iy + sz * 0.94f, sz * 0.42f, sz * 0.10f,
                       D2D1::ColorF(0, 0, 0, darkMode ? 0.36f : 0.22f), D2D1::ColorF(0, 0, 0, 0.0f));
        if (it.bmp) {
            if (it.isRunningEntry && gfx.d2dFactory) {
                float pad = sz * 0.05f, bs = sz * 0.90f, r = sz * 0.23f;
                ID2D1RoundedRectangleGeometry* clip = nullptr;
                if (SUCCEEDED(gfx.d2dFactory->CreateRoundedRectangleGeometry(
                        D2D1::RoundedRect(D2D1::RectF(ix + pad, iy + pad, ix + pad + bs, iy + pad + bs), r, r), &clip))) {
                    FillRound(dc, ix + pad, iy + pad, bs, bs, r, D2D1::ColorF(0.10f, 0.14f, 0.22f, 0.65f));
                    dc->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), clip), nullptr);
                    dc->DrawBitmap(it.bmp, D2D1::RectF(ix + pad + sz * 0.06f, iy + pad + sz * 0.06f, ix + pad + bs - sz * 0.06f, iy + pad + bs - sz * 0.06f));
                    dc->PopLayer();
                    clip->Release();
                    FillSpecularTop(dc, ix + pad + 1.f, iy + pad + 1.f, bs - 2.f, bs * 0.42f, r, 0.24f);
                    StrokeGlassRim(dc, ix + pad + 0.5f, iy + pad + 0.5f, bs - 1.f, bs - 1.f, r, 1.0f, false);
                    return;
                }
            }
            dc->DrawBitmap(it.bmp, D2D1::RectF(ix, iy, ix + sz, iy + sz));
            return;
        }
        float pad = sz * 0.05f, bs = sz * 0.90f, r = sz * 0.24f;
        float bx = ix + pad, by = iy + pad;
        float cx = bx + bs * 0.5f, cy = by + bs * 0.5f;

        if (it.iconPath == L"#stock:settings") {
            // Anodized brushed-aluminum macOS-style Settings squircle
            FillGradientBar(dc, bx, by, bs, bs, r,
                            D2D1::ColorF(0.56f, 0.62f, 0.70f, 0.98f), D2D1::ColorF(0.24f, 0.28f, 0.36f, 0.98f), true);
            FillRadialGlow(dc, cx, cy * 0.99f, bs * 0.46f, bs * 0.46f,
                           D2D1::ColorF(0.86f, 0.90f, 0.96f, 0.22f), D2D1::ColorF(0.10f, 0.12f, 0.16f, 0.0f));
            FillSpecularTop(dc, bx + 1.f, by + 1.f, bs - 2.f, bs * 0.48f, r, 0.36f);
            // Recessed gear backing ring
            if (auto* br = GetSolidBrush(dc, D2D1::ColorF(0.12f, 0.15f, 0.20f, 0.52f))) {
                dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), bs * 0.34f, bs * 0.34f), br);
            }
            if (auto* br = GetSolidBrush(dc, D2D1::ColorF(0.92f, 0.95f, 0.99f, 0.96f))) {
                for (int t = 0; t < 8; ++t) {
                    float a = t * (3.14159265f / 4.0f);
                    float tx = cx + cosf(a) * bs * 0.26f;
                    float ty = cy + sinf(a) * bs * 0.26f;
                    dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(tx, ty), bs * 0.075f, bs * 0.075f), br);
                }
                dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), bs * 0.24f, bs * 0.24f), br);
            }
            if (auto* br = GetSolidBrush(dc, D2D1::ColorF(0.18f, 0.22f, 0.29f, 0.98f))) {
                dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), bs * 0.115f, bs * 0.115f), br);
            }
            if (auto* br = GetSolidBrush(dc, D2D1::ColorF(0.82f, 0.88f, 0.96f, 0.34f))) {
                dc->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), bs * 0.115f, bs * 0.115f), br, 1.0f);
            }
            StrokeGlassRim(dc, bx + 0.5f, by + 0.5f, bs - 1.f, bs - 1.f, r, 1.2f, true);
            return;
        }
        if (it.iconPath == L"#stock:search") {
            // Sapphire liquid-glass Spotlight squircle with chrome magnifier + glass lens sheen
            FillGradientBar(dc, bx, by, bs, bs, r,
                            D2D1::ColorF(0.14f, 0.68f, 1.00f, 0.98f), D2D1::ColorF(0.05f, 0.32f, 0.88f, 0.98f), true);
            FillRadialGlow(dc, cx - bs * 0.10f, cy - bs * 0.10f, bs * 0.44f, bs * 0.44f,
                           D2D1::ColorF(0.56f, 0.92f, 1.00f, 0.45f), D2D1::ColorF(0.05f, 0.32f, 0.88f, 0.0f));
            FillSpecularTop(dc, bx + 1.f, by + 1.f, bs - 2.f, bs * 0.50f, r, 0.38f);
            float lx = cx - bs * 0.07f, ly = cy - bs * 0.07f, lr = bs * 0.20f;
            if (auto* lbr = GetSolidBrush(dc, D2D1::ColorF(1, 1, 1, 0.18f))) {
                dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(lx, ly), lr, lr), lbr);
            }
            if (auto* br = GetSolidBrush(dc, D2D1::ColorF(1, 1, 1, 0.98f))) {
                dc->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(lx, ly), lr, lr), br, bs * 0.072f);
                dc->DrawLine(D2D1::Point2F(lx + lr * 0.72f, ly + lr * 0.72f),
                             D2D1::Point2F(cx + bs * 0.28f, cy + bs * 0.28f), br, bs * 0.088f, gfx.roundCap);
            }
            // Tiny glass reflection dot inside lens
            if (auto* gbr = GetSolidBrush(dc, D2D1::ColorF(1, 1, 1, 0.72f))) {
                dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(lx - lr * 0.34f, ly - lr * 0.34f), lr * 0.19f, lr * 0.14f), gbr);
            }
            StrokeGlassRim(dc, bx + 0.5f, by + 0.5f, bs - 1.f, bs - 1.f, r, 1.2f, true);
            return;
        }
        if (it.iconPath == L"#stock:panel") {
            // Iconic macOS Control Center squircle with two authentic mini toggle switches!
            FillGradientBar(dc, bx, by, bs, bs, r,
                            D2D1::ColorF(0.46f, 0.32f, 0.98f, 0.98f), D2D1::ColorF(0.22f, 0.14f, 0.66f, 0.98f), true);
            FillRadialGlow(dc, cx - bs * 0.15f, cy - bs * 0.20f, bs * 0.48f, bs * 0.48f,
                           D2D1::ColorF(0.76f, 0.60f, 1.00f, 0.36f), D2D1::ColorF(0.22f, 0.14f, 0.66f, 0.0f));
            FillSpecularTop(dc, bx + 1.f, by + 1.f, bs - 2.f, bs * 0.48f, r, 0.34f);
            float tw = bs * 0.62f, th = bs * 0.24f, tx = cx - tw * 0.5f;
            float t1y = cy - th - bs * 0.045f, t2y = cy + bs * 0.045f;
            // Top switch: ON (bright white glass capsule, thumb on right)
            FillRound(dc, tx, t1y, tw, th, th * 0.5f, D2D1::ColorF(1, 1, 1, 0.32f));
            StrokeRound(dc, tx + 0.5f, t1y + 0.5f, tw - 1.f, th - 1.f, th * 0.5f, D2D1::ColorF(1, 1, 1, 0.54f), 0.9f);
            float kr = th - bs * 0.06f;
            FillRound(dc, tx + tw - kr - bs * 0.03f, t1y + bs * 0.03f, kr, kr, kr * 0.5f, D2D1::ColorF(1, 1, 1, 0.98f));
            // Bottom switch: OFF (dimmed track, thumb on left)
            FillRound(dc, tx, t2y, tw, th, th * 0.5f, D2D1::ColorF(1, 1, 1, 0.18f));
            StrokeRound(dc, tx + 0.5f, t2y + 0.5f, tw - 1.f, th - 1.f, th * 0.5f, D2D1::ColorF(1, 1, 1, 0.36f), 0.9f);
            FillRound(dc, tx + bs * 0.03f, t2y + bs * 0.03f, kr, kr, kr * 0.5f, D2D1::ColorF(1, 1, 1, 0.92f));
            StrokeGlassRim(dc, bx + 0.5f, by + 0.5f, bs - 1.f, bs - 1.f, r, 1.2f, true);
            return;
        }
        // Fallback generic glossy squircle
        FillGradientBar(dc, bx, by, bs, bs, r,
                        D2D1::ColorF(0.18f, 0.50f, 0.94f, 0.96f), D2D1::ColorF(0.08f, 0.34f, 0.80f, 0.96f), true);
        FillSpecularTop(dc, bx + 1.f, by + 1.f, bs - 2.f, bs * 0.50f, r, 0.32f);
        StrokeGlassRim(dc, bx + 0.5f, by + 0.5f, bs - 1.f, bs - 1.f, r, 1.2f, true);
        DrawTxtCentered(dc, L"\uE71D", gfx.fIcon, ix, iy, sz, sz, D2D1::ColorF(1, 1, 1, 0.98f));
    }

    // ---------- Shared Menu Bar Geometry (right-to-left anchored so zero overlap at any DPI!) ----------
    struct MenuSlot { float x, w; };
    void GetMenuSlots(float W, MenuSlot slots[8]) const {
        float px = 10.f * dpr;
        float txW = std::clamp(gfx.MeasureTextWidth(activeTitle, gfx.fMenuBold, 160.f * dpr) + 18.f * dpr, 76.f * dpr, 160.f * dpr);
        slots[0] = { px + 8.f * dpr, 32.f * dpr + txW }; // App mark + active title
        float cx = slots[0].x + slots[0].w + 6.f * dpr;
        slots[1] = { cx, 58.f * dpr }; cx += 60.f * dpr; // Search
        slots[2] = { cx, 52.f * dpr }; cx += 54.f * dpr; // Panel
        slots[3] = { cx, 64.f * dpr }; cx += 66.f * dpr; // Widgets
        slots[4] = { cx, 46.f * dpr };                   // Help
        // Right side anchored backwards from clock edge (W - 22)
        float rightEdge = W - 22.f * dpr;
        float clkW = 136.f * dpr;
        float batW = (stats.batteryPct >= 0) ? 62.f * dpr : 0.f;
        float iconAnchor = rightEdge - clkW - 12.f * dpr - batW - 8.f * dpr;
        slots[7] = { iconAnchor - 26.f * dpr, 26.f * dpr };      // Wi-Fi
        slots[6] = { iconAnchor - 54.f * dpr, 26.f * dpr };      // Volume
        slots[5] = { iconAnchor - 82.f * dpr, 26.f * dpr };      // Search icon
    }

    // ---------- 1. Render Top Liquid-Glass Menu Bar ----------
    void RenderMenuBarContent(GlassSurface& s, ID2D1DeviceContext* dc, float px, float py, float pw, float ph, float W) {
        auto th = T();
        FillSpecularTop(dc, px + 1.f, py + 1.f, pw - 2.f, ph * 0.58f, 15.f * dpr, darkMode ? 0.16f : 0.44f);
        StrokeGlassRim(dc, px + 0.5f, py + 0.5f, pw - 1.f, ph - 1.f, 15.f * dpr, 1.15f, false);

        MenuSlot slots[8]{};
        GetMenuSlots(W, slots);

        // Hover & active pills
        for (int i = 0; i < 8; ++i) {
            float amt = menuHoverAnim[i];
            if (i == 1 && showSearch) amt = std::max(amt, 0.90f);
            if (i == 2 && showPanel)  amt = std::max(amt, 0.90f);
            if (amt > 0.01f) {
                D2D1_COLOR_F hp = th.hoverPill;
                hp.a *= amt;
                FillRound(dc, slots[i].x, py + 3.5f * dpr, slots[i].w, ph - 7.f * dpr, 8.f * dpr, hp);
                if ((i == 1 && showSearch) || (i == 2 && showPanel) || amt > 0.65f) {
                    StrokeRound(dc, slots[i].x + 0.5f, py + 4.f * dpr, slots[i].w - 1.f, ph - 8.f * dpr, 8.f * dpr, th.rim, 0.8f);
                }
            }
        }

        // Left: Glossy squircle BLAST UI mark + Active App + Menu links
        float mx = px + 11 * dpr, my = py + 4.5f * dpr, ms = 21 * dpr;
        FillGradientBar(dc, mx, my, ms, ms, 6.5f * dpr,
                        D2D1::ColorF(0.16f, 0.72f, 1.00f, 0.98f), D2D1::ColorF(0.24f, 0.34f, 0.98f, 0.98f), true);
        FillSpecularTop(dc, mx + 1, my + 1, ms - 2, ms * 0.5f, 6.f * dpr, 0.36f);
        StrokeGlassRim(dc, mx + 0.5f, my + 0.5f, ms - 1, ms - 1, 6.5f * dpr, 0.9f, false);
        DrawTxtCentered(dc, L"B", gfx.fMenuBold, mx, my, ms, ms, D2D1::ColorF(1, 1, 1, 1));
        DrawTxt(dc, activeTitle, gfx.fMenuBold, px + 39 * dpr, py, slots[0].w - 30.f * dpr, ph, th.textPrimary);

        DrawTxtCentered(dc, L"Search",  gfx.fMenu, slots[1].x, py, slots[1].w, ph, th.textSecondary);
        DrawTxtCentered(dc, L"Panel",   gfx.fMenu, slots[2].x, py, slots[2].w, ph, th.textSecondary);
        DrawTxtCentered(dc, L"Widgets", gfx.fMenu, slots[3].x, py, slots[3].w, ph, th.textSecondary);
        DrawTxtCentered(dc, L"Help",    gfx.fMenu, slots[4].x, py, slots[4].w, ph, th.textSecondary);

        // Right: Quiet indicator + icons + Battery glyph & % + subtle divider + Clock
        SYSTEMTIME st{}; GetLocalTime(&st);
        const wchar_t* days[] = { L"Sun",L"Mon",L"Tue",L"Wed",L"Thu",L"Fri",L"Sat" };
        const wchar_t* mons[] = { L"",L"Jan",L"Feb",L"Mar",L"Apr",L"May",L"Jun",L"Jul",L"Aug",L"Sep",L"Oct",L"Nov",L"Dec" };
        wchar_t clk[64]{};
        swprintf_s(clk, L"%s %s %d  %02d:%02d", days[st.wDayOfWeek], mons[st.wMonth], st.wDay, st.wHour, st.wMinute);
        float rightEdge = W - 22.f * dpr;
        float clkX = rightEdge - 136.f * dpr;
        DrawTxt(dc, clk, gfx.fMenuBold, clkX, py, 136.f * dpr, ph, th.textPrimary);

        // Subtle vertical divider before clock
        FillRound(dc, clkX - 8.f * dpr, py + 7.f * dpr, 1.0f * dpr, ph - 14.f * dpr, 0.5f, th.divider);

        if (stats.batteryPct >= 0) {
            float bx = clkX - 68.f * dpr;
            DrawBatteryGlyph(dc, bx, py + (ph - 10.5f * dpr) * 0.5f, stats.batteryPct, stats.charging, th);
            wchar_t bat[32]{}; swprintf_s(bat, L"%d%%", stats.batteryPct);
            DrawTxt(dc, bat, gfx.fSmall, bx + 25.f * dpr, py, 34.f * dpr, ph, th.textSecondary);
        }
        DrawTxt(dc, L"\uE721", gfx.fIconSm, slots[5].x, py, slots[5].w, ph, th.textPrimary);
        DrawTxt(dc, muted ? L"\uE74F" : L"\uE767", gfx.fIconSm, slots[6].x, py, slots[6].w, ph, th.textPrimary);
        DrawTxt(dc, wifiOnline ? L"\uE701" : L"\uE871", gfx.fIconSm, slots[7].x, py, slots[7].w, ph,
                wifiOnline ? th.textPrimary : D2D1::ColorF(1.0f, 0.45f, 0.38f, 0.94f));
        if (quietMode) {
            DrawTxt(dc, L"\uE708", gfx.fIconSm, slots[5].x - 26.f * dpr, py, 24.f * dpr, ph, D2D1::ColorF(0.68f, 0.56f, 1.0f, 0.98f));
        }
        (void)s;
    }

    void RenderMenuBar(GlassSurface& s, float ox, float oy) {
        auto th = T();
        float W = static_cast<float>(s.w), H = static_cast<float>(s.h);
        float px = 10.f * dpr, py = 4.f * dpr, pw = W - 20.f * dpr, ph = H - 8.f * dpr;
        gfx.BeginGlassPass(s);
        gfx.DrawGlassRect(s, px, py, pw, ph, 14.f, ox, oy, dpr, P(), 0.98f,
                          darkMode ? 0.42f : 0.28f, 12.f, 0, 0, 0, th.menuKit, th.menuStrength, 0.24f, 3.0f,
                          0, 0, 0, 1.0f, darkMode ? kDarkGlassTint : nullptr);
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
        float baseIcon = 48.f * dpr, gap = 10.f * dpr, padX = kDockPadXLogical * dpr, divW = 16.f * dpr;
        dockH = kDockPillHLogical * dpr;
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
        gfx.DrawGlassRect(s, dockX, dockY, dockW, dockH, 24.f, ox, oy, dpr, P(), 0.99f,
                          darkMode ? 0.34f : 0.14f, 10.f, 0, 0, 0, th.dockKit, darkMode ? 0.22f : 0.54f, 0.30f, 7.0f,
                          0, 0, 0, 1.0f, darkMode ? kDarkGlassTint : nullptr);

        // Hover tooltip pill using shared GetDockTooltipRect() & shader/glass.hlsl speech bubble (shape = 3.0)!
        float tipX = 0, tipY = 0, tipW = 0, tipH = 26.f * dpr, tailOff = 0.f;
        if (dockHover >= 0 && dockHover < n) {
            GetDockTooltipRect(W, H, tipX, tipY, tipW, tipH, tailOff);
            gfx.DrawGlassRect(s, tipX, tipY, tipW, tipH, 12.f, ox, oy, dpr, P(), 0.99f,
                              darkMode ? 0.52f : 0.22f, 10.f, 0, 0, 0, th.bubbleKit, darkMode ? 0.20f : 0.72f,
                              0.24f, 3.0f, 3.0f, tailOff, 6.0f, 1.0f, darkMode ? kDarkGlassTint : nullptr);
        }
        gfx.EndGlassPass();

        auto* dc = s.d2dCtx;
        dc->SetTarget(s.d2dTarget);
        dc->BeginDraw();
        FillSpecularTop(dc, dockX + 1.f, dockY + 1.f, dockW - 2.f, dockH * 0.48f, 24.f * dpr, darkMode ? 0.12f : 0.44f);
        StrokeGlassRim(dc, dockX + 0.5f, dockY + 0.5f, dockW - 1.f, dockH - 1.f, 24.f * dpr, 1.35f, true);

        // Divider between pinned apps and live running windows
        if (hasDiv && pinCount > 0 && pinCount < n) {
            float divX = (centers[pinCount - 1] + centers[pinCount]) * 0.5f;
            FillRound(dc, divX - 0.75f * dpr, dockY + 14.f * dpr, 1.5f * dpr, dockH - 28.f * dpr, 1.f, th.divider);
        }

        for (int i = 0; i < n; ++i) {
            const auto& it = dock[i];
            float cx = centers[i];
            float sz = baseIcon * it.scale;
            float lift = (it.scale - 1.0f) * 18.f * dpr;
            float ix = cx - sz * 0.5f;
            float iy = dockY + dockH - 15.f * dpr - sz - lift - it.bounce * dpr;

            DrawDockIconOrBadge(dc, it, ix, iy, sz);

            // Active / focused indicator pill dot (clean clearance below icons!)
            if (it.isActive || it.isFocused || i == dockHover) {
                float dotW = it.isFocused ? 14.f * dpr : 5.f * dpr;
                float dotH = 4.2f * dpr;
                D2D1_COLOR_F dcCol = it.isFocused
                    ? D2D1::ColorF(0.36f, 0.80f, 1.0f, 1.0f)
                    : (darkMode ? D2D1::ColorF(1, 1, 1, i == dockHover ? 0.96f : 0.76f)
                                : D2D1::ColorF(0.06f, 0.22f, 0.48f, i == dockHover ? 0.96f : 0.72f));
                FillRound(dc, cx - dotW * 0.5f, dockY + dockH - 8.f * dpr, dotW, dotH, 2.1f * dpr, dcCol);
            }
        }

        if (dockHover >= 0 && dockHover < n) {
            StrokeGlassRim(dc, tipX + 0.5f, tipY + 0.5f, tipW - 1.f, tipH - 1.f, 12.f * dpr, 1.0f, false);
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
        gfx.DrawGlassRect(s, pad, pad, cw, ch, 24.f, ox, oy, dpr, P(), 0.98f,
                          darkMode ? 0.44f : 0.18f, 14.f, hoverGlow * 0.22f, 0, 0,
                          th.panelKit, th.panelStrength, 0.30f, 6.0f,
                          0, 0, 0, 1.0f, darkMode ? kDarkGlassTint : nullptr);
        gfx.EndGlassPass();
    }

    void DrawClockWidgetContent(ID2D1DeviceContext* dc, float x, float y, float w, float h, const SYSTEMTIME& st) {
        auto th = T();
        auto wb = GetWidgetContentBounds(dpr);
        FillSpecularTop(dc, x + 1, y + 1, w - 2, h * 0.50f, 24.f * dpr, darkMode ? 0.20f : 0.48f);
        StrokeGlassRim(dc, x + 0.5f, y + 0.5f, w - 1, h - 1, 24.f * dpr, 1.25f, true);
        const wchar_t* days[] = { L"Sunday",L"Monday",L"Tuesday",L"Wednesday",L"Thursday",L"Friday",L"Saturday" };
        const wchar_t* mons[] = { L"",L"Jan",L"Feb",L"Mar",L"Apr",L"May",L"Jun",L"Jul",L"Aug",L"Sep",L"Oct",L"Nov",L"Dec" };
        wchar_t hm[16]{}, dt[64]{};
        swprintf_s(hm, L"%02d:%02d", st.wHour, st.wMinute);
        swprintf_s(dt, L"%s, %s %d", days[st.wDayOfWeek], mons[st.wMonth], st.wDay);
        // Generously spaced bold tabular clock above frosted date pill (zero overlap at any DPI)
        DrawTxt(dc, hm, gfx.fClock, x, y + wb.clockDigitsTop, w, wb.clockDigitsH, th.textPrimary);
        float pillW = 152.f * dpr, pillH = wb.clockPillH;
        float px = x + (w - pillW) * 0.5f, py = y + wb.clockPillTop;
        FillRound(dc, px, py, pillW, pillH, pillH * 0.5f,
                  darkMode ? D2D1::ColorF(1, 1, 1, 0.14f) : D2D1::ColorF(0.05f, 0.14f, 0.30f, 0.09f));
        StrokeRound(dc, px + 0.5f, py + 0.5f, pillW - 1, pillH - 1, pillH * 0.5f, th.rim, 0.8f);
        DrawTxtCentered(dc, dt, gfx.fDate, px, py, pillW, pillH, th.textSecondary);
    }

    void DrawStatusWidgetContent(ID2D1DeviceContext* dc, float x, float y, float w, float h) {
        auto th = T();
        auto wb = GetWidgetContentBounds(dpr);
        FillSpecularTop(dc, x + 1, y + 1, w - 2, h * 0.45f, 24.f * dpr, darkMode ? 0.20f : 0.48f);
        StrokeGlassRim(dc, x + 0.5f, y + 0.5f, w - 1, h - 1, 24.f * dpr, 1.25f, true);
        DrawTxt(dc, L"SYSTEM STATUS", gfx.fMicro, x + 16 * dpr, y + wb.statusHdrTop, 120 * dpr, wb.statusHdrH,
                darkMode ? D2D1::ColorF(0.66f, 0.88f, 1.0f, 0.94f) : D2D1::ColorF(0.06f, 0.34f, 0.78f, 0.94f));
        if (stats.ramTotalGB > 0.5f) {
            wchar_t mem[32]{};
            swprintf_s(mem, L"%.1f/%.0f GB", stats.ramUsedGB, stats.ramTotalGB);
            DWRITE_TEXT_ALIGNMENT prev = gfx.fMicro->GetTextAlignment();
            gfx.fMicro->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
            DrawTxt(dc, mem, gfx.fMicro, x + w - 98 * dpr, y + wb.statusHdrTop, 82 * dpr, wb.statusHdrH, th.textMuted);
            gfx.fMicro->SetTextAlignment(prev);
        }
        // Iconic 3-ring radial gauges (CPU, RAM, BAT or UP) with generous bottom margin
        float rad = wb.statusGaugeRad, sw = wb.statusGaugeSw;
        float cy = y + wb.statusGaugeCy;
        float span = (w - 32.f * dpr) / 3.f;
        float cx0 = x + 16.f * dpr + span * 0.5f;
        float cx1 = cx0 + span;
        float cx2 = cx1 + span;

        DrawArcGauge(dc, cx0, cy, rad, sw, stats.cpuPct,
                     D2D1::ColorF(0.28f, 0.82f, 1.00f, 0.98f), D2D1::ColorF(0.08f, 0.46f, 1.00f, 0.98f),
                     std::to_wstring(stats.cpuPct) + L"%", L"CPU", th);
        DrawArcGauge(dc, cx1, cy, rad, sw, stats.ramPct,
                     D2D1::ColorF(0.28f, 0.94f, 0.76f, 0.98f), D2D1::ColorF(0.08f, 0.72f, 0.58f, 0.98f),
                     std::to_wstring(stats.ramPct) + L"%", L"RAM", th);
        if (stats.batteryPct >= 0) {
            DrawArcGauge(dc, cx2, cy, rad, sw, stats.batteryPct,
                         D2D1::ColorF(0.72f, 0.96f, 0.44f, 0.98f), D2D1::ColorF(0.18f, 0.80f, 0.42f, 0.98f),
                         std::to_wstring(stats.batteryPct) + L"%", L"BAT", th);
        } else {
            ULONGLONG hrs = GetTickCount64() / 3600000ULL;
            DrawArcGauge(dc, cx2, cy, rad, sw, 100,
                         D2D1::ColorF(0.76f, 0.56f, 1.00f, 0.96f), D2D1::ColorF(0.46f, 0.34f, 0.98f, 0.96f),
                         std::to_wstring(hrs) + L"h", L"UPTIME", th);
        }
    }

    void DrawCalendarWidgetContent(ID2D1DeviceContext* dc, float x, float y, float w, float h, const SYSTEMTIME& st) {
        auto th = T();
        auto wb = GetWidgetContentBounds(dpr);
        FillSpecularTop(dc, x + 1, y + 1, w - 2, h * 0.36f, 24.f * dpr, darkMode ? 0.20f : 0.48f);
        StrokeGlassRim(dc, x + 0.5f, y + 0.5f, w - 1, h - 1, 24.f * dpr, 1.25f, true);
        const wchar_t* mons[] = { L"",L"JANUARY",L"FEBRUARY",L"MARCH",L"APRIL",L"MAY",L"JUNE",
                                  L"JULY",L"AUGUST",L"SEPTEMBER",L"OCTOBER",L"NOVEMBER",L"DECEMBER" };
        const wchar_t* shDays[] = { L"SUN",L"MON",L"TUE",L"WED",L"THU",L"FRI",L"SAT" };
        wchar_t hdr[48]{}, badge[24]{};
        swprintf_s(hdr, L"%s %d", mons[st.wMonth], st.wYear);
        swprintf_s(badge, L"%s %d", shDays[st.wDayOfWeek], st.wDay);
        DrawTxt(dc, hdr, gfx.fMicro, x + 16 * dpr, y + wb.calHdrTop, 140 * dpr, wb.calHdrH,
                darkMode ? D2D1::ColorF(0.62f, 0.88f, 1.0f, 0.98f) : D2D1::ColorF(0.06f, 0.38f, 0.88f, 0.98f));
        // Right-aligned mini today pill
        float bw = 52.f * dpr, bh = 16.f * dpr;
        FillRound(dc, x + w - bw - 14 * dpr, y + wb.calHdrTop + 1.f * dpr, bw, bh, bh * 0.5f,
                  D2D1::ColorF(0.10f, 0.54f, 1.00f, darkMode ? 0.42f : 0.22f));
        DrawTxtCentered(dc, badge, gfx.fKey, x + w - bw - 14 * dpr, y + wb.calHdrTop + 1.f * dpr, bw, bh,
                        darkMode ? D2D1::ColorF(0.92f, 0.97f, 1.0f, 0.98f) : D2D1::ColorF(0.06f, 0.32f, 0.78f, 0.98f));

        const wchar_t* dow[7] = { L"S",L"M",L"T",L"W",L"T",L"F",L"S" };
        float gridX = x + 14.f * dpr;
        float cellW = (w - 28.f * dpr) / 7.f;
        for (int c = 0; c < 7; ++c) {
            D2D1_COLOR_F dcCol = (c == 0 || c == 6)
                ? D2D1::ColorF(th.textMuted.r, th.textMuted.g, th.textMuted.b, th.textMuted.a * 0.72f)
                : th.textMuted;
            DrawTxtCentered(dc, dow[c], gfx.fMicro, gridX + c * cellW, y + wb.calDowTop, cellW, wb.calDowH, dcCol);
        }
        int dim = DaysInMonth(st.wYear, st.wMonth);
        int startDow = DayOfWeekForDate(st.wYear, st.wMonth, 1);
        int day = 1;
        for (int r = 0; r < 6 && day <= dim; ++r) {
            for (int c = 0; c < 7 && day <= dim; ++c) {
                if (r == 0 && c < startDow) continue;
                float cx = gridX + c * cellW;
                float cy = y + wb.calRow0Top + r * wb.calRowStep;
                if (day == st.wDay) {
                    float pill = 18.f * dpr;
                    float px = cx + (cellW - pill) * 0.5f, py = cy;
                    FillGradientBar(dc, px, py, pill, pill, pill * 0.5f,
                                    D2D1::ColorF(0.22f, 0.68f, 1.00f, 0.98f), D2D1::ColorF(0.06f, 0.40f, 0.96f, 0.98f), true);
                    StrokeRound(dc, px + 0.5f, py + 0.5f, pill - 1.f, pill - 1.f, pill * 0.5f, D2D1::ColorF(1, 1, 1, 0.55f), 0.9f);
                }
                D2D1_COLOR_F numCol = (day == st.wDay) ? D2D1::ColorF(1, 1, 1, 1)
                    : (c == 0 || c == 6) ? th.textSecondary : th.textPrimary;
                DrawTxtCentered(dc, std::to_wstring(day), gfx.fSmall, cx, cy, cellW, wb.calRowH, numCol);
                day++;
            }
        }
    }

    void DrawWeatherWidgetContent(ID2D1DeviceContext* dc, float x, float y, float w, float h,
                                  const std::wstring& temp, const std::wstring& cond, const std::wstring& detail,
                                  const std::wstring& glyph, bool ok) {
        auto th = T();
        auto wb = GetWidgetContentBounds(dpr);
        FillSpecularTop(dc, x + 1, y + 1, w - 2, h * 0.48f, 24.f * dpr, darkMode ? 0.20f : 0.48f);
        StrokeGlassRim(dc, x + 0.5f, y + 0.5f, w - 1, h - 1, 24.f * dpr, 1.25f, true);
        DrawTxt(dc, L"WEATHER", gfx.fMicro, x + 16 * dpr, y + wb.weatherHdrTop, 84 * dpr, wb.weatherHdrH,
                darkMode ? D2D1::ColorF(0.66f, 0.88f, 1.0f, 0.92f) : D2D1::ColorF(0.06f, 0.34f, 0.78f, 0.92f));
        // Strictly right-aligned Live / Refresh status badge with dynamically measured green dot!
        DWRITE_TEXT_ALIGNMENT prev = gfx.fMicro->GetTextAlignment();
        gfx.fMicro->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
        std::wstring stLbl = ok ? L"Live" : L"Refresh";
        DrawTxt(dc, stLbl, gfx.fMicro, x + w - 78 * dpr, y + wb.weatherHdrTop, 62 * dpr, wb.weatherHdrH, th.textMuted);
        gfx.fMicro->SetTextAlignment(prev);
        if (ok) {
            float liveW = gfx.MeasureTextWidth(stLbl, gfx.fMicro, 64.f * dpr);
            FillRound(dc, x + w - 16 * dpr - liveW - 11 * dpr, y + wb.weatherHdrTop + 5 * dpr, 6 * dpr, 6 * dpr, 3 * dpr, D2D1::ColorF(0.28f, 0.92f, 0.60f, 0.98f));
        }
        // Soft atmospheric halo behind weather glyph
        D2D1_COLOR_F glowInner = ok ? D2D1::ColorF(1.0f, 0.82f, 0.28f, darkMode ? 0.38f : 0.28f)
                                    : D2D1::ColorF(0.54f, 0.78f, 1.0f, 0.22f);
        FillRadialGlow(dc, x + 40 * dpr, y + 58 * dpr, 28 * dpr, 28 * dpr, glowInner, D2D1::ColorF(glowInner.r, glowInner.g, glowInner.b, 0.0f));
        DrawTxt(dc, glyph, gfx.fIconLg, x + 16 * dpr, y + 36 * dpr, 48 * dpr, 44 * dpr,
                ok ? (darkMode ? D2D1::ColorF(1.0f, 0.86f, 0.36f, 0.98f) : D2D1::ColorF(0.92f, 0.56f, 0.04f, 0.98f)) : th.textSecondary);
        DrawTxt(dc, temp, gfx.fTemp, x + 70 * dpr, y + wb.weatherTempTop, w - 84 * dpr, wb.weatherTempH, th.textPrimary);
        DrawTxt(dc, cond, gfx.fSmall, x + 72 * dpr, y + wb.weatherCondTop, w - 88 * dpr, wb.weatherCondH, th.textSecondary);
        if (!detail.empty()) {
            DrawTxt(dc, detail, gfx.fDetail, x + 72 * dpr, y + wb.weatherDetTop, w - 88 * dpr, wb.weatherDetH, th.textMuted);
        }
    }

    void RenderWidgetWin(WidgetWin& ww, int kind) {
        if (!ww.surf.hwnd || !ww.visible) return;
        float pad = kWidgetPadLogical * dpr;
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
            std::wstring tmp, cond, det, gl; bool ok = false;
            weather.Snapshot(tmp, cond, det, gl, ok);
            DrawWeatherWidgetContent(dc, pad, pad, cw, ch, tmp, cond, det, gl, ok);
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
        g.tileY0 = g.pad + 42.f * dpr;
        g.mediaY = g.tileY0 + 3 * (g.tileH + g.gap) + 2.f * dpr;
        g.mediaH = 66.f * dpr;
        g.sliderH = 54.f * dpr;
        g.brightY = g.mediaY + g.mediaH + g.gap;
        g.volY = g.brightY + g.sliderH + g.gap;
        g.actY = g.volY + g.sliderH + g.gap;
        g.actW = (g.innerW - g.gap * 2.f) / 3.f;
        g.actH = 34.f * dpr;
        return g;
    }

    // Shared exact hit-test / render rectangle for the 3 Quick Panel media transport buttons
    D2D1_RECT_F GetPanelMediaBtnRect(const PanelGeom& pg, float ix, float my, int i) const {
        float bx = ix + pg.innerW - 96.f * dpr + i * 29.f * dpr;
        float by = my + 16.f * dpr;
        float bs = 26.f * dpr;
        return D2D1::RectF(bx, by, bx + bs, by + bs);
    }

    void RenderQuickPanelGlass(GlassSurface& s, float qx, float qy, float qw, float qh, float ox, float oy,
                               float opacity, const PanelGeom& pg) {
        auto th = T();
        // Outer luminous liquid-glass container (deep smoked obsidian in Dark Mode)
        gfx.DrawGlassRect(s, qx, qy, qw, qh, 26.f, ox, oy, dpr, P(), opacity,
                          darkMode ? 0.56f : 0.18f, 20.f, 0, 0, 0,
                          th.panelKit, th.panelStrength, 0.36f, 9.0f,
                          0, 0, 0, 1.0f, darkMode ? kDarkGlassTint : nullptr);

        // 6 separate liquid-glass drop tiles!
        bool actives[6] = { wifiOnline, darkMode, quietMode, hideTaskbar, showWidgets, true };
        const float blueTint[3]   = { 0.08f, 0.50f, 1.00f };
        const float indigoTint[3] = { 0.24f, 0.44f, 0.98f };
        const float purpleTint[3] = { 0.54f, 0.30f, 0.98f };
        const float tealTint[3]   = { 0.04f, 0.72f, 0.68f };
        const float cyanTint[3]   = { 0.08f, 0.58f, 0.98f };
        const float* tints[6]     = { blueTint, indigoTint, purpleTint, tealTint, blueTint, cyanTint };

        for (int i = 0; i < 6; ++i) {
            int col = i % 2, row = i / 2;
            float tx = qx + (pg.innerX - pg.pad) + col * (pg.tileW + pg.gap);
            float ty = qy + (pg.tileY0 - pg.pad) + row * (pg.tileH + pg.gap);
            bool on = actives[i];
            float hover = panelTileHover[i];
            // Active tiles use rich translucent colored liquid-glass; Dark Mode inactive tiles use deep smoked obsidian glass for crisp AA+ contrast!
            float tileKit = (on || darkMode) ? 0.0f : th.tileKit;
            float tileTint = on ? (darkMode ? 0.62f : 0.56f) : (darkMode ? 0.68f : 0.20f);
            float tileKitStr = (on || darkMode) ? 0.0f : 0.30f;
            const float* tc = on ? tints[i] : (darkMode ? kDarkCardTint : nullptr);
            gfx.DrawGlassRect(s, tx, ty, pg.tileW, pg.tileH, 16.f, ox, oy, dpr, P(), opacity,
                              tileTint,
                              on ? 10.f : 14.f,
                              hover * 0.24f, 0, 0,
                              tileKit, tileKitStr,
                              0.20f, 3.0f, 0, 0, 0, 1.0f, tc);
        }

        // Now Playing drop glass card
        float ix = qx + (pg.innerX - pg.pad);
        float cardKit = darkMode ? 0.0f : th.tileKit;
        float cardTint = darkMode ? 0.66f : 0.20f;
        float cardKitStr = darkMode ? 0.0f : 0.32f;
        const float* cardCol = darkMode ? kDarkCardTint : nullptr;
        gfx.DrawGlassRect(s, ix, qy + (pg.mediaY - pg.pad), pg.innerW, pg.mediaH, 16.f, ox, oy, dpr, P(), opacity,
                          cardTint, 14.f, 0, 0, 0, cardKit, cardKitStr, 0.20f, 3.0f, 0, 0, 0, 1.0f, cardCol);
        // Brightness drop glass card
        gfx.DrawGlassRect(s, ix, qy + (pg.brightY - pg.pad), pg.innerW, pg.sliderH, 16.f, ox, oy, dpr, P(), opacity,
                          cardTint, 14.f, 0, 0, 0, cardKit, cardKitStr, 0.20f, 3.0f, 0, 0, 0, 1.0f, cardCol);
        // Volume drop glass card
        gfx.DrawGlassRect(s, ix, qy + (pg.volY - pg.pad), pg.innerW, pg.sliderH, 16.f, ox, oy, dpr, P(), opacity,
                          cardTint, 14.f, 0, 0, 0, cardKit, cardKitStr, 0.20f, 3.0f, 0, 0, 0, 1.0f, cardCol);
    }

    void RenderQuickPanelContent(ID2D1DeviceContext* dc, float qx, float qy, float qw, float qh, const PanelGeom& pg) {
        auto th = T();
        FillSpecularTop(dc, qx + 1, qy + 1, qw - 2, qh * 0.20f, 26.f * dpr, darkMode ? 0.12f : 0.44f);
        StrokeGlassRim(dc, qx + 0.5f, qy + 0.5f, qw - 1, qh - 1, 26.f * dpr, 1.35f, true);

        DrawTxt(dc, L"Quick Panel", gfx.fTitle, qx + 18 * dpr, qy + 11 * dpr, 160 * dpr, 24 * dpr, th.textPrimary);
        // Crisp glass version pill badge
        float vpW = 42.f * dpr, vpH = 18.f * dpr;
        float vpX = qx + qw - vpW - 14 * dpr, vpY = qy + 14 * dpr;
        FillRound(dc, vpX, vpY, vpW, vpH, vpH * 0.5f, D2D1::ColorF(darkMode ? 1.f : 0.08f, darkMode ? 1.f : 0.16f, darkMode ? 1.f : 0.30f, darkMode ? 0.12f : 0.10f));
        StrokeRound(dc, vpX + 0.5f, vpY + 0.5f, vpW - 1, vpH - 1, vpH * 0.5f, th.rim, 0.8f);
        DrawTxtCentered(dc, L"v6.0", gfx.fKey, vpX, vpY, vpW, vpH, th.textSecondary);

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
            D2D1::ColorF(0.18f, 0.64f, 1.00f, 0.96f),
            D2D1::ColorF(0.28f, 0.54f, 1.00f, 0.96f),
            D2D1::ColorF(0.68f, 0.44f, 1.00f, 0.96f),
            D2D1::ColorF(0.12f, 0.84f, 0.76f, 0.96f),
            D2D1::ColorF(0.20f, 0.66f, 1.00f, 0.96f),
            D2D1::ColorF(0.24f, 0.74f, 1.00f, 0.96f),
        };

        float ix = qx + (pg.innerX - pg.pad);
        for (int i = 0; i < 6; ++i) {
            int col = i % 2, row = i / 2;
            float tx = ix + col * (pg.tileW + pg.gap);
            float ty = qy + (pg.tileY0 - pg.pad) + row * (pg.tileH + pg.gap);
            bool on = actives[i];
            float hv = panelTileHover[i];
            FillSpecularTop(dc, tx + 1, ty + 1, pg.tileW - 2, pg.tileH * 0.50f, 16.f * dpr, on ? 0.24f : (darkMode ? 0.08f : 0.20f));
            StrokeGlassRim(dc, tx + 0.5f, ty + 0.5f, pg.tileW - 1, pg.tileH - 1, 16.f * dpr, 1.0f + hv * 0.25f, on);

            // Glossy circular icon orb
            float orb = 32.f * dpr;
            float oxOrb = tx + 9 * dpr, oyOrb = ty + (pg.tileH - orb) * 0.5f;
            D2D1_COLOR_F oc = on ? badgeCols[i] : D2D1::ColorF(1, 1, 1, darkMode ? 0.13f : 0.42f);
            FillRound(dc, oxOrb, oyOrb, orb, orb, orb * 0.5f, oc);
            if (on) {
                FillSpecularTop(dc, oxOrb + 1, oyOrb + 1, orb - 2, orb * 0.52f, orb * 0.5f, 0.36f);
                StrokeRound(dc, oxOrb + 0.5f, oyOrb + 0.5f, orb - 1, orb - 1, orb * 0.5f, D2D1::ColorF(1, 1, 1, 0.46f), 0.9f);
            }
            DrawTxtCentered(dc, glyphs[i], gfx.fIconSm, oxOrb, oyOrb, orb, orb,
                            on ? D2D1::ColorF(1, 1, 1, 1) : th.textPrimary);

            DrawTxt(dc, titles[i], gfx.fMenuBold, tx + 46 * dpr, ty + 10 * dpr, pg.tileW - 52 * dpr, 18 * dpr,
                    on ? D2D1::ColorF(1, 1, 1, 0.98f) : th.textPrimary);
            DrawTxt(dc, subs[i], gfx.fSmall, tx + 46 * dpr, ty + 28 * dpr, pg.tileW - 60 * dpr, 16 * dpr,
                    on ? D2D1::ColorF(0.92f, 0.96f, 1.0f, 0.90f) : th.textSecondary);
            if (i == 5) {
                DrawTxt(dc, L"\uE76C", gfx.fIconSm, tx + pg.tileW - 20 * dpr, ty + 18 * dpr, 14 * dpr, 18 * dpr,
                        D2D1::ColorF(1, 1, 1, 0.72f));
            }
        }

        // Now Playing glass card content with glossy art & live progress bar!
        float my = qy + (pg.mediaY - pg.pad);
        FillSpecularTop(dc, ix + 1, my + 1, pg.innerW - 2, pg.mediaH * 0.44f, 16.f * dpr, darkMode ? 0.08f : 0.38f);
        StrokeGlassRim(dc, ix + 0.5f, my + 0.5f, pg.innerW - 1, pg.mediaH - 1, 16.f * dpr, 1.0f, false);
        FillGradientBar(dc, ix + 10 * dpr, my + 11 * dpr, 38 * dpr, 38 * dpr, 11 * dpr,
                        D2D1::ColorF(1.00f, 0.36f, 0.56f, 0.98f), D2D1::ColorF(0.56f, 0.22f, 0.96f, 0.98f), true);
        FillSpecularTop(dc, ix + 11 * dpr, my + 12 * dpr, 36 * dpr, 18 * dpr, 10 * dpr, 0.30f);
        StrokeGlassRim(dc, ix + 10.5f * dpr, my + 11.5f * dpr, 37 * dpr, 37 * dpr, 11 * dpr, 0.9f, false);
        DrawTxtCentered(dc, L"\uEC4F", gfx.fIcon, ix + 10 * dpr, my + 11 * dpr, 38 * dpr, 38 * dpr, D2D1::ColorF(1, 1, 1, 1));
        DrawTxt(dc, media.title, gfx.fMenuBold, ix + 56 * dpr, my + 12 * dpr, pg.innerW - 156 * dpr, 18 * dpr, th.textPrimary);
        DrawTxt(dc, media.source, gfx.fDetail, ix + 56 * dpr, my + 30 * dpr, pg.innerW - 156 * dpr, 15 * dpr, th.textSecondary);
        const wchar_t* mg[3] = { L"\uE892", mediaPaused ? L"\uE768" : L"\uE769", L"\uE893" };
        for (int i = 0; i < 3; ++i) {
            D2D1_RECT_F mr = GetPanelMediaBtnRect(pg, ix, my, i);
            float bx = mr.left, by = mr.top, bs = mr.right - mr.left;
            bool isPlay = (i == 1);
            if (isPlay) {
                FillRound(dc, bx, by, bs, bs, bs * 0.5f,
                          D2D1::ColorF(darkMode ? 1.f : 0.08f, darkMode ? 1.f : 0.14f, darkMode ? 1.f : 0.28f,
                                       (darkMode ? 0.20f : 0.14f) + panelMediaHover[i] * 0.14f));
                StrokeRound(dc, bx + 0.5f, by + 0.5f, bs - 1, bs - 1, (bs - 1) * 0.5f, th.rim, 0.8f);
            } else if (panelMediaHover[i] > 0.01f) {
                D2D1_COLOR_F hc = th.hoverPill; hc.a *= (1.4f * panelMediaHover[i]);
                FillRound(dc, bx, by, bs, bs, bs * 0.5f, hc);
            }
            DrawTxtCentered(dc, mg[i], gfx.fIconSm, bx, by, bs, bs, th.textPrimary);
        }
        // Sleek live progress bar with glowing scrubber dot across bottom of Now Playing card
        float pbX = ix + 12 * dpr, pbY = my + pg.mediaH - 10.f * dpr, pbW = pg.innerW - 24 * dpr, pbH = 4.5f * dpr;
        float frac = std::clamp(media.active ? mediaProgress : 0.0f, 0.0f, 1.0f);
        float pfw = std::max(8.f * dpr, pbW * frac);
        FillRound(dc, pbX, pbY, pbW, pbH, pbH * 0.5f, th.trackBg);
        FillGradientBar(dc, pbX, pbY, pfw, pbH, pbH * 0.5f,
                        D2D1::ColorF(1.00f, 0.34f, 0.62f, 0.98f), D2D1::ColorF(0.54f, 0.32f, 1.00f, 0.98f));
        if (media.active) {
            float dotSz = 8.f * dpr;
            float dxDot = std::clamp(pbX + pfw - dotSz * 0.5f, pbX, pbX + pbW - dotSz);
            FillRound(dc, dxDot, pbY + (pbH - dotSz) * 0.5f, dotSz, dotSz, dotSz * 0.5f, D2D1::ColorF(1, 1, 1, 0.98f));
        }

        // Redesigned Slider helper (clean header row ABOVE sleek recessed capsule track — zero collision!)
        auto drawSliderCard = [&](float sy, const wchar_t* glyph, const wchar_t* label, int pctVal,
                                  const wchar_t* badge, float val, bool dimFill,
                                  D2D1_COLOR_F fc0, D2D1_COLOR_F fc1) {
            FillSpecularTop(dc, ix + 1, sy + 1, pg.innerW - 2, pg.sliderH * 0.44f, 16.f * dpr, darkMode ? 0.08f : 0.38f);
            StrokeGlassRim(dc, ix + 0.5f, sy + 0.5f, pg.innerW - 1, pg.sliderH - 1, 16.f * dpr, 1.0f, false);
            // Header row
            DrawTxt(dc, glyph, gfx.fIconSm, ix + 11 * dpr, sy + 7 * dpr, 18 * dpr, 18 * dpr, th.textPrimary);
            DrawTxt(dc, label, gfx.fSmall, ix + 33 * dpr, sy + 7 * dpr, 108 * dpr, 18 * dpr, th.textPrimary);
            // Right-aligned tabular percentage + subtle badge
            wchar_t pctBuf[20]{};
            if (dimFill) swprintf_s(pctBuf, L"Muted");
            else swprintf_s(pctBuf, L"%d%%", pctVal);
            DWRITE_TEXT_ALIGNMENT prev = gfx.fSmall->GetTextAlignment();
            gfx.fSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
            DrawTxt(dc, pctBuf, gfx.fSmall, ix + pg.innerW - 110 * dpr, sy + 7 * dpr, 46 * dpr, 18 * dpr, th.textPrimary);
            gfx.fSmall->SetTextAlignment(prev);
            float bw = 48.f * dpr, bh = 15.f * dpr, bx = ix + pg.innerW - bw - 11 * dpr, by = sy + 8.5f * dpr;
            FillRound(dc, bx, by, bw, bh, bh * 0.5f,
                      D2D1::ColorF(darkMode ? 1.f : 0.06f, darkMode ? 1.f : 0.14f, darkMode ? 1.f : 0.28f, darkMode ? 0.13f : 0.10f));
            DrawTxtCentered(dc, badge, gfx.fKey, bx, by, bw, bh, th.textSecondary);

            // Recessed glass capsule slider track
            float sx = ix + 12 * dpr, trY = sy + 31.5f * dpr, sw = pg.innerW - 24 * dpr, sh = 11 * dpr;
            FillRound(dc, sx, trY, sw, sh, sh * 0.5f, th.trackBg);
            StrokeRound(dc, sx + 0.5f, trY + 0.5f, sw - 1.f, sh - 1.f, (sh - 1.f) * 0.5f,
                        darkMode ? D2D1::ColorF(1, 1, 1, 0.14f) : D2D1::ColorF(0.05f, 0.12f, 0.26f, 0.14f), 0.7f);
            float fw = std::max(sh, sw * std::clamp(val, 0.f, 1.f));
            if (dimFill) {
                FillRound(dc, sx, trY, fw, sh, sh * 0.5f, D2D1::ColorF(0.60f, 0.68f, 0.78f, 0.50f));
            } else {
                FillGradientBar(dc, sx, trY, fw, sh, sh * 0.5f, fc0, fc1);
            }
            // Sculpted white thumb knob with soft drop ring
            float ks = 16.5f * dpr;
            float kx = std::clamp(sx + fw - ks * 0.5f, sx - 1.f, sx + sw - ks + 1.f);
            float ky = trY + (sh - ks) * 0.5f;
            FillRound(dc, kx - 1.0f * dpr, ky - 0.5f * dpr, ks + 2.f * dpr, ks + 2.f * dpr, (ks + 2.f * dpr) * 0.5f,
                      D2D1::ColorF(0.02f, 0.06f, 0.14f, dimFill ? 0.20f : 0.34f));
            FillRound(dc, kx, ky, ks, ks, ks * 0.5f, D2D1::ColorF(1, 1, 1, 0.99f));
            StrokeRound(dc, kx + 0.5f, ky + 0.5f, ks - 1.f, ks - 1.f, (ks - 1.f) * 0.5f, D2D1::ColorF(0.75f, 0.85f, 0.98f, 0.65f), 0.8f);
        };

        drawSliderCard(qy + (pg.brightY - pg.pad), L"\uE706", L"Brightness",
                       static_cast<int>(std::lround(brightness * 100)),
                       bright.hardwareSupported ? L"DDC/CI" : L"Display", brightness, false,
                       D2D1::ColorF(1.00f, 0.78f, 0.28f, 0.98f), D2D1::ColorF(1.00f, 0.95f, 0.78f, 0.99f));
        drawSliderCard(qy + (pg.volY - pg.pad), muted ? L"\uE74F" : L"\uE767", L"Sound",
                       static_cast<int>(std::lround(vol * 100)),
                       L"Mute", vol, muted,
                       D2D1::ColorF(0.18f, 0.64f, 1.00f, 0.98f), D2D1::ColorF(0.76f, 0.94f, 1.00f, 0.99f));

        // Bottom 3 translucent glass action pills with icons (smoked obsidian in Dark Mode!)
        float ay = qy + (pg.actY - pg.pad);
        const wchar_t* acts[3] = { L"Settings", L"Task Mgr", L"Quit" };
        const wchar_t* agly[3] = { L"\uE713", L"\uE9D9", L"\uE7E8" };
        for (int i = 0; i < 3; ++i) {
            float ax = ix + i * (pg.actW + pg.gap);
            float hv = panelActionHover[i];
            D2D1_COLOR_F abg = (i == 2)
                ? D2D1::ColorF(0.88f, 0.22f, 0.30f, (darkMode ? 0.64f : 0.82f) + hv * 0.14f)
                : (darkMode ? D2D1::ColorF(0.05f, 0.08f, 0.15f, 0.68f + hv * 0.14f)
                            : D2D1::ColorF(0.08f, 0.14f, 0.28f, 0.11f + hv * 0.12f));
            FillRound(dc, ax, ay, pg.actW, pg.actH, 12.f * dpr, abg);
            FillSpecularTop(dc, ax + 1, ay + 1, pg.actW - 2, pg.actH * 0.48f, 12.f * dpr, darkMode ? 0.12f : 0.22f);
            StrokeGlassRim(dc, ax + 0.5f, ay + 0.5f, pg.actW - 1, pg.actH - 1, 12.f * dpr, 1.0f, i == 2);
            D2D1_COLOR_F tc = (i == 2) ? D2D1::ColorF(1, 1, 1, 0.98f) : th.textPrimary;
            DrawTxt(dc, agly[i], gfx.fIconSm, ax + 8 * dpr, ay, 16 * dpr, pg.actH, tc);
            DrawTxt(dc, acts[i], gfx.fSmall, ax + 26 * dpr, ay, pg.actW - 30 * dpr, pg.actH, tc);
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
        FillSpecularTop(dc, sx + 1, sy + 1, sw - 2, sh * 0.18f, 26.f * dpr, darkMode ? 0.10f : 0.44f);
        StrokeGlassRim(dc, sx + 0.5f, sy + 0.5f, sw - 1, sh - 1, 26.f * dpr, 1.35f, true);

        // Input row
        DrawTxt(dc, L"\uE721", gfx.fIcon, sx + 18 * dpr, sy + 13 * dpr, 28 * dpr, 36 * dpr,
                darkMode ? D2D1::ColorF(0.66f, 0.88f, 1.0f, 0.96f) : D2D1::ColorF(0.06f, 0.42f, 0.92f, 0.96f));
        float textX = sx + 52 * dpr;
        if (querySelectedAll && !query.empty()) {
            float qwSel = std::min(sw - 90 * dpr, gfx.MeasureTextWidth(query, gfx.fSearch, sw - 90 * dpr) + 4.0f * dpr);
            FillRound(dc, textX - 2.0f * dpr, sy + 18 * dpr, qwSel, 26 * dpr, 5.0f * dpr,
                      D2D1::ColorF(0.18f, 0.58f, 1.00f, darkMode ? 0.42f : 0.28f));
        }
        std::wstring disp = query.empty() ? L"Search apps, windows, actions, or math..." : query;
        D2D1_COLOR_F qcol = query.empty() ? th.textMuted : th.textPrimary;
        DrawTxt(dc, disp, gfx.fSearch, textX, sy + 11 * dpr, sw - 76 * dpr, 40 * dpr, qcol);

        // Visible blinking text caret measured via DirectWrite!
        if (showCaret) {
            float caretX = textX + (query.empty() ? 0.0f : gfx.MeasureTextWidth(query, gfx.fSearch, sw - 90 * dpr)) + 2.0f * dpr;
            caretX = std::min(caretX, sx + sw - 24 * dpr);
            FillRound(dc, caretX, sy + 18 * dpr, 2.2f * dpr, 26.f * dpr, 1.1f * dpr, D2D1::ColorF(0.28f, 0.78f, 1.00f, 0.98f));
        }

        FillRound(dc, sx + 16 * dpr, sy + 57 * dpr, sw - 32 * dpr, 1.f, 0.5f, th.divider);

        // Filter pills: All / Apps / Actions
        const wchar_t* flabels[3] = { L"All", L"Apps", L"Actions" };
        float fx = sx + 16 * dpr, fy = sy + (sg.filterY - sg.pad);
        for (int i = 0; i < 3; ++i) {
            float fw = (i == 0 ? 48.f : (i == 1 ? 58.f : 72.f)) * dpr;
            bool active = static_cast<int>(searchFilter) == i;
            bool hover = (searchFilterHover == i);
            if (active) {
                FillGradientBar(dc, fx, fy, fw, sg.filterH, sg.filterH * 0.5f,
                                D2D1::ColorF(0.14f, 0.62f, 1.00f, 0.90f), D2D1::ColorF(0.06f, 0.40f, 0.94f, 0.90f), true);
                FillSpecularTop(dc, fx + 1, fy + 1, fw - 2, sg.filterH * 0.5f, sg.filterH * 0.5f, 0.30f);
            } else {
                FillRound(dc, fx, fy, fw, sg.filterH, sg.filterH * 0.5f,
                          hover ? th.hoverPill : D2D1::ColorF(darkMode ? 1.f : 0.06f, darkMode ? 1.f : 0.12f, darkMode ? 1.f : 0.24f, 0.09f));
            }
            StrokeRound(dc, fx + 0.5f, fy + 0.5f, fw - 1, sg.filterH - 1, sg.filterH * 0.5f,
                        active ? D2D1::ColorF(1, 1, 1, 0.50f) : th.rim, 0.9f);
            DrawTxtCentered(dc, flabels[i], gfx.fSmall, fx, fy, fw, sg.filterH,
                            active ? D2D1::ColorF(1, 1, 1, 1) : th.textSecondary);
            fx += fw + 8.f * dpr;
        }
        // Dynamic result count pill (replaces redundant "Tab filter" hint already in footer)
        std::wstring cntLbl = !mathResult.empty()
            ? (L"Math + " + std::to_wstring(matches.size()))
            : (std::to_wstring(matches.size()) + (matches.size() == 1 ? L" result" : L" results"));
        float cw = std::max(58.f * dpr, gfx.MeasureTextWidth(cntLbl, gfx.fKey, 110.f * dpr) + 18.f * dpr);
        float cxPill = sx + sw - cw - 16 * dpr, cyPill = fy + 4 * dpr;
        FillRound(dc, cxPill, cyPill, cw, 18 * dpr, 9 * dpr,
                  D2D1::ColorF(darkMode ? 1.f : 0.06f, darkMode ? 1.f : 0.14f, darkMode ? 1.f : 0.28f, darkMode ? 0.12f : 0.09f));
        StrokeRound(dc, cxPill + 0.5f, cyPill + 0.5f, cw - 1, 17 * dpr, 8.5f * dpr, th.rim, 0.7f);
        DrawTxtCentered(dc, cntLbl, gfx.fKey, cxPill, cyPill, cw, 18 * dpr, th.textSecondary);

        // Luminous translucent Liquid-Glass math card (no solid opaque blue slab!)
        float ry = sy + (sg.rowY0 - sg.pad);
        if (!mathResult.empty()) {
            FillGradientBar(dc, sx + 14 * dpr, ry, sw - 28 * dpr, 50 * dpr, 15.f * dpr,
                            D2D1::ColorF(0.10f, 0.58f, 1.00f, darkMode ? 0.36f : 0.44f),
                            D2D1::ColorF(0.32f, 0.42f, 0.98f, darkMode ? 0.28f : 0.38f), true);
            FillSpecularTop(dc, sx + 15 * dpr, ry + 1 * dpr, sw - 30 * dpr, 24 * dpr, 15.f * dpr, 0.28f);
            StrokeGlassRim(dc, sx + 14.5f * dpr, ry + 0.5f, sw - 29 * dpr, 49 * dpr, 15.f * dpr, 1.15f, true);
            // Glossy '=' orb
            FillRound(dc, sx + 23 * dpr, ry + 10 * dpr, 30 * dpr, 30 * dpr, 10 * dpr,
                      D2D1::ColorF(1, 1, 1, darkMode ? 0.22f : 0.36f));
            DrawTxtCentered(dc, L"=", gfx.fTitle, sx + 23 * dpr, ry + 10 * dpr, 30 * dpr, 30 * dpr, D2D1::ColorF(1, 1, 1, 1));
            DrawTxt(dc, mathResult, gfx.fSearchVal, sx + 62 * dpr, ry + 4 * dpr, sw - 210 * dpr, 28 * dpr,
                    darkMode ? D2D1::ColorF(1, 1, 1, 1) : D2D1::ColorF(0.04f, 0.14f, 0.32f, 1));
            DrawTxt(dc, L"= " + query, gfx.fMicro, sx + 63 * dpr, ry + 29 * dpr, sw - 210 * dpr, 15 * dpr,
                    darkMode ? D2D1::ColorF(0.88f, 0.95f, 1.0f, 0.80f) : D2D1::ColorF(0.10f, 0.24f, 0.48f, 0.82f));
            DrawKeycap(dc, L"Copy", sx + sw - 74 * dpr, ry + 14 * dpr, 50 * dpr, 22 * dpr, th);
            ry += 56 * dpr;
        }

        int rowIdx = 0;
        for (const auto* e : matches) {
            if (ry + sg.rowH > sy + sh - 32 * dpr) break;
            bool selected = (rowIdx == searchSel && mathResult.empty());
            bool hovered = (rowIdx == searchHover);
            if (selected || hovered) {
                D2D1_COLOR_F rbg = selected ? D2D1::ColorF(darkMode ? 1.f : 0.06f, darkMode ? 1.f : 0.14f, darkMode ? 1.f : 0.32f, 0.18f)
                                            : th.hoverPill;
                FillRound(dc, sx + 14 * dpr, ry, sw - 28 * dpr, sg.rowH - 2 * dpr, 12.f * dpr, rbg);
                if (selected) StrokeGlassRim(dc, sx + 14.5f * dpr, ry + 0.5f, sw - 29 * dpr, sg.rowH - 3 * dpr, 12.f * dpr, 1.0f, false);
            }
            // Icon or color-coded glossy badge
            float bx = sx + 22 * dpr, by = ry + 6 * dpr, bsz = 26 * dpr;
            ID2D1Bitmap* ibmp = GetSearchEntryIcon(dc, *e);
            if (ibmp) {
                dc->DrawBitmap(ibmp, D2D1::RectF(bx, by, bx + bsz, by + bsz));
            } else {
                D2D1_COLOR_F bc = (e->kind == SearchKind::Action) ? D2D1::ColorF(0.48f, 0.30f, 0.98f, 0.92f)
                                : (e->kind == SearchKind::System) ? D2D1::ColorF(0.30f, 0.42f, 0.56f, 0.92f)
                                : (e->kind == SearchKind::Window) ? D2D1::ColorF(0.08f, 0.72f, 0.62f, 0.92f)
                                                                  : D2D1::ColorF(0.10f, 0.50f, 0.96f, 0.92f);
                FillRound(dc, bx, by, bsz, bsz, 7.5f * dpr, bc);
                FillSpecularTop(dc, bx + 1, by + 1, bsz - 2, bsz * 0.5f, 7.f * dpr, 0.28f);
                DrawTxtCentered(dc, e->glyph, gfx.fIconSm, bx, by, bsz, bsz, D2D1::ColorF(1, 1, 1, 0.98f));
            }
            DrawTxt(dc, e->name, gfx.fTitle, sx + 58 * dpr, ry, sw * 0.56f, sg.rowH - 2 * dpr, th.textPrimary);
            // Crisp category pill badge on right
            float pw = std::max(54.f * dpr, gfx.MeasureTextWidth(e->subtitle, gfx.fKey, 120.f * dpr) + 18.f * dpr);
            float ppx = sx + sw - pw - 20 * dpr, ppy = ry + (sg.rowH - 20 * dpr) * 0.5f - 1.f;
            FillRound(dc, ppx, ppy, pw, 18 * dpr, 9 * dpr,
                      D2D1::ColorF(darkMode ? 1.f : 0.06f, darkMode ? 1.f : 0.14f, darkMode ? 1.f : 0.28f, darkMode ? 0.10f : 0.08f));
            DrawTxtCentered(dc, e->subtitle, gfx.fKey, ppx, ppy, pw, 18 * dpr, th.textSecondary);
            ry += sg.rowH;
            rowIdx++;
        }

        // Bottom hint strip with real mini keycap badges!
        float hx = sx + 74 * dpr, hy = sy + sh - 26 * dpr;
        DrawKeycap(dc, L"\u2191\u2193", hx, hy + 1 * dpr, 28 * dpr, 17 * dpr, th); hx += 33 * dpr;
        DrawTxt(dc, L"Navigate", gfx.fMicro, hx, hy, 52 * dpr, 19 * dpr, th.textSecondary); hx += 58 * dpr;
        DrawKeycap(dc, L"Enter", hx, hy + 1 * dpr, 38 * dpr, 17 * dpr, th); hx += 43 * dpr;
        DrawTxt(dc, L"Launch", gfx.fMicro, hx, hy, 44 * dpr, 19 * dpr, th.textSecondary); hx += 50 * dpr;
        DrawKeycap(dc, L"Tab", hx, hy + 1 * dpr, 28 * dpr, 17 * dpr, th); hx += 33 * dpr;
        DrawTxt(dc, L"Filter", gfx.fMicro, hx, hy, 36 * dpr, 19 * dpr, th.textSecondary); hx += 42 * dpr;
        DrawKeycap(dc, L"Esc", hx, hy + 1 * dpr, 28 * dpr, 17 * dpr, th); hx += 33 * dpr;
        DrawTxt(dc, L"Close", gfx.fMicro, hx, hy, 40 * dpr, 19 * dpr, th.textSecondary);
    }

    void RenderSearch(GlassSurface& s, float ox, float oy, float anim) {
        auto th = T();
        auto sg = ComputeSearchGeom();
        float W = static_cast<float>(s.w), H = static_cast<float>(s.h);
        float a = std::clamp(anim, 0.0f, 1.0f);
        float ySlide = (1.0f - anim) * 16.0f * dpr;
        float sx = sg.pad, sy = sg.pad + ySlide, sw = W - sg.pad * 2, sh = H - sg.pad * 2 - 12.f * dpr;

        gfx.BeginGlassPass(s);
        gfx.DrawGlassRect(s, sx, sy, sw, sh, 26.f, ox, oy, dpr, P(), a,
                          darkMode ? 0.58f : 0.18f, 22.f, 0, 0, 0,
                          th.panelKit, th.panelStrength, 0.36f, 9.0f,
                          0, 0, 0, 1.0f, darkMode ? kDarkGlassTint : nullptr);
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

    // Shared helper to copy text to Windows clipboard
    bool CopyTextToClipboard(HWND owner, const std::wstring& txt) const {
        if (txt.empty() || !OpenClipboard(owner)) return false;
        EmptyClipboard();
        size_t bytes = (txt.size() + 1) * sizeof(wchar_t);
        HGLOBAL m = GlobalAlloc(GMEM_MOVEABLE, bytes);
        if (m) {
            if (void* ptr = GlobalLock(m)) {
                std::memcpy(ptr, txt.c_str(), bytes);
                GlobalUnlock(m);
                SetClipboardData(CF_UNICODETEXT, m);
            } else {
                GlobalFree(m);
            }
        }
        CloseClipboard();
        return m != nullptr;
    }

    std::wstring PasteTextFromClipboard(HWND owner) const {
        std::wstring res;
        if (!OpenClipboard(owner)) return res;
        if (HANDLE h = GetClipboardData(CF_UNICODETEXT)) {
            if (const auto* ptr = static_cast<const wchar_t*>(GlobalLock(h))) {
                for (const wchar_t* p = ptr; *p && res.size() < 80; ++p) {
                    if (*p == L'\r' || *p == L'\n') break;
                    if (*p >= 32 && *p != 127) res.push_back(*p);
                }
                GlobalUnlock(h);
            }
        }
        CloseClipboard();
        return res;
    }

    // Shared exact dock tooltip rect for rendering & WM_NCHITTEST
    void GetDockTooltipRect(float W, float H, float& tipX, float& tipY, float& tipW, float& tipH, float& tailOff) const {
        tipX = tipY = tipW = tailOff = 0.0f;
        tipH = 26.f * dpr;
        int n = static_cast<int>(dock.size());
        if (dockHover < 0 || dockHover >= n) return;
        float dockX, dockY, dockW, dockH;
        std::vector<float> centers;
        ComputeDockLayout(W, H, dockX, dockY, dockW, dockH, centers);
        const auto& hi = dock[dockHover];
        float cx = centers[dockHover];
        float sz = 48.f * dpr * hi.scale;
        float lift = (hi.scale - 1.0f) * 18.f * dpr;
        float iy = dockY + dockH - 15.f * dpr - sz - lift - hi.bounce * dpr;
        tipW = std::max(64.f * dpr, gfx.MeasureTextWidth(hi.label, gfx.fSmall, 180.f * dpr) + 24.f * dpr);
        tipX = std::clamp(cx - tipW * 0.5f, 8.f * dpr, W - tipW - 8.f * dpr);
        tipY = std::max(4.f * dpr, iy - tipH - 12.f * dpr);
        tailOff = (cx - (tipX + tipW * 0.5f)) / dpr;
    }

    // ---------- 6. Render Spring-Animated Glass Toast Banner ----------
    void RenderToast(GlassSurface& s, float ox, float oy, float anim) {
        if (!s.hwnd || anim <= 0.01f || toastText.empty()) return;
        auto th = T();
        float W = static_cast<float>(s.w), H = static_cast<float>(s.h);
        float a = std::clamp(anim, 0.0f, 1.0f);
        float pad = 10.f * dpr;
        float tw = W - pad * 2.f;
        float thCard = 36.f * dpr;
        float ySlide = (1.0f - anim) * -14.0f * dpr;
        float tx = pad, ty = pad + ySlide;
        const float errTint[3] = { 0.72f, 0.14f, 0.22f };

        gfx.BeginGlassPass(s);
        gfx.DrawGlassRect(s, tx, ty, tw, thCard, thCard * 0.5f, ox, oy, dpr, P(), a,
                          toastIsError ? 0.62f : (darkMode ? 0.56f : 0.24f), 16.f, 0, 0, 0,
                          th.bubbleKit, darkMode ? 0.22f : 0.54f, 0.28f, 5.0f,
                          0, 0, 0, 1.0f, toastIsError ? errTint : (darkMode ? kDarkGlassTint : nullptr));
        gfx.EndGlassPass();

        auto* dc = s.d2dCtx;
        dc->SetTarget(s.d2dTarget);
        dc->BeginDraw();
        dc->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE, D2D1::IdentityMatrix(), a), nullptr);
        FillSpecularTop(dc, tx + 1, ty + 1, tw - 2, thCard * 0.5f, thCard * 0.5f, darkMode ? 0.14f : 0.42f);
        StrokeGlassRim(dc, tx + 0.5f, ty + 0.5f, tw - 1, thCard - 1, thCard * 0.5f, 1.15f, true);
        D2D1_COLOR_F icCol = toastIsError ? D2D1::ColorF(1.0f, 0.58f, 0.62f, 1.0f)
                                          : (darkMode ? D2D1::ColorF(0.46f, 0.86f, 1.0f, 1.0f) : D2D1::ColorF(0.06f, 0.44f, 0.94f, 1.0f));
        DrawTxtCentered(dc, toastGlyph, gfx.fIconSm, tx + 10 * dpr, ty, 24 * dpr, thCard, icCol);
        DrawTxt(dc, toastText, gfx.fMenuBold, tx + 38 * dpr, ty, tw - 52 * dpr, thCard,
                toastIsError ? D2D1::ColorF(1, 1, 1, 0.98f) : th.textPrimary);
        dc->PopLayer();
        dc->EndDraw();
        dc->SetTarget(nullptr);
        s.swap->Present(0, 0);
        (void)H;
    }

    // ---------- Export Real Preview Composite PNG/BMP (uses EXACT live geometry & DPI!) ----------
    bool SavePreviewBmp(const std::wstring& outPath, bool lightTheme = false, float previewDpr = 1.0f) {
        dpr = previewDpr;
        UINT W = static_cast<UINT>(S(1280.0f));
        UINT H = static_cast<UINT>(S(720.0f));
        gfx.CreateFonts(dpr);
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
        querySelectedAll = false;
        searchFilter = SearchFilter::All;
        UpdateSearchResults();
        stats.cpuPct = 21; stats.ramPct = 44; stats.ramUsedGB = 7.1f; stats.ramTotalGB = 16.0f; stats.batteryPct = 89;
        media = { L"Midnight Echoes", L"Spotify", true };
        mediaProgress = 0.42f;
        vol = 0.72f; brightness = 0.84f;
        activeTitle = L"BLAST UI";
        menuHoverAnim[2] = 0.85f;
        panelTileHover[0] = 0.6f;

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

        // Exact live card dimensions derived from shared constants (ZERO preview-only overrides!)
        float wX  = 22.0f * dpr;
        float w0Y = 50.0f * dpr, w0W = kWidgetClockW * dpr,   w0H = kWidgetClockH * dpr;
        float w1Y = w0Y + w0H + kWidgetGapLogical * dpr, w1W = kWidgetStatusW * dpr,  w1H = kWidgetStatusH * dpr;
        float w2Y = w1Y + w1H + kWidgetGapLogical * dpr, w2W = kWidgetCalW * dpr,     w2H = kWidgetCalH * dpr;
        float w3Y = w2Y + w2H + kWidgetGapLogical * dpr, w3W = kWidgetWeatherW * dpr, w3H = kWidgetWeatherH * dpr;

        float mpx = 10.0f * dpr, mpy = 4.0f * dpr, mpw = static_cast<float>(W) - 20.0f * dpr, mph = (kMenuBarHLogical - 8.0f) * dpr;

        float panWinW = kPanelWinW * dpr, panWinH = kPanelWinH * dpr;
        auto pg = ComputePanelGeom(panWinW);
        float qpw = panWinW - pg.pad * 2.0f, qph = panWinH - pg.pad * 2.0f - 12.0f * dpr;
        float qpx = static_cast<float>(W) - qpw - 22.0f * dpr, qpy = 50.0f * dpr;

        auto sg = ComputeSearchGeom();
        float srWinW = kSearchWinW * dpr, srWinH = kSearchWinH * dpr;
        float srw = srWinW - sg.pad * 2.0f, srh = srWinH - sg.pad * 2.0f - 12.0f * dpr;
        // Center horizontally between the left widget column and right Quick Panel
        float midLeft = wX + w0W, midRight = qpx;
        float srx = midLeft + (midRight - midLeft - srw) * 0.5f;
        float sry = 148.0f * dpr;

        float dw = dock.size() * 48.0f * dpr + (dock.size() - 1) * 10.0f * dpr + 16.0f * dpr + kDockPadXLogical * 2.0f * dpr;
        float dh = kDockPillHLogical * dpr, dx = (static_cast<float>(W) - dw) * 0.5f, dy = static_cast<float>(H) - dh - 12.0f * dpr;

        gfx.ctx->CopySubresourceRegion(canvas, 0, 0, 0, 0, gfx.texDesktop, 0, nullptr);

        auto th = T();
        gfx.BindGlassPipeline(tmp);

        gfx.DrawGlassRect(tmp, mpx, mpy, mpw, mph, 14.f, 0, 0, dpr, P(), 0.99f, darkMode ? 0.42f : 0.28f, 12.f, 0, 0, 0,
                          th.menuKit, th.menuStrength, 0.26f, 4.0f, 0, 0, 0, 1.0f, darkMode ? kDarkGlassTint : nullptr);

        gfx.DrawGlassRect(tmp, wX, w0Y, w0W, w0H, 24.f, 0, 0, dpr, P(), 0.99f, darkMode ? 0.44f : 0.18f, 14.f, 0, 0, 0,
                          th.panelKit, th.panelStrength, 0.30f, 6.0f, 0, 0, 0, 1.0f, darkMode ? kDarkGlassTint : nullptr);
        gfx.DrawGlassRect(tmp, wX, w1Y, w1W, w1H, 24.f, 0, 0, dpr, P(), 0.99f, darkMode ? 0.44f : 0.18f, 14.f, 0, 0, 0,
                          th.panelKit, th.panelStrength, 0.30f, 6.0f, 0, 0, 0, 1.0f, darkMode ? kDarkGlassTint : nullptr);
        gfx.DrawGlassRect(tmp, wX, w2Y, w2W, w2H, 24.f, 0, 0, dpr, P(), 0.99f, darkMode ? 0.44f : 0.18f, 14.f, 0, 0, 0,
                          th.panelKit, th.panelStrength, 0.30f, 6.0f, 0, 0, 0, 1.0f, darkMode ? kDarkGlassTint : nullptr);
        gfx.DrawGlassRect(tmp, wX, w3Y, w3W, w3H, 24.f, 0, 0, dpr, P(), 0.99f, darkMode ? 0.44f : 0.18f, 14.f, 0, 0, 0,
                          th.panelKit, th.panelStrength, 0.30f, 6.0f, 0, 0, 0, 1.0f, darkMode ? kDarkGlassTint : nullptr);

        RenderQuickPanelGlass(tmp, qpx, qpy, qpw, qph, 0, 0, 1.0f, pg);

        gfx.DrawGlassRect(tmp, srx, sry, srw, srh, 26.f, 0, 0, dpr, P(), 0.99f, darkMode ? 0.58f : 0.18f, 22.f, 0, 0, 0,
                          th.panelKit, th.panelStrength, 0.36f, 9.0f, 0, 0, 0, 1.0f, darkMode ? kDarkGlassTint : nullptr);

        gfx.DrawGlassRect(tmp, dx, dy, dw, dh, 24.f, 0, 0, dpr, P(), 0.99f, darkMode ? 0.34f : 0.14f, 10.f, 0, 0, 0,
                          th.dockKit, darkMode ? 0.22f : 0.54f, 0.30f, 7.0f, 0, 0, 0, 1.0f, darkMode ? kDarkGlassTint : nullptr);
        float tipW = 86.f * dpr, tipH = 26.f * dpr;
        float termCx = dx + kDockPadXLogical * dpr + 2.0f * 58.f * dpr + 24.f * dpr;
        float tipX = termCx - tipW * 0.5f, tipY = dy - tipH - 30.f * dpr;
        gfx.DrawGlassRect(tmp, tipX, tipY, tipW, tipH, 12.f, 0, 0, dpr, P(), 0.99f, darkMode ? 0.52f : 0.22f, 10.f, 0, 0, 0,
                          th.bubbleKit, darkMode ? 0.20f : 0.72f, 0.24f, 3.0f, 3.0f, 0.f, 6.0f, 1.0f, darkMode ? kDarkGlassTint : nullptr);
        gfx.EndGlassPass();

        auto* dc = tmp.d2dCtx;
        dc->SetTarget(tmp.d2dTarget);
        dc->BeginDraw();

        RenderMenuBarContent(tmp, dc, mpx, mpy, mpw, mph, static_cast<float>(W));

        SYSTEMTIME st{}; GetLocalTime(&st);
        // Use a deterministic 6-row month (Aug 2026) only? No, keep real local date — --self-test asserts 6-row math!
        DrawClockWidgetContent(dc,    wX, w0Y, w0W, w0H, st);
        DrawStatusWidgetContent(dc,   wX, w1Y, w1W, w1H);
        DrawCalendarWidgetContent(dc, wX, w2Y, w2W, w2H, st);
        DrawWeatherWidgetContent(dc,  wX, w3Y, w3W, w3H, L"24\u00B0C", L"Clear sky", L"48% \u00B7 12 km/h", L"\uE706", true);

        RenderQuickPanelContent(dc, qpx, qpy, qpw, qph, pg);
        RenderSearchContent(dc, srx, sry, srw, srh, true, sg);

        FillSpecularTop(dc, dx + 1, dy + 1, dw - 2, dh * 0.48f, 24.f * dpr, darkMode ? 0.12f : 0.44f);
        StrokeGlassRim(dc, dx + 0.5f, dy + 0.5f, dw - 1, dh - 1, 24.f * dpr, 1.35f, true);
        int pinN = static_cast<int>(pinnedDock.size());
        float cur = dx + kDockPadXLogical * dpr;
        for (int i = 0; i < static_cast<int>(dock.size()); ++i) {
            if (i == pinN) {
                FillRound(dc, cur + 3.f * dpr, dy + 14.f * dpr, 1.5f * dpr, dh - 28.f * dpr, 1.f * dpr, th.divider);
                cur += 16.f * dpr;
            }
            float sc = (i == 2) ? 1.24f : (i == 1 || i == 3 ? 1.10f : 1.0f);
            float sz = 48.f * dpr * sc;
            float lift = (sc - 1.0f) * 18.f * dpr;
            float cx = cur + 24.f * dpr;
            DrawDockIconOrBadge(dc, dock[i], cx - sz * 0.5f, dy + dh - 15.f * dpr - sz - lift, sz);
            if (dock[i].isActive || dock[i].isFocused) {
                float dotW = (dock[i].isFocused ? 14.f : 5.f) * dpr;
                D2D1_COLOR_F dcCol = dock[i].isFocused
                    ? D2D1::ColorF(0.36f, 0.80f, 1.0f, 1.0f)
                    : (darkMode ? D2D1::ColorF(1, 1, 1, 0.80f) : D2D1::ColorF(0.06f, 0.22f, 0.48f, 0.72f));
                FillRound(dc, cx - dotW * 0.5f, dy + dh - 8.f * dpr, dotW, 4.2f * dpr, 2.1f * dpr, dcCol);
            }
            cur += 58.f * dpr;
        }
        StrokeGlassRim(dc, tipX + 0.5f, tipY + 0.5f, tipW - 1, tipH - 1, 12.f * dpr, 1.0f, false);
        DrawTxtCentered(dc, L"Terminal", gfx.fSmall, tipX, tipY, tipW, tipH, th.textPrimary);

        dc->EndDraw();
        dc->SetTarget(nullptr);
        SafeRel(simLive.bmp);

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
                    std::wstring lowOut = ToLower(outPath);
                    if (lowOut.size() >= 4 && lowOut.substr(lowOut.size() - 4) == L".png") {
                        ok = gfx.SaveBgraAsPng(outPath, W, H, out.data()) && nonzero > 0;
                    } else {
                        std::ofstream f(outPath, std::ios::binary);
                        f.write(reinterpret_cast<const char*>(&bfh), sizeof(bfh));
                        f.write(reinterpret_cast<const char*>(&bih), sizeof(bih));
                        f.write(reinterpret_cast<const char*>(out.data()), out.size());
                        ok = f.good() && nonzero > 0;
                    }
                } else {
                    ok = (nonzero > 0);
                }
            }
            SafeRel(stage);
        }
        auto dcit = dcCaches.find(tmp.d2dCtx);
        if (dcit != dcCaches.end()) { dcit->second.Release(); dcCaches.erase(dcit); }
        SafeRel(tmp.d2dTarget); SafeRel(tmp.d2dCtx); SafeRel(tmp.rtv); SafeRel(canvas);
        return ok;
    }

    void HandleDisplayOrDpiChange(float newDpr, HMONITOR targetMon = nullptr) {
        HMONITOR m = targetMon ? targetMon : MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);
        mon = m;
        MONITORINFO mi{ sizeof(mi) };
        if (GetMonitorInfoW(mon, &mi)) {
            monX = mi.rcMonitor.left; monY = mi.rcMonitor.top;
            monW = mi.rcMonitor.right - mi.rcMonitor.left;
            monH = mi.rcMonitor.bottom - mi.rcMonitor.top;
        }
        float oldDpr = std::max(0.5f, dpr);
        dpr = std::clamp(newDpr, 0.75f, 3.0f);
        float scale = dpr / oldDpr;
        gfx.CreateFonts(dpr);

        if (!gfx.usingLiveCapture) {
            gfx.EnsureDesktopTex(static_cast<UINT>(monW), static_cast<UINT>(monH));
            gfx.FillFallbackDesktop(0.0f);
        }

        if (sMenu.hwnd) {
            int mh = S(kMenuBarHLogical);
            SetWindowPos(sMenu.hwnd, nullptr, monX, monY, monW, mh, SWP_NOZORDER | SWP_NOACTIVATE);
            gfx.ResizeSurface(sMenu, static_cast<UINT>(monW), static_cast<UINT>(mh));
        }
        lastDockCount = -1;
        SyncDockWindowSize();

        // Rescale widget positions & sizes proportionally, then clamp inside monitor bounds
        auto widgets = AllWidgets();
        for (int i = 0; i < 4; ++i) {
            float iw = 0, ih = 0;
            GetWidgetInnerLogicalSize(i, iw, ih);
            widgets[i]->w = S(iw + kWidgetPadLogical * 2.0f);
            widgets[i]->h = S(ih + kWidgetPadLogical * 2.0f);
            int relX = static_cast<int>(std::lround((widgets[i]->x - monX) * scale));
            int relY = static_cast<int>(std::lround((widgets[i]->y - monY) * scale));
            int cx = std::clamp<int>(monX + relX, monX + 2, std::max<int>(monX + 2, monX + monW - widgets[i]->w - 2));
            int cy = std::clamp<int>(monY + relY, monY + S(36), std::max<int>(monY + S(36), monY + monH - widgets[i]->h - 2));
            widgets[i]->x = static_cast<float>(cx);
            widgets[i]->y = static_cast<float>(cy);
            widgets[i]->animX.Snap(widgets[i]->x);
            widgets[i]->animY.Snap(widgets[i]->y);
            if (widgets[i]->surf.hwnd) {
                SetWindowPos(widgets[i]->surf.hwnd, nullptr, cx, cy, widgets[i]->w, widgets[i]->h, SWP_NOZORDER | SWP_NOACTIVATE);
                gfx.ResizeSurface(widgets[i]->surf, static_cast<UINT>(widgets[i]->w), static_cast<UINT>(widgets[i]->h));
            }
        }
        if (sPanel.hwnd) {
            int panW = S(kPanelWinW), panH = S(kPanelWinH);
            SetWindowPos(sPanel.hwnd, nullptr, monX + monW - panW - S(12), monY + S(44), panW, panH, SWP_NOZORDER | SWP_NOACTIVATE);
            gfx.ResizeSurface(sPanel, static_cast<UINT>(panW), static_cast<UINT>(panH));
        }
        if (sSearch.hwnd) {
            int srW = S(kSearchWinW), srH = S(kSearchWinH);
            SetWindowPos(sSearch.hwnd, nullptr, monX + (monW - srW) / 2, monY + monH / 5, srW, srH, SWP_NOZORDER | SWP_NOACTIVATE);
            gfx.ResizeSurface(sSearch, static_cast<UINT>(srW), static_cast<UINT>(srH));
        }
        if (sToast.hwnd) {
            int tw = toastText.empty()
                ? S(260)
                : std::clamp(S(std::max(190.0f, gfx.MeasureTextWidth(toastText, gfx.fMenuBold, 420.0f * dpr) / std::max(0.5f, dpr) + 66.0f)), S(190.0f), S(480.0f));
            int th = S(58.0f);
            SetWindowPos(sToast.hwnd, nullptr, monX + (monW - tw) / 2, monY + S(44.0f), tw, th, SWP_NOZORDER | SWP_NOACTIVATE);
            gfx.ResizeSurface(sToast, static_cast<UINT>(tw), static_cast<UINT>(th));
        }
        MarkDirty(DIRTY_ALL);
    }

    void Cleanup() {
        if (isLiveShell) SaveCurrentSettings();
        RemoveTrayIcon();
        if (hideTaskbar) SetTaskbarVisible(true);
        for (auto& kv : dcCaches) kv.second.Release();
        dcCaches.clear();
        for (auto& it : pinnedDock) SafeRel(it.bmp);
        for (auto& kv : liveIconCache) SafeRel(kv.second);
        liveIconCache.clear();
        for (auto& kv : searchIconCache) SafeRel(kv.second);
        searchIconCache.clear();
        sToast.ReleaseAll(); sSearch.ReleaseAll(); sPanel.ReleaseAll();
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
LRESULT CALLBACK ToastProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCHITTEST) return HTTRANSPARENT;
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT CALLBACK MenuProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (g.wmTaskbarCreated && msg == g.wmTaskbarCreated) {
        g.AddTrayIcon(hwnd);
        return 0;
    }
    switch (msg) {
    case WM_TRAYICON:
        if (LOWORD(lp) == WM_LBUTTONUP) {
            // Avoid double-toggle: clicking the tray icon deactivates Quick Panel milliseconds earlier.
            if (!g.showPanel && (GetTickCount() - g.lastPanelDeactivateTick) < 280) return 0;
            g.TogglePanel();
        }
        else if (LOWORD(lp) == WM_RBUTTONUP || LOWORD(lp) == WM_CONTEXTMENU) g.ShowTrayMenu(hwnd);
        return 0;
    case WM_DISPLAYCHANGE: {
        HDC sdc = GetDC(nullptr);
        float newDpr = GetDeviceCaps(sdc, LOGPIXELSX) / 96.0f;
        ReleaseDC(nullptr, sdc);
        g.HandleDisplayOrDpiChange(newDpr, MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST));
        return 0;
    }
    case WM_DPICHANGED: {
        float newDpr = static_cast<float>(HIWORD(wp)) / 96.0f;
        g.HandleDisplayOrDpiChange(newDpr, MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST));
        return 0;
    }
    case WM_MOUSEMOVE: {
        float x = static_cast<float>(GET_X_LPARAM(lp));
        if (!g.menuMouseIn) {
            g.menuMouseIn = true;
            TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
        }
        ShellApp::MenuSlot slots[8]{};
        g.GetMenuSlots(static_cast<float>(g.sMenu.w), slots);
        int prev = g.menuHoverIdx;
        g.menuHoverIdx = -1;
        for (int i = 0; i < 8; ++i) {
            if (x >= slots[i].x && x <= slots[i].x + slots[i].w) { g.menuHoverIdx = i; break; }
        }
        if (g.menuHoverIdx != prev) g.MarkDirty(ShellApp::DIRTY_MENU);
        return 0;
    }
    case WM_MOUSELEAVE: g.menuMouseIn = false; g.menuHoverIdx = -1; g.MarkDirty(ShellApp::DIRTY_MENU); return 0;
    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wp);
        g.vol = std::clamp(g.vol + (delta > 0 ? 0.04f : -0.04f), 0.f, 1.f);
        g.audio.SetVolume(g.vol);
        g.MarkDirty(ShellApp::DIRTY_MENU | ShellApp::DIRTY_PANEL);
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
        else if (x >= slots[6].x && x <= slots[6].x + slots[6].w) { g.audio.ToggleMute(); g.muted = g.audio.IsMuted(); g.MarkDirty(); }
        else if (x >= slots[7].x) g.TogglePanel();
        else if (g.quietMode && x >= slots[5].x - 26.f * g.dpr && x < slots[5].x) { g.ToggleQuietMode(); }
        return 0;
    }
    case WM_RBUTTONUP: { POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) }; ClientToScreen(hwnd, &pt); g.ShowContextMenu(hwnd, pt); return 0; }
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case CMD_SEARCH:          g.ToggleSearch(); break;
        case CMD_PANEL:           g.TogglePanel(); break;
        case CMD_WIDGETS:         g.ToggleWidgets(); break;
        case CMD_W_CLOCK:         g.wClock.visible = !g.wClock.visible; g.ApplyWidgetVisibility(); g.SaveCurrentSettings(); break;
        case CMD_W_STATUS:        g.wStatus.visible = !g.wStatus.visible; g.ApplyWidgetVisibility(); g.SaveCurrentSettings(); break;
        case CMD_W_CAL:           g.wCal.visible = !g.wCal.visible; g.ApplyWidgetVisibility(); g.SaveCurrentSettings(); break;
        case CMD_W_WEATHER:       g.wWeather.visible = !g.wWeather.visible; g.ApplyWidgetVisibility(); g.SaveCurrentSettings(); if (g.wWeather.visible) { g.weather.TriggerRefresh(); g.ShowToast(L"Refreshing weather...", L"\uE753"); } break;
        case CMD_WEATHER_REFRESH: g.weather.TriggerRefresh(); g.ShowToast(L"Refreshing weather...", L"\uE753"); break;
        case CMD_RESET_WIDGETS:   g.InitWidgetLayout(true); g.SaveCurrentSettings(); g.ShowToast(L"Widget layout reset", L"\uE72C"); break;
        case CMD_TASKBAR:         g.ToggleTaskbar(); break;
        case CMD_SHOW_TASKBAR:    g.hideTaskbar = false; SetTaskbarVisible(true); g.ShowToast(L"Taskbar Shown", L"\uE740"); g.MarkDirty(); break;
        case CMD_DARK:            g.ToggleDarkMode(); break;
        case CMD_QUIET:           g.ToggleQuietMode(); break;
        case CMD_PRESET_0: case CMD_PRESET_1: case CMD_PRESET_2: case CMD_PRESET_3: g.SetPreset(LOWORD(wp) - CMD_PRESET_0); break;
        case CMD_SETTINGS:        g.LaunchTarget(L"ms-settings:"); break;
        case CMD_TASKMGR:         g.LaunchTarget(L"taskmgr.exe"); break;
        case CMD_SNIP:            g.LaunchTarget(L"ms-screenclip:"); break;
        case CMD_WIFI:            g.LaunchTarget(L"ms-settings:network-wifi"); break;
        case CMD_LOCK:            g.LaunchTarget(L"#lock"); break;
        case CMD_RELOAD:          g.ReloadShaderWithToast(); break;
        case CMD_SHORTCUTS:       g.ShowShortcuts(); break;
        case CMD_ABOUT:           g.ShowAbout(); break;
        case CMD_QUIT:            PostQuitMessage(0); break;
        case CMD_DOCK_OPEN:
            if (!g.dockCtxTarget.empty() && g.dockCtxTarget != L"#hwnd" && g.dockCtxTarget.rfind(L"#hwnd:", 0) != 0) {
                g.LaunchTarget(g.dockCtxTarget);
            }
            break;
        case CMD_DOCK_FOCUS:
            if (g.dockCtxHwnd && IsWindow(g.dockCtxHwnd)) {
                if (IsIconic(g.dockCtxHwnd)) ShowWindow(g.dockCtxHwnd, SW_RESTORE);
                SetForegroundWindow(g.dockCtxHwnd);
            }
            break;
        case CMD_DOCK_MINIMIZE:
            if (g.dockCtxHwnd && IsWindow(g.dockCtxHwnd)) ShowWindow(g.dockCtxHwnd, SW_MINIMIZE);
            break;
        case CMD_DOCK_CLOSE:
            if (g.dockCtxHwnd && IsWindow(g.dockCtxHwnd)) PostMessageW(g.dockCtxHwnd, WM_CLOSE, 0, 0);
            break;
        }
        return 0;
    case WM_HOTKEY:
        if (wp == HOTKEY_SEARCH) g.ToggleSearch();
        else if (wp == HOTKEY_TBAR) g.ToggleTaskbar();
        else if (wp == HOTKEY_QUIT) PostQuitMessage(0);
        return 0;
    case WM_CLOSE: PostQuitMessage(0); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT CALLBACK DockProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CLOSE: PostQuitMessage(0); return 0;
    case WM_NCHITTEST: {
        POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ScreenToClient(hwnd, &pt);
        float px = static_cast<float>(pt.x), py = static_cast<float>(pt.y);
        float W = static_cast<float>(g.sDock.w), H = static_cast<float>(g.sDock.h);
        float dockX, dockY, dockW, dockH;
        std::vector<float> centers;
        g.ComputeDockLayout(W, H, dockX, dockY, dockW, dockH, centers);
        if (PointInRoundRect(px, py, dockX, dockY, dockW, dockH, 24.f * g.dpr)) return HTCLIENT;
        // Also keep lifted magnified icons clickable
        float baseIcon = 48.f * g.dpr;
        for (int i = 0; i < static_cast<int>(g.dock.size()); ++i) {
            const auto& it = g.dock[i];
            float sz = baseIcon * it.scale;
            float lift = (it.scale - 1.0f) * 18.f * g.dpr;
            float ix = centers[i] - sz * 0.5f;
            float iy = dockY + dockH - 15.f * g.dpr - sz - lift - it.bounce * g.dpr;
            if (px >= ix && px <= ix + sz && py >= iy && py <= iy + sz) return HTCLIENT;
        }
        if (g.dockHover >= 0) {
            float tipX, tipY, tipW, tipH, tailOff;
            g.GetDockTooltipRect(W, H, tipX, tipY, tipW, tipH, tailOff);
            if (PointInRoundRect(px, py, tipX, tipY, tipW, tipH, 12.f * g.dpr)) return HTCLIENT;
        }
        return HTTRANSPARENT;
    }
    case WM_MOUSEMOVE: {
        g.dockMouse = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        if (!g.dockMouseIn) {
            g.dockMouseIn = true;
            TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
        }
        g.MarkDirty(ShellApp::DIRTY_DOCK);
        return 0;
    }
    case WM_MOUSELEAVE: g.dockMouseIn = false; g.dockHover = -1; g.MarkDirty(ShellApp::DIRTY_DOCK); return 0;
    case WM_LBUTTONUP:
        if (g.dockHover >= 0 && g.dockHover < static_cast<int>(g.dock.size())) {
            auto& item = g.dock[g.dockHover];
            item.bounceV = 230.f;
            g.MarkDirty(ShellApp::DIRTY_DOCK);
            if (item.isRunningEntry && item.runningHwnd) {
                g.ActivateWindow(item.runningHwnd);
            } else if (item.runningHwnd && !item.isFocused && item.target[0] != L'#') {
                g.ActivateWindow(item.runningHwnd);
            } else {
                g.LaunchTarget(item.target);
            }
        }
        return 0;
    case WM_RBUTTONUP: {
        POINT cl{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        float dockX, dockY, dockW, dockH;
        std::vector<float> centers;
        g.ComputeDockLayout(static_cast<float>(g.sDock.w), static_cast<float>(g.sDock.h), dockX, dockY, dockW, dockH, centers);
        int hit = -1;
        float halfSlot = (48.f + 10.f) * 0.5f * g.dpr;
        for (int i = 0; i < static_cast<int>(centers.size()); ++i) {
            if (std::fabs(static_cast<float>(cl.x) - centers[i]) < halfSlot) { hit = i; break; }
        }
        POINT scr = cl;
        ClientToScreen(hwnd, &scr);
        g.ShowDockIconMenu(g.sMenu.hwnd, scr, hit);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT CALLBACK WidgetProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    WidgetWin* ww = g.WidgetByHwnd(hwnd);
    if (!ww) return DefWindowProcW(hwnd, msg, wp, lp);
    switch (msg) {
    case WM_NCHITTEST: {
        POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ScreenToClient(hwnd, &pt);
        float pad = kWidgetPadLogical * g.dpr;
        float cw = static_cast<float>(ww->surf.w) - pad * 2.f;
        float ch = static_cast<float>(ww->surf.h) - pad * 2.f;
        if (PointInRoundRect(static_cast<float>(pt.x), static_cast<float>(pt.y), pad, pad, cw, ch, 24.f * g.dpr)) {
            return HTCLIENT;
        }
        return HTTRANSPARENT;
    }
    case WM_LBUTTONDOWN:
        ww->dragging = true;
        ww->dragOff = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        SetCapture(hwnd);
        g.MarkDirty(g.WidgetDirtyBit(ww));
        return 0;
    case WM_MOUSEMOVE:
        if (!ww->mouseIn) {
            ww->mouseIn = true;
            TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            g.MarkDirty(g.WidgetDirtyBit(ww));
        }
        if (ww->dragging) {
            POINT pt{}; GetCursorPos(&pt);
            ww->x = static_cast<float>(pt.x - ww->dragOff.x);
            ww->y = static_cast<float>(pt.y - ww->dragOff.y);
            ww->animX.Snap(ww->x);
            ww->animY.Snap(ww->y);
            SetWindowPos(hwnd, nullptr, static_cast<int>(ww->x), static_cast<int>(ww->y), 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            g.MarkDirty(g.WidgetDirtyBit(ww));
        }
        return 0;
    case WM_MOUSELEAVE: ww->mouseIn = false; g.MarkDirty(g.WidgetDirtyBit(ww)); return 0;
    case WM_LBUTTONUP:
        if (ww->dragging) {
            ww->dragging = false;
            ReleaseCapture();
            // Magnetic snap visible glass card edges & 12px visible gap to screen edges & sibling widgets
            int pad = g.S(kWidgetPadLogical);
            RECT bounds{ g.monX, g.monY, g.monX + g.monW, g.monY + g.monH };
            std::vector<WidgetRect> others;
            for (auto* o : g.AllWidgets()) {
                if (o == ww || !o->visible) continue;
                others.push_back({ static_cast<int>(o->x) + pad, static_cast<int>(o->y) + pad, o->w - pad * 2, o->h - pad * 2 });
            }
            POINT snapped = SnapWidgetPos(static_cast<int>(ww->x) + pad, static_cast<int>(ww->y) + pad,
                                          ww->w - pad * 2, ww->h - pad * 2,
                                          bounds, g.S(46), g.S(92), others, g.S(18));
            ww->x = static_cast<float>(snapped.x - pad);
            ww->y = static_cast<float>(snapped.y - pad);
            g.SaveCurrentSettings();
            g.MarkDirty();
            if (ww == &g.wWeather && std::abs(GET_X_LPARAM(lp) - ww->dragOff.x) < 4 && std::abs(GET_Y_LPARAM(lp) - ww->dragOff.y) < 4) {
                g.weather.TriggerRefresh();
                g.ShowToast(L"Refreshing weather...", L"\uE753");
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
    case WM_NCHITTEST: {
        if (!g.showPanel || g.panelAnim.val < 0.05f) return HTTRANSPARENT;
        POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ScreenToClient(hwnd, &pt);
        float ySlide = (1.0f - g.panelAnim.val) * -18.0f * g.dpr;
        float qx = pg.pad, qy = pg.pad + ySlide;
        float qw = static_cast<float>(g.sPanel.w) - pg.pad * 2.f;
        float qh = static_cast<float>(g.sPanel.h) - pg.pad * 2.f - 12.f * g.dpr;
        if (PointInRoundRect(static_cast<float>(pt.x), static_cast<float>(pt.y), qx, qy, qw, qh, 26.f * g.dpr)) {
            return HTCLIENT;
        }
        return HTTRANSPARENT;
    }
    case WM_MOUSEMOVE: {
        if (!g.showPanel) return 0;
        float x = static_cast<float>(GET_X_LPARAM(lp)), y = static_cast<float>(GET_Y_LPARAM(lp));
        if (!g.panelMouseIn) {
            g.panelMouseIn = true;
            TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
        }
        if (g.draggingVol) { handleVol(static_cast<int>(x)); g.MarkDirty(ShellApp::DIRTY_PANEL | ShellApp::DIRTY_MENU); return 0; }
        if (g.draggingBright) { handleBright(static_cast<int>(x)); g.MarkDirty(ShellApp::DIRTY_PANEL); return 0; }
        int pt = g.panelHoverTile, pm = g.panelHoverMedia, pa = g.panelHoverAction;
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
                D2D1_RECT_F mr = g.GetPanelMediaBtnRect(pg, pg.innerX, pg.mediaY, i);
                if (x >= mr.left && x <= mr.right && y >= mr.top && y <= mr.bottom) { g.panelHoverMedia = i; break; }
            }
        }
        g.panelHoverAction = hitActionPill(x, y);
        if (pt != g.panelHoverTile || pm != g.panelHoverMedia || pa != g.panelHoverAction) g.MarkDirty(ShellApp::DIRTY_PANEL);
        return 0;
    }
    case WM_MOUSELEAVE: g.panelMouseIn = false; g.panelHoverTile = g.panelHoverMedia = g.panelHoverAction = -1; g.MarkDirty(ShellApp::DIRTY_PANEL); return 0;
    case WM_LBUTTONDOWN: {
        if (!g.showPanel) return 0;
        float x = static_cast<float>(GET_X_LPARAM(lp)), y = static_cast<float>(GET_Y_LPARAM(lp));
        if (x >= pg.innerX && x <= pg.innerX + pg.innerW) {
            if (y >= pg.brightY + 22 * g.dpr && y <= pg.brightY + pg.sliderH) {
                g.draggingBright = true; SetCapture(hwnd); handleBright(static_cast<int>(x)); g.MarkDirty(ShellApp::DIRTY_PANEL);
            } else if (y >= pg.volY + 22 * g.dpr && y <= pg.volY + pg.sliderH) {
                g.draggingVol = true; SetCapture(hwnd); handleVol(static_cast<int>(x)); g.MarkDirty(ShellApp::DIRTY_PANEL | ShellApp::DIRTY_MENU);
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
            g.audio.ToggleMute(); g.muted = g.audio.IsMuted(); g.MarkDirty(); return 0;
        }
        // Tiles
        for (int i = 0; i < 6; ++i) {
            int col = i % 2, row = i / 2;
            float tx = pg.innerX + col * (pg.tileW + pg.gap);
            float ty = pg.tileY0 + row * (pg.tileH + pg.gap);
            if (x >= tx && x <= tx + pg.tileW && y >= ty && y <= ty + pg.tileH) {
                switch (i) {
                case 0: g.LaunchTarget(L"ms-settings:network-wifi"); break;
                case 1: g.ToggleDarkMode(); break;
                case 2: g.ToggleQuietMode(); break;
                case 3: g.ToggleTaskbar(); break;
                case 4: g.ToggleWidgets(); break;
                case 5: g.SetPreset((g.presetIdx + 1) % 4); break;
                }
                return 0;
            }
        }
        // Media buttons (exact shared rect with renderer!)
        if (y >= pg.mediaY && y <= pg.mediaY + pg.mediaH) {
            for (int i = 0; i < 3; ++i) {
                D2D1_RECT_F mr = g.GetPanelMediaBtnRect(pg, pg.innerX, pg.mediaY, i);
                if (x >= mr.left && x <= mr.right && y >= mr.top && y <= mr.bottom) {
                    if (i == 0) { SendMediaKey(VK_MEDIA_PREV_TRACK); g.mediaProgress = 0.08f; }
                    else if (i == 1) { SendMediaKey(VK_MEDIA_PLAY_PAUSE); g.mediaPaused = !g.mediaPaused; }
                    else { SendMediaKey(VK_MEDIA_NEXT_TRACK); g.mediaProgress = 0.04f; }
                    g.MarkDirty();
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
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE && g.showPanel) {
            g.showPanel = false;
            g.lastPanelDeactivateTick = GetTickCount();
            g.MarkDirty(ShellApp::DIRTY_PANEL | ShellApp::DIRTY_DOCK | ShellApp::DIRTY_MENU);
        }
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT CALLBACK SearchProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto sg = g.ComputeSearchGeom();
    auto copyMath = [&](bool closeAfter = true) {
        if (!g.mathResult.empty() && g.CopyTextToClipboard(hwnd, g.mathResult)) {
            g.ShowToast(L"Copied: " + g.mathResult, L"\uE8C8");
        }
        if (closeAfter) g.ToggleSearch();
    };
    switch (msg) {
    case WM_NCHITTEST: {
        if (!g.showSearch || g.searchAnim.val < 0.05f) return HTTRANSPARENT;
        POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ScreenToClient(hwnd, &pt);
        float ySlide = (1.0f - g.searchAnim.val) * 16.0f * g.dpr;
        float sx = sg.pad, sy = sg.pad + ySlide;
        float sw = static_cast<float>(g.sSearch.w) - sg.pad * 2.f;
        float sh = static_cast<float>(g.sSearch.h) - sg.pad * 2.f - 12.f * g.dpr;
        if (PointInRoundRect(static_cast<float>(pt.x), static_cast<float>(pt.y), sx, sy, sw, sh, 26.f * g.dpr)) {
            return HTCLIENT;
        }
        return HTTRANSPARENT;
    }
    case WM_MOUSEMOVE: {
        if (!g.showSearch) return 0;
        TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&tme);
        float x = static_cast<float>(GET_X_LPARAM(lp)), y = static_cast<float>(GET_Y_LPARAM(lp));
        int prevF = g.searchFilterHover, prevH = g.searchHover;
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
        if (!g.mathResult.empty()) ry += 56 * g.dpr;
        if (y >= ry && y < static_cast<float>(g.sSearch.h) - 38 * g.dpr) {
            int idx = static_cast<int>((y - ry) / sg.rowH);
            if (idx >= 0 && idx < static_cast<int>(g.matches.size())) g.searchHover = idx;
        }
        if (prevF != g.searchFilterHover || prevH != g.searchHover) g.MarkDirty(ShellApp::DIRTY_SEARCH);
        return 0;
    }
    case WM_MOUSELEAVE: g.searchFilterHover = -1; g.searchHover = -1; g.MarkDirty(ShellApp::DIRTY_SEARCH); return 0;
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
            if (y >= ry && y <= ry + 50 * g.dpr) { copyMath(true); return 0; }
            ry += 56 * g.dpr;
        }
        if (y >= ry && y < static_cast<float>(g.sSearch.h) - 38 * g.dpr) {
            int idx = static_cast<int>((y - ry) / sg.rowH);
            if (idx >= 0 && idx < static_cast<int>(g.matches.size())) {
                std::wstring t = g.matches[idx]->target;
                HWND wh = g.matches[idx]->windowHwnd;
                g.ToggleSearch();
                g.LaunchTarget(t, wh);
            }
        }
        return 0;
    }
    case WM_CHAR:
        if (!g.showSearch) return 0;
        if (wp == VK_BACK) {
            if (GetKeyState(VK_CONTROL) < 0) return 0; // handled in WM_KEYDOWN
            if (g.querySelectedAll) { g.query.clear(); g.querySelectedAll = false; }
            else if (!g.query.empty()) g.query.pop_back();
            g.UpdateSearchResults(); g.caretPhase = 0.0f;
        } else if (wp == VK_RETURN) {
            if (!g.mathResult.empty()) copyMath(true);
            else if (g.searchSel >= 0 && g.searchSel < static_cast<int>(g.matches.size())) {
                std::wstring t = g.matches[g.searchSel]->target;
                HWND wh = g.matches[g.searchSel]->windowHwnd;
                g.ToggleSearch();
                g.LaunchTarget(t, wh);
            }
        } else if (wp == VK_TAB) {
            g.searchFilter = static_cast<SearchFilter>((static_cast<int>(g.searchFilter) + 1) % 3);
            g.UpdateSearchResults();
        } else if (wp >= 32 && wp != 127) {
            if (g.querySelectedAll) { g.query.clear(); g.querySelectedAll = false; }
            if (g.query.size() < 80) g.query.push_back(static_cast<wchar_t>(wp));
            g.UpdateSearchResults();
            g.caretPhase = 0.0f;
        }
        return 0;
    case WM_KEYDOWN: {
        if (!g.showSearch) return 0;
        bool ctrl = (GetKeyState(VK_CONTROL) < 0);
        if (ctrl && wp == 'A') {
            if (!g.query.empty()) { g.querySelectedAll = true; g.MarkDirty(); }
            return 0;
        }
        if (ctrl && wp == 'V') {
            std::wstring p = g.PasteTextFromClipboard(hwnd);
            if (!p.empty()) {
                if (g.querySelectedAll) { g.query.clear(); g.querySelectedAll = false; }
                for (wchar_t ch : p) {
                    if (g.query.size() < 80) g.query.push_back(ch);
                }
                g.UpdateSearchResults();
                g.caretPhase = 0.0f;
            }
            return 0;
        }
        if (ctrl && wp == 'C') {
            if (!g.mathResult.empty()) {
                copyMath(false);
            } else if (!g.query.empty() && g.CopyTextToClipboard(hwnd, g.query)) {
                g.ShowToast(L"Copied query", L"\uE8C8");
            }
            return 0;
        }
        if (ctrl && wp == VK_BACK) {
            if (g.querySelectedAll) { g.query.clear(); g.querySelectedAll = false; }
            else DeletePrevWord(g.query);
            g.UpdateSearchResults();
            g.caretPhase = 0.0f;
            return 0;
        }
        if (wp == VK_ESCAPE) g.ToggleSearch();
        else if (wp == VK_DOWN && !g.matches.empty()) { g.searchSel = (g.searchSel + 1) % static_cast<int>(g.matches.size()); g.MarkDirty(ShellApp::DIRTY_SEARCH); }
        else if (wp == VK_UP && !g.matches.empty()) { g.searchSel = (g.searchSel - 1 + static_cast<int>(g.matches.size())) % static_cast<int>(g.matches.size()); g.MarkDirty(ShellApp::DIRTY_SEARCH); }
        return 0;
    }
    case WM_ACTIVATE: if (LOWORD(wp) == WA_INACTIVE && g.showSearch) { g.showSearch = false; g.MarkDirty(ShellApp::DIRTY_SEARCH | ShellApp::DIRTY_DOCK | ShellApp::DIRTY_MENU); } return 0;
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
        bool gfxOk = g.gfx.Init(1280, 720, 1.0f) && g.SavePreviewBmp(L"", false, 1.0f);
        g.Cleanup();
        CoUninitialize();
        return (coreOk && gfxOk) ? 0 : 2;
    }

    // Preview screenshot exports (--preview-shot, --preview-shot-light, --preview-shot-dpi150)
    if (cmdLine && std::wcsstr(cmdLine, L"--preview-shot-dpi150")) {
        const wchar_t* p = std::wcsstr(cmdLine, L"--preview-shot-dpi150") + 21;
        while (*p == L' ' || *p == L'"') ++p;
        std::wstring out = p;
        while (!out.empty() && (out.back() == L'"' || out.back() == L' ')) out.pop_back();
        bool ok = g.gfx.Init(1920, 1080, 1.5f) && g.SavePreviewBmp(out, false, 1.5f);
        g.Cleanup();
        CoUninitialize();
        return ok ? 0 : 3;
    }
    if (cmdLine && std::wcsstr(cmdLine, L"--preview-shot-light")) {
        const wchar_t* p = std::wcsstr(cmdLine, L"--preview-shot-light") + 20;
        while (*p == L' ' || *p == L'"') ++p;
        std::wstring out = p;
        while (!out.empty() && (out.back() == L'"' || out.back() == L' ')) out.pop_back();
        bool ok = g.gfx.Init(1280, 720, 1.0f) && g.SavePreviewBmp(out, true, 1.0f);
        g.Cleanup();
        CoUninitialize();
        return ok ? 0 : 3;
    }
    if (cmdLine && std::wcsstr(cmdLine, L"--preview-shot")) {
        const wchar_t* p = std::wcsstr(cmdLine, L"--preview-shot") + 14;
        while (*p == L' ' || *p == L'"') ++p;
        std::wstring out = p;
        while (!out.empty() && (out.back() == L'"' || out.back() == L' ')) out.pop_back();
        bool ok = g.gfx.Init(1280, 720, 1.0f) && g.SavePreviewBmp(out, false, 1.0f);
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

    if (!g.gfx.Init(static_cast<UINT>(g.monW), static_cast<UINT>(g.monH), g.dpr)) {
        MessageBoxW(nullptr, L"BLAST UI could not initialize Direct3D 11 or load glass.hlsl.", kAppFullName, MB_OK | MB_ICONERROR);
        CoUninitialize();
        return 1;
    }
    g.watchdog = SpawnTaskbarWatchdog();
    g.settingsPath = GetSettingsPath();
    g.wmTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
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
    g.LoadAndApplySettings();
    g.isLiveShell = true;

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
    reg(kClsToast, ToastProc);

    DWORD exBar = WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    DWORD exDock = exBar | WS_EX_LAYERED | WS_EX_TRANSPARENT;
    DWORD exWid = WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_LAYERED | WS_EX_TRANSPARENT;
    DWORD exPop = WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_TRANSPARENT;
    DWORD exToast = WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_LAYERED | WS_EX_TRANSPARENT;

    int menuH = g.S(kMenuBarHLogical);
    HWND hMenu = CreateWindowExW(exBar, kClsMenu, L"BLAST UI Menu Bar", WS_POPUP | WS_VISIBLE,
                                 g.monX, g.monY, g.monW, menuH, nullptr, nullptr, hInst, nullptr);
    g.gfx.CreateSurface(g.sMenu, hMenu, static_cast<UINT>(g.monW), static_cast<UINT>(menuH));
    g.AddTrayIcon(hMenu);

    int dockW = g.ComputeDockSurfaceW(), dockH = g.S(kDockSurfaceHLogical);
    int dockX = g.monX + (g.monW - dockW) / 2, dockY = g.monY + g.monH - dockH;
    HWND hDock = CreateWindowExW(exDock, kClsDock, L"BLAST UI Dock", WS_POPUP | WS_VISIBLE,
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
    g.ApplyWidgetVisibility();

    int panW = g.S(kPanelWinW), panH = g.S(kPanelWinH);
    HWND hPan = CreateWindowExW(exPop, kClsPanel, L"BLAST UI Quick Panel", WS_POPUP,
                                g.monX + g.monW - panW - g.S(12), g.monY + g.S(44), panW, panH, nullptr, nullptr, hInst, nullptr);
    g.gfx.CreateSurface(g.sPanel, hPan, static_cast<UINT>(panW), static_cast<UINT>(panH));

    int srW = g.S(kSearchWinW), srH = g.S(kSearchWinH);
    HWND hSr = CreateWindowExW(exPop, kClsSearch, L"BLAST UI Quick Search", WS_POPUP,
                               g.monX + (g.monW - srW) / 2, g.monY + g.monH / 5, srW, srH, nullptr, nullptr, hInst, nullptr);
    g.gfx.CreateSurface(g.sSearch, hSr, static_cast<UINT>(srW), static_cast<UINT>(srH));

    int tsW = g.S(260), tsH = g.S(58);
    HWND hTs = CreateWindowExW(exToast, kClsToast, L"BLAST UI Toast", WS_POPUP,
                               g.monX + (g.monW - tsW) / 2, g.monY + g.S(44), tsW, tsH, nullptr, nullptr, hInst, nullptr);
    g.gfx.CreateSurface(g.sToast, hTs, static_cast<UINT>(tsW), static_cast<UINT>(tsH));

    RegisterHotKey(hMenu, HOTKEY_SEARCH, MOD_ALT, VK_SPACE);
    RegisterHotKey(hMenu, HOTKEY_TBAR,   MOD_CONTROL | MOD_ALT, 'T');
    RegisterHotKey(hMenu, HOTKEY_QUIT,   MOD_CONTROL | MOD_ALT | MOD_SHIFT, 'Q');

    QueryPerformanceFrequency(&g.freq);
    QueryPerformanceCounter(&g.lastTick);
    g.SyncClickThroughRegions();
    g.MarkDirty(ShellApp::DIRTY_ALL);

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

        bool animating = false;
        if (g.showSearch) {
            bool caretOn = std::fmod(g.caretPhase, 1.0f) < 0.54f;
            if (caretOn != g.lastCaretOn) { g.lastCaretOn = caretOn; g.MarkDirty(ShellApp::DIRTY_SEARCH); }
        }
        if (g.media.active && !g.mediaPaused && g.showPanel) {
            g.mediaProgress += dt * 0.012f;
            if (g.mediaProgress > 1.0f) g.mediaProgress = 0.02f;
            g.MarkDirty(ShellApp::DIRTY_PANEL);
            animating = true;
        }

        // Toast countdown
        if (g.toastTimer > 0.0f) {
            g.toastTimer -= dt;
            if (g.toastTimer <= 0.0f) { g.toastTimer = 0.0f; g.MarkDirty(ShellApp::DIRTY_TOAST); }
        }

        DWORD tick = GetTickCount();
        auto own = g.OwnHwnds();

        SYSTEMTIME stNow{}; GetLocalTime(&stNow);
        if (stNow.wMinute != g.lastClockMinute) {
            g.lastClockMinute = stNow.wMinute;
            g.MarkDirty(ShellApp::DIRTY_MENU | ShellApp::DIRTY_CLOCK | ShellApp::DIRTY_CAL);
        }

        bool wf = g.weather.shared->fetching.load();
        if (g.lastWeatherFetching && !wf) g.MarkDirty(ShellApp::DIRTY_WEATHER);
        g.lastWeatherFetching = wf;

        if (tick - g.lastStatsTick > 1500) {
            int pCpu = g.stats.cpuPct, pRam = g.stats.ramPct, pBat = g.stats.batteryPct;
            g.stats.Sample();
            if (g.stats.cpuPct != pCpu || g.stats.ramPct != pRam || g.stats.batteryPct != pBat) {
                g.MarkDirty(ShellApp::DIRTY_STATUS | (g.stats.batteryPct != pBat ? ShellApp::DIRTY_MENU : 0u));
            }
            g.lastStatsTick = tick;
        }
        if (tick - g.lastTitleTick > 400) {
            std::wstring prevTitle = g.activeTitle;
            g.activeTitle = ActiveWindowTitle(own);
            if (g.activeTitle != prevTitle) g.MarkDirty(ShellApp::DIRTY_MENU);
            g.lastTitleTick = tick;
        }
        if (tick - g.lastHotTick > 500) {
            bool attempted = false;
            bool ok = g.gfx.CheckHotReload(&attempted);
            if (attempted) {
                if (ok) g.ShowToast(L"Reloaded glass.hlsl", L"\uE72C", false);
                else    g.ShowToast(L"glass.hlsl compile error (kept previous)", L"\uE783", true, 3.2f);
                g.MarkDirty(ShellApp::DIRTY_ALL);
            }
            g.lastHotTick = tick;
        }
        if (tick - g.lastNetTick > 5000) {
            bool prevNet = g.wifiOnline;
            g.wifiOnline = IsNetworkConnected();
            if (g.wifiOnline != prevNet) g.MarkDirty(ShellApp::DIRTY_MENU | ShellApp::DIRTY_PANEL);
            g.lastNetTick = tick;
        }
        if (tick - g.lastMediaTick > (g.showPanel ? 1800u : 3500u)) {
            std::wstring prevMt = g.media.title;
            bool prevAct = g.media.active;
            g.media = DetectNowPlaying();
            if (g.media.title != prevMt || g.media.active != prevAct) g.MarkDirty(ShellApp::DIRTY_PANEL);
            g.lastMediaTick = tick;
        }
        if (tick - g.lastWinTick > 1000) {
            std::vector<HWND> prevHwnds;
            for (const auto& lw : g.liveWindows) prevHwnds.push_back(lw.hwnd);
            HWND prevFg = nullptr;
            for (const auto& lw : g.liveWindows) if (lw.focused) { prevFg = lw.hwnd; break; }
            g.liveWindows = EnumerateRunningWindows(own, 10);
            bool changed = (g.liveWindows.size() != prevHwnds.size());
            HWND newFg = nullptr;
            if (!changed) {
                for (size_t i = 0; i < g.liveWindows.size(); ++i) {
                    if (g.liveWindows[i].hwnd != prevHwnds[i]) { changed = true; break; }
                    if (g.liveWindows[i].focused) newFg = g.liveWindows[i].hwnd;
                }
            }
            if (newFg != prevFg) changed = true;
            if (changed) {
                g.RebuildDockList(g.sDock.d2dCtx);
                g.SyncDockWindowSize();
                g.MarkDirty(ShellApp::DIRTY_DOCK);
            }
            g.lastWinTick = tick;
        }
        if (tick - g.lastFsTick > 400) {
            bool fs = IsFullscreenAppActive(g.mon, own);
            if (fs != g.hiddenForFullscreen) {
                g.hiddenForFullscreen = fs;
                int c = fs ? SW_HIDE : SW_SHOWNA;
                ShowWindow(hMenu, c); ShowWindow(hDock, c);
                if (fs) ShowWindow(hTs, SW_HIDE);
                g.ApplyWidgetVisibility();
                g.MarkDirty(ShellApp::DIRTY_ALL);
            }
            g.lastFsTick = tick;
        }

        // Smooth spring animations
        float prevPan = g.panelAnim.val, prevSr = g.searchAnim.val, prevTs = g.toastAnim.val;
        g.panelAnim.Step(g.showPanel ? 1.0f : 0.0f, 340.0f, 24.0f, dt);
        g.searchAnim.Step(g.showSearch ? 1.0f : 0.0f, 360.0f, 26.0f, dt);
        g.toastAnim.Step(g.toastTimer > 0.0f ? 1.0f : 0.0f, 320.0f, 24.0f, dt);
        if (std::fabs(g.panelAnim.val - prevPan) > 0.001f) { g.MarkDirty(ShellApp::DIRTY_PANEL); animating = true; }
        if (std::fabs(g.searchAnim.val - prevSr) > 0.001f) { g.MarkDirty(ShellApp::DIRTY_SEARCH); animating = true; }
        if (std::fabs(g.toastAnim.val - prevTs) > 0.001f) { g.MarkDirty(ShellApp::DIRTY_TOAST); animating = true; }
        if (!g.showPanel && g.panelAnim.val < 0.01f && IsWindowVisible(hPan)) ShowWindow(hPan, SW_HIDE);
        if (!g.showSearch && g.searchAnim.val < 0.01f && IsWindowVisible(hSr)) ShowWindow(hSr, SW_HIDE);
        if (g.toastTimer <= 0.0f && g.toastAnim.val < 0.01f && IsWindowVisible(hTs)) ShowWindow(hTs, SW_HIDE);

        for (int i = 0; i < 8; ++i) {
            float o = g.menuHoverAnim[i];
            g.menuHoverAnim[i] = ExpLerp(o, (g.menuHoverIdx == i) ? 1.0f : 0.0f, 18.0f, dt);
            if (std::fabs(g.menuHoverAnim[i] - o) > 0.003f) { g.MarkDirty(ShellApp::DIRTY_MENU); animating = true; }
        }
        for (int i = 0; i < 6; ++i) {
            float o = g.panelTileHover[i];
            g.panelTileHover[i] = ExpLerp(o, (g.panelHoverTile == i) ? 1.0f : 0.0f, 18.0f, dt);
            if (std::fabs(g.panelTileHover[i] - o) > 0.003f) { g.MarkDirty(ShellApp::DIRTY_PANEL); animating = true; }
        }
        for (int i = 0; i < 3; ++i) {
            float o = g.panelMediaHover[i];
            g.panelMediaHover[i] = ExpLerp(o, (g.panelHoverMedia == i) ? 1.0f : 0.0f, 18.0f, dt);
            if (std::fabs(g.panelMediaHover[i] - o) > 0.003f) { g.MarkDirty(ShellApp::DIRTY_PANEL); animating = true; }
        }
        for (int i = 0; i < 3; ++i) {
            float o = g.panelActionHover[i];
            g.panelActionHover[i] = ExpLerp(o, (g.panelHoverAction == i) ? 1.0f : 0.0f, 18.0f, dt);
            if (std::fabs(g.panelActionHover[i] - o) > 0.003f) { g.MarkDirty(ShellApp::DIRTY_PANEL); animating = true; }
        }

        // Animate widget snap settling & hover glow
        const uint32_t wBits[4] = { ShellApp::DIRTY_CLOCK, ShellApp::DIRTY_STATUS, ShellApp::DIRTY_CAL, ShellApp::DIRTY_WEATHER };
        auto allW = g.AllWidgets();
        for (int wi = 0; wi < 4; ++wi) {
            auto* ww = allW[wi];
            float oh = ww->hoverAnim;
            ww->hoverAnim = ExpLerp(oh, ww->mouseIn ? 1.0f : 0.0f, 14.0f, dt);
            if (std::fabs(ww->hoverAnim - oh) > 0.003f) { g.MarkDirty(wBits[wi]); animating = true; }
            if (!ww->dragging && ww->surf.hwnd) {
                float ox = ww->animX.val, oy = ww->animY.val;
                ww->animX.Step(ww->x, 300.0f, 26.0f, dt);
                ww->animY.Step(ww->y, 300.0f, 26.0f, dt);
                if (std::fabs(ww->animX.val - ox) > 0.2f || std::fabs(ww->animY.val - oy) > 0.2f) {
                    SetWindowPos(ww->surf.hwnd, nullptr, static_cast<int>(std::lround(ww->animX.val)),
                                 static_cast<int>(std::lround(ww->animY.val)), 0, 0,
                                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
                    g.MarkDirty(wBits[wi]);
                    animating = true;
                }
            }
        }

        if (!g.hiddenForFullscreen) {
            // Update cross-process WS_EX_TRANSPARENT pass-through on Dock, Widgets, Quick Panel & Quick Search
            g.SyncClickThroughRegions();

            // Throttle live DXGI capture when idle (150ms = ~6.7Hz vs 16ms when actively hovering/animating)
            DWORD capInterval = (animating || g.dockMouseIn || g.showPanel || g.showSearch) ? 16u : 150u;
            bool newDeskFrame = g.gfx.CaptureDesktop(capInterval);
            if (newDeskFrame) g.MarkDirty(ShellApp::DIRTY_ALL);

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
                float oldSc = g.dock[i].scale;
                g.dock[i].scale = ExpLerp(oldSc, tgt, 16.0f, dt);
                if (std::fabs(g.dock[i].scale - oldSc) > 0.002f) { g.MarkDirty(ShellApp::DIRTY_DOCK); animating = true; }
                if (g.dock[i].bounce > 0.f || g.dock[i].bounceV != 0.f) {
                    g.dock[i].bounce += g.dock[i].bounceV * dt;
                    g.dock[i].bounceV -= 920.f * dt;
                    if (g.dock[i].bounce <= 0.f) { g.dock[i].bounce = 0.f; g.dock[i].bounceV = 0.f; }
                    g.MarkDirty(ShellApp::DIRTY_DOCK);
                    animating = true;
                }
            }
            if (hovered != g.dockHover) { g.dockHover = hovered; g.MarkDirty(ShellApp::DIRTY_DOCK); }

            uint32_t mask = g.dirtyMask;
            if (mask != ShellApp::DIRTY_NONE) {
                g.dirtyMask = ShellApp::DIRTY_NONE;
                if (mask & ShellApp::DIRTY_MENU) g.RenderMenuBar(g.sMenu, 0.0f, 0.0f);
                if (mask & ShellApp::DIRTY_DOCK) {
                    RECT drc{}; GetWindowRect(hDock, &drc);
                    g.RenderDock(g.sDock, static_cast<float>(drc.left - g.monX), static_cast<float>(drc.top - g.monY));
                }
                if (g.showWidgets) {
                    if (mask & ShellApp::DIRTY_CLOCK)   g.RenderWidgetWin(g.wClock,   0);
                    if (mask & ShellApp::DIRTY_STATUS)  g.RenderWidgetWin(g.wStatus,  1);
                    if (mask & ShellApp::DIRTY_CAL)     g.RenderWidgetWin(g.wCal,     2);
                    if (mask & ShellApp::DIRTY_WEATHER) g.RenderWidgetWin(g.wWeather, 3);
                }
                if ((mask & ShellApp::DIRTY_PANEL) && g.panelAnim.val > 0.01f) {
                    RECT prc{}; GetWindowRect(hPan, &prc);
                    g.RenderQuickPanel(g.sPanel, static_cast<float>(prc.left - g.monX), static_cast<float>(prc.top - g.monY), g.panelAnim.val);
                }
                if ((mask & ShellApp::DIRTY_SEARCH) && g.searchAnim.val > 0.01f) {
                    RECT src{}; GetWindowRect(hSr, &src);
                    g.RenderSearch(g.sSearch, static_cast<float>(src.left - g.monX), static_cast<float>(src.top - g.monY), g.searchAnim.val);
                }
                if ((mask & ShellApp::DIRTY_TOAST) && g.toastAnim.val > 0.01f) {
                    RECT trc{}; GetWindowRect(hTs, &trc);
                    g.RenderToast(g.sToast, static_cast<float>(trc.left - g.monX), static_cast<float>(trc.top - g.monY), g.toastAnim.val);
                }
                g.gfx.dcomp->Commit();
            }
        }
        // Idle-aware throttling: wake fast during animations/hover, sleep calmly when idle (wakes immediately on input!)
        DWORD waitMs = animating ? 14u : (g.dockMouseIn || g.showPanel || g.showSearch ? 33u : 80u);
        MsgWaitForMultipleObjects(0, nullptr, FALSE, waitMs, QS_ALLINPUT);
    }

    UnregisterHotKey(hMenu, HOTKEY_SEARCH);
    UnregisterHotKey(hMenu, HOTKEY_TBAR);
    UnregisterHotKey(hMenu, HOTKEY_QUIT);
    g.Cleanup();
    CoUninitialize();
    return 0;
}
