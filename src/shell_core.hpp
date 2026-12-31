#pragma once
// BLAST UI v7.0.0 by Udaykiran Jammula — Native Windows Liquid Glass Desktop Shell
// License: MIT (see LICENSE and NOTICE.md).
// Core utilities: presets, optics clamping, shared geometry (widgets/panel/search/settings/calendar),
// spring physics, math evaluator, calendar math & navigation, clock/temp formatting, city URL encoding,
// semver compare, widget snapping, persistent INI settings, auto-start registry, taskbar safety, Dark Mode,
// Volume COM, Brightness DDC/CI, Wi-Fi status, Media keys, async Weather & Update Check,
// running window enumeration, system stats, Start Menu deduplication, relevance-ranked search, hit-test helpers.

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
#include <shellapi.h>
#include <shlobj.h>
#include <dwmapi.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <physicalmonitorenumerationapi.h>
#include <highlevelmonitorconfigurationapi.h>
#include <wininet.h>
#include <winhttp.h>
#include <psapi.h>
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cwctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#pragma comment(lib, "wininet.lib")
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "dxva2.lib")

namespace bui {

constexpr wchar_t kAppName[]     = L"BLAST UI";
constexpr wchar_t kAppFullName[] = L"BLAST UI by Udaykiran Jammula";
constexpr wchar_t kAppVersion[]  = L"7.0.0";

// ---------- Shared Single-Source-of-Truth Logical Geometry ----------
// Live windows, Render*(), SavePreviewBmp(), and --self-test ALL use these exact values.
constexpr float kWidgetPadLogical     = 10.0f;
constexpr float kWidgetGapLogical     = 12.0f; // visible glass-to-glass gap
constexpr float kWidgetClockW         = 248.0f;
constexpr float kWidgetClockH         = 114.0f;
constexpr float kWidgetStatusW        = 248.0f;
constexpr float kWidgetStatusH        = 126.0f;
constexpr float kWidgetCalW           = 248.0f;
constexpr float kWidgetCalH           = 180.0f;
constexpr float kWidgetWeatherW       = 248.0f;
constexpr float kWidgetWeatherH       = 104.0f;
constexpr float kPanelWinW            = 340.0f;
constexpr float kPanelWinH            = 516.0f;
constexpr float kPanelPadLogical      = 12.0f;
constexpr float kSearchWinW           = 580.0f;
constexpr float kSearchWinH           = 396.0f;
constexpr float kSearchPadLogical     = 12.0f;
constexpr float kSettingsWinW         = 548.0f;
constexpr float kSettingsWinH         = 536.0f;
constexpr float kSettingsPadLogical   = 12.0f;
constexpr float kCalPopWinW           = 324.0f;
constexpr float kCalPopWinH           = 334.0f;
constexpr float kCalPopPadLogical     = 12.0f;
constexpr float kMenuBarHLogical      = 38.0f;
constexpr float kDockSurfaceHLogical  = 148.0f;
constexpr float kDockPillHLogical     = 68.0f;
constexpr float kDockPadXLogical      = 22.0f;

// ---------- Custom Optics Override Defaults & Clamping ----------
constexpr float kOptRefMin = 0.50f, kOptRefMax = 5.00f;
constexpr float kOptBlurMin = 0.0f, kOptBlurMax = 32.0f;
constexpr float kOptTintMin = 0.02f, kOptTintMax = 0.85f;
constexpr float kOptEdgeMin = 1.0f, kOptEdgeMax = 18.0f;
constexpr float kDockScaleMin = 0.75f, kDockScaleMax = 1.35f;
constexpr float kDefaultOptBlurAnchor = 12.0f;
constexpr float kDefaultOptTintAnchor = 0.34f;

struct OpticsParams {
    float refraction = 3.30f;
    float blur       = 12.0f;
    float tint       = 0.34f;
    float edge       = 9.5f;
};

constexpr OpticsParams kPresetOptics[4] = {
    { 2.25f,  6.0f, 0.18f,  5.5f }, // Clear
    { 3.30f, 12.0f, 0.34f,  9.5f }, // Liquid
    { 1.45f, 22.0f, 0.58f,  8.0f }, // Frosted
    { 3.90f,  4.0f, 0.14f, 13.0f }, // Prism
};

inline OpticsParams ClampOptics(OpticsParams o) {
    o.refraction = std::clamp(o.refraction, kOptRefMin, kOptRefMax);
    o.blur       = std::clamp(o.blur,       kOptBlurMin, kOptBlurMax);
    o.tint       = std::clamp(o.tint,       kOptTintMin, kOptTintMax);
    o.edge       = std::clamp(o.edge,       kOptEdgeMin, kOptEdgeMax);
    return o;
}

inline float ScaleOpticsBlur(float surfaceBias, const OpticsParams& o) {
    float b = std::clamp(o.blur, kOptBlurMin, kOptBlurMax);
    return std::clamp(b * (surfaceBias / kDefaultOptBlurAnchor), 0.0f, 32.0f);
}

inline float ScaleOpticsTint(float baseDark, float baseLight, bool isDark, const OpticsParams& o) {
    float base = isDark ? baseDark : baseLight;
    float t = std::clamp(o.tint, kOptTintMin, kOptTintMax);
    return std::clamp(base * (t / kDefaultOptTintAnchor), 0.02f, 0.88f);
}

// ---------- Clock & Temperature Formatting ----------
inline std::wstring FormatClockTime(int hour, int minute, int second, bool use24h, bool showSeconds) {
    wchar_t buf[32]{};
    hour = std::clamp(hour, 0, 23);
    minute = std::clamp(minute, 0, 59);
    second = std::clamp(second, 0, 59);
    if (use24h) {
        if (showSeconds) swprintf_s(buf, L"%02d:%02d:%02d", hour, minute, second);
        else             swprintf_s(buf, L"%02d:%02d", hour, minute);
    } else {
        int h12 = hour % 12;
        if (h12 == 0) h12 = 12;
        const wchar_t* ampm = (hour < 12) ? L"AM" : L"PM";
        if (showSeconds) swprintf_s(buf, L"%d:%02d:%02d %s", h12, minute, second, ampm);
        else             swprintf_s(buf, L"%d:%02d %s", h12, minute, ampm);
    }
    return buf;
}

inline std::wstring FormatMenuBarClock(const SYSTEMTIME& st, bool use24h, bool showSeconds) {
    static const wchar_t* days[] = { L"Sun",L"Mon",L"Tue",L"Wed",L"Thu",L"Fri",L"Sat" };
    static const wchar_t* mons[] = { L"",L"Jan",L"Feb",L"Mar",L"Apr",L"May",L"Jun",L"Jul",L"Aug",L"Sep",L"Oct",L"Nov",L"Dec" };
    int d = std::clamp<int>(st.wDayOfWeek, 0, 6);
    int m = std::clamp<int>(st.wMonth, 1, 12);
    return std::wstring(days[d]) + L" " + mons[m] + L" " + std::to_wstring(st.wDay) +
           L"  " + FormatClockTime(st.wHour, st.wMinute, st.wSecond, use24h, showSeconds);
}

inline std::wstring ConvertWeatherTemp(const std::wstring& rawTemp, bool wantFahrenheit) {
    if (rawTemp.empty() || rawTemp.find(L"--") != std::wstring::npos) return rawTemp;
    wchar_t* endPtr = nullptr;
    double val = std::wcstod(rawTemp.c_str(), &endPtr);
    if (endPtr == rawTemp.c_str() || !std::isfinite(val)) return rawTemp;
    bool srcIsF = (rawTemp.find(L'F') != std::wstring::npos || rawTemp.find(L'f') != std::wstring::npos);
    bool srcIsC = (rawTemp.find(L'C') != std::wstring::npos || rawTemp.find(L'c') != std::wstring::npos);
    if (!srcIsF && !srcIsC) srcIsC = true; // default assume Celsius from wttr.in metric
    double c = srcIsF ? ((val - 32.0) * 5.0 / 9.0) : val;
    double out = wantFahrenheit ? (c * 9.0 / 5.0 + 32.0) : c;
    long rounded = static_cast<long>(std::lround(out));
    wchar_t buf[32]{};
    swprintf_s(buf, L"%ld\u00B0%c", rounded, wantFahrenheit ? L'F' : L'C');
    return buf;
}

inline std::wstring UrlEncodeUtf8(const std::wstring& input) {
    if (input.empty()) return {};
    int needed = WideCharToMultiByte(CP_UTF8, 0, input.c_str(), static_cast<int>(input.size()), nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return {};
    std::string utf8(needed, '\0');
    WideCharToMultiByte(CP_UTF8, 0, input.c_str(), static_cast<int>(input.size()), utf8.data(), needed, nullptr, nullptr);
    std::wstring out;
    out.reserve(utf8.size() * 2);
    static const wchar_t kHex[] = L"0123456789ABCDEF";
    for (unsigned char c : utf8) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.' || c == '~') {
            out.push_back(static_cast<wchar_t>(c));
        } else {
            out.push_back(L'%');
            out.push_back(kHex[(c >> 4) & 0xF]);
            out.push_back(kHex[c & 0xF]);
        }
    }
    return out;
}

// Parse X.Y.Z from a string (tolerates leading 'v'/'V' and trailing whitespace/hash like version.txt).
inline bool ParseSemver(const std::wstring& raw, int& maj, int& min, int& pat) {
    maj = min = pat = 0;
    size_t i = 0;
    while (i < raw.size() && (raw[i] == L' ' || raw[i] == L'\t' || raw[i] == L'\r' || raw[i] == L'\n')) ++i;
    if (i < raw.size() && (raw[i] == L'v' || raw[i] == L'V')) ++i;
    auto readNum = [&](int& out) -> bool {
        if (i >= raw.size() || !std::iswdigit(raw[i])) return false;
        long v = 0;
        while (i < raw.size() && std::iswdigit(raw[i])) {
            v = v * 10 + (raw[i] - L'0');
            if (v > 999999) return false;
            ++i;
        }
        out = static_cast<int>(v);
        return true;
    };
    if (!readNum(maj)) return false;
    if (i >= raw.size() || raw[i] != L'.') return false;
    ++i;
    if (!readNum(min)) return false;
    if (i < raw.size() && raw[i] == L'.') {
        ++i;
        if (!readNum(pat)) return false;
    }
    return true;
}

// Returns -1 if a < b, 0 if a == b, +1 if a > b. Returns -2 if either string is invalid semver.
inline int CompareSemver(const std::wstring& a, const std::wstring& b) {
    int a1, a2, a3, b1, b2, b3;
    if (!ParseSemver(a, a1, a2, a3) || !ParseSemver(b, b1, b2, b3)) return -2;
    if (a1 != b1) return a1 < b1 ? -1 : 1;
    if (a2 != b2) return a2 < b2 ? -1 : 1;
    if (a3 != b3) return a3 < b3 ? -1 : 1;
    return 0;
}

// ---------- Calendar Month Navigation Helper ----------
inline void ShiftYearMonth(int& year, int& month, int delta) {
    int total = year * 12 + (month - 1) + delta;
    if (total < 12) total = 12; // clamp year >= 1
    year = total / 12;
    month = (total % 12) + 1;
}

// Exact rounded-rect hit-test used for WM_NCHITTEST -> HTTRANSPARENT click-through air.
inline bool PointInRoundRect(float px, float py, float rx, float ry, float rw, float rh, float rad) {
    if (rw <= 0.0f || rh <= 0.0f) return false;
    if (px < rx || py < ry || px > rx + rw || py > ry + rh) return false;
    float r = std::clamp(rad, 0.0f, std::min(rw, rh) * 0.5f);
    if (r <= 0.0f) return true;
    float cx = px, cy = py;
    if (px < rx + r) cx = rx + r;
    else if (px > rx + rw - r) cx = rx + rw - r;
    if (py < ry + r) cy = ry + r;
    else if (py > ry + rh - r) cy = ry + rh - r;
    float dx = px - cx, dy = py - cy;
    return (dx * dx + dy * dy) <= (r * r);
}

