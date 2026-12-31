<div align="center">

<img src="docs/blast-ui-icon.svg" alt="BLAST UI icon" width="88">

# BLAST UI by Udaykiran Jammula

**A native Windows 10 &amp; 11 Liquid Glass desktop shell, built 100% from scratch in MIT C++ / Direct3D 11 / Direct2D / DirectComposition.**

[![Release v6.0.0](https://img.shields.io/badge/release-v6.0.0-0a6cf5?style=flat-square)](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/tag/v6.0.0)
[![License: MIT](https://img.shields.io/badge/license-MIT-22c55e?style=flat-square)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011-0f3a5c?style=flat-square)](https://blast-ui.vercel.app)

### [⬇ Download Installer (2.32 MB)](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/download/v6.0.0/BLAST-UI-Setup.exe) &nbsp;·&nbsp; [Portable ZIP](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/download/v6.0.0/BLAST-UI-Portable-v6.0.0.zip) &nbsp;·&nbsp; [Live Website &amp; Playground](https://blast-ui.vercel.app)

<br>

<img src="docs/blast-ui-shell-preview.png" alt="BLAST UI v6.0 native Liquid Glass desktop shell in Dark Mode with exact live geometry across Menu Bar, Clock pill widget, 3-ring radial System Status gauges, Calendar, Weather, Quick Search math card, Quick Panel v6.0, and custom glossy squircle dock icons" width="100%">

<sub>Real output rendered directly by <code>BLAST UI.exe --preview-shot</code> (native WIC PNG) using exact live widget/panel/search geometry, Direct3D 11, Direct2D, DirectWrite, and <code>shader/glass.hlsl</code>. Light Mode preview: <a href="docs/blast-ui-shell-preview-light.png"><code>blast-ui-shell-preview-light.png</code></a> (also toggleable interactively on the <a href="https://blast-ui.vercel.app">live website</a>).</sub>

</div>

<br>

## What BLAST UI v6.0.0 Includes

| Component | Details |
|---|---|
| **Live / Preview Geometry Parity** | Single source-of-truth logical constants in `src/shell_core.hpp` shared by `InitWidgetLayout()`, `RenderWidgetWin()`, `SavePreviewBmp()`, and `--self-test` — fixing live widget clipping across Clock, Status (`CPU`/`RAM`/`BAT`), 6-row Calendar months, and Weather detail lines at 100%, 125%, and 150% DPI |
| **Click-Through Transparent Air** | Real cross-process click-through (`WS_EX_LAYERED \| WS_EX_TRANSPARENT` toggled dynamically by cursor hit-test alongside `WM_NCHITTEST` → `HTTRANSPARENT`) outside the glass pill / magnified icons / tooltip on the Dock, and outside the rounded glass card bounds on all 4 Widgets, Quick Panel, and Quick Search (Toast is always click-through) — zero shadow clipping |
| **Persistent Settings &amp; System Tray** | Saves widget positions, master + per-widget visibility, Dark Mode, Quiet Mode, and Glass Style in `%APPDATA%\BLAST UI\settings.ini` (guarded against `--self-test`/`--preview-shot` writes). Full `Shell_NotifyIcon` tray menu with `TaskbarCreated` recovery |
| **Spring Glass Toast Banner** | Top-center frosted glass toast overlay for Glass Style switches, `glass.hlsl` hot-reload (success/error), copied math results, layout reset, Dark/Quiet/Taskbar toggles, and Weather refresh |
| **Upgraded Quick Search (`Alt+Space`)** | `Ctrl+V` paste, `Ctrl+C` copy math/query, `Ctrl+A` select-all with visual highlight, `Ctrl+Backspace` word delete, Start Menu `.lnk` deduplication across common + user folders, relevance scoring (`exact > prefix > word-boundary > substring`), and live open windows (`Switch to window`) |
| **Dock Right-Click Menu** | Right-click any Dock icon for `Open New` / `Focus` / `Restore` / `Minimize` / `Close` context actions on live running Windows windows, alongside custom glossy squircle icons and UWP/`WindowsTerminal.exe` deduplication |
| **Idle-Aware DXGI &amp; DPI Robustness** | Canonical `fi.LastPresentTime.QuadPart != 0` capture check (ignores cursor-only updates) with idle throttling (`150ms` idle vs `16ms` active), per-surface dirty bitmask, cached `StrokeGlassRim()`/`FillSpecularTop()` gradient brushes, exponential backoff &amp; permanent-error stop for `DuplicateOutput`, and proportional `WM_DISPLAYCHANGE` / `WM_DPICHANGED` widget/toast/wallpaper rescaling |
| **Safety Watchdog &amp; Clean Exit** | `--watchdog <pid>` restores `Shell_TrayWnd` on crash/exit; `WM_CLOSE` on both Menu Bar and Dock exits gracefully, saves `settings.ini`, removes tray icon, and stops the watchdog cleanly |

## Shortcuts

| Keys / Input | Action |
|---|---|
| `Alt` `Space` | Open / close Quick Search, Live Windows &amp; Calculator |
| `Ctrl+A` / `Ctrl+C` / `Ctrl+V` | Select all, copy math/query, or paste inside Quick Search |
| `Ctrl` `Backspace` | Delete previous word in Quick Search |
| `Tab` (in Search) | Cycle filter pills (`All` / `Apps` / `Actions`) |
| `Ctrl` `Alt` `T` | Toggle Windows taskbar visibility (auto-restored on exit/crash) |
| `Ctrl` `Alt` `Shift` `Q` | Quit BLAST UI, save `settings.ini` &amp; restore Windows taskbar |
| Drag any Widget | Move independently with magnetic edge &amp; sibling snapping (persisted!) |
| Right-click Dock Icon | Open New / Focus / Restore / Minimize / Close menu for live windows |
| System Tray Icon | Quick Panel, Search, Widgets, Reset Layout, Glass Styles, Reload &amp; Show Taskbar |
| Scroll Menu Bar Volume | Adjust Windows master volume |

## Build From Source (1 Command)

Requires Windows 10/11, Visual Studio Build Tools (C++), Windows 10/11 SDK, and Inno Setup 6:

```bat
BLAST-UI-BUILD.bat
```

Outputs:
- `build\glass_vs.cso` (`vs_5_0`, `668` B) &amp; `build\glass_ps.cso` (`ps_5_0`, `99,056` B)
- `build\BLAST-UI.res` (7-layer `16`–`256` px 32-bpp icon + `VERSIONINFO` `6.0.0.0`)
- `build\BLAST UI.exe` (`444,416` B, MIT Liquid Glass Desktop Shell v6.0.0)
- `build\BLAST-UI-Setup.exe` (`2,434,654` B, Inno Setup 6 per-user installer)

Run automated checks:
```bat
"build\BLAST UI.exe" --self-test
"build\BLAST UI.exe" --preview-shot preview-dark.png
"build\BLAST UI.exe" --preview-shot-light preview-light.png
"build\BLAST UI.exe" --preview-shot-dpi150 preview-dpi150.png
```

## Verified Checksums (`v6.0.0`)

- **`BLAST-UI-Setup.exe`** (`2,434,654` B): `4bad418d5bd10216d0743c987e36254e517a4f7603ad8a07d82755f0efb9b540`
- **`BLAST-UI-Portable-v6.0.0.zip`** (`278,475` B): `6a17ec4d70ae819ce3f81b11138ca89abfd3aaa359fe065603d23709084e504b`
- **`BLAST-UI-by-Udaykiran-Jammula-v6.0.0-MIT-Package.zip`** (`4,567,246` B): `1dd448280018a2a589245138e4dfab38ccad54ded6cff2a9ea9db6c765569f7a`
- Full checksum list is published in `SHA256SUMS.txt` on the [v6.0.0 GitHub Release](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/tag/v6.0.0).

## Licensing & Attribution

- **100% MIT License** (see [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md)).
- All C++ shell code (`src/shell_core.hpp`, `src/glass_renderer.hpp`, `src/main.cpp`), icon assets, build scripts, installer, and website polish are original work by **Udaykiran Jammula** (Copyright © 2026).
- Uses the MIT-licensed liquid-glass shader (`shader/glass.hlsl`) and WebGL 2 demo basis from **[BubuOS](https://github.com/Hellomyfriend19/BubuOS)** (Copyright © 2026 hellomyfriend19).
- Zero closed-source upstream binaries, videos, or screenshots are patched, extracted, or redistributed.
