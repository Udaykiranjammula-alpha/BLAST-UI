# Changelog — BLAST UI by Udaykiran Jammula

## 2.0.0 — 2026-12-30

### Added
- **Direct3D 11 Liquid Glass Studio (`src/main.cpp` → `BLAST UI.exe`, 161,792 B)**
  - GPU-accelerated animated backdrop pixel shader (`Caustics`, `Color Bars`, `Editorial Grid`, key `B`)
  - Multi-element real-time liquid-glass rendering: draggable **Glass Slab**, **Dock Pill**, and draggable **Speech Bubble**
  - Toggleable native Win32 **Controls Drawer** (`Tab`) with live trackbar sliders for all 6 shader parameters, preset buttons, live FPS counter, and real DXGI GPU adapter name readout
  - Smooth exponential morphing when switching presets (`1`–`4`)
  - Safe live `glass.hlsl` hot-reload (`R` or auto-detect on save) keeping the previous working shader on syntax error
  - Copy Preset JSON (`Ctrl+C`), borderless fullscreen (`F11`), Windows 11 dark title bar & rounded corners (DWM), Per-Monitor DPI v2
  - Upgraded `--self-test` verifying all 4 presets and 3 GPU backdrops
- **Website v2.0 (`https://blast-ui.vercel.app`)**
  - Backdrop switcher (`Caustics` / `Color Bars` / `Grid`) matching the native app 1:1
  - Live FPS readout pill inside the interactive WebGL 2 playground
  - Capped offscreen ambient backdrop resolution for silky 60 FPS on mobile/integrated GPUs
  - Quick stats strip, complete Shortcuts & Controls table, PowerShell `Get-FileHash` copy button, verified build metrics, scroll-reveal animations, active nav highlight, and FAQ accordion

### Fixed
- Fixed HLSL reserved keyword (`line` → `gridLine`) in the native backdrop shader caught by `--self-test`
- Added `NOMINMAX` guard for MSVC Windows header macro compatibility

## 1.8.0 — 2026-12-30

### Added
- Original MIT-licensed native Windows Direct3D 11 Glass Shader Host (`src/main.cpp` → `build/BLAST UI.exe`)
  - Drag the glass slab directly with the mouse, press glow feedback, and Per-Monitor DPI Awareness v2
  - Presets `1`–`4` (`Slab`, `Water drop`, `Frosted`, `Prism`) and right-click context menu
  - Live hot-reload of `glass.hlsl` placed next to `BLAST UI.exe`
  - About dialog (`F1`) with full attribution and `--self-test` automated GPU/WARP verification flag
- Original multi-resolution liquid-glass icon (`assets/blast-ui.ico`: `16`–`256` px at 32-bpp, plus `docs/blast-ui-icon.png`)
- Windows `VERSIONINFO` + icon resource script (`resources/BLAST-UI.rc` → `build/BLAST-UI.res`)
- Inno Setup 6 installer (`installer/BLAST-UI.iss` → `build/BLAST-UI-Setup.exe`) with Desktop & Start Menu shortcuts and clean uninstall
- One-command full build script (`BLAST-UI-BUILD.bat`) compiling DXBC shaders, Windows resources, native EXE, and Inno Setup 6 installer
- GitHub Actions CI workflow (`.github/workflows/build.yml`) and Vercel deployment configuration (`vercel.json`)
- Verified standalone downloads on the web showcase (`BLAST-UI-Setup.exe`, `BLAST-UI-v1.8.0-MIT-Package.zip`, `version.txt`)

### Changed
- Rebranded all MIT-licensed upstream BubuOS files (`shader/glass.hlsl`, `docs/glass.js`, `docs/index.html`, `examples/web.html`, `tools/build_web.py`) to **BLAST UI by Udaykiran Jammula**, preserving original `LICENSE` (`Copyright (c) 2026 hellomyfriend19`)
- Upgraded `docs/index.html` with live animated caustic backdrop behind the WebGL 2 glass letters, floating translucent nav bar, smooth native scrolling, Preset JSON copy button, SHA-256 copy button, and accurate scope/licensing documentation
- Fixed missing upstream `Flow` uniform block (`binding 1`) and `gSdf` texture (`unit 1`) bindings in `examples/web.html` so the minimal WebGL 2 example renders and cycles all 4 glass modes cleanly