// Compute inner card bounds for widget kind (0=Clock, 1=Status, 2=Calendar, 3=Weather)
inline void GetWidgetInnerLogicalSize(int kind, float& outW, float& outH) {
    switch (kind) {
    case 0:  outW = kWidgetClockW;   outH = kWidgetClockH;   break;
    case 1:  outW = kWidgetStatusW;  outH = kWidgetStatusH;  break;
    case 2:  outW = kWidgetCalW;     outH = kWidgetCalH;     break;
    default: outW = kWidgetWeatherW; outH = kWidgetWeatherH; break;
    }
}

// Exact layout metrics for widgets, validated by --self-test at 100%, 125%, and 150% DPI.
struct WidgetContentBounds {
    float clockDigitsTop, clockDigitsH, clockPillTop, clockPillH;
    float statusHdrTop, statusHdrH, statusGaugeCy, statusGaugeRad, statusGaugeSw, statusLblTop, statusLblH;
    float calHdrTop, calHdrH, calDowTop, calDowH, calRow0Top, calRowStep, calRowH;
    float weatherHdrTop, weatherHdrH, weatherTempTop, weatherTempH, weatherCondTop, weatherCondH, weatherDetTop, weatherDetH;
};

inline WidgetContentBounds GetWidgetContentBounds(float dpr) {
    WidgetContentBounds b{};
    b.clockDigitsTop = 8.0f * dpr;    b.clockDigitsH = 58.0f * dpr;
    b.clockPillTop   = 78.0f * dpr;   b.clockPillH   = 24.0f * dpr;

    b.statusHdrTop   = 10.0f * dpr;   b.statusHdrH     = 16.0f * dpr;
    b.statusGaugeCy  = 65.0f * dpr;   b.statusGaugeRad = 25.0f * dpr;
    b.statusGaugeSw  = 5.5f * dpr;    b.statusLblTop   = 98.0f * dpr;
    b.statusLblH     = 14.0f * dpr;

    b.calHdrTop  = 11.0f * dpr;       b.calHdrH    = 18.0f * dpr;
    b.calDowTop  = 34.0f * dpr;       b.calDowH    = 16.0f * dpr;
    b.calRow0Top = 54.0f * dpr;       b.calRowStep = 19.0f * dpr;
    b.calRowH    = 18.0f * dpr;

    b.weatherHdrTop  = 10.0f * dpr;   b.weatherHdrH  = 16.0f * dpr;
    b.weatherTempTop = 26.0f * dpr;   b.weatherTempH = 35.0f * dpr;
    b.weatherCondTop = 62.0f * dpr;   b.weatherCondH = 16.0f * dpr;
    b.weatherDetTop  = 79.0f * dpr;   b.weatherDetH  = 15.0f * dpr;
    return b;
}

// Verify zero clipping & zero overlap across all 4 widgets (including 6-row calendar months).
inline bool CheckWidgetLayoutNoClip(float dpr) {
    auto b = GetWidgetContentBounds(dpr);
    float cw = kWidgetClockW * dpr,   ch = kWidgetClockH * dpr;
    float sw = kWidgetStatusW * dpr,  sh = kWidgetStatusH * dpr;
    float lw = kWidgetCalW * dpr,     lh = kWidgetCalH * dpr;
    float ww = kWidgetWeatherW * dpr, wh = kWidgetWeatherH * dpr;
    float minPad = 8.0f * dpr;

    bool clockOk = (cw > 200.0f * dpr) &&
                   (b.clockDigitsTop >= 6.0f * dpr) &&
                   (b.clockDigitsTop + b.clockDigitsH + 8.0f * dpr <= b.clockPillTop) &&
                   (b.clockPillTop + b.clockPillH + minPad <= ch);

    float ringTop = b.statusGaugeCy - b.statusGaugeRad - b.statusGaugeSw * 0.5f;
    float ringBot = b.statusGaugeCy + b.statusGaugeRad + b.statusGaugeSw * 0.5f;
    bool statusOk = (sw > 200.0f * dpr) &&
                    (b.statusHdrTop + b.statusHdrH + 8.0f * dpr <= ringTop) &&
                    (ringBot + 3.0f * dpr <= b.statusLblTop) &&
                    (b.statusLblTop + b.statusLblH + minPad <= sh);

    float row5Bot = b.calRow0Top + 5.0f * b.calRowStep + b.calRowH;
    bool calOk = (lw > 200.0f * dpr) &&
                 (b.calHdrTop + b.calHdrH + 3.0f * dpr <= b.calDowTop) &&
                 (b.calDowTop + b.calDowH + 2.0f * dpr <= b.calRow0Top) &&
                 (row5Bot + minPad <= lh);

    bool weatherOk = (ww > 200.0f * dpr) &&
                     (b.weatherHdrTop + b.weatherHdrH <= b.weatherTempTop + 1.0f * dpr) &&
                     (b.weatherTempTop + b.weatherTempH <= b.weatherCondTop + 1.0f * dpr) &&
                     (b.weatherCondTop + b.weatherCondH <= b.weatherDetTop + 1.0f * dpr) &&
                     (b.weatherDetTop + b.weatherDetH + minPad <= wh);

    return clockOk && statusOk && calOk && weatherOk;
}

// ---------- Settings Window & Calendar Popover Layout Validators ----------
struct SettingsContentBounds {
    float hdrTop, hdrH, tabsTop, tabsH, bodyTop, bodyBottom, footerTop, footerH;
};

inline SettingsContentBounds GetSettingsContentBounds(float dpr) {
    SettingsContentBounds b{};
    float ch = (kSettingsWinH - kSettingsPadLogical * 2.0f - 12.0f) * dpr;
    b.hdrTop = 14.0f * dpr;
    b.hdrH = 30.0f * dpr;
    b.tabsTop = 52.0f * dpr;
    b.tabsH = 32.0f * dpr;
    b.bodyTop = 94.0f * dpr;
    b.footerH = 52.0f * dpr;
    b.footerTop = ch - b.footerH - 12.0f * dpr;
    b.bodyBottom = b.footerTop - 10.0f * dpr;
    return b;
}

inline bool CheckSettingsLayoutNoClip(float dpr) {
    auto b = GetSettingsContentBounds(dpr);
    float cw = (kSettingsWinW - kSettingsPadLogical * 2.0f) * dpr;
    float ch = (kSettingsWinH - kSettingsPadLogical * 2.0f - 12.0f) * dpr;
    bool chromeOk = (cw >= 480.0f * dpr) &&
                    (b.hdrTop + b.hdrH + 6.0f * dpr <= b.tabsTop) &&
                    (b.tabsTop + b.tabsH + 8.0f * dpr <= b.bodyTop) &&
                    (b.footerTop + b.footerH + 8.0f * dpr <= ch);
    float bodyH = b.bodyBottom - b.bodyTop;
    // Tab 0 (Optics): presets(36)+gap(10) + 4 sliders(3*47+42=183)+gap(9) + dark toggle(36)+gap(8) + action row(34) = 316
    bool opticsOk = (316.0f * dpr <= bodyH);
    // Tab 1 (Dock & Shell): dock size card(68)+gap(12) + 3 toggles(2*58+48=164) = 244
    bool dockOk = (244.0f * dpr <= bodyH);
    // Tab 2 (Clock & Widgets): 3 toggles(2*45+38+9=137) + city input(38+10=48) + widgets lbl+chips(52+12=64) + reset row(34) = 283
    bool clockOk = (283.0f * dpr <= bodyH);
    return chromeOk && opticsOk && dockOk && clockOk;
}

struct CalPopoverContentBounds {
    float hdrTop, hdrH, dowTop, dowH, row0Top, rowStep, rowH, footerTop, footerH;
};

inline CalPopoverContentBounds GetCalPopoverContentBounds(float dpr) {
    CalPopoverContentBounds b{};
    float ch = (kCalPopWinH - kCalPopPadLogical * 2.0f - 12.0f) * dpr;
    b.hdrTop = 14.0f * dpr;
    b.hdrH = 26.0f * dpr;
    b.dowTop = 48.0f * dpr;
    b.dowH = 18.0f * dpr;
    b.row0Top = 70.0f * dpr;
    b.rowStep = 28.0f * dpr;
    b.rowH = 24.0f * dpr;
    b.footerH = 44.0f * dpr;
    b.footerTop = ch - b.footerH - 12.0f * dpr;
    return b;
}

inline bool CheckCalendarPopoverLayoutNoClip(float dpr) {
    auto b = GetCalPopoverContentBounds(dpr);
    float cw = (kCalPopWinW - kCalPopPadLogical * 2.0f) * dpr;
    float ch = (kCalPopWinH - kCalPopPadLogical * 2.0f - 12.0f) * dpr;
    float row5Bot = b.row0Top + 5.0f * b.rowStep + b.rowH;
    // Header horizontal clearance: padL(16) + max month title "September 2026"(~132) + gap(8) + prev(26)+today(54)+next(26)+gaps(8) + padR(14) = 284
    bool hdrHorizOk = (cw >= 284.0f * dpr);
    return hdrHorizOk &&
           (b.hdrTop + b.hdrH + 6.0f * dpr <= b.dowTop) &&
           (b.dowTop + b.dowH + 2.0f * dpr <= b.row0Top) &&
           (row5Bot + 6.0f * dpr <= b.footerTop) &&
           (b.footerTop + b.footerH + 8.0f * dpr <= ch);
}

// ---------- Persistent INI Settings (%APPDATA%\BLAST UI\settings.ini) ----------
inline std::wstring ExeDir();
inline std::wstring ExePath();

struct ShellSettings {
    bool showWidgets = true;
    bool wVisible[4] = { true, true, true, true };
    bool hasWidgetPos[4] = { false, false, false, false };
    int wx[4]{}, wy[4]{};
    bool hasDarkMode = false;
    bool darkMode = true;
    bool quietMode = false;
    int presetIdx = 1;

    // v7.0.0 settings
    bool clock24h = true;
    bool showSeconds = false;
    bool weatherFahrenheit = false;
    std::wstring weatherCity;
    float dockScale = 1.0f;
    bool dockAutoHide = false;
    float optRefraction = kPresetOptics[1].refraction;
    float optBlur = kPresetOptics[1].blur;
    float optTint = kPresetOptics[1].tint;
    float optEdge = kPresetOptics[1].edge;
    bool autoStart = false;
};

inline std::wstring GetSettingsPath() {
    wchar_t appData[MAX_PATH]{};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, appData))) {
        std::wstring dir = std::wstring(appData) + L"\\BLAST UI";
        CreateDirectoryW(dir.c_str(), nullptr);
        return dir + L"\\settings.ini";
    }
    return ExeDir() + L"\\settings.ini";
}

