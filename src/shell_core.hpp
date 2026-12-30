#pragma once
// BLAST UI v3.0 by Udaykiran Jammula — Native Windows Liquid Glass Desktop Shell
// License: MIT (see LICENSE and NOTICE.md).
// Core utilities: presets, math evaluator, taskbar safety, Dark Mode, Volume COM,
// system stats (CPU/RAM/Battery), and Start Menu shortcut indexing.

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
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <psapi.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace bui {

constexpr wchar_t kAppName[]     = L"BLAST UI";
constexpr wchar_t kAppFullName[] = L"BLAST UI by Udaykiran Jammula";
constexpr wchar_t kAppVersion[]  = L"3.0.0";

struct GlassPreset {
    const wchar_t* name;
    float refraction, edge, chroma, tintStrength, blur;
    float tint[3];
    float fx;
    bool lightText;
};

constexpr GlassPreset kPresets[] = {
    { L"Clear",   2.15f, 5.0f, 0.020f, 0.06f,  4.0f, {0.10f, 0.14f, 0.20f}, 1.0f, true },
    { L"Liquid",  3.20f, 9.0f, 0.038f, 0.04f,  2.5f, {0.06f, 0.12f, 0.20f}, 1.0f, true },
    { L"Frosted", 1.35f, 8.0f, 0.015f, 0.28f, 18.0f, {0.14f, 0.18f, 0.26f}, 1.0f, true },
    { L"Prism",   3.80f, 13.f, 0.110f, 0.03f,  1.5f, {0.08f, 0.10f, 0.16f}, 1.0f, true },
};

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
        if (GlobalMemoryStatusEx(&ms)) ramPct = static_cast<int>(ms.dwMemoryLoad);
        SYSTEM_POWER_STATUS sps{};
        if (GetSystemPowerStatus(&sps) && sps.BatteryLifePercent <= 100 && !(sps.BatteryFlag & 128)) {
            batteryPct = sps.BatteryLifePercent;
            charging = (sps.ACLineStatus == 1);
        } else {
            batteryPct = -1;
        }
    }
};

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
    // Support natural "X% of Y" syntax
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
    // Reject single plain numbers without operators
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
struct SearchEntry {
    std::wstring name;
    std::wstring subtitle;
    std::wstring target; // exe/uri/lnk OR special "#cmd"
    std::wstring key;    // lowercase search key
};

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
                out.push_back({ title, L"Application", full, low });
            }
        }
    } while (FindNextFileW(h, &fd) && out.size() < 260);
    FindClose(h);
}

inline std::vector<SearchEntry> BuildSearchIndex() {
    std::vector<SearchEntry> list = {
        { L"File Explorer",      L"Windows App",    L"explorer.exe",        L"file explorer folders files" },
        { L"Terminal",           L"PowerShell",     L"powershell.exe",      L"terminal powershell console cmd" },
        { L"Windows Settings",   L"System",         L"ms-settings:",        L"settings pc preferences" },
        { L"Task Manager",       L"System",         L"taskmgr.exe",         L"task manager cpu ram processes" },
        { L"Notepad",            L"Windows App",    L"notepad.exe",         L"notepad text editor notes" },
        { L"Calculator",         L"Windows App",    L"calc.exe",            L"calculator math calc" },
        { L"Snipping Tool",      L"Screenshot",     L"ms-screenclip:",      L"screenshot snipping tool capture" },
        { L"Toggle Dark Mode",   L"BLAST UI Action",L"#dark",               L"dark mode light mode theme" },
        { L"Toggle Taskbar",     L"BLAST UI Action",L"#taskbar",            L"taskbar hide show windows taskbar" },
        { L"Toggle Widgets",     L"BLAST UI Action",L"#widgets",            L"widgets clock system" },
        { L"Cycle Glass Preset", L"BLAST UI Action",L"#preset",             L"preset glass clear liquid frosted prism" },
        { L"Reload glass.hlsl",  L"BLAST UI Action",L"#reload",             L"reload shader hlsl hot" },
        { L"Lock PC",            L"System Action",  L"#lock",               L"lock screen pc" },
        { L"About BLAST UI",     L"BLAST UI Action",L"#about",              L"about blast ui udaykiran" },
        { L"Quit BLAST UI",      L"BLAST UI Action",L"#quit",               L"quit exit close blast ui" },
    };
    wchar_t path[MAX_PATH]{};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_COMMON_PROGRAMS, nullptr, 0, path))) ScanStartMenuDir(path, list);
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_PROGRAMS, nullptr, 0, path)))        ScanStartMenuDir(path, list);
    return list;
}

inline bool IsFullscreenAppActive(HMONITOR mon, HWND selfIgnore1, HWND selfIgnore2) {
    HWND fg = GetForegroundWindow();
    if (!fg || fg == selfIgnore1 || fg == selfIgnore2) return false;
    wchar_t cls[64]{};
    GetClassNameW(fg, cls, 64);
    if (std::wcscmp(cls, L"Progman") == 0 || std::wcscmp(cls, L"WorkerW") == 0 || std::wcscmp(cls, L"Shell_TrayWnd") == 0) return false;
    if (MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST) != mon) return false;
    RECT rc{};
    if (!GetWindowRect(fg, &rc)) return false;
    MONITORINFO mi{ sizeof(mi) };
    if (!GetMonitorInfoW(mon, &mi)) return false;
    return rc.left <= mi.rcMonitor.left && rc.top <= mi.rcMonitor.top &&
           rc.right >= mi.rcMonitor.right && rc.bottom >= mi.rcMonitor.bottom;
}

inline std::wstring ActiveWindowTitle(HWND ignoreA, HWND ignoreB, HWND ignoreC) {
    HWND fg = GetForegroundWindow();
    if (!fg || fg == ignoreA || fg == ignoreB || fg == ignoreC) return L"Desktop";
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

} // namespace bui
