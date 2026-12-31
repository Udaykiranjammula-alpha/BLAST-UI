# Verification Report — BLAST UI by Udaykiran Jammula (v7.0.0)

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
- **Original MIT code in BLAST UI v7.0.0:** `src/shell_core.hpp`, `src/glass_renderer.hpp`, `src/main.cpp` (compiled into `build\BLAST UI.exe`), `assets/blast-ui.ico`, `resources/BLAST-UI.rc`, `installer/BLAST-UI.iss` (compiled into `build\BLAST-UI-Setup.exe`), `BLAST-UI-BUILD.bat`.
- **Closed-source upstream items NOT touched, modified, extracted, or redistributed:** `BubuOS.exe`, `BubuOS-Setup.exe`, `BackgroundVideo.mp4`, upstream `docs/` images/screenshots.

## 3. Build & Runtime Verification Results (`v7.0.0`)

| Check | Result | Details |
|---|---|---|
| `BLAST-UI-BUILD.bat` (full pipeline) | **PASS** | Exit `0` (22s); zero C++ warnings (`/W3`); built `glass_vs.cso`, `glass_ps.cso`, `BLAST-UI.res`, `BLAST UI.exe`, and `BLAST-UI-Setup.exe` |
| `build/glass_vs.cso` (`vs_5_0`, `VSMain`) | **PASS** | `668` B; SHA-256 `bfd233b621cb42b381ab975441e327ae6f65250e4a0f84d84635d66f40567091` |
| `build/glass_ps.cso` (`ps_5_0`, `PSMain`) | **PASS** | `99,056` B; SHA-256 `38e103ddc73505845e1e3a720086f5193e74acf4d04254ca3ff17cfe6b62eb70` (2 harmless upstream `X4000` warnings) |
| `build/BLAST-UI.res` | **PASS** | `85,560` B; `RT_ICON` (7 layers `16`–`256` px), `RT_VERSION` (`7.0.0.0`) |
| `build/BLAST UI.exe` | **PASS** | `543,744` B; SHA-256 `a69a90b7a2ca06f0fdb001d21067d7f2180ddcb73efa4cec8d7519d385b52be2` |
| `build/BLAST UI.exe --self-test` | **PASS** | Exit `0`; verified math, calendar, springs, snapping, search filters, weather parser, UWP/Terminal dedup, gauge clamping, zero widget clipping at 100/125/150% DPI, 6-row August 2026 calendar, Start Menu dedup, relevance ranking, `DeletePrevWord`, `PointInRoundRect`, **12h/24h + seconds formatting**, **°C↔°F conversion**, **Weather city URL-encoding**, **`version.txt` semver compare**, **Dec→Jan / Jan→Dec / leap-year Feb navigation**, **custom optics clamping**, **full v7.0 `settings.ini` round-trip + out-of-range clamping + v6.0.0 `presetIdx` migration**, **zero clipping in Settings (exact Tab 0/1/2 heights) & Calendar Popover (incl. header width) at 100/125/150% DPI**, and D3D11/D2D offscreen render |
| Preview PNG exports & visual audit | **PASS** | Exit `0` for all: `blast-ui-shell-preview.png` (`939,412` B), `blast-ui-shell-preview-light.png` (`946,673` B), `blast-ui-settings-preview.png` (`737,713` B, Tab 0), `build/v70-settings-tab1.png` (Tab 1 + `September 2026` popover), `build/v70-settings-tab2.png` (Tab 2), `build/v70-dpi150.png` (`1,921,066` B). Fixed Calendar Popover header overlap (`kCalPopWinW=324`), Dock narrow high-DPI overflow scaling, v6.0.0 preset migration, `WM_CLOSE`/`WM_CAPTURECHANGED` cleanup, separate `lastSettingsCaretOn`, and `Ctrl+C` in Weather City input |
| Live idle CPU, RAM, handles & click-through | **PASS** | With cursor in empty desktop: `IDLE_CPU_PCT=0.49%` (`CPU_DELTA_S=0.234s` over 3s), `RAM_MB=85.3 MB`, `HANDLES=872`. Empirical Dock click-through: `DOCK_FAR_TRANSP=True`, `PILL_CLEARED_MS=92` (instantaneous teleport into pill during `80ms` idle sleep), `BACK_TRANSP=True`, `LEFTOVER=0` |
| Live interactive Settings, AutoStart, Auto-Hide, Hotkey & Calendar tests | **PASS** | Verified live at `125%` DPI (`DPR=1.25`): `FALLBACK_CTRL_ALT_SPACE_CLAIMED=True` (real `Alt+Space` collision fallback), `SETTINGS_VISIBLE=True`, `AUTOSTART_ON=True` → `AUTOSTART_OFF_CLEAN=True`, `DOCK_SCALE_W: BASE=918 LARGE=1062`, `DOCK_AUTOHIDE: BASE_TOP=862 HIDDEN_TOP=998` → `SPRINGBACK DIFF_FROM_BASE=1`, `V6_MIGRATION_FIXED: presetIdx=2 \| optRefraction=1.450 \| optBlur=22.000`, `CITY_TYPED: weatherCity=Tokyo`, `SETTINGS_HIDDEN_AFTER_WM_CLOSE=True`, `CALPOP_VISIBLE=True` (`CALPOP_LOGICAL_W=324`), `CLEAN_EXIT=True`, `LEFTOVER=0` |
| `build/BLAST-UI-Setup.exe` | **PASS** | `2,468,460` B; SHA-256 `d3aa16400bb44090af09842583ad5fc80fb1ca7ccae3a5feede3ef76d026efe8` |
| Silent install → self-test → silent uninstall | **PASS** | `INSTALL_EXIT=0`, `INSTALLED_EXISTS=True`, `INSTALLED_FILEVER=7.0.0.0`, `PRODVER=7.0.0`, `INSTALLED_SELFTEST=0`, `UNINSTALL_EXIT=0`, `DIR_EXISTS_AFTER=False`, `RUN_REG_PRESENT=False` |
| Release ZIPs & `SHA256SUMS.txt` | **PASS** | `BLAST-UI-Portable-v7.0.0.zip` (`323,736` B, `31614b2693ca1ab95e6ce0d99c8156983fca3d0bc88c806b2ce4819914f91509`); `BLAST-UI-by-Udaykiran-Jammula-v7.0.0-MIT-Package.zip` (`3,063,933` B, `778b092d73e208dc018d20bd1e3cee65b52ddda1bac81e8703fcf33220cfdea3`); `build/SHA256SUMS.txt` updated |
| Website JS syntax checks | **PASS** | `node --check docs/glass.js` exit `0`; `node --check` on extracted inline `<script>` from `docs/index.html` exit `0` |

## 4. Known Untested / Environment-Dependent Items

- **Physical DDC/CI brightness slider**: compile/init path verified; actual hardware brightness requires an external DDC/CI-capable monitor (`dxva2.lib`).
- **Live WinHTTP in-app Weather / Update Check UI states**: endpoints verified externally (`https://wttr.in/Tokyo?format=%t|%C|%h|%w` returned `+12°C|Light rain|81%|↙17km/h`; `https://blast-ui.vercel.app/version.txt` still serves `6.0.0` until Vercel redeploy), but captive-portal/offline/update-available UI branches were not driven end-to-end inside the app.
- **Custom optics sliders extremes (`optBlur=0`, `optTint=0.02`, `optRefraction=5.0`)**: clamped math verified and shader parameters confirmed wired without hardcoded overrides across all surfaces, but extreme visual screenshots were not captured.
- **Live `12h + seconds` Clock widget (`12:30:45 PM`)**: formatted in `--self-test`, not screenshot-captured at `150%` DPI.
- **Live Vercel browser audit** (desktop + `390×844` mobile, 3-way preview switcher `Dark Mode` / `Light Mode` / `Settings`, WebGL 2 FPS HUD) is pending parent's Vercel redeployment.