inline bool SaveSettingsIni(const std::wstring& path, const ShellSettings& s) {
    // Ensure parent dir exists
    auto slash = path.find_last_of(L"\\/");
    if (slash != std::wstring::npos) {
        CreateDirectoryW(path.substr(0, slash).c_str(), nullptr);
    }
    std::wstring tmp = path + L".tmp";
    FILE* f = nullptr;
    if (_wfopen_s(&f, tmp.c_str(), L"w, ccs=UTF-8") != 0 || !f) return false;
    OpticsParams cl = ClampOptics({ s.optRefraction, s.optBlur, s.optTint, s.optEdge });
    float ds = std::clamp(s.dockScale, kDockScaleMin, kDockScaleMax);
    std::wstring city = s.weatherCity;
    for (auto& ch : city) { if (ch == L'\r' || ch == L'\n') ch = L' '; }
    if (city.size() > 64) city.resize(64);

    std::fwprintf(f, L"[shell]\n");
    std::fwprintf(f, L"version=%s\n", kAppVersion);
    std::fwprintf(f, L"showWidgets=%d\n", s.showWidgets ? 1 : 0);
    std::fwprintf(f, L"darkMode=%d\n", s.darkMode ? 1 : 0);
    std::fwprintf(f, L"quietMode=%d\n", s.quietMode ? 1 : 0);
    std::fwprintf(f, L"presetIdx=%d\n", std::clamp(s.presetIdx, 0, 3));
    std::fwprintf(f, L"clock24h=%d\n", s.clock24h ? 1 : 0);
    std::fwprintf(f, L"showSeconds=%d\n", s.showSeconds ? 1 : 0);
    std::fwprintf(f, L"weatherFahrenheit=%d\n", s.weatherFahrenheit ? 1 : 0);
    std::fwprintf(f, L"weatherCity=%s\n", city.c_str());
    std::fwprintf(f, L"dockScale=%.3f\n", ds);
    std::fwprintf(f, L"dockAutoHide=%d\n", s.dockAutoHide ? 1 : 0);
    std::fwprintf(f, L"optRefraction=%.3f\n", cl.refraction);
    std::fwprintf(f, L"optBlur=%.3f\n", cl.blur);
    std::fwprintf(f, L"optTint=%.3f\n", cl.tint);
    std::fwprintf(f, L"optEdge=%.3f\n", cl.edge);
    std::fwprintf(f, L"autoStart=%d\n", s.autoStart ? 1 : 0);
    for (int i = 0; i < 4; ++i) {
        std::fwprintf(f, L"w%d_vis=%d\n", i, s.wVisible[i] ? 1 : 0);
        if (s.hasWidgetPos[i]) {
            std::fwprintf(f, L"w%d_x=%d\n", i, s.wx[i]);
            std::fwprintf(f, L"w%d_y=%d\n", i, s.wy[i]);
        }
    }
    std::fclose(f);
    if (!MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW(tmp.c_str());
        return false;
    }
    return true;
}

inline bool LoadSettingsIni(const std::wstring& path, ShellSettings& s) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"r, ccs=UTF-8") != 0 || !f) return false;
    wchar_t line[512]{};
    bool hasX[4]{}, hasY[4]{};
    bool hasOptRef = false, hasOptBlur = false, hasOptTint = false, hasOptEdge = false;
    while (std::fgetws(line, 512, f)) {
        std::wstring ln = line;
        while (!ln.empty() && (ln.back() == L'\r' || ln.back() == L'\n' || ln.back() == L' ' || ln.back() == L'\t')) ln.pop_back();
        if (ln.empty() || ln[0] == L'[' || ln[0] == L';' || ln[0] == L'#') continue;
        auto eq = ln.find(L'=');
        if (eq == std::wstring::npos) continue;
        std::wstring k = ln.substr(0, eq);
        std::wstring v = ln.substr(eq + 1);
        int iv = _wtoi(v.c_str());
        float fv = static_cast<float>(_wtof(v.c_str()));
        if (k == L"showWidgets") s.showWidgets = (iv != 0);
        else if (k == L"darkMode") { s.darkMode = (iv != 0); s.hasDarkMode = true; }
        else if (k == L"quietMode") s.quietMode = (iv != 0);
        else if (k == L"presetIdx") s.presetIdx = std::clamp(iv, 0, 3);
        else if (k == L"clock24h") s.clock24h = (iv != 0);
        else if (k == L"showSeconds") s.showSeconds = (iv != 0);
        else if (k == L"weatherFahrenheit") s.weatherFahrenheit = (iv != 0);
        else if (k == L"weatherCity") {
            s.weatherCity = v;
            if (s.weatherCity.size() > 64) s.weatherCity.resize(64);
        }
        else if (k == L"dockScale") s.dockScale = std::isfinite(fv) ? std::clamp(fv, kDockScaleMin, kDockScaleMax) : 1.0f;
        else if (k == L"dockAutoHide") s.dockAutoHide = (iv != 0);
        else if (k == L"optRefraction") { s.optRefraction = std::isfinite(fv) ? std::clamp(fv, kOptRefMin, kOptRefMax) : kPresetOptics[1].refraction; hasOptRef = true; }
        else if (k == L"optBlur")       { s.optBlur = std::isfinite(fv) ? std::clamp(fv, kOptBlurMin, kOptBlurMax) : kPresetOptics[1].blur; hasOptBlur = true; }
        else if (k == L"optTint")       { s.optTint = std::isfinite(fv) ? std::clamp(fv, kOptTintMin, kOptTintMax) : kPresetOptics[1].tint; hasOptTint = true; }
        else if (k == L"optEdge")       { s.optEdge = std::isfinite(fv) ? std::clamp(fv, kOptEdgeMin, kOptEdgeMax) : kPresetOptics[1].edge; hasOptEdge = true; }
        else if (k == L"autoStart") s.autoStart = (iv != 0);
        else {
            for (int i = 0; i < 4; ++i) {
                std::wstring p = L"w" + std::to_wstring(i);
                if (k == p + L"_vis") s.wVisible[i] = (iv != 0);
                else if (k == p + L"_x") { s.wx[i] = iv; hasX[i] = true; }
                else if (k == p + L"_y") { s.wy[i] = iv; hasY[i] = true; }
            }
        }
    }
    std::fclose(f);
    // Preserve v6.0.0 preset optics when upgrading from an INI without explicit opt* keys.
    const OpticsParams& defOpt = kPresetOptics[std::clamp(s.presetIdx, 0, 3)];
    if (!hasOptRef)  s.optRefraction = defOpt.refraction;
    if (!hasOptBlur) s.optBlur       = defOpt.blur;
    if (!hasOptTint) s.optTint       = defOpt.tint;
    if (!hasOptEdge) s.optEdge       = defOpt.edge;
    for (int i = 0; i < 4; ++i) s.hasWidgetPos[i] = hasX[i] && hasY[i];
    return true;
}

// ---------- Per-User Windows Startup (zero admin rights) ----------
constexpr wchar_t kRunRegKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t kRunRegVal[] = L"BLAST UI";

inline bool IsAutoStartEnabled() {
    wchar_t buf[MAX_PATH * 2]{};
    DWORD sz = sizeof(buf);
    return RegGetValueW(HKEY_CURRENT_USER, kRunRegKey, kRunRegVal, RRF_RT_REG_SZ, nullptr, buf, &sz) == ERROR_SUCCESS && buf[0] != L'\0';
}

inline bool SetAutoStartEnabled(bool enable) {
    HKEY hk = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kRunRegKey, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &hk, nullptr) != ERROR_SUCCESS) {
        return false;
    }
    bool ok = false;
    if (enable) {
        std::wstring cmd = L"\"" + ExePath() + L"\"";
        DWORD bytes = static_cast<DWORD>((cmd.size() + 1) * sizeof(wchar_t));
        ok = (RegSetValueExW(hk, kRunRegVal, 0, REG_SZ, reinterpret_cast<const BYTE*>(cmd.c_str()), bytes) == ERROR_SUCCESS);
    } else {
        LSTATUS st = RegDeleteValueW(hk, kRunRegVal);
        ok = (st == ERROR_SUCCESS || st == ERROR_FILE_NOT_FOUND);
    }
    RegCloseKey(hk);
    return ok;
}

struct GlassPreset {
    const wchar_t* name;
    float refraction, edge, chroma, tintStrength, blur;
    float tint[3];
    float fx;
    bool lightText;
};

constexpr GlassPreset kPresets[] = {
    { L"Clear",   2.25f, 5.5f, 0.022f, 0.05f,  5.0f, {0.10f, 0.16f, 0.24f}, 1.0f, true },
    { L"Liquid",  3.30f, 9.5f, 0.042f, 0.04f,  3.5f, {0.06f, 0.14f, 0.24f}, 1.0f, true },
    { L"Frosted", 1.45f, 8.0f, 0.016f, 0.20f, 18.0f, {0.14f, 0.20f, 0.30f}, 1.0f, true },
    { L"Prism",   3.90f, 13.f, 0.115f, 0.03f,  2.0f, {0.08f, 0.12f, 0.20f}, 1.0f, true },
};

// ---------- Smooth Liquid Spring Physics ----------
struct SpringFloat {
    float val = 0.0f;
    float vel = 0.0f;

    void Snap(float v) { val = v; vel = 0.0f; }

    // Semi-implicit Euler damped spring, clamped dt for stability
    float Step(float target, float stiffness, float damping, float dt) {
        dt = std::clamp(dt, 0.0f, 0.05f);
        float force = (target - val) * stiffness;
        float accel = force - vel * damping;
        vel += accel * dt;
        val += vel * dt;
        if (std::fabs(target - val) < 0.001f && std::fabs(vel) < 0.002f) {
            val = target;
            vel = 0.0f;
        }
        return val;
    }
};

inline float ExpLerp(float cur, float tgt, float speed, float dt) {
    return cur + (tgt - cur) * (1.0f - std::exp(-std::max(0.0f, dt) * speed));
}

inline std::wstring ExePath() {
    wchar_t buf[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    return buf;
}

inline std::wstring ExeDir() {
    auto p = ExePath();
    auto pos = p.find_last_of(L"\\/");
    return pos == std::wstring::npos ? L"." : p.substr(0, pos);
}

inline std::wstring ToLower(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return static_cast<wchar_t>(towlower(c)); });
    return s;
}

inline std::wstring BaseFileName(const std::wstring& path) {
    auto pos = path.find_last_of(L"\\/");
    return pos == std::wstring::npos ? path : path.substr(pos + 1);
}

// ---------- Calendar Math (Leap-Year Accurate) ----------
inline bool IsLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

inline int DaysInMonth(int year, int month) {
    static const int kDays[13] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (month < 1 || month > 12) return 30;
    if (month == 2 && IsLeapYear(year)) return 29;
    return kDays[month];
}

