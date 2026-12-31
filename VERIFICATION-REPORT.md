# Verification Report — BLAST UI by Udaykiran Jammula (v4.0.0)

**Date:** 2026-12-31  
**Target Identity:** `BLAST UI` / `Udaykiran Jammula` / `BLAST UI by Udaykiran Jammula`  
**Upstream Repository:** `https://github.com/Hellomyfriend19/BubuOS` (`main`, commit `3fd858d5a5d1ab0b87217a80344f5d6ed0316f98`, tag `1.8.0`)

## 1. Installed Build & Shader Tools

| Tool | Version / Source | Status |
|---|---|---|
| Visual Studio Build Tools (`cl.exe`) | `14.44.35207` (`F:\app\ZOR-LENS\.tools\vsbuildtools`) | **Installed & Verified** |
| Windows 10 SDK (`fxc.exe`, `rc.exe`) | `10.0.26100.0` | **Installed & Verified** |
| Inno Setup 6 (`ISCC.exe`) | `6.7.3` (`%LOCALAPPDATA%\Programs\Inno Setup 6\ISCC.exe`) | **Installed & Verified** |
| `glslangValidator.exe` | `16.7.0` (`%LOCALAPPDATA%\BLAST-UI-Tools\bin`) | **Installed & Verified** |
| `spirv-cross.exe` | Built from `KhronosGroup/SPIRV-Cross` (`%LOCALAPPDATA%\BLAST-UI-Tools\bin`) | **Installed & Verified** |

## 2. Licensing & Scope Boundary

- **MIT-licensed upstream files (rebranded):** `shader/glass.hlsl`, `docs/glass.js`, `docs/index.html`, `examples/web.html`, `tools/build_web.py`. Original `LICENSE` (`Copyright (c) 2026 hellomyfriend19`) preserved verbatim.
- **Original MIT code in BLAST UI v4.0.0:** `src/shell_core.hpp`, `src/glass_renderer.hpp`, `src/main.cpp` (compiled into `build\BLAST UI.exe`), `assets/blast-ui.ico`, `resources/BLAST-UI.rc`, `installer/BLAST-UI.iss` (compiled into `build\BLAST-UI-Setup.exe`), `BLAST-UI-BUILD.bat`.
- **Closed-source upstream items NOT modified, extracted, or redistributed:** `BubuOS-Setup.exe`, `BackgroundVideo.mp4`, upstream `docs/` images/screenshots.
- **Important distinction:** `BLAST UI.exe` v4.0.0 is an original MIT-licensed native Windows Liquid Glass desktop shell built 100% from scratch in C++ / Direct3D 11 / Direct2D / DirectWrite / DirectComposition / DXGI Desktop Duplication.

## 3. Build & Runtime Verification Results (`v4.0.0`)

| Check | Result | Details |
|---|---|---|
| `BLAST-UI-BUILD.bat` (full pipeline) | **PASS** | Exit `0`; zero C++ warnings; built `glass_vs.cso`, `glass_ps.cso`, `BLAST-UI.res`, `BLAST UI.exe`, and `BLAST-UI-Setup.exe` |
| `build/glass_vs.cso` (`vs_5_0`, `VSMain`) | **PASS** | `668` B; SHA-256 `bfd233b621cb42b381ab975441e327ae6f65250e4a0f84d84635d66f40567091` |
| `build/glass_ps.cso` (`ps_5_0`, `PSMain`) | **PASS** | `99,056` B; SHA-256 `38e103ddc73505845e1e3a720086f5193e74acf4d04254ca3ff17cfe6b62eb70` (includes `uB.zw` multi-window sampling fix; 2 harmless upstream `X4000` warnings) |
| `build/BLAST-UI.res` | **PASS** | `85,560` B; SHA-256 `ac299046b4360c4e7e7f00b609850cb173518e2a084fac80aadc1d3909246f8c`; `RT_ICON` (7 layers `16`–`256` px), `RT_VERSION` (`4.0.0.0`) |
| `build/BLAST UI.exe` | **PASS** | `334,848` B; SHA-256 `7c8b530ef43d44dac4c44e4a3da7c2ffd80aa3528a0ce9cf03c16cf9e33f0e6d` |
| `build/BLAST UI.exe --self-test` | **PASS** | Exit `0` (verified math evaluator + edge cases, leap-year calendar math, spring convergence, widget magnetic snapping, search filtering, D3D11/D2D offscreen composite render) |
| `build/BLAST UI.exe --preview-shot` | **PASS** | Exit `0`; rendered `1280×720` PNG (`docs/blast-ui-shell-preview.png`), visually inspected twice (caught & fixed Quick Panel bottom padding, empty math suggestion list, and glass text contrast) |
| Live runtime smoke test | **PASS** | Caught & fixed real bug where `IsFullscreenAppActive()` hid the shell on normal maximized Electron/Chrome windows; verified Menu Bar, Dock, Clock, Status, Calendar, and Weather all launch `[VIS]` and stay alive cleanly |
| `build/BLAST-UI-Setup.exe` | **PASS** | `2,394,421` B; SHA-256 `636ecb728066fdcf54ccc7e475ec075e0423ae439f979ff472b05572057d3e7d` |
| Silent install → self-test → silent uninstall | **PASS** | Install exit `0`; installed `BLAST UI.exe --self-test` exit `0`; uninstall exit `0` and cleanly removed target directory (`Dir exists after uninstall: False`) |
| Preserved `docs/glass.js` (`Flow` UBO) | **PASS** | `BLAST-UI-BUILD.bat` preserved the Flow-enabled WebGL 2 `docs/glass.js` |

## 4. Known Untested / Environment-Dependent Items

- **Physical DDC/CI brightness slider**: tested compile/init path; actual hardware brightness change depends on an external monitor exposing DDC/CI (`dxva2.lib`). Falls back gracefully with `"Display"` label when unsupported.
- **Live Weather HTTPS fetch (`wttr.in`)**: async WinHTTP worker compiles cleanly with honest `"Offline"` fallback; interactive click-to-refresh UI & live API response under captive portals/proxies were not manually exercised.
- **Interactive UI mouse/keyboard gestures** (dragging widgets with snapping, opening dropdowns, clicking running dock windows, dragging Quick Panel sliders, pressing `Alt+Space` + `Tab`): implemented and geometrically matched to rendered pixels, not driven via automated GUI click tests.
