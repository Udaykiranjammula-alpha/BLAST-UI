<div align="center">

<img src="docs/blast-ui-icon.svg" alt="BLAST UI icon" width="88">

# BLAST UI by Udaykiran Jammula

**A native Windows 10 &amp; 11 Liquid Glass desktop shell, built 100% from scratch in C++ / Direct3D 11 / Direct2D / DirectComposition.**

[![Release v3.0.0](https://img.shields.io/badge/release-v3.0.0-0a6cf5?style=flat-square)](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/tag/v3.0.0)
[![License: MIT](https://img.shields.io/badge/license-MIT-22c55e?style=flat-square)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011-0f3a5c?style=flat-square)](https://blast-ui.vercel.app)

### [⬇ Download Installer (2.25 MB)](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/download/v3.0.0/BLAST-UI-Setup.exe) &nbsp;·&nbsp; [Portable ZIP (179 KB)](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/download/v3.0.0/BLAST-UI-Portable-v3.0.0.zip) &nbsp;·&nbsp; [Live Website &amp; Playground](https://blast-ui.vercel.app)

<br>

<img src="docs/blast-ui-shell-preview.png" alt="BLAST UI v3.0 native Liquid Glass desktop shell: top menu bar, clock, system status & calendar widgets, Quick Search, Quick Panel, and floating glass dock" width="100%">

<sub>Real output rendered directly by <code>BLAST UI.exe --preview-shot</code> using Direct3D 11, Direct2D, DirectWrite, and <code>shader/glass.hlsl</code>.</sub>

</div>

<br>

## What BLAST UI v3.0 Includes

| Component | Details |
|---|---|
| **Top Liquid-Glass Menu Bar** | Active window title, clickable `Search`, `Panel`, `Widgets`, `Help`, Wi-Fi/Volume/Search icons, Battery %, live Date & Clock |
| **Floating Bottom Glass Dock** | Real Windows app icons (`Explorer`, `Edge`, `Terminal`, `Notepad`, `Recycle Bin`) + custom glass badges (`Settings`, `Search`, `Quick Panel`), macOS-style magnification curve, launch bounce, hover tooltip pills, active dots, right-click menu |
| **Desktop Glass Widgets** | Draggable **Clock**, **System Status** (live CPU & RAM %), and **Calendar** widgets |
| **Quick Panel (Control Center)** | Real Windows **Dark Mode** toggle, safe **Hide Taskbar** toggle (with watchdog!), **Widgets** toggle, **Glass Style** selector (`Clear` / `Liquid` / `Frosted` / `Prism`), real **Core Audio Volume Slider**, and `Settings` / `Task Mgr` / `Quit` |
| **Quick Search (`Alt+Space`)** | Centered Spotlight glass bar with instant math evaluator (`15% of 80 = 12`, `sqrt(144) = 12`) and live Start Menu `.lnk` + action launcher |
| **Taskbar Safety Watchdog** | Spawns `--watchdog <pid>` so Windows `Shell_TrayWnd` is automatically restored even if the shell crashes |
| **Fullscreen Game Auto-Hide** | Automatically hides Menu Bar, Dock, and Widgets when a fullscreen game or app is active |
| **Live HLSL Hot-Reload** | Edit & save `glass.hlsl` next to `BLAST UI.exe` for live GPU shader updates |
| **Live Capture** | DXGI Desktop Duplication with `WDA_EXCLUDEFROMCAPTURE` (graceful ambient fallback when unavailable) |

## Shortcuts

| Keys | Action |
|---|---|
| `Alt` `Space` | Open / close Quick Search & Calculator |
| `Ctrl` `Alt` `T` | Toggle Windows taskbar visibility (auto-restored on exit/crash) |
| `Ctrl` `Alt` `Shift` `Q` | Quit BLAST UI & restore Windows taskbar |
| `Right-click` dock / menu bar / widgets | Quick menu for styles, toggles, reload, About & Quit |

## Build From Source (1 Command)

Requires Windows 10/11, Visual Studio Build Tools (C++), Windows 10/11 SDK, and Inno Setup 6:

```bat
BLAST-UI-BUILD.bat
```

Outputs:
- `build\glass_vs.cso` (`vs_5_0`) & `build\glass_ps.cso` (`ps_5_0`)
- `build\BLAST-UI.res` (7-layer `16`–`256` px 32-bpp icon + `VERSIONINFO`)
- `build\BLAST UI.exe` (`245,760` B, MIT Liquid Glass Desktop Shell)
- `build\BLAST-UI-Setup.exe` (`2,363,747` B, Inno Setup 6 per-user installer)

Run automated checks:
```bat
"build\BLAST UI.exe" --self-test
"build\BLAST UI.exe" --preview-shot preview.bmp
```

## Verified Checksums (`v3.0.0`)

| Asset | Size | SHA-256 |
|---|---|---|
| `BLAST-UI-Setup.exe` | `2,363,747` B | `2ca2c8be161873e556a97f6537405fa21020637a24fb16ca4c8c324a2f9e77d6` |
| `BLAST-UI-Portable-v3.0.0.zip` | `183,783` B | `01692d7b43338db669ea7807c4bd28970ce655bc7e9c40becda50a482dae1851` |
| `BLAST-UI-by-Udaykiran-Jammula-v3.0.0-MIT-Package.zip` | `3,020,290` B | `2145f3894c46151786f574445f7401b218f5ec7ef115bfad32961da908efaa06` |

## Licensing & Attribution

- **100% MIT License** (see [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md)).
- All C++ shell code (`src/shell_core.hpp`, `src/glass_renderer.hpp`, `src/main.cpp`), icon assets, build scripts, installer, and website polish are original work by **Udaykiran Jammula** (Copyright © 2026).
- Uses the MIT-licensed liquid-glass shader (`shader/glass.hlsl`) and WebGL 2 demo basis from **[BubuOS](https://github.com/Hellomyfriend19/BubuOS)** (Copyright © 2026 hellomyfriend19).
- Zero closed-source upstream binaries, videos, or screenshots are patched, extracted, or redistributed.