// Returns 0 = Sunday .. 6 = Saturday (Tomohiko Sakamoto's algorithm)
inline int DayOfWeekForDate(int y, int m, int d) {
    static const int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    if (m < 3) y -= 1;
    return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

// ---------- Widget Magnetic Snapping ----------
struct WidgetRect { int x, y, w, h; };

inline POINT SnapWidgetPos(int x, int y, int w, int h,
                           const RECT& bounds, int topMargin, int bottomMargin,
                           const std::vector<WidgetRect>& others, int snapDist = 16) {
    int leftBound   = bounds.left + 14;
    int rightBound  = bounds.right - 14;
    int topBound    = bounds.top + topMargin;
    int bottomBound = bounds.bottom - bottomMargin;

    int bestX = x, bestDx = snapDist + 1;
    int bestY = y, bestDy = snapDist + 1;

    auto tryX = [&](int candidate) {
        int d = std::abs(candidate - x);
        if (d < bestDx) { bestDx = d; bestX = candidate; }
    };
    auto tryY = [&](int candidate) {
        int d = std::abs(candidate - y);
        if (d < bestDy) { bestDy = d; bestY = candidate; }
    };

    // Snap to screen margins
    tryX(leftBound);
    tryX(rightBound - w);
    tryX(bounds.left + (bounds.right - bounds.left - w) / 2);
    tryY(topBound);
    tryY(bottomBound - h);

    // Snap to neighboring widgets (align edges or butt with 12px gap)
    constexpr int kGap = 12;
    for (const auto& o : others) {
        tryX(o.x);
        tryX(o.x + o.w - w);
        tryX(o.x + o.w + kGap);
        tryX(o.x - w - kGap);
        tryY(o.y);
        tryY(o.y + o.h - h);
        tryY(o.y + o.h + kGap);
        tryY(o.y - h - kGap);
    }

    // Clamp inside visible workspace
    bestX = std::clamp<int>(bestX, bounds.left + 4, std::max<int>(bounds.left + 4, bounds.right - w - 4));
    bestY = std::clamp<int>(bestY, topBound, std::max<int>(topBound, bottomBound - h));
    return POINT{ bestX, bestY };
}

// ---------- Safe Windows Taskbar Control + Watchdog ----------
inline void SetTaskbarVisible(bool show) {
    int cmd = show ? SW_SHOW : SW_HIDE;
    if (HWND tb = FindWindowW(L"Shell_TrayWnd", nullptr)) ShowWindow(tb, cmd);
    HWND sec = nullptr;
    while ((sec = FindWindowExW(nullptr, sec, L"Shell_SecondaryTrayWnd", nullptr)) != nullptr) {
        ShowWindow(sec, cmd);
    }
}

inline HANDLE SpawnTaskbarWatchdog() {
    DWORD pid = GetCurrentProcessId();
    std::wstring cmd = L"\"" + ExePath() + L"\" --watchdog " + std::to_wstring(pid);
    STARTUPINFOW si{ sizeof(si) };
    PROCESS_INFORMATION pi{};
    if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE,
                       CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        CloseHandle(pi.hThread);
        return pi.hProcess;
    }
    return nullptr;
}

inline int RunWatchdog(DWORD parentPid) {
    if (HANDLE h = OpenProcess(SYNCHRONIZE, FALSE, parentPid)) {
        WaitForSingleObject(h, INFINITE);
        CloseHandle(h);
    }
    SetTaskbarVisible(true);
    return 0;
}

// ---------- Real Windows Dark Mode Toggle ----------
inline bool IsSystemDarkMode() {
    DWORD val = 0, sz = sizeof(val);
    if (RegGetValueW(HKEY_CURRENT_USER,
                     L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &val, &sz) == ERROR_SUCCESS) {
        return val == 0;
    }
    return true;
}

inline void SetSystemDarkMode(bool dark) {
    DWORD light = dark ? 0 : 1;
    HKEY hk = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER,
                        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                        0, nullptr, 0, KEY_SET_VALUE, nullptr, &hk, nullptr) == ERROR_SUCCESS) {
        RegSetValueExW(hk, L"AppsUseLightTheme", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&light), sizeof(light));
        RegSetValueExW(hk, L"SystemUsesLightTheme", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&light), sizeof(light));
        RegCloseKey(hk);
        SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
                            reinterpret_cast<LPARAM>(L"ImmersiveColorSet"),
                            SMTO_ABORTIFHUNG, 500, nullptr);
    }
}

// ---------- Real Network / Wi-Fi Connectivity Check ----------
inline bool IsNetworkConnected() {
    DWORD flags = 0;
    return InternetGetConnectedState(&flags, 0) != FALSE;
}

// ---------- Media Transport Keys (SendInput) ----------
inline void SendMediaKey(WORD vk) {
    INPUT inputs[2]{};
    inputs[0].type = INPUT_KEYBOARD;
    inputs[0].ki.wVk = vk;
    inputs[1].type = INPUT_KEYBOARD;
    inputs[1].ki.wVk = vk;
    inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(2, inputs, sizeof(INPUT));
}

struct NowPlayingInfo {
    std::wstring title = L"Ready to Play";
    std::wstring source = L"Media Controls";
    bool active = false;
};

inline NowPlayingInfo DetectNowPlaying() {
    struct Ctx { NowPlayingInfo info; } c;
    EnumWindows([](HWND hwnd, LPARAM lp) -> BOOL {
        auto* ctx = reinterpret_cast<Ctx*>(lp);
        if (!IsWindowVisible(hwnd)) return TRUE;
        wchar_t title[256]{};
        if (GetWindowTextW(hwnd, title, 256) <= 0) return TRUE;
        std::wstring s = title;
        std::wstring low = ToLower(s);
        // Check common media apps
        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        std::wstring exe;
        if (HANDLE hp = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) {
            wchar_t path[MAX_PATH]{}; DWORD sz = MAX_PATH;
            if (QueryFullProcessImageNameW(hp, 0, path, &sz)) exe = ToLower(BaseFileName(path));
            CloseHandle(hp);
        }
        auto trimTo = [](const std::wstring& str, size_t maxLen) {
            return str.size() > maxLen ? str.substr(0, maxLen - 1) + L"\u2026" : str;
        };
        if (exe == L"spotify.exe" && low != L"spotify" && low != L"spotify free" && low != L"spotify premium") {
            ctx->info = { trimTo(s, 26), L"Spotify", true };
            return FALSE;
        }
        if (exe == L"vlc.exe" && low.find(L"vlc media player") != std::wstring::npos && s.size() > 19) {
            auto dash = s.rfind(L" - VLC");
            ctx->info = { trimTo(dash != std::wstring::npos ? s.substr(0, dash) : s, 26), L"VLC", true };
            return FALSE;
        }
        if (low.find(L"youtube") != std::wstring::npos &&
            (exe == L"msedge.exe" || exe == L"chrome.exe" || exe == L"firefox.exe" || exe == L"brave.exe")) {
            auto dash = s.find(L" - YouTube");
            ctx->info = { trimTo(dash != std::wstring::npos ? s.substr(0, dash) : s, 26), L"YouTube", true };
            return FALSE;
        }
        if (exe == L"music.ui.exe" || exe == L"microsoft.media.player.exe") {
            ctx->info = { trimTo(s, 26), L"Media Player", true };
            return FALSE;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&c));
    return c.info;
}

// ---------- Real Hardware Brightness Control (DDC/CI with safe fallback) ----------
struct BrightnessControl {
    float level = 0.80f;
    bool hardwareSupported = false;
    bool initialized = false;
    HANDLE physMon = nullptr;
    DWORD minB = 0, maxB = 100;

    void Init(HMONITOR mon) {
        if (initialized) return;
        initialized = true;
        if (!mon) return;
        DWORD count = 0;
        if (GetNumberOfPhysicalMonitorsFromHMONITOR(mon, &count) && count > 0) {
            std::vector<PHYSICAL_MONITOR> mons(count);
            if (GetPhysicalMonitorsFromHMONITOR(mon, count, mons.data())) {
                DWORD cur = 0;
                if (GetMonitorBrightness(mons[0].hPhysicalMonitor, &minB, &cur, &maxB) && maxB > minB) {
                    physMon = mons[0].hPhysicalMonitor;
                    hardwareSupported = true;
                    level = std::clamp(static_cast<float>(cur - minB) / static_cast<float>(maxB - minB), 0.0f, 1.0f);
                    for (DWORD i = 1; i < count; ++i) DestroyPhysicalMonitor(mons[i].hPhysicalMonitor);
                } else {
                    DestroyPhysicalMonitors(count, mons.data());
                }
            }
        }
    }
    void SetLevel(float v) {
        level = std::clamp(v, 0.05f, 1.0f);
        if (hardwareSupported && physMon && maxB > minB) {
            DWORD hw = minB + static_cast<DWORD>(std::lround(level * static_cast<float>(maxB - minB)));
            SetMonitorBrightness(physMon, hw);
        }
    }
    void Release() {
        if (physMon) { DestroyPhysicalMonitor(physMon); physMon = nullptr; }
        hardwareSupported = false;
        initialized = false;
    }
};

// ---------- Radial Gauge & Battery Helpers ----------
inline float GaugeSweepDeg(int pct) {
    return (static_cast<float>(std::clamp(pct, 0, 100)) / 100.0f) * 359.5f;
}

inline int ClampBatteryPct(int pct) {
    return std::clamp(pct, 0, 100);
}

// ---------- Weather Payload Parser (supports "t|cond|hum|wind" or "t|cond") ----------
struct ParsedWeather {
    bool ok = false;
    std::wstring temp;
    std::wstring cond;
    std::wstring detail; // e.g. "52% · 12 km/h"
    std::wstring glyph;
};

inline std::wstring Utf8ToWide(const std::string& in) {
    if (in.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, in.c_str(), static_cast<int>(in.size()), nullptr, 0);
    std::wstring out(std::max(0, n), L'\0');
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, in.c_str(), static_cast<int>(in.size()), out.data(), n);
    return out;
}

inline ParsedWeather ParseWeatherPayload(const std::string& body) {
    ParsedWeather pw{};
    std::vector<std::string> parts;
    size_t start = 0;
    while (start <= body.size()) {
        size_t bar = body.find('|', start);
        std::string tok = (bar == std::string::npos) ? body.substr(start) : body.substr(start, bar - start);
        while (!tok.empty() && (tok.back() == '\r' || tok.back() == '\n' || tok.back() == ' ')) tok.pop_back();
        while (!tok.empty() && (tok.front() == ' ' || tok.front() == '\t')) tok.erase(tok.begin());
        parts.push_back(tok);
        if (bar == std::string::npos) break;
        start = bar + 1;
    }
    if (parts.size() < 2 || parts[0].empty() || parts[1].empty()) return pw;
    if (parts[0].size() > 12 || parts[1].size() > 40) return pw;
    std::string t = parts[0];
    if (!t.empty() && t[0] == '+') t.erase(t.begin());
    pw.temp = Utf8ToWide(t);
    pw.cond = Utf8ToWide(parts[1]);
    if (parts.size() >= 4 && !parts[2].empty() && !parts[3].empty() && parts[2].size() <= 10 && parts[3].size() <= 16) {
        pw.detail = Utf8ToWide(parts[2] + " \xC2\xB7 " + parts[3]);
    } else if (parts.size() >= 3 && !parts[2].empty() && parts[2].size() <= 10) {
        pw.detail = Utf8ToWide("Humidity " + parts[2]);
    }
    std::wstring low = ToLower(pw.cond);
    if (low.find(L"rain") != std::wstring::npos || low.find(L"drizzle") != std::wstring::npos) pw.glyph = L"\uE9C4";
    else if (low.find(L"sun") != std::wstring::npos || low.find(L"clear") != std::wstring::npos) pw.glyph = L"\uE706";
    else if (low.find(L"snow") != std::wstring::npos) pw.glyph = L"\uE9C8";
    else if (low.find(L"storm") != std::wstring::npos || low.find(L"thunder") != std::wstring::npos) pw.glyph = L"\uE9C6";
    else pw.glyph = L"\uE753";
    pw.ok = true;
    return pw;
}

// ---------- UWP & Modern Windows App Alias / Duplicate Detection ----------
// ApplicationFrameHost.exe wraps Settings/Calculator/etc. WindowsTerminal.exe fronts PowerShell/Terminal on Win11.
inline bool MatchesPinnedUwpTitle(const std::wstring& exeLower, const std::wstring& title, const std::wstring& pinnedExeMatch) {
    if (exeLower == L"windowsterminal.exe" && pinnedExeMatch == L"powershell.exe") return true;
    if (exeLower != L"applicationframehost.exe") return false;
    std::wstring low = ToLower(title);
    if (pinnedExeMatch == L"systemsettings.exe" && (low == L"settings" || low.find(L"windows settings") != std::wstring::npos)) return true;
    if (pinnedExeMatch == L"calc.exe" && low == L"calculator") return true;
    if (pinnedExeMatch == L"notepad.exe" && low == L"notepad") return true;
    if (pinnedExeMatch == L"explorer.exe" && low == L"file explorer") return true;
    return false;
}

