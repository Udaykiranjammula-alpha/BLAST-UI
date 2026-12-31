<div align="center">

<img src="docs/blast-ui-icon.svg" alt="BLAST UI icon" width="88">

# BLAST UI by Udaykiran Jammula

**A native Windows 10 &amp; 11 Liquid Glass desktop shell, built 100% from scratch in MIT C++ / Direct3D 11 / Direct2D / DirectComposition.**

[![Release v4.0.0](https://img.shields.io/badge/release-v4.0.0-0a6cf5?style=flat-square)](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/tag/v4.0.0)
[![License: MIT](https://img.shields.io/badge/license-MIT-22c55e?style=flat-square)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011-0f3a5c?style=flat-square)](https://blast-ui.vercel.app)

### [⬇ Download Installer (2.28 MB)](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/download/v4.0.0/BLAST-UI-Setup.exe) &nbsp;·&nbsp; [Portable ZIP](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/download/v4.0.0/BLAST-UI-Portable-v4.0.0.zip) &nbsp;·&nbsp; [Live Website &amp; Playground](https://blast-ui.vercel.app)

<br>

<img src="docs/blast-ui-shell-preview.png" alt="BLAST UI v4.0 native Liquid Glass desktop shell: top menu bar with hover pills, 4 draggable desktop widgets (Clock, System Status, Calendar, Weather), Quick Search with caret &amp; filter pills, Quick Panel with separate liquid-glass drop tiles, and floating glass dock with live running window" width="100%">

<sub>Real output rendered directly by <code>BLAST UI.exe --preview-shot</code> using Direct3D 11, Direct2D, DirectWrite, and <code>shader/glass.hlsl</code>.</sub>

</div>

<br>

## What BLAST UI v4.0 Includes

| Component | Details |
|---|---|
| **True Liquid-Glass Shader Pipeline** | Fixed `uB.zw` desktop sampling offset in `shader/glass.hlsl` so every floating shell window refracts the **actual** pixels behind it, with tuned translucency and specular bevels across Dark &amp; Light modes |
| **Top Liquid-Glass Menu Bar** | Active window title, animated hover pill highlights, real dropdown menus (`BLAST UI`, `Widgets`, `Help`), clickable Search / Volume (mute + mouse wheel) / Wi-Fi / Quiet Mode icons, Battery %, live Date &amp; Clock |
| **Floating Bottom Glass Dock** | 8 pinned apps + vertical divider + **live currently-running Windows windows** with extracted real icons &amp; click-to-focus/restore/minimize, macOS-style magnification, launch bounce, active pill dots, and `glass.hlsl` speech-bubble hover tooltips |
| **4 Individual Desktop Widgets** | Independently draggable &amp; magnetically snapping **Clock**, **System Status** (CPU, RAM &amp; Battery %), live leap-year-accurate **Calendar**, and optional async **Weather** widget (`wttr.in`, honest offline fallback) |
| **Quick Panel (Control Center)** | Smooth liquid-spring open/close, **6 separate translucent liquid-glass drop tiles** (`Wi-Fi`, `Dark Mode`, `Quiet Mode`, `Taskbar`, `Widgets`, `Glass Style`), **Now Playing** media controls (`Prev / Play / Next`), **Brightness** slider (DDC/CI with fallback), **Sound** slider (Core Audio COM + mute), and hover highlights |
| **Quick Search (`Alt+Space`)** | Smooth liquid-spring Spotlight bar with **visible blinking caret** (DirectWrite-measured), **`All` / `Apps` / `Actions` filter pills** (`Tab` or click), **clickable hover rows**, real app icons &amp; color-coded badges, instant math (`15% of 80 = 12`), and Start Menu `.lnk` launcher |
| **Taskbar Safety Watchdog** | Spawns `--watchdog <pid>` so Windows `Shell_TrayWnd` is automatically restored even if the shell crashes |
| **Smart Fullscreen Auto-Hide** | Uses `IsZoomed` + `DWMWA_EXTENDED_FRAME_BOUNDS` so normal maximized apps keep the shell visible while true fullscreen games/F11 videos auto-hide it |
| **Live HLSL Hot-Reload** | Edit &amp; save `glass.hlsl` next to `BLAST UI.exe` for live GPU shader updates |

## Shortcuts

| Keys / Input | Action |
|---|---|
| `Alt` `Space` | Open / close Quick Search &amp; Calculator |
| `Tab` (in Search) | Cycle filter pills (`All` / `Apps` / `Actions`) |
| `Ctrl` `Alt` `T` | Toggle Windows taskbar visibility (auto-restored on exit/crash) |
| `Ctrl` `Alt` `Shift` `Q` | Quit BLAST UI &amp; restore Windows taskbar |
| Drag any Widget | Move independently with magnetic edge &amp; sibling snapping |
| Scroll Menu Bar Volume | Adjust Windows master volume |
| Right-click Shell | Context menu for styles, widgets, toggles, reload, About &amp; Quit |

## Build From Source (1 Command)

Requires Windows 10/11, Visual Studio Build Tools (C++), Windows 10/11 SDK, and Inno Setup 6:

```bat
BLAST-UI-BUILD.bat
```

Outputs:
- `build\glass_vs.cso` (`vs_5_0`, `668` B) &amp; `build\glass_ps.cso` (`ps_5_0`, `99,056` B)
- `build\BLAST-UI.res` (7-layer `16`–`256` px 32-bpp icon + `VERSIONINFO`)
- `build\BLAST UI.exe` (`337,920` B, MIT Liquid Glass Desktop Shell v4.0.0)
- `build\BLAST-UI-Setup.exe` (`2,395,967` B, Inno Setup 6 per-user installer)

Run automated checks:
```bat
"build\BLAST UI.exe" --self-test
"build\BLAST UI.exe" --preview-shot preview.bmp
```

## Verified Checksum (`v4.0.0`)

- **`BLAST-UI-Setup.exe`** (`2,395,967` B): `3d131cb9cca3e74426503f1940bf6f37eb9f64fdc4be43dd321d685e9a517fd3`
- Checksums for all release assets (`BLAST-UI-Setup.exe`, `BLAST-UI-Portable-v4.0.0.zip`, and `BLAST-UI-by-Udaykiran-Jammula-v4.0.0-MIT-Package.zip`) are published in `SHA256SUMS.txt` on the [v4.0.0 GitHub Release](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/tag/v4.0.0).

## Licensing & Attribution

- **100% MIT License** (see [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md)).
- All C++ shell code (`src/shell_core.hpp`, `src/glass_renderer.hpp`, `src/main.cpp`), icon assets, build scripts, installer, and website polish are original work by **Udaykiran Jammula** (Copyright © 2026).
- Uses the MIT-licensed liquid-glass shader (`shader/glass.hlsl`) and WebGL 2 demo basis from **[BubuOS](https://github.com/Hellomyfriend19/BubuOS)** (Copyright © 2026 hellomyfriend19).
- Zero closed-source upstream binaries, videos, or screenshots are patched, extracted, or redistributed.
