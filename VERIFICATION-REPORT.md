# Verification Report — BLAST UI by Udaykiran Jammula

**Date:** 2026-12-30  
**Target Identity:** `BLAST UI` / `Udaykiran Jammula` / `BLAST UI by Udaykiran Jammula`  
**Upstream Repository:** `https://github.com/Hellomyfriend19/BubuOS` (`main`, commit `3fd858d5a5d1ab0b87217a80344f5d6ed0316f98`, tag `1.8.0`)

## 1. Installed Build & Shader Tools

| Tool | Version / Source | Status |
|---|---|---|
| Visual Studio Build Tools (`cl.exe`) | `14.44.35207` (`F:\app\ZOR-LENS\.tools\vsbuildtools`) | **Installed & Verified** |
| Windows 10 SDK (`fxc.exe`, `rc.exe`) | `10.0.26100.0` | **Installed & Verified** |
| Inno Setup 6 (`ISCC.exe`) | `6.7.3` via `winget` (`JRSoftware.InnoSetup`) | **Installed & Verified** |
| `glslangValidator.exe` | `16.7.0` official Khronos release (`%LOCALAPPDATA%\BLAST-UI-Tools\bin`, User PATH) | **Installed & Verified** |
| `spirv-cross.exe` | Built from official `KhronosGroup/SPIRV-Cross` via MSVC (`%LOCALAPPDATA%\BLAST-UI-Tools\bin`, User PATH) | **Installed & Verified** |

## 2. Licensing & Closed-Source Scope Boundary

- **MIT-licensed upstream files (rebranded):** `shader/glass.hlsl`, `docs/glass.js`, `docs/index.html`, `examples/web.html`, `tools/build_web.py`. Original `LICENSE` (`Copyright (c) 2026 hellomyfriend19`) preserved verbatim.
- **Original MIT code added in BLAST UI:** `src/main.cpp` (compiled into `build\BLAST UI.exe`), `assets/blast-ui.ico`, `resources/BLAST-UI.rc`, `installer/BLAST-UI.iss` (compiled into `build\BLAST-UI-Setup.exe`), `BLAST-UI-BUILD.bat`.
- **Closed-source upstream items NOT modified or redistributed:** `BubuOS-Setup.exe` (7,444,096 B, unsigned Inno Setup 7.1.1, SHA-256 `71FF55A6649E010C0C033E81D1EB15EB39F10548DDA6EA3CFF866029777657D9`), `BackgroundVideo.mp4`, upstream `docs/` screenshots/icon.
- **Important distinction:** `build\BLAST UI.exe` is an **original MIT-licensed native Direct3D 11 Glass Shader Host** running `shader/glass.hlsl` — it is **not** the closed-source BubuOS Windows taskbar-replacement shell (dock, menu bar, Quick Panel, Quick Search, Overview, Folders, taskbar-restore helper).

## 3. Build & Runtime Verification Results

| Check | Result | Details |
|---|---|---|
| `BLAST-UI-BUILD.bat` (full pipeline) | **PASS** | Exit `0`; built `glass_vs.cso`, `glass_ps.cso`, `BLAST-UI.res`, `BLAST UI.exe`, and `BLAST-UI-Setup.exe` |
| `build/glass_vs.cso` (`vs_5_0`, `VSMain`) | **PASS** | 668 B; SHA-256 identical to original upstream shader build |
| `build/glass_ps.cso` (`ps_5_0`, `PSMain`) | **PASS** | 99,024 B; SHA-256 identical to original upstream shader build (2 harmless upstream `X4000` warnings) |
| `build/BLAST-UI.res` | **PASS** | 85,504 B; `RT_ICON` (7), `RT_GROUP_ICON` (1), `RT_VERSION` (1); all UTF-16 `BLAST UI` / `Udaykiran Jammula` / `BLAST UI.exe` strings verified |
| `assets/blast-ui.ico` | **PASS** | 7 layers at 32-bpp: `16×16`, `24×24`, `32×32`, `48×48`, `64×64`, `128×128`, `256×256` |
| `build/BLAST UI.exe` | **PASS** | 161,792 B (v2.0.0); SHA-256 `2591818322DC06A5D3E2C4D418F795D13AE23B1FDED34E20AEA798F81B0062D7`; PE metadata: `ProductName=BLAST UI`, `FileDescription=BLAST UI - Direct3D 11 Liquid Glass Studio`, `CompanyName=Udaykiran Jammula`, `OriginalFilename=BLAST UI.exe`, `ProductVersion=2.0.0` |
| `build/BLAST UI.exe --self-test` | **PASS** | Exit `0` (created D3D11 device, verified all 4 presets, all 3 GPU backdrops, `glass_vs.cso` + `glass_ps.cso`, and output pixel readback) |
| `build/BLAST-UI-Setup.exe` | **PASS** | 2,334,263 B (v2.0.0); SHA-256 `3D408DD092C75C183E36E5383D5C0E1F042F6E0E726810BDF688A5F849C247B6`; Inno Setup 6.7.3; PE metadata: `ProductName=BLAST UI`, `FileDescription=BLAST UI by Udaykiran Jammula Setup`, `CompanyName=Udaykiran Jammula`, `OriginalFilename=BLAST-UI-Setup.exe`, `FileVersion=2.0.0.0`, `ProductVersion=2.0.0` |
| Installer silent install → self-test → silent uninstall | **PASS** | Install exit `0` (installed `BLAST UI.exe`, `glass.hlsl`, `shaders\glass_*.cso`, `LICENSE`, `NOTICE.md`, `unins000.*`); installed `BLAST UI.exe --self-test` exit `0`; uninstall exit `0` and cleanly removed target directory |
| `python tools/build_web.py` (sandbox test) | **PASS** | Exit `0` using installed `glslangValidator.exe` (`16.7.0`) + `spirv-cross.exe`; emitted 160,338 B WebGL 2 GLSL |
| Preserved `docs/glass.js` (`Flow` UBO) | **PASS** | Sandbox check detected that upstream `shader/glass.hlsl` lacks the `Flow` metaball UBO present in prebuilt `docs/glass.js`, so `BLAST-UI-BUILD.bat` preserves `docs/glass.js` by default (pass `--regen-web-shader` to overwrite) |
| Browser check: `docs/index.html` | **PASS** | Centered `"BLAST UI"` glass letters + `"by Udaykiran Jammula"` byline, zero console errors, zero broken assets, `#playground` presets (including **Prism**) and `#install` verified |
| Browser check: `examples/web.html` | **PASS** | Fixed missing upstream `Flow` UBO (`binding 1`) & `gSdf` (`unit 1`); glass lens rendered cleanly and cycled all 4 modes with zero console errors |

## 4. Remaining Honest Limitation

- The upstream **BubuOS Windows taskbar-replacement shell** (dock, menu bar, Quick Panel, Quick Search, Overview, Folders, taskbar-restore helper) remains **closed-source** and is **not** available on GitHub; therefore those specific closed-source desktop shell features could not be rebranded or tested.
