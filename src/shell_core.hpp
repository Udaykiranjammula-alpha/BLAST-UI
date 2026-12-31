#pragma once
// BLAST UI v5.0 by Udaykiran Jammula — Native Windows Liquid Glass Desktop Shell
// License: MIT (see LICENSE and NOTICE.md).
// Core utilities: presets, spring physics, math evaluator, calendar math, widget snapping,
// taskbar safety, Dark Mode, Volume COM, Brightness DDC/CI, Wi-Fi status, Media keys,
// async Weather, running window enumeration, system stats, and Start Menu search index.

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
constexpr wchar_t kAppVersion[]  = L"5.1.0";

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

    void TriggerRefresh() {
        if (!shared || shared->fetching.exchange(true)) return;
        lastAttemptTick = GetTickCount();
        auto* holder = new std::shared_ptr<Shared>(shared);
        HANDLE th = CreateThread(nullptr, 0, [](LPVOID param) -> DWORD {
            std::unique_ptr<std::shared_ptr<Shared>> ptr(static_cast<std::shared_ptr<Shared>*>(param));
            auto st = *ptr;
            std::string body;
            HINTERNET hSess = WinHttpOpen(L"BLAST-UI/5.1", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                          WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
            if (hSess) {
                WinHttpSetTimeouts(hSess, 2000, 2000, 2000, 2500);
                HINTERNET hConn = WinHttpConnect(hSess, L"wttr.in", INTERNET_DEFAULT_HTTPS_PORT, 0);
                if (hConn) {
                    HINTERNET hReq = WinHttpOpenRequest(hConn, L"GET", L"/?format=%t|%C|%h|%w", nullptr,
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

// ---------- Quick Search App & Action Index ----------
enum class SearchFilter : int { All = 0, Apps = 1, Actions = 2 };
enum class SearchKind   : int { App = 0, Action = 1, System = 2 };

struct SearchEntry {
    std::wstring name;
    std::wstring subtitle;
    std::wstring target; // exe/uri/lnk OR special "#cmd"
    std::wstring key;    // lowercase search key
    SearchKind   kind = SearchKind::App;
    const wchar_t* glyph = L"\uE71D"; // fallback MDL2 glyph
};

inline bool EntryMatchesFilter(const SearchEntry& e, SearchFilter f) {
    if (f == SearchFilter::All) return true;
    if (f == SearchFilter::Apps) return e.kind == SearchKind::App;
    return e.kind == SearchKind::Action || e.kind == SearchKind::System;
}

inline void ScanStartMenuDir(const std::wstring& dir, std::vector<SearchEntry>& out, int depth = 0) {
    if (depth > 2 || out.size() > 260) return;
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
    } while (FindNextFileW(h, &fd) && out.size() < 260);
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

    return mathOk && calOk && springOk && snapOk && filterOk && weatherOk && uwpOk && gaugeOk;
}

} // namespace bui
