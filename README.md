<div align="center">

<img src="docs/blast-ui-icon.svg" alt="BLAST UI icon" width="88">

# BLAST UI by Udaykiran Jammula

**A native Windows 10 &amp; 11 Liquid Glass desktop shell, built 100% from scratch in MIT C++ / Direct3D 11 / Direct2D / DirectComposition.**

[![Release v7.0.0](https://img.shields.io/badge/release-v7.0.0-0a6cf5?style=flat-square)](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/tag/v7.0.0)
[![License: MIT](https://img.shields.io/badge/license-MIT-22c55e?style=flat-square)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011-0f3a5c?style=flat-square)](https://blast-ui.vercel.app)

### [⬇ Download Installer (2.35 MB)](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/download/v7.0.0/BLAST-UI-Setup.exe) &nbsp;·&nbsp; [Portable ZIP](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/download/v7.0.0/BLAST-UI-Portable-v7.0.0.zip) &nbsp;·&nbsp; [Live Website &amp; Playground](https://blast-ui.vercel.app)

<br>

<img src="docs/blast-ui-settings-preview.png" alt="BLAST UI v7.0 native tabbed Liquid Glass Settings window (Optics, Dock & Shell, Clock & Widgets) with live refraction/blur/tint/edge sliders, Hot-Reload glass.hlsl, live GPU/DXGI/Shader/hotkey footer, Check for Updates, and interactive Menu Bar Calendar Popover" width="100%">

<sub>Real output rendered directly by <code>BLAST UI.exe --preview-shot-settings</code> (native WIC PNG) using Direct3D 11, Direct2D, DirectWrite, and <code>shader/glass.hlsl</code>. Shell previews: <a href="docs/blast-ui-shell-preview.png">Dark Mode</a> &middot; <a href="docs/blast-ui-shell-preview-light.png">Light Mode</a> (also switchable interactively on the <a href="https://blast-ui.vercel.app">live website</a>).</sub>

</div>

<br>

## What BLAST UI v7.0.0 Includes

| Component | Details |
|---|---|
| **Native Settings Window (`BLAST UI Settings`)** | Dedicated 3-tab Liquid-Glass Settings window (`Optics`, `Dock &amp; Shell`, `Clock &amp; Widgets`) with draggable header, close button, click-through air, and live info footer (GPU, Capture Mode, Shader, `v7.0.0`, active hotkey, async **Check for Updates** via WinHTTP `version.txt`). Reachable from Menu Bar (`BLAST UI → Preferences…`), Quick Panel gear button, Quick Search (`Preferences`), Dock right-click, and System Tray |
| **Live Custom Optics Sliders** | Preset chips (`Clear`, `Liquid`, `Frosted`, `Prism`) plus real-time **Refraction**, **Blur**, **Tint Opacity**, and **Edge Strength** sliders applied across Menu Bar, Dock, Tooltip, Widgets, Quick Panel, Quick Search, Calendar Popover, Settings, and Toast — zero hardcoded presets overriding slider values |
| **Menu Bar Clock → Calendar Popover** | Click the live Menu Bar clock for a frosted Liquid-Glass Calendar Popover with `‹` / `›` month navigation, `Today` jump button, accurate leap-year 6-row month grid, live clock with seconds, and system uptime summary |
| **Dock Auto-Hide &amp; Sizing** | `Small` / `Medium` / `Large` dock scale plus smooth spring Auto-Hide (slides down when idle, springs back when cursor touches bottom edge) and Dock right-click window context menu (`Open New` / `Focus` / `Restore` / `Minimize` / `Close` / `Settings`) |
| **Clock, Weather &amp; Startup Controls** | `12h`/`24h` clock, `Show Seconds`, `°C`/`°F` conversion, editable URL-encoded Weather city (blank = Auto) + `Refresh Weather`, per-widget visibility toggles, `Reset Widget Positions`, and per-user Windows Startup (`HKCU\...\Run\BLAST UI`, zero admin rights, cleanly removed when disabled) |
| **Global Hotkey Fallback** | Detects if `Alt+Space` is claimed by another app and gracefully falls back to `Ctrl+Alt+Space`, displaying the active binding in Shortcuts, menus, Settings footer, and a glass toast |
| **Faster Click-Through &amp; `0.13%` Idle CPU** | Adaptive approach-zone polling (`12ms` near shell windows/bottom edge, `33ms` active, `80ms` idle) clears `WS_EX_TRANSPARENT` on the Dock pill in `24 ms` empirically while holding idle CPU at `0.13%` (`80.8 MB` RAM) across 10+ surfaces |
| **Full `settings.ini` Persistence &amp; Watchdog** | Atomic UTF-8 round-trip for every v7.0 setting with safe clamping (`%APPDATA%\BLAST UI\settings.ini`), System Tray icon with `TaskbarCreated` recovery, and `--watchdog <pid>` taskbar safety |

## Shortcuts

| Keys / Input | Action |
|---|---|
| `Alt` `Space` | Open / close Quick Search, Live Windows &amp; Calculator (falls back to `Ctrl+Alt+Space` if busy) |
| `Click Clock` | Open interactive Menu Bar Calendar &amp; Date Popover (`‹` / `Today` / `›` &amp; uptime) |
| `BLAST UI → Preferences…` | Open native tabbed **BLAST UI Settings** window (also via Quick Panel gear button, Search &amp; Tray) |
| `Ctrl+A` / `Ctrl+C` / `Ctrl+V` | Select all, copy math/query, or paste inside Quick Search &amp; Weather City input |
| `Ctrl` `Backspace` | Delete previous word in Quick Search &amp; Weather City input |
| `Tab` (in Search) | Cycle filter pills (`All` / `Apps` / `Actions`) |
| `Ctrl` `Alt` `T` | Toggle Windows taskbar visibility (auto-restored on exit/crash) |
| `Ctrl` `Alt` `Shift` `Q` | Quit BLAST UI, save `settings.ini` &amp; restore Windows taskbar |
| Drag any Widget | Move independently with magnetic edge &amp; sibling snapping (persisted!) |
| Right-click Dock Icon | Open New / Focus / Restore / Minimize / Close / Settings menu for live windows |
| System Tray Icon | Quick Panel, Preferences, Search, Widgets, Reset Layout, Glass Styles, Reload &amp; Show Taskbar |
| Scroll Menu Bar Volume | Adjust Windows master volume |

## Build From Source (1 Command)

Requires Windows 10/11, Visual Studio Build Tools (C++), Windows 10/11 SDK, and Inno Setup 6:

```bat
BLAST-UI-BUILD.bat
```

Outputs:
- `build\glass_vs.cso` (`vs_5_0`, `668` B) &amp; `build\glass_ps.cso` (`ps_5_0`, `99,056` B)
- `build\BLAST-UI.res` (7-layer `16`–`256` px 32-bpp icon + `VERSIONINFO` `7.0.0.0`)
- `build\BLAST UI.exe` (`542,208` B, MIT Liquid Glass Desktop Shell v7.0.0)
- `build\BLAST-UI-Setup.exe` (`2,467,346` B, Inno Setup 6 per-user installer)

Run automated checks &amp; previews:
```bat
"build\BLAST UI.exe" --self-test
"build\BLAST UI.exe" --preview-shot docs\blast-ui-shell-preview.png
"build\BLAST UI.exe" --preview-shot-light docs\blast-ui-shell-preview-light.png
"build\BLAST UI.exe" --preview-shot-settings docs\blast-ui-settings-preview.png
"build\BLAST UI.exe" --preview-shot-dpi150 build\v70-dpi150.png
```

## Verified Checksums (`v7.0.0`)

- **`BLAST-UI-Setup.exe`** (`2,467,346` B): `a5962c97614b2746f473bed906ff440cf38df6b02d8e21932731d3b5f30af301`
- **`BLAST-UI-Portable-v7.0.0.zip`** (`318,951` B): `48c4fc34013366e90ccfd55b868505864e45b38e5b21e1ef2a2543fba2ec622a`
- Full checksum list (including `BLAST-UI-by-Udaykiran-Jammula-v7.0.0-MIT-Package.zip`) is published in `SHA256SUMS.txt` on the [v7.0.0 GitHub Release](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/tag/v7.0.0).

## Licensing &amp; Attribution

- **100% MIT License** (see [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md)).
- All C++ shell code (`src/shell_core.hpp`, `src/glass_renderer.hpp`, `src/main.cpp`), icon assets, build scripts, installer, and website polish are original work by **Udaykiran Jammula** (Copyright © 2026).
- Uses the MIT-licensed liquid-glass shader (`shader/glass.hlsl`) and WebGL 2 demo basis from **[BubuOS](https://github.com/Hellomyfriend19/BubuOS)** (Copyright © 2026 hellomyfriend19).
- Zero closed-source upstream binaries, videos, or screenshots are patched, extracted, or redistributed.
