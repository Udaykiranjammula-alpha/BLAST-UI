# Verification Report — BLAST UI by Udaykiran Jammula (v5.0.0)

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
- **Original MIT code in BLAST UI v5.0.0:** `src/shell_core.hpp`, `src/glass_renderer.hpp`, `src/main.cpp` (compiled into `build\BLAST UI.exe`), `assets/blast-ui.ico`, `resources/BLAST-UI.rc`, `installer/BLAST-UI.iss` (compiled into `build\BLAST-UI-Setup.exe`), `BLAST-UI-BUILD.bat`.
- **Closed-source upstream items NOT modified, extracted, or redistributed:** `BubuOS-Setup.exe`, `BackgroundVideo.mp4`, upstream `docs/` images/screenshots.
- **Important distinction:** `BLAST UI.exe` v5.0.0 is an original MIT-licensed native Windows Liquid Glass desktop shell built 100% from scratch in C++ / Direct3D 11 / Direct2D / DirectWrite / DirectComposition / DXGI Desktop Duplication.

## 3. Build & Runtime Verification Results (`v5.0.0`)

| Check | Result | Details |
|---|---|---|
| `BLAST-UI-BUILD.bat` (full pipeline) | **PASS** | Exit `0`; zero C++ warnings; built `glass_vs.cso`, `glass_ps.cso`, `BLAST-UI.res`, `BLAST UI.exe`, and `BLAST-UI-Setup.exe` |
| `build/glass_vs.cso` (`vs_5_0`, `VSMain`) | **PASS** | `668` B; SHA-256 `bfd233b621cb42b381ab975441e327ae6f65250e4a0f84d84635d66f40567091` |
| `build/glass_ps.cso` (`ps_5_0`, `PSMain`) | **PASS** | `99,056` B; SHA-256 `38e103ddc73505845e1e3a720086f5193e74acf4d04254ca3ff17cfe6b62eb70` (2 harmless upstream `X4000` warnings) |
| `build/BLAST-UI.res` | **PASS** | `85,560` B; SHA-256 `ca55a7a9d88c58849d1b26c6fd1534c7a006b1f2495bc7512b0dad949c4ffbc5`; `RT_ICON` (7 layers `16`–`256` px), `RT_VERSION` (`5.0.0.0`) |
| `build/BLAST UI.exe` | **PASS** | `370,688` B; SHA-256 `6950892d3c0b4e07005a613bc3150a5b9f5294ce36ee89d5c0fe4fc697597143` |
| `build/BLAST UI.exe --self-test` | **PASS** | Exit `0` (verified math evaluator, leap-year calendar, spring convergence, widget magnetic snapping, search filtering, weather payload parsing, UWP deduplication, gauge clamping, and D3D11/D2D offscreen render) |
| `build/BLAST UI.exe --preview-shot` / `--preview-shot-light` | **PASS** | Exit `0`; visually inspected BOTH Dark Mode (`docs/blast-ui-shell-preview.png`) and Light Mode `1280×720` renders; verified contrast fix for Dark Mode inactive tiles, custom squircle dock icons, 3-ring radial gauges, redesigned sliders, frosted math card, and `Copy`/`Enter` keycaps |
| `build/BLAST-UI-Setup.exe` | **PASS** | `2,407,764` B; SHA-256 `86bb36fa7cf4bd17fe0e097102669e5faec06a794b769f83d0a22d74a247e3fb` |
| Silent install → self-test → silent uninstall | **PASS** | Install exit `0`; installed `BLAST UI.exe --self-test` exit `0`; `FileVersion=5.0.0.0`, `ProductVersion=5.0.0`, `CompanyName=Udaykiran Jammula`; uninstall exit `0`, directory cleanly removed (`dir still exists: False`) |
| Preserved `docs/glass.js` (`Flow` UBO) | **PASS** | `BLAST-UI-BUILD.bat` preserved the Flow-enabled WebGL 2 `docs/glass.js` |

## 4. Known Untested / Environment-Dependent Items

- **Physical DDC/CI brightness slider**: compile/init path verified; actual hardware brightness depends on an external DDC/CI-capable monitor (`dxva2.lib`). Falls back gracefully with `"Display"` label when unsupported.
- **Live Weather HTTPS fetch (`wttr.in`)**: parser verified on 4-field, 2-field, and malformed payloads via `--self-test`; live HTTPS call against `wttr.in` and captive-portal/proxy behavior were not exercised manually.
- **Interactive GUI mouse/keyboard gestures** (dragging widgets with snapping, opening menu bar dropdowns, clicking running dock windows, dragging sliders, pressing `Alt+Space` + `Tab`) and **125%/150% DPI live desktop rendering** were not driven via automated GUI tests.
- **Live desktop runtime smoke test** was not re-run after v5.0.0 visual changes (`--self-test` + `--preview-shot` + `--preview-shot-light` + silent install/uninstall were run).