// ---------- Optional Non-Blocking Weather Widget State ----------
// Uses a shared state block so a detached WinHTTP request can never touch a destroyed mutex on exit.
struct WeatherState {
    struct Shared {
        std::mutex mtx;
        std::wstring tempText = L"--\u00B0";
        std::wstring condText = L"Offline";
        std::wstring detailText;
        std::wstring glyph    = L"\uE753"; // Cloud icon
        bool ok = false;
        std::atomic<bool> fetching{ false };
    };
    std::shared_ptr<Shared> shared = std::make_shared<Shared>();
    DWORD lastAttemptTick = 0;

    void TriggerRefresh(const std::wstring& city = L"") {
        if (!shared || shared->fetching.exchange(true)) return;
        lastAttemptTick = GetTickCount();
        struct ReqCtx { std::shared_ptr<Shared> st; std::wstring city; };
        auto* holder = new ReqCtx{ shared, city };
        HANDLE th = CreateThread(nullptr, 0, [](LPVOID param) -> DWORD {
            std::unique_ptr<ReqCtx> ptr(static_cast<ReqCtx*>(param));
            auto st = ptr->st;
            std::wstring cityTrim = ptr->city;
            while (!cityTrim.empty() && std::iswspace(cityTrim.front())) cityTrim.erase(cityTrim.begin());
            while (!cityTrim.empty() && std::iswspace(cityTrim.back())) cityTrim.pop_back();
            std::wstring reqPath = cityTrim.empty()
                ? L"/?format=%t|%C|%h|%w"
                : (L"/" + UrlEncodeUtf8(cityTrim) + L"?format=%t|%C|%h|%w");
            std::string body;
            HINTERNET hSess = WinHttpOpen(L"BLAST-UI/7.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                          WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
            if (hSess) {
                WinHttpSetTimeouts(hSess, 2000, 2000, 2000, 2500);
                HINTERNET hConn = WinHttpConnect(hSess, L"wttr.in", INTERNET_DEFAULT_HTTPS_PORT, 0);
                if (hConn) {
                    HINTERNET hReq = WinHttpOpenRequest(hConn, L"GET", reqPath.c_str(), nullptr,
                                                        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
                    if (hReq) {
                        if (WinHttpSendRequest(hReq, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
                            WinHttpReceiveResponse(hReq, nullptr)) {
                            DWORD status = 0, ssz = sizeof(status);
                            WinHttpQueryHeaders(hReq, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                                WINHTTP_HEADER_NAME_BY_INDEX, &status, &ssz, WINHTTP_NO_HEADER_INDEX);
                            if (status == 200) {
                                char buf[256]{};
                                DWORD got = 0;
                                while (WinHttpReadData(hReq, buf, sizeof(buf) - 1, &got) && got > 0) {
                                    body.append(buf, got);
                                    if (body.size() > 160) break;
                                }
                            }
                        }
                        WinHttpCloseHandle(hReq);
                    }
                    WinHttpCloseHandle(hConn);
                }
                WinHttpCloseHandle(hSess);
            }
            {
                std::lock_guard<std::mutex> lk(st->mtx);
                ParsedWeather pw = ParseWeatherPayload(body);
                if (pw.ok) {
                    st->tempText = pw.temp;
                    st->condText = pw.cond;
                    st->detailText = pw.detail;
                    st->glyph = pw.glyph;
                    st->ok = true;
                } else {
                    st->ok = false;
                    st->tempText = L"--\u00B0";
                    st->condText = L"Offline";
                    st->detailText.clear();
                    st->glyph = L"\uE753";
                }
            }
            st->fetching.store(false);
            return 0;
        }, holder, 0, nullptr);
        if (th) CloseHandle(th);
        else { delete holder; shared->fetching.store(false); }
    }

    void Snapshot(std::wstring& outTemp, std::wstring& outCond, std::wstring& outDetail, std::wstring& outGlyph, bool& outOk) {
        std::lock_guard<std::mutex> lk(shared->mtx);
        outTemp = shared->tempText;
        outCond = shared->condText;
        outDetail = shared->detailText;
        outGlyph = shared->glyph;
        outOk = shared->ok;
    }
};

// ---------- Non-Blocking Update Checker (https://blast-ui.vercel.app/version.txt) ----------
struct UpdateCheckState {
    enum class Status : int { Idle = 0, Checking = 1, UpToDate = 2, Available = 3, Failed = 4 };
    struct Shared {
        std::mutex mtx;
        Status status = Status::Idle;
        std::wstring remoteVersion;
        std::wstring message = L"Check for Updates";
        std::atomic<bool> fetching{ false };
    };
    std::shared_ptr<Shared> shared = std::make_shared<Shared>();

    void TriggerCheck() {
        if (!shared || shared->fetching.exchange(true)) return;
        {
            std::lock_guard<std::mutex> lk(shared->mtx);
            shared->status = Status::Checking;
            shared->message = L"Checking...";
        }
        auto* holder = new std::shared_ptr<Shared>(shared);
        HANDLE th = CreateThread(nullptr, 0, [](LPVOID param) -> DWORD {
            std::unique_ptr<std::shared_ptr<Shared>> ptr(static_cast<std::shared_ptr<Shared>*>(param));
            auto st = *ptr;
            std::string body;
            HINTERNET hSess = WinHttpOpen(L"BLAST-UI/7.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                          WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
            if (hSess) {
                WinHttpSetTimeouts(hSess, 2500, 2500, 2500, 3000);
                HINTERNET hConn = WinHttpConnect(hSess, L"blast-ui.vercel.app", INTERNET_DEFAULT_HTTPS_PORT, 0);
                if (hConn) {
                    HINTERNET hReq = WinHttpOpenRequest(hConn, L"GET", L"/version.txt", nullptr,
                                                        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
                    if (hReq) {
                        if (WinHttpSendRequest(hReq, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
                            WinHttpReceiveResponse(hReq, nullptr)) {
                            DWORD status = 0, ssz = sizeof(status);
                            WinHttpQueryHeaders(hReq, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                                WINHTTP_HEADER_NAME_BY_INDEX, &status, &ssz, WINHTTP_NO_HEADER_INDEX);
                            if (status == 200) {
                                char buf[256]{};
                                DWORD got = 0;
                                while (WinHttpReadData(hReq, buf, sizeof(buf) - 1, &got) && got > 0) {
                                    body.append(buf, got);
                                    if (body.size() > 160) break;
                                }
                            }
                        }
                        WinHttpCloseHandle(hReq);
                    }
                    WinHttpCloseHandle(hConn);
                }
                WinHttpCloseHandle(hSess);
            }
            {
                std::lock_guard<std::mutex> lk(st->mtx);
                std::wstring wb = Utf8ToWide(body);
                int mj = 0, mn = 0, pt = 0;
                if (ParseSemver(wb, mj, mn, pt)) {
                    wchar_t rv[48]{};
                    swprintf_s(rv, L"%d.%d.%d", mj, mn, pt);
                    st->remoteVersion = rv;
                    int cmp = CompareSemver(kAppVersion, rv);
                    if (cmp < 0) {
                        st->status = Status::Available;
                        st->message = L"Update v" + st->remoteVersion;
                    } else {
                        st->status = Status::UpToDate;
                        st->message = L"Up to date";
                    }
                } else {
                    st->status = Status::Failed;
                    st->message = L"Offline / Retry";
                }
            }
            st->fetching.store(false);
            return 0;
        }, holder, 0, nullptr);
        if (th) CloseHandle(th);
        else { delete holder; shared->fetching.store(false); }
    }

    void Snapshot(Status& outStatus, std::wstring& outRemote, std::wstring& outMsg) {
        std::lock_guard<std::mutex> lk(shared->mtx);
        outStatus = shared->status;
        outRemote = shared->remoteVersion;
        outMsg = shared->message;
    }
};

// ---------- Real Windows Master Volume (Core Audio COM) ----------
struct AudioControl {
    IAudioEndpointVolume* ep = nullptr;
    void Init() {
        if (ep) return;
        IMMDeviceEnumerator* en = nullptr;
        if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&en)))) return;
        IMMDevice* dev = nullptr;
        if (SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, eConsole, &dev))) {
            dev->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&ep));
            dev->Release();
        }
        en->Release();
    }
    float GetVolume() {
        if (!ep) Init();
        float v = 0.65f;
        if (ep) ep->GetMasterVolumeLevelScalar(&v);
        return v;
    }
    void SetVolume(float v) {
        if (!ep) Init();
        if (ep) ep->SetMasterVolumeLevelScalar(std::clamp(v, 0.0f, 1.0f), nullptr);
    }
    bool IsMuted() {
        if (!ep) Init();
        BOOL m = FALSE;
        if (ep) ep->GetMute(&m);
        return m != FALSE;
    }
    void ToggleMute() {
        if (!ep) Init();
        if (ep) ep->SetMute(!IsMuted(), nullptr);
    }
    void Release() {
        if (ep) { ep->Release(); ep = nullptr; }
    }
};

// ---------- System Telemetry (CPU / RAM / Battery) ----------
struct SysStats {
    int cpuPct = 0;
    int ramPct = 0;
    float ramUsedGB = 0.0f;
    float ramTotalGB = 0.0f;
    int batteryPct = -1; // -1 = desktop / no battery
    bool charging = false;
    ULONGLONG lastIdle = 0, lastKernel = 0, lastUser = 0;

