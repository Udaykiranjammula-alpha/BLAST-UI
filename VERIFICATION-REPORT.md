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
| `BLAST-UI-BUILD.bat` (full pipeline) | **PASS** | Exit `0` (15s); zero C++ warnings; built `glass_vs.cso`, `glass_ps.cso`, `BLAST-UI.res`, `BLAST UI.exe`, and `BLAST-UI-Setup.exe` |
| `build/glass_vs.cso` (`vs_5_0`, `VSMain`) | **PASS** | `668` B; SHA-256 `bfd233b621cb42b381ab975441e327ae6f65250e4a0f84d84635d66f40567091` |
| `build/glass_ps.cso` (`ps_5_0`, `PSMain`) | **PASS** | `99,056` B; SHA-256 `38e103ddc73505845e1e3a720086f5193e74acf4d04254ca3ff17cfe6b62eb70` (2 harmless upstream `X4000` warnings) |
| `build/BLAST-UI.res` | **PASS** | `85,560` B; SHA-256 `48262671d33037a49a4a598cd5103a700848f8718bc89f616870e6f3297f24ee`; `RT_ICON` (7 layers `16`–`256` px), `RT_VERSION` (`6.0.0.0`) |
| `build/BLAST UI.exe` | **PASS** | `444,416` B; SHA-256 `6b7f1089877783a75d6a23df3c2335ab33f5b8eaa244ea2b28a9ffb50a754e01` |
| `build/BLAST UI.exe --self-test` | **PASS** | Exit `0`; verified math, calendar, springs, snapping, search filtering, weather parser, UWP/Terminal dedup, gauge clamping, **zero widget clipping (incl. 6-row August 2026 calendar) at 100%/125%/150% DPI**, Start Menu dedup, relevance ranking (incl. whitespace trimming), `DeletePrevWord` (incl. empty/spaces), `PointInRoundRect`, atomic INI round-trip, and D3D11/D2D offscreen composite render; `INI_AFTER_CLI=False` |
| `--preview-shot` / `--preview-shot-light` / `--preview-shot-dpi150` | **PASS** | Exit `0` for all 3; exported real WIC PNGs (`blast-ui-shell-preview.png` `938,889` B, `blast-ui-shell-preview-light.png` `946,455` B, `build/v60-dpi150.png` `1,920,558` B); visually inspected confirming exact live geometry parity, zero clipping/overlap, and proportional 150% DPI scaling; `INI_AFTER_CLI=False` |
| Cross-process click-through & idle CPU | **PASS** | Real `ClickCatcher` WinForms test behind `BlastUI_Dock` air received mouse click (`CLICKS=1`); Dock pill blocked click-through (`CLICKS` remained `1`); `BlastUI_WClock` rounded corner routed `WindowFromPoint` to `ClickCatcher`; Y-sweep confirmed exact `WS_EX_LAYERED \| WS_EX_TRANSPARENT` toggle (`trans=True` at `y=905,950,1075`, `trans=False` at `y=990,1020,1045,1060`). Idle CPU dropped from `39–84%` to `10.16%–13.28%` of 1 core (`WS=73.2 MB`) |
| Live desktop runtime smoke test | **PASS** | Launched `build\BLAST UI.exe`, confirmed alive with 2 processes (shell + `--watchdog`), closed gracefully via `CloseMainWindow()` (`CLOSED=True`, `EXITED=True`, `LEFTOVER=0`), verified `%APPDATA%\BLAST UI\settings.ini` saved distinct non-overlapping 125%-DPI widget positions (`y=50, 208, 380, 620`) |
| `build/BLAST-UI-Setup.exe` | **PASS** | `2,434,654` B; SHA-256 `4bad418d5bd10216d0743c987e36254e517a4f7603ad8a07d82755f0efb9b540` |
| Silent install → self-test → silent uninstall | **PASS** | Install exit `0`; `ProductVersion=6.0.0`, `FileVersion=6.0.0.0`, `CompanyName=Udaykiran Jammula`; installed `BLAST UI.exe --self-test` exit `0`; uninstall exit `0`, target directory removed (`DIR_EXISTS_AFTER=False`) |
| Release ZIPs & `SHA256SUMS.txt` | **PASS** | `BLAST-UI-Portable-v6.0.0.zip` (`278,475` B, `6a17ec4d...504b`), `BLAST-UI-by-Udaykiran-Jammula-v6.0.0-MIT-Package.zip` (`4,567,246` B, `1dd44828...9f7a`) |
| Website JS syntax checks | **PASS** | `node --check docs/glass.js` exit `0`; `node --check` on extracted inline `<script>` from `docs/index.html` exit `0` |

## 4. Known Untested / Environment-Dependent Items

- **Physical DDC/CI brightness slider**: compile/init path verified; actual hardware brightness requires an external DDC/CI-capable monitor (`dxva2.lib`).
- **Live Weather HTTPS fetch (`wttr.in`)**: parser verified via `--self-test`; live network responses and captive-portal/proxy behavior were not driven manually.
- **Interactive GUI mouse/keyboard gestures** (dragging widgets with snapping, Quick Search `Ctrl+A`/`C`/`V`/`Backspace`, Dock right-click menu actions, System Tray menu clicks, toast banner animation timing, live `glass.hlsl` hot-reload, and live `WM_DPICHANGED` monitor moves) were verified via compile, unit self-tests, and launch/close smoke test — not automated UI driving. (Cross-process click-through air on Dock & Widget corners **was** verified empirically with a real WinForms `ClickCatcher` behind `BLAST UI`.)
- **Live browser audit of `docs/index.html`** (Dark/Light preview switcher rendering and WebGL 2 FPS readout behavior) is pending parent's Vercel redeployment + browser verification.
