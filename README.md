<div align="center">

<img src="docs/blast-ui-icon.svg" alt="BLAST UI icon" width="88">

# BLAST UI by Udaykiran Jammula

**A native Windows 10 &amp; 11 Liquid Glass desktop shell, built 100% from scratch in MIT C++ / Direct3D 11 / Direct2D / DirectComposition.**

[![Release v5.1.0](https://img.shields.io/badge/release-v5.1.0-0a6cf5?style=flat-square)](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/tag/v5.1.0)
[![License: MIT](https://img.shields.io/badge/license-MIT-22c55e?style=flat-square)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011-0f3a5c?style=flat-square)](https://blast-ui.vercel.app)

### [⬇ Download Installer (2.30 MB)](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/download/v5.1.0/BLAST-UI-Setup.exe) &nbsp;·&nbsp; [Portable ZIP](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/download/v5.1.0/BLAST-UI-Portable-v5.1.0.zip) &nbsp;·&nbsp; [Live Website &amp; Playground](https://blast-ui.vercel.app)

<br>

<img src="docs/blast-ui-shell-preview.png" alt="BLAST UI v5.1 native Liquid Glass desktop shell with smoked obsidian Dark Mode optics, outer micro-bezel rims, battery glyph menu bar, Clock pill widget, 3-ring radial System Status gauges with inner contrast discs, Calendar with THU 31 badge, left-aligned Weather with solar halo, Quick Search frosted math card &amp; result count pill, Quick Panel v5.1 with glowing scrubber bar, and custom glossy squircle dock icons" width="100%">

<sub>Real output rendered directly by <code>BLAST UI.exe --preview-shot</code> (native WIC PNG) using Direct3D 11, Direct2D, DirectWrite, and <code>shader/glass.hlsl</code>.</sub>

</div>

<br>

## What BLAST UI v5.1 Includes

| Component | Details |
|---|---|
| **Smoked Liquid Glass Optics** | True smoked obsidian Dark Mode glass (`kDarkGlassTint` / `kDarkCardTint`), airy frosted Light Mode glass, delicate outer micro-bezel rims (`StrokeGlassRim`), multi-stop specular highlights, and fixed `uB.zw` multi-window refraction in `shader/glass.hlsl` |
| **Top Liquid-Glass Menu Bar** | Glossy `B` prism mark, active window title, animated hover/active pills, real dropdown menus (`BLAST UI`, `Widgets`, `Help`), right-to-left anchored Search / Volume (mute + mouse wheel) / Wi-Fi / Quiet Mode, **real Battery glyph + %**, vertical divider & Clock |
| **Floating Glass Dock &amp; Custom Squircle Icons** | Custom glossy **Settings** (anodized gear), **Search** (sapphire lens), and **Quick Panel** (twin toggle switches) squircle icons alongside native Windows icons, grounded icon shadows, UWP &amp; Win11 Terminal deduplication (`ApplicationFrameHost.exe`, `WindowsTerminal.exe`), live running windows, magnification lift with uniform tooltip clearance, and speech-bubble tooltips |
| **4 Redesigned Desktop Widgets** | Independently draggable &amp; magnetically snapping **Clock** (frosted date pill), **System Status** (**3-ring radial gauges** with inner contrast discs for CPU, RAM with GB readout, and Battery/Uptime), **Calendar** (`THU 31` badge + luminous today pill), and **Weather** (solar halo, left-aligned humidity &amp; wind detail via `wttr.in`, dynamic `Live` dot, honest offline fallback) |
| **Quick Panel v5.1 (Control Center)** | Smooth liquid-spring open/close, **6 drop-glass tiles** with smoked Dark Mode contrast &amp; glossy icon orbs, **Now Playing** card with glowing scrubber bar &amp; exact shared media button hit-testing, **recessed Brightness &amp; Sound capsule sliders** (zero text collision), and icon action pills (`Settings`, `Task Mgr`, ruby glass `Quit`) |
| **Quick Search (`Alt+Space`)** | Frosted sapphire **glass math card** (`15% of 80 = 12`) with `Copy` keycap, blinking DirectWrite caret, `All` / `Apps` / `Actions` filter pills (`Tab`), dynamic result count pill, category pill badges, real `.exe` icons, and crisp mini keycap footer (`↑↓`, `Enter`, `Tab`, `Esc`) |
| **Cached Direct2D Rendering &amp; Safety** | Cached `ID2D1SolidColorBrush` per surface eliminates per-frame COM brush churn; `--watchdog <pid>` restores `Shell_TrayWnd`; `IsZoomed` + `DWMWA_EXTENDED_FRAME_BOUNDS` keeps maximized apps visible; real WIC PNG output for `--preview-shot *.png` |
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
- `build\BLAST UI.exe` (`374,272` B, MIT Liquid Glass Desktop Shell v5.1.0)
- `build\BLAST-UI-Setup.exe` (`2,408,989` B, Inno Setup 6 per-user installer)

Run automated checks:
```bat
"build\BLAST UI.exe" --self-test
"build\BLAST UI.exe" --preview-shot preview.png
```

## Verified Checksum (`v5.1.0`)

- **`BLAST-UI-Setup.exe`** (`2,408,989` B): `912dba1cd49fe0c38f5162be70d83d5c49a0141c1e50e7dc53e4d37d854f710a`
- Checksums for all release assets (`BLAST-UI-Setup.exe`, `BLAST-UI-Portable-v5.1.0.zip`, and `BLAST-UI-by-Udaykiran-Jammula-v5.1.0-MIT-Package.zip`) are published in `SHA256SUMS.txt` on the [v5.1.0 GitHub Release](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/tag/v5.1.0).

## Licensing & Attribution

- **100% MIT License** (see [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md)).
- All C++ shell code (`src/shell_core.hpp`, `src/glass_renderer.hpp`, `src/main.cpp`), icon assets, build scripts, installer, and website polish are original work by **Udaykiran Jammula** (Copyright © 2026).
- Uses the MIT-licensed liquid-glass shader (`shader/glass.hlsl`) and WebGL 2 demo basis from **[BubuOS](https://github.com/Hellomyfriend19/BubuOS)** (Copyright © 2026 hellomyfriend19).
- Zero closed-source upstream binaries, videos, or screenshots are patched, extracted, or redistributed.