    void Sample() {
        FILETIME idle{}, kernel{}, user{};
        if (GetSystemTimes(&idle, &kernel, &user)) {
            auto u64 = [](FILETIME ft) { return (static_cast<ULONGLONG>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime; };
            ULONGLONG i = u64(idle), k = u64(kernel), u = u64(user);
            if (lastKernel != 0) {
                ULONGLONG di = i - lastIdle, dk = k - lastKernel, du = u - lastUser;
                ULONGLONG tot = dk + du;
                if (tot > 0) cpuPct = static_cast<int>(std::clamp<LONGLONG>(static_cast<LONGLONG>((tot - di) * 100 / tot), 0, 100));
            }
            lastIdle = i; lastKernel = k; lastUser = u;
        }
        MEMORYSTATUSEX ms{ sizeof(ms) };
        if (GlobalMemoryStatusEx(&ms)) {
            ramPct = static_cast<int>(ms.dwMemoryLoad);
            constexpr double kGB = 1024.0 * 1024.0 * 1024.0;
            ramTotalGB = static_cast<float>(ms.ullTotalPhys / kGB);
            ramUsedGB = static_cast<float>((ms.ullTotalPhys - ms.ullAvailPhys) / kGB);
        }
        SYSTEM_POWER_STATUS sps{};
        if (GetSystemPowerStatus(&sps) && sps.BatteryLifePercent <= 100 && !(sps.BatteryFlag & 128)) {
            batteryPct = sps.BatteryLifePercent;
            charging = (sps.ACLineStatus == 1);
        } else {
            batteryPct = -1;
        }
    }
};

// ---------- Live Running Windows Enumeration for Dock ----------
struct RunningWindow {
    HWND hwnd = nullptr;
    std::wstring title;
    std::wstring exePath;
    std::wstring exeLower;
    bool focused = false;
    bool minimized = false;
};

inline bool IsShellOwnHwnd(HWND h, const std::vector<HWND>& ignores) {
    for (HWND ig : ignores) if (h == ig) return true;
    return false;
}

inline HICON ExtractWindowIcon(HWND hwnd, const std::wstring& exePath) {
    DWORD_PTR res = 0;
    if (SendMessageTimeoutW(hwnd, WM_GETICON, ICON_BIG, 0, SMTO_ABORTIFHUNG, 40, &res) && res) {
        return CopyIcon(reinterpret_cast<HICON>(res));
    }
    if (SendMessageTimeoutW(hwnd, WM_GETICON, ICON_SMALL2, 0, SMTO_ABORTIFHUNG, 40, &res) && res) {
        return CopyIcon(reinterpret_cast<HICON>(res));
    }
    if (HICON hCls = reinterpret_cast<HICON>(GetClassLongPtrW(hwnd, GCLP_HICON))) {
        return CopyIcon(hCls);
    }
    if (HICON hSm = reinterpret_cast<HICON>(GetClassLongPtrW(hwnd, GCLP_HICONSM))) {
        return CopyIcon(hSm);
    }
    if (!exePath.empty()) {
        SHFILEINFOW sfi{};
        if (SHGetFileInfoW(exePath.c_str(), 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_LARGEICON) && sfi.hIcon) {
            return sfi.hIcon;
        }
    }
    return nullptr;
}

inline std::vector<RunningWindow> EnumerateRunningWindows(const std::vector<HWND>& ignores, int maxCount = 8) {
    struct EnumCtx {
        const std::vector<HWND>* ignores;
        HWND fg;
        int maxCount;
        std::vector<RunningWindow> out;
    } ctx{ &ignores, GetForegroundWindow(), maxCount, {} };

    EnumWindows([](HWND hwnd, LPARAM lp) -> BOOL {
        auto* c = reinterpret_cast<EnumCtx*>(lp);
        if (static_cast<int>(c->out.size()) >= c->maxCount) return FALSE;
        if (!IsWindowVisible(hwnd)) return TRUE;
        if (IsShellOwnHwnd(hwnd, *c->ignores)) return TRUE;

        LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        if (ex & WS_EX_TOOLWINDOW) return TRUE;
        if (!(ex & WS_EX_APPWINDOW) && GetWindow(hwnd, GW_OWNER) != nullptr) return TRUE;

        // Skip cloaked UWP background windows
        DWORD cloaked = 0;
        if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked != 0) {
            return TRUE;
        }

        wchar_t cls[64]{};
        GetClassNameW(hwnd, cls, 64);
        if (std::wcscmp(cls, L"Progman") == 0 ||
            std::wcscmp(cls, L"WorkerW") == 0 ||
            std::wcscmp(cls, L"Shell_TrayWnd") == 0 ||
            std::wcscmp(cls, L"Shell_SecondaryTrayWnd") == 0 ||
            std::wcscmp(cls, L"Windows.UI.Core.CoreWindow") == 0 ||
            std::wcscmp(cls, L"ApplicationFrameWindow") == 0) {
            // Allow ApplicationFrameWindow only if it has a real title
            if (std::wcscmp(cls, L"ApplicationFrameWindow") != 0) return TRUE;
        }

        wchar_t buf[256]{};
        if (GetWindowTextW(hwnd, buf, 256) <= 0) return TRUE;
        std::wstring title = buf;
        if (title == L"Program Manager") return TRUE;

        bool isMin = IsIconic(hwnd) != FALSE;
        if (!isMin) {
            RECT rc{};
            if (!GetWindowRect(hwnd, &rc) || (rc.right - rc.left) < 80 || (rc.bottom - rc.top) < 60) return TRUE;
        }

        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        if (pid == GetCurrentProcessId()) return TRUE;
        std::wstring exePath;
        if (HANDLE hp = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) {
            wchar_t p[MAX_PATH]{}; DWORD sz = MAX_PATH;
            if (QueryFullProcessImageNameW(hp, 0, p, &sz)) exePath = p;
            CloseHandle(hp);
        }

        // Short friendly dock label
        std::wstring label = title;
        auto dash = label.rfind(L" - ");
        if (dash != std::wstring::npos && dash + 3 < label.size() && label.size() > 20) {
            label = label.substr(dash + 3);
        }
        if (label.size() > 20) label = label.substr(0, 19) + L"\u2026";

        c->out.push_back({ hwnd, label, exePath, ToLower(BaseFileName(exePath)), hwnd == c->fg, isMin });
        return TRUE;
    }, reinterpret_cast<LPARAM>(&ctx));

    return ctx.out;
}

// ---------- Safe Instant Math Evaluator for Quick Search ----------
namespace math_eval {
struct Parser {
    const char* p;
    bool ok = true;
    void ws() { while (*p && std::isspace(static_cast<unsigned char>(*p))) ++p; }
    double parseNum() {
        ws();
        char* end = nullptr;
        double v = std::strtod(p, &end);
        if (end == p) { ok = false; return 0; }
        p = end;
        return v;
    }
    double parsePrimary() {
        ws();
        if (*p == '(') {
            ++p; double v = parseExpr(); ws();
            if (*p == ')') ++p; else ok = false;
            return v;
        }
        if (*p == '-') { ++p; return -parsePrimary(); }
        if (*p == '+') { ++p; return parsePrimary(); }
        if (std::isalpha(static_cast<unsigned char>(*p))) {
            std::string id;
            while (std::isalpha(static_cast<unsigned char>(*p))) id += static_cast<char>(std::tolower(*p++));
            ws();
            if (id == "pi") return 3.14159265358979323846;
            if (id == "e")  return 2.71828182845904523536;
            if (*p == '(') {
                ++p; double a = parseExpr(); ws();
                if (*p == ')') ++p; else ok = false;
                if (id == "sqrt") return a >= 0 ? std::sqrt(a) : (ok = false, 0);
                if (id == "abs")  return std::fabs(a);
                if (id == "sin")  return std::sin(a);
                if (id == "cos")  return std::cos(a);
            }
            ok = false; return 0;
        }
        return parseNum();
    }
    double parsePow() {
        double v = parsePrimary(); ws();
        if (*p == '^') { ++p; v = std::pow(v, parsePow()); }
        return v;
    }
    double parseTerm() {
        double v = parsePow();
        while (true) {
            ws();
            if (*p == '*') { ++p; v *= parsePow(); }
            else if (*p == '/') { ++p; double r = parsePow(); if (r == 0) { ok = false; return 0; } v /= r; }
            else break;
        }
        return v;
    }
    double parseExpr() {
        double v = parseTerm();
        while (true) {
            ws();
            if (*p == '+') { ++p; v += parseTerm(); }
            else if (*p == '-') { ++p; v -= parseTerm(); }
            else break;
        }
        return v;
    }
};

inline bool TryEval(const std::wstring& input, std::wstring& out) {
    std::string s;
    for (wchar_t c : input) {
        if (c > 127) return false;
        s.push_back(static_cast<char>(c));
    }
    std::string low = s;
    std::transform(low.begin(), low.end(), low.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    auto ofPos = low.find("% of ");
    if (ofPos != std::string::npos) {
        std::string a = s.substr(0, ofPos), b = s.substr(ofPos + 5);
        s = "(" + a + "/100)*(" + b + ")";
    }
    Parser pr{ s.c_str() };
    double val = pr.parseExpr();
    pr.ws();
    if (!pr.ok || *pr.p != '\0' || !std::isfinite(val)) return false;
    if (s.find_first_of("+-*/^()%") == std::string::npos && low.find("sqrt") == std::string::npos &&
        low.find("abs") == std::string::npos && low.find("sin") == std::string::npos && low.find("cos") == std::string::npos) {
        return false;
    }
    wchar_t buf[64]{};
    if (std::fabs(val - std::round(val)) < 1e-9) swprintf_s(buf, L"%.0f", val);
    else swprintf_s(buf, L"%.6g", val);
    out = buf;
    return true;
}
} // namespace math_eval

// ---------- Quick Search App, Window & Action Index ----------
enum class SearchFilter : int { All = 0, Apps = 1, Actions = 2 };
enum class SearchKind   : int { App = 0, Action = 1, System = 2, Window = 3 };

struct SearchEntry {
    std::wstring name;
    std::wstring subtitle;
    std::wstring target; // exe/uri/lnk OR special "#cmd"
    std::wstring key;    // lowercase search key
    SearchKind   kind = SearchKind::App;
    const wchar_t* glyph = L"\uE71D"; // fallback MDL2 glyph
    HWND windowHwnd = nullptr;
};

inline bool EntryMatchesFilter(const SearchEntry& e, SearchFilter f) {
    if (f == SearchFilter::All) return true;
    if (f == SearchFilter::Apps) return e.kind == SearchKind::App || e.kind == SearchKind::Window;
    return e.kind == SearchKind::Action || e.kind == SearchKind::System;
}

inline bool IsWordBoundaryAt(const std::wstring& s, size_t pos) {
    if (pos == 0) return true;
    wchar_t prev = s[pos - 1];
    return prev == L' ' || prev == L'-' || prev == L'_' || prev == L'.' || prev == L'/' || prev == L'\\' || prev == L'(';
}

inline std::wstring TrimWhitespace(std::wstring s) {
    while (!s.empty() && std::iswspace(s.front())) s.erase(s.begin());
    while (!s.empty() && std::iswspace(s.back())) s.pop_back();
    return s;
}

// Relevance scoring: exact (1000) > prefix (700) > word-boundary (500) > substring (300)
// plus key matches and small boost for live open windows. Returns 0 for no match.
inline int ScoreSearchMatch(const std::wstring& queryRaw, const SearchEntry& e) {
    std::wstring queryLower = TrimWhitespace(ToLower(queryRaw));
    if (queryLower.empty()) return 10;
    std::wstring nameLow = ToLower(e.name);
    int score = 0;
    if (nameLow == queryLower) {
        score = 1000;
    } else if (nameLow.rfind(queryLower, 0) == 0) {
        score = 700;
    } else {
        size_t pos = nameLow.find(queryLower);
        if (pos != std::wstring::npos) {
            score = IsWordBoundaryAt(nameLow, pos) ? 500 : 300;
        }
    }
    if (score == 0 && !e.key.empty()) {
        std::wstring keyLow = ToLower(e.key);
        if (keyLow == queryLower) score = 450;
        else if (keyLow.rfind(queryLower, 0) == 0) score = 250;
        else {
            size_t pos = keyLow.find(queryLower);
            if (pos != std::wstring::npos) {
                score = IsWordBoundaryAt(keyLow, pos) ? 180 : 120;
            }
        }
    }
    if (score > 0 && e.kind == SearchKind::Window) score += 60;
    return score;
}

inline void DeletePrevWord(std::wstring& s) {
    while (!s.empty() && std::iswspace(s.back())) s.pop_back();
    while (!s.empty() && !std::iswspace(s.back())) s.pop_back();
}

// Deduplicate entries by case-insensitive normalized title, preserving first occurrence.
inline void DeduplicateSearchEntries(std::vector<SearchEntry>& list) {
    std::vector<std::wstring> seen;
    seen.reserve(list.size());
    std::vector<SearchEntry> out;
    out.reserve(list.size());
    for (auto& e : list) {
        std::wstring norm = ToLower(e.name);
        while (!norm.empty() && norm.back() == L' ') norm.pop_back();
        while (!norm.empty() && norm.front() == L' ') norm.erase(norm.begin());
        if (norm.empty()) continue;
        bool dup = false;
        for (const auto& s : seen) if (s == norm) { dup = true; break; }
        if (!dup) {
            seen.push_back(norm);
            out.push_back(std::move(e));
        }
    }
    list.swap(out);
}

inline void ScanStartMenuDir(const std::wstring& dir, std::vector<SearchEntry>& out, int depth = 0) {
    if (depth > 2 || out.size() > 360) return;
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (fd.cFileName[0] == L'.') continue;
        std::wstring full = dir + L"\\" + fd.cFileName;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            ScanStartMenuDir(full, out, depth + 1);
        } else {
            std::wstring fn = fd.cFileName;
            auto dot = fn.rfind(L".lnk");
            if (dot != std::wstring::npos && dot + 4 == fn.size()) {
                std::wstring title = fn.substr(0, dot);
                std::wstring low = ToLower(title);
                if (low.find(L"uninstall") != std::wstring::npos) continue;
                out.push_back({ title, L"Application", full, low, SearchKind::App, L"\uE71D" });
            }
        }
    } while (FindNextFileW(h, &fd) && out.size() < 360);
    FindClose(h);
}

