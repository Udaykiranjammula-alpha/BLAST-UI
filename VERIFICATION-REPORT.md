# Verification Report — BLAST UI by Udaykiran Jammula (v6.0.0)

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
- **Original MIT code in BLAST UI v6.0.0:** `src/shell_core.hpp`, `src/glass_renderer.hpp`, `src/main.cpp` (compiled into `build\BLAST UI.exe`), `assets/blast-ui.ico`, `resources/BLAST-UI.rc`, `installer/BLAST-UI.iss` (compiled into `build\BLAST-UI-Setup.exe`), `BLAST-UI-BUILD.bat`.
- **Closed-source upstream items NOT modified, extracted, or redistributed:** `BubuOS-Setup.exe`, `BackgroundVideo.mp4`, upstream `docs/` images/screenshots.

## 3. Build & Runtime Verification Results (`v6.0.0`)

| Check | Result | Details |
|---|---|---|
| `BLAST-UI-BUILD.bat` (full pipeline) | **PASS** | Exit `0` (17s); zero C++ warnings; built `glass_vs.cso`, `glass_ps.cso`, `BLAST-UI.res`, `BLAST UI.exe`, and `BLAST-UI-Setup.exe` |
| `build/glass_vs.cso` (`vs_5_0`, `VSMain`) | **PASS** | `668` B; SHA-256 `bfd233b621cb42b381ab975441e327ae6f65250e4a0f84d84635d66f40567091` |
| `build/glass_ps.cso` (`ps_5_0`, `PSMain`) | **PASS** | `99,056` B; SHA-256 `38e103ddc73505845e1e3a720086f5193e74acf4d04254ca3ff17cfe6b62eb70` (2 harmless upstream `X4000` warnings) |
| `build/BLAST-UI.res` | **PASS** | `85,560` B; SHA-256 `48262671d33037a49a4a598cd5103a700848f8718bc89f616870e6f3297f24ee`; `RT_ICON` (7 layers `16`–`256` px), `RT_VERSION` (`6.0.0.0`) |
| `build/BLAST UI.exe` | **PASS** | `438,272` B; SHA-256 `ea7225a04dffc01c8a6aeaded8477e61a908a9449d19b9b572557cc5c2b550a7` |
| `build/BLAST UI.exe --self-test` | **PASS** | Exit `0`; verified math, calendar, springs, snapping, search filtering, weather parser, UWP/Terminal dedup, gauge clamping, **zero widget clipping (incl. 6-row August 2026 calendar) at 100%/125%/150% DPI**, Start Menu dedup, relevance ranking, `DeletePrevWord`, `PointInRoundRect`, INI round-trip, and D3D11/D2D offscreen composite render; `INI_AFTER_SELFTEST=False` |
| `--preview-shot` / `--preview-shot-light` / `--preview-shot-dpi150` | **PASS** | Exit `0` for all 3; exported real WIC PNGs (`blast-ui-shell-preview.png` `939,066` B, `blast-ui-shell-preview-light.png` `946,557` B, `build/v60-dpi150.png` `1,919,733` B); visually inspected all 3 confirming exact live geometry parity, zero clipping/overlap, and proportional 150% DPI scaling; `INI_AFTER_PREVIEWS=False` |
| Live desktop runtime smoke test | **PASS** | Launched `build\BLAST UI.exe`, confirmed alive after 3s with 2 processes (shell + `--watchdog`), closed gracefully via `CloseMainWindow()` (`CLOSE_MAIN_RESULT=True`, `USED_KILL=False`, `LEFTOVER_COUNT=0`), verified `%APPDATA%\BLAST UI\settings.ini` saved distinct non-overlapping 125%-DPI widget positions (`y=50, 208, 380, 620`) |
| `build/BLAST-UI-Setup.exe` | **PASS** | `2,431,993` B; SHA-256 `dd2a7a9019a622db0768fd125c43e5ba975971b7e2f7d56895c0c2e93e0b166e` |
| Silent install → self-test → silent uninstall | **PASS** | Install exit `0`; `ProductVersion=6.0.0`, `FileVersion=6.0.0.0`, `CompanyName=Udaykiran Jammula`; installed `BLAST UI.exe --self-test` exit `0`; uninstall exit `0`, target directory removed (`DIR_EXISTS_AFTER_UNINSTALL=False`) |
| Release ZIPs & `SHA256SUMS.txt` | **PASS** | `BLAST-UI-Portable-v6.0.0.zip` (`272,017` B, `65754db7...c4f5`), `BLAST-UI-by-Udaykiran-Jammula-v6.0.0-MIT-Package.zip` (`4,559,171` B, `75ad24fe...d4cb`) |
| Website JS syntax checks | **PASS** | `node --check docs/glass.js` exit `0`; `node --check` on extracted inline `<script>` from `docs/index.html` exit `0` |

## 4. Known Untested / Environment-Dependent Items

- **Physical DDC/CI brightness slider**: compile/init path verified; actual hardware brightness requires an external DDC/CI-capable monitor (`dxva2.lib`).
- **Live Weather HTTPS fetch (`wttr.in`)**: parser verified via `--self-test`; live network responses and captive-portal/proxy behavior were not driven manually.
- **Interactive GUI mouse/keyboard gestures** (WM_NCHITTEST click-through to underlying apps, dragging widgets with snapping, Quick Search `Ctrl+A`/`C`/`V`/`Backspace`, Dock right-click menu actions, System Tray menu clicks, toast banner animation timing, live `glass.hlsl` hot-reload, and live `WM_DPICHANGED` monitor moves) were verified via compile, unit self-tests, and launch/close smoke test — not automated UI driving.
- **Live browser audit of `docs/index.html`** (Dark/Light preview switcher rendering and WebGL 2 FPS readout behavior) is pending parent's Vercel redeployment + browser verification.
