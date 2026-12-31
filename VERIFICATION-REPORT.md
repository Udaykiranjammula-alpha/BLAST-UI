# Verification Report — BLAST UI by Udaykiran Jammula (v5.1.0)

**Date:** 2026-12-31  
**Target Identity:** `BLAST UI` / `Udaykiran Jammula` / `BLAST UI by Udaykiran Jammula`  
**Upstream Repository:** `https://github.com/Hellomyfriend19/BubuOS` (`main`, commit `3fd858d5a5d1ab0b87217a80344f5d6ed0316f98`, tag `1.8.0`)

## 1. Installed Build & Shader Tools

| Tool | Version / Source | Status |
|---|---|---|
| Visual Studio Build Tools (`cl.exe`) | `14.44.35207` | **Installed & Verified** |
| Windows 10 SDK (`fxc.exe`, `rc.exe`) | `10.0.26100.0` | **Installed & Verified** |
| Inno Setup 6 (`ISCC.exe`) | `6.7.3` (`%LOCALAPPDATA%\Programs\Inno Setup 6\ISCC.exe`) | **Installed & Verified** |
| `glslangValidator.exe` | `16.7.0` (`%LOCALAPPDATA%\BLAST-UI-Tools\bin`) | **Installed & Verified** |
| `spirv-cross.exe` | Built from `KhronosGroup/SPIRV-Cross` (`%LOCALAPPDATA%\BLAST-UI-Tools\bin`) | **Installed & Verified** |

## 2. Licensing & Scope Boundary

- **MIT-licensed upstream files (rebranded):** `shader/glass.hlsl`, `docs/glass.js`, `docs/index.html`, `examples/web.html`, `tools/build_web.py`. Original `LICENSE` (`Copyright (c) 2026 hellomyfriend19`) preserved verbatim.
- **Original MIT code in BLAST UI v5.1.0:** `src/shell_core.hpp`, `src/glass_renderer.hpp`, `src/main.cpp` (compiled into `build\BLAST UI.exe`), `assets/blast-ui.ico`, `resources/BLAST-UI.rc`, `installer/BLAST-UI.iss` (compiled into `build\BLAST-UI-Setup.exe`), `BLAST-UI-BUILD.bat`.
- **Closed-source upstream items NOT modified, extracted, or redistributed:** `BubuOS-Setup.exe`, `BackgroundVideo.mp4`, upstream `docs/` images/screenshots.
- **Important distinction:** `BLAST UI.exe` v5.1.0 is an original MIT-licensed native Windows Liquid Glass desktop shell built 100% from scratch in C++ / Direct3D 11 / Direct2D / DirectWrite / DirectComposition / DXGI Desktop Duplication.

## 3. Build & Runtime Verification Results (`v5.1.0`)

| Check | Result | Details |
|---|---|---|
| `BLAST-UI-BUILD.bat` (full pipeline) | **PASS** | Exit `0` (13s); zero C++ warnings; built `glass_vs.cso`, `glass_ps.cso`, `BLAST-UI.res`, `BLAST UI.exe`, and `BLAST-UI-Setup.exe` |
| `build/glass_vs.cso` (`vs_5_0`, `VSMain`) | **PASS** | `668` B; SHA-256 `bfd233b621cb42b381ab975441e327ae6f65250e4a0f84d84635d66f40567091` |
| `build/glass_ps.cso` (`ps_5_0`, `PSMain`) | **PASS** | `99,056` B; SHA-256 `38e103ddc73505845e1e3a720086f5193e74acf4d04254ca3ff17cfe6b62eb70` (2 harmless upstream `X4000` warnings) |
| `build/BLAST-UI.res` | **PASS** | `85,560` B; SHA-256 `ce771196f459445b01a88e0b28e69621dc0413893cd92627ed9adeb8ba4d27a3`; `RT_ICON` (7 layers `16`–`256` px), `RT_VERSION` (`5.1.0.0`) |
| `build/BLAST UI.exe` | **PASS** | `374,272` B; SHA-256 `41aa680716991804d4cd044be3073e4076e0dd8f010d0471b58f6e4fa337481a` |
| `build/BLAST UI.exe --self-test` | **PASS** | Exit `0` (math evaluator, leap-year calendar, spring convergence, widget magnetic snapping, search filtering, weather payload parser, UWP & `WindowsTerminal.exe` deduplication, gauge clamping, and D3D11/D2D offscreen composite render) |
| `build/BLAST UI.exe --preview-shot` / `--preview-shot-light` (native WIC PNG) | **PASS** | Exit `0`; generated real PNG files (`v51-dark.png` `914,292` B, `v51-light.png` `922,599` B); visually inspected both Dark & Light `1280×720` renders confirming smoked obsidian Dark Mode tiles/cards, outer micro-bezels, gauge inner discs, left-aligned Weather detail, `Math + 3` pill, glowing Now Playing scrubber bar, uniform tooltip lift, and dock corner padding |
| Live desktop runtime smoke test | **PASS** | Launched `build\BLAST UI.exe`, confirmed alive after 3s with 2 processes (shell + `--watchdog`), closed cleanly via `CloseMainWindow()`, confirmed `LEFTOVER_COUNT=0` |
| `build/BLAST-UI-Setup.exe` | **PASS** | `2,408,989` B; SHA-256 `912dba1cd49fe0c38f5162be70d83d5c49a0141c1e50e7dc53e4d37d854f710a` |
| Silent install → self-test → silent uninstall | **PASS** | Install exit `0`; `ProductVersion=5.1.0`, `FileVersion=5.1.0.0`, `CompanyName=Udaykiran Jammula`; installed `BLAST UI.exe --self-test` exit `0`; uninstall exit `0`, target directory cleanly removed (`DIR_EXISTS_AFTER_UNINSTALL=False`) |
| Preserved `docs/glass.js` (`Flow` UBO) | **PASS** | `BLAST-UI-BUILD.bat` preserved the Flow-enabled WebGL 2 `docs/glass.js` |

## 4. Known Untested / Environment-Dependent Items

- **Physical DDC/CI brightness slider**: compile/init path verified; actual hardware brightness depends on an external DDC/CI-capable monitor (`dxva2.lib`). Falls back gracefully with `"Display"` label when unsupported.
- **Live Weather HTTPS fetch (`wttr.in`)**: parser verified on 4-field, 2-field, and malformed payloads via `--self-test`; live HTTPS call against `wttr.in` and captive-portal/proxy behavior were not exercised manually.
- **Interactive GUI mouse/keyboard gestures** (dragging widgets with snapping, opening menu bar dropdowns, clicking running dock windows, dragging sliders, pressing `Alt+Space` + `Tab`) and **125%/150% DPI live desktop rendering** were not driven via automated GUI tests.