inline std::vector<SearchEntry> BuildSearchIndex() {
    std::vector<SearchEntry> list = {
        { L"File Explorer",      L"Windows App",     L"explorer.exe",   L"file explorer folders files",           SearchKind::App,    L"\uE8B7" },
        { L"Terminal",           L"PowerShell",      L"powershell.exe", L"terminal powershell console cmd",       SearchKind::App,    L"\uE756" },
        { L"Calculator",         L"Windows App",     L"calc.exe",       L"calculator math calc",                  SearchKind::App,    L"\uE8EF" },
        { L"Notepad",            L"Windows App",     L"notepad.exe",    L"notepad text editor notes",             SearchKind::App,    L"\uE70B" },
        { L"Windows Settings",   L"System",          L"ms-settings:",   L"settings pc preferences",               SearchKind::System, L"\uE713" },
        { L"Task Manager",       L"System",          L"taskmgr.exe",    L"task manager cpu ram processes",        SearchKind::System, L"\uE9D9" },
        { L"Snipping Tool",      L"Screenshot",      L"ms-screenclip:", L"screenshot snipping tool capture",      SearchKind::System, L"\uE7A8" },
        { L"Wi-Fi Settings",     L"System",          L"ms-settings:network-wifi", L"wifi network internet",       SearchKind::System, L"\uE701" },
        { L"BLAST UI Settings",  L"BLAST UI Action", L"#prefs",         L"blast ui settings preferences options optics dock clock", SearchKind::Action, L"\uE713" },
        { L"Calendar Popover",   L"BLAST UI Action", L"#calendar",      L"calendar date month popover clock uptime",              SearchKind::Action, L"\uE787" },
        { L"Toggle Dark Mode",   L"BLAST UI Action", L"#dark",          L"dark mode light mode theme",            SearchKind::Action, L"\uE708" },
        { L"Toggle Quiet Mode",  L"BLAST UI Action", L"#quiet",         L"quiet mode focus dnd mute do not disturb", SearchKind::Action, L"\uE708" },
        { L"Toggle Taskbar",     L"BLAST UI Action", L"#taskbar",       L"taskbar hide show windows taskbar",     SearchKind::Action, L"\uE740" },
        { L"Toggle Widgets",     L"BLAST UI Action", L"#widgets",       L"widgets clock calendar weather system", SearchKind::Action, L"\uE74C" },
        { L"Toggle Weather",     L"BLAST UI Action", L"#weather",       L"weather forecast temperature widget",   SearchKind::Action, L"\uE753" },
        { L"Reset Widgets",      L"BLAST UI Action", L"#resetwidgets",  L"reset widget positions snap layout",    SearchKind::Action, L"\uE72C" },
        { L"Cycle Glass Preset", L"BLAST UI Action", L"#preset",        L"preset glass clear liquid frosted prism", SearchKind::Action, L"\uE790" },
        { L"Reload glass.hlsl",  L"BLAST UI Action", L"#reload",        L"reload shader hlsl hot",                SearchKind::Action, L"\uE72C" },
        { L"Lock PC",            L"System Action",   L"#lock",          L"lock screen pc",                        SearchKind::System, L"\uE72E" },
        { L"About BLAST UI",     L"BLAST UI Action", L"#about",         L"about blast ui udaykiran",              SearchKind::Action, L"\uE946" },
        { L"Quit BLAST UI",      L"BLAST UI Action", L"#quit",          L"quit exit close blast ui",              SearchKind::Action, L"\uE7E8" },
    };
    wchar_t path[MAX_PATH]{};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_COMMON_PROGRAMS, nullptr, 0, path))) ScanStartMenuDir(path, list);
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_PROGRAMS, nullptr, 0, path)))        ScanStartMenuDir(path, list);
    DeduplicateSearchEntries(list);
    return list;
}

inline bool IsFullscreenAppActive(HMONITOR mon, const std::vector<HWND>& ignores) {
    HWND fg = GetForegroundWindow();
    if (!fg || IsShellOwnHwnd(fg, ignores)) return false;
    wchar_t cls[64]{};
    GetClassNameW(fg, cls, 64);
    if (std::wcscmp(cls, L"Progman") == 0 || std::wcscmp(cls, L"WorkerW") == 0 || std::wcscmp(cls, L"Shell_TrayWnd") == 0) return false;
    if (MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST) != mon) return false;
    // Normal maximized desktop windows (Chrome, VS Code, Explorer, Electron) overhang monitor bounds
    // due to DWM resize borders — never treat them as fullscreen games/videos.
    LONG_PTR style = GetWindowLongPtrW(fg, GWL_STYLE);
    if (IsZoomed(fg)) return false;
    RECT rc{};
    if (!SUCCEEDED(DwmGetWindowAttribute(fg, DWMWA_EXTENDED_FRAME_BOUNDS, &rc, sizeof(rc)))) {
        if (!GetWindowRect(fg, &rc)) return false;
    }
    MONITORINFO mi{ sizeof(mi) };
    if (!GetMonitorInfoW(mon, &mi)) return false;
    bool covers = rc.left <= mi.rcMonitor.left && rc.top <= mi.rcMonitor.top &&
                  rc.right >= mi.rcMonitor.right && rc.bottom >= mi.rcMonitor.bottom;
    return covers && (((style & WS_CAPTION) != WS_CAPTION) || ((style & WS_THICKFRAME) == 0));
}

inline std::wstring ActiveWindowTitle(const std::vector<HWND>& ignores) {
    HWND fg = GetForegroundWindow();
    if (!fg || IsShellOwnHwnd(fg, ignores)) return L"BLAST UI";
    wchar_t cls[64]{};
    GetClassNameW(fg, cls, 64);
    if (std::wcscmp(cls, L"Progman") == 0 || std::wcscmp(cls, L"WorkerW") == 0) return L"Desktop";
    wchar_t buf[128]{};
    GetWindowTextW(fg, buf, 128);
    std::wstring s = buf;
    if (s.empty()) return L"Desktop";
    auto dash = s.rfind(L" - ");
    if (dash != std::wstring::npos && dash + 3 < s.size()) return s.substr(dash + 3);
    if (s.size() > 28) return s.substr(0, 26) + L"\u2026";
    return s;
}

// ---------- Core Self-Test Suite (used by --self-test) ----------
inline bool RunCoreSelfTests() {
    std::wstring m;
    bool mathOk = math_eval::TryEval(L"15% of 80", m) && m == L"12" &&
                  math_eval::TryEval(L"(12+8)*3", m) && m == L"60" &&
                  math_eval::TryEval(L"sqrt(144)", m) && m == L"12" &&
                  math_eval::TryEval(L"2^10", m) && m == L"1024" &&
                  !math_eval::TryEval(L"42", m) &&
                  !math_eval::TryEval(L"10/0", m);

    bool calOk = DaysInMonth(2024, 2) == 29 &&
                 DaysInMonth(2026, 2) == 28 &&
                 DaysInMonth(2026, 12) == 31 &&
                 DayOfWeekForDate(2026, 12, 30) == 3 && // Wednesday
                 DayOfWeekForDate(2026, 12, 1) == 2;    // Tuesday

    SpringFloat sp;
    for (int i = 0; i < 120; ++i) sp.Step(1.0f, 340.0f, 24.0f, 0.016f);
    bool springOk = std::fabs(sp.val - 1.0f) < 0.01f;

    RECT mon{ 0, 0, 1920, 1080 };
    std::vector<WidgetRect> others = { { 20, 50, 240, 114 } };
    POINT p1 = SnapWidgetPos(28, 172, 240, 102, mon, 46, 92, others, 16);
    bool snapOk = (p1.x == 20 && p1.y == 176); // snapped left edge & 12px below clock

    SearchEntry app{ L"Notepad", L"App", L"notepad.exe", L"notepad", SearchKind::App };
    SearchEntry act{ L"Dark", L"Action", L"#dark", L"dark", SearchKind::Action };
    bool filterOk = EntryMatchesFilter(app, SearchFilter::All) &&
                    EntryMatchesFilter(app, SearchFilter::Apps) &&
                    !EntryMatchesFilter(app, SearchFilter::Actions) &&
                    EntryMatchesFilter(act, SearchFilter::Actions) &&
                    !EntryMatchesFilter(act, SearchFilter::Apps);

    bool weatherOk = false;
    {
        auto p4 = ParseWeatherPayload("+24\xC2\xB0""C|Clear sky|48%|12 km/h\n");
        auto p2 = ParseWeatherPayload("19\xC2\xB0""C|Rain");
        auto pBad = ParseWeatherPayload("error");
        weatherOk = p4.ok && p4.temp == L"24\u00B0C" && p4.cond == L"Clear sky" && !p4.detail.empty() &&
                    p2.ok && p2.glyph == L"\uE9C4" && !pBad.ok;
    }

    bool uwpOk = MatchesPinnedUwpTitle(L"applicationframehost.exe", L"Settings", L"systemsettings.exe") &&
                 MatchesPinnedUwpTitle(L"applicationframehost.exe", L"Calculator", L"calc.exe") &&
                 MatchesPinnedUwpTitle(L"windowsterminal.exe", L"Windows PowerShell", L"powershell.exe") &&
                 !MatchesPinnedUwpTitle(L"applicationframehost.exe", L"Settings", L"explorer.exe") &&
                 !MatchesPinnedUwpTitle(L"notepad.exe", L"Settings", L"systemsettings.exe");

    bool gaugeOk = GaugeSweepDeg(-10) == 0.0f && GaugeSweepDeg(120) == 359.5f && ClampBatteryPct(150) == 100;

    // v6.0.0: Zero clipping/overlap in all 4 widgets (incl. 6-row calendars!) at 100%, 125%, 150% DPI
    bool layoutOk = CheckWidgetLayoutNoClip(1.0f) &&
                    CheckWidgetLayoutNoClip(1.25f) &&
                    CheckWidgetLayoutNoClip(1.5f);

    // v6.0.0: Verify 6-row month detection (August 2026 starts Saturday, 31 days -> 6 rows)
    int aug26Rows = (DayOfWeekForDate(2026, 8, 1) + DaysInMonth(2026, 8) + 6) / 7;
    bool sixRowCalOk = (aug26Rows == 6);

    // v6.0.0: Start Menu dedup test
    std::vector<SearchEntry> dupList = {
        { L"Notepad", L"Windows App", L"notepad.exe", L"notepad", SearchKind::App },
        { L"notepad", L"Application", L"C:\\dup.lnk", L"notepad", SearchKind::App },
        { L"  Notepad  ", L"Application", L"C:\\dup2.lnk", L"notepad", SearchKind::App },
        { L"Calculator", L"Windows App", L"calc.exe", L"calc", SearchKind::App },
    };
    DeduplicateSearchEntries(dupList);
    bool dedupOk = (dupList.size() == 2 && dupList[0].target == L"notepad.exe" && dupList[1].name == L"Calculator");

    // v6.0.0: Relevance scoring (exact > prefix > word-boundary > substring)
    SearchEntry seExact{ L"Note", L"App", L"1", L"note", SearchKind::App };
    SearchEntry sePref { L"Notepad", L"App", L"2", L"notepad", SearchKind::App };
    SearchEntry seWord { L"Quick Note", L"App", L"3", L"quick note", SearchKind::App };
    SearchEntry seSub  { L"Evernote", L"App", L"4", L"evernote", SearchKind::App };
    SearchEntry seWin  { L"Note", L"Switch to window", L"#hwnd", L"note", SearchKind::Window };
    bool rankOk = ScoreSearchMatch(L"note", seWin) > ScoreSearchMatch(L"note", seExact) &&
                  ScoreSearchMatch(L"note", seExact) > ScoreSearchMatch(L"note", sePref) &&
                  ScoreSearchMatch(L"note", sePref) > ScoreSearchMatch(L"note", seWord) &&
                  ScoreSearchMatch(L"note", seWord) > ScoreSearchMatch(L"note", seSub) &&
                  ScoreSearchMatch(L"note", seSub) > 0 &&
                  ScoreSearchMatch(L"  Note  ", seExact) == 1000 &&
                  ScoreSearchMatch(L"note ", sePref) == 700 &&
                  ScoreSearchMatch(L"   ", seSub) == 10 &&
                  ScoreSearchMatch(L"zzzzz", seSub) == 0;

    // v6.0.0: Ctrl+Backspace DeletePrevWord helper
    std::wstring w1 = L"toggle dark mode  ";
    DeletePrevWord(w1);
    bool wordDelOk = (w1 == L"toggle dark ");
    DeletePrevWord(w1);
    wordDelOk = wordDelOk && (w1 == L"toggle ");
    DeletePrevWord(w1);
    wordDelOk = wordDelOk && w1.empty();
    std::wstring wEmpty, wSpaces = L"   ";
    DeletePrevWord(wEmpty);
    DeletePrevWord(wSpaces);
    wordDelOk = wordDelOk && wEmpty.empty() && wSpaces.empty();

    // v6.0.0: Click-through rounded rect hit test
    bool hitOk = PointInRoundRect(50, 50, 10, 10, 100, 100, 20) &&
                 PointInRoundRect(12, 50, 10, 10, 100, 100, 20) &&
                 !PointInRoundRect(11, 11, 10, 10, 100, 100, 20) && // outside rounded top-left corner
                 !PointInRoundRect(5, 50, 10, 10, 100, 100, 20);

    // v7.0.0: Settings INI full round-trip + clamping test
    bool iniOk = false;
    {
        wchar_t tmpDir[MAX_PATH]{};
        if (GetTempPathW(MAX_PATH, tmpDir) > 0) {
            std::wstring tmpPath = std::wstring(tmpDir) + L"blast_ui_selftest_settings.ini";
            ShellSettings ws{};
            ws.showWidgets = false;
            ws.darkMode = false;
            ws.quietMode = true;
            ws.presetIdx = 3;
            ws.clock24h = false;
            ws.showSeconds = true;
            ws.weatherFahrenheit = true;
            ws.weatherCity = L"San Francisco";
            ws.dockScale = 1.18f;
            ws.dockAutoHide = true;
            ws.optRefraction = 4.25f;
            ws.optBlur = 18.5f;
            ws.optTint = 0.42f;
            ws.optEdge = 12.25f;
            ws.autoStart = true;
            ws.wVisible[0] = true; ws.wVisible[1] = false; ws.wVisible[2] = true; ws.wVisible[3] = false;
            ws.hasWidgetPos[0] = true; ws.wx[0] = 42; ws.wy[0] = 88;
            ws.hasWidgetPos[2] = true; ws.wx[2] = 300; ws.wy[2] = 400;
            ShellSettings rs{};
            if (SaveSettingsIni(tmpPath, ws) && LoadSettingsIni(tmpPath, rs)) {
                iniOk = (!rs.showWidgets && rs.hasDarkMode && !rs.darkMode && rs.quietMode && rs.presetIdx == 3 &&
                         !rs.clock24h && rs.showSeconds && rs.weatherFahrenheit && rs.weatherCity == L"San Francisco" &&
                         std::fabs(rs.dockScale - 1.18f) < 0.005f && rs.dockAutoHide &&
                         std::fabs(rs.optRefraction - 4.25f) < 0.005f &&
                         std::fabs(rs.optBlur - 18.5f) < 0.005f &&
                         std::fabs(rs.optTint - 0.42f) < 0.005f &&
                         std::fabs(rs.optEdge - 12.25f) < 0.005f &&
                         rs.autoStart &&
                         rs.wVisible[0] && !rs.wVisible[1] && rs.wVisible[2] && !rs.wVisible[3] &&
                         rs.hasWidgetPos[0] && rs.wx[0] == 42 && rs.wy[0] == 88 &&
                         !rs.hasWidgetPos[1] &&
                         rs.hasWidgetPos[2] && rs.wx[2] == 300 && rs.wy[2] == 400);
            }
            // Out-of-range clamping verification
            ShellSettings oob{};
            oob.dockScale = 99.0f;
            oob.optRefraction = -5.0f;
            oob.optBlur = 200.0f;
            oob.optTint = 0.0f;
            oob.optEdge = 50.0f;
            ShellSettings rOob{};
            if (SaveSettingsIni(tmpPath, oob) && LoadSettingsIni(tmpPath, rOob)) {
                iniOk = iniOk &&
                        std::fabs(rOob.dockScale - kDockScaleMax) < 0.005f &&
                        std::fabs(rOob.optRefraction - kOptRefMin) < 0.005f &&
                        std::fabs(rOob.optBlur - kOptBlurMax) < 0.005f &&
                        std::fabs(rOob.optTint - kOptTintMin) < 0.005f &&
                        std::fabs(rOob.optEdge - kOptEdgeMax) < 0.005f;
            }
            // v6.0.0 migration: presetIdx without opt* keys must adopt that preset's optics (Frosted, not Liquid)
            {
                FILE* mf = nullptr;
                if (_wfopen_s(&mf, tmpPath.c_str(), L"w, ccs=UTF-8") == 0 && mf) {
                    std::fwprintf(mf, L"[shell]\nversion=6.0.0\npresetIdx=2\n");
                    std::fclose(mf);
                }
                ShellSettings rMig{};
                if (LoadSettingsIni(tmpPath, rMig)) {
                    iniOk = iniOk && rMig.presetIdx == 2 &&
                            std::fabs(rMig.optRefraction - kPresetOptics[2].refraction) < 0.005f &&
                            std::fabs(rMig.optBlur - kPresetOptics[2].blur) < 0.005f &&
                            std::fabs(rMig.optTint - kPresetOptics[2].tint) < 0.005f &&
                            std::fabs(rMig.optEdge - kPresetOptics[2].edge) < 0.005f;
                } else {
                    iniOk = false;
                }
            }
            DeleteFileW(tmpPath.c_str());
        }
    }

    // v7.0.0: 12h/24h + seconds clock formatting
    bool clkFmtOk = (FormatClockTime(0, 5, 9, false, false) == L"12:05 AM") &&
                    (FormatClockTime(12, 30, 45, false, true) == L"12:30:45 PM") &&
                    (FormatClockTime(15, 7, 3, false, false) == L"3:07 PM") &&
                    (FormatClockTime(0, 5, 9, true, true) == L"00:05:09") &&
                    (FormatClockTime(23, 59, 58, true, false) == L"23:59");

    // v7.0.0: Celsius <-> Fahrenheit conversion
    bool tempOk = (ConvertWeatherTemp(L"0\u00B0C", true) == L"32\u00B0F") &&
                  (ConvertWeatherTemp(L"100\u00B0C", true) == L"212\u00B0F") &&
                  (ConvertWeatherTemp(L"24\u00B0C", true) == L"75\u00B0F") &&
                  (ConvertWeatherTemp(L"68\u00B0F", false) == L"20\u00B0C") &&
                  (ConvertWeatherTemp(L"-10\u00B0C", true) == L"14\u00B0F") &&
                  (ConvertWeatherTemp(L"--\u00B0", true) == L"--\u00B0");

    // v7.0.0: Weather city URL encoding
    bool urlEncOk = (UrlEncodeUtf8(L"San Francisco, CA") == L"San%20Francisco%2C%20CA") &&
                    (UrlEncodeUtf8(L"New York") == L"New%20York") &&
                    (UrlEncodeUtf8(L"London") == L"London") &&
                    (UrlEncodeUtf8(L"") == L"");

    // v7.0.0: Semver comparison
    bool semverOk = (CompareSemver(L"7.0.0", L"6.0.0") == 1) &&
                    (CompareSemver(L"7.0.0", L"7.1.0") == -1) &&
                    (CompareSemver(L"7.0.0", L"7.0.0") == 0) &&
                    (CompareSemver(L"7.0.0", L"7.0.1") == -1) &&
                    (CompareSemver(L"v7.0.0 abc123", L"7.0.0") == 0) &&
                    (CompareSemver(L"7.0.0", L"10.0.0") == -1) &&
                    (CompareSemver(L"bad", L"7.0.0") == -2);

    // v7.0.0: Month navigation across Dec->Jan, Jan->Dec, and leap-year Feb
    int ny = 2026, nm = 12;
    ShiftYearMonth(ny, nm, 1);
    bool navOk = (ny == 2027 && nm == 1);
    ShiftYearMonth(ny, nm, -1);
    navOk = navOk && (ny == 2026 && nm == 12);
    int ly = 2024, lm = 1;
    ShiftYearMonth(ly, lm, 1);
    navOk = navOk && (ly == 2024 && lm == 2 && DaysInMonth(ly, lm) == 29);
    int nly = 2026, nlm = 3;
    ShiftYearMonth(nly, nlm, -1);
    navOk = navOk && (nly == 2026 && nlm == 2 && DaysInMonth(nly, nlm) == 28);

    // v7.0.0: Custom optics clamping
    OpticsParams optCl = ClampOptics({ 0.0f, -5.0f, 5.0f, 99.0f });
    bool opticsClampOk = (optCl.refraction == kOptRefMin && optCl.blur == kOptBlurMin &&
                          optCl.tint == kOptTintMax && optCl.edge == kOptEdgeMax &&
                          ScaleOpticsBlur(14.0f, { 3.3f, 0.0f, 0.34f, 9.5f }) == 0.0f &&
                          ScaleOpticsBlur(12.0f, kPresetOptics[1]) == 12.0f);

    // v7.0.0: Settings window & Calendar Popover no-clip checks at 100%, 125%, 150% DPI
    bool settingsLayoutOk = CheckSettingsLayoutNoClip(1.0f) &&
                            CheckSettingsLayoutNoClip(1.25f) &&
                            CheckSettingsLayoutNoClip(1.5f);
    bool calPopLayoutOk = CheckCalendarPopoverLayoutNoClip(1.0f) &&
                          CheckCalendarPopoverLayoutNoClip(1.25f) &&
                          CheckCalendarPopoverLayoutNoClip(1.5f);

    return mathOk && calOk && springOk && snapOk && filterOk && weatherOk && uwpOk && gaugeOk &&
           layoutOk && sixRowCalOk && dedupOk && rankOk && wordDelOk && hitOk && iniOk &&
           clkFmtOk && tempOk && urlEncOk && semverOk && navOk && opticsClampOk &&
           settingsLayoutOk && calPopLayoutOk;
}

} // namespace bui
