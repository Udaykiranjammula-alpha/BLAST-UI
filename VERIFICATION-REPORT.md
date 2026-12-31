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
| `BLAST-UI-BUILD.bat` (full pipeline) | **PASS** | Exit `0` (19s); zero C++ warnings (`/W3`); built `glass_vs.cso`, `glass_ps.cso`, `BLAST-UI.res`, `BLAST UI.exe`, and `BLAST-UI-Setup.exe` |
| `build/glass_vs.cso` (`vs_5_0`, `VSMain`) | **PASS** | `668` B; SHA-256 `bfd233b621cb42b381ab975441e327ae6f65250e4a0f84d84635d66f40567091` |
| `build/glass_ps.cso` (`ps_5_0`, `PSMain`) | **PASS** | `99,056` B; SHA-256 `38e103ddc73505845e1e3a720086f5193e74acf4d04254ca3ff17cfe6b62eb70` (2 harmless upstream `X4000` warnings) |
| `build/BLAST-UI.res` | **PASS** | `85,560` B; SHA-256 `fecd8701ade24181266409f814cc399e53772393a926ee91e15acc50369927eb`; `RT_ICON` (7 layers `16`–`256` px), `RT_VERSION` (`7.0.0.0`) |
| `build/BLAST UI.exe` | **PASS** | `542,208` B; SHA-256 `6aec6ac3e537c4a8e0ed0ba3728cd274451e7078833da74ccc28f45d96c6b405` |
| `build/BLAST UI.exe --self-test` | **PASS** | Exit `0`; verified math, calendar, springs, snapping, search filters, weather parser, UWP/Terminal dedup, gauge clamping, zero widget clipping at 100/125/150% DPI, 6-row August 2026 calendar, Start Menu dedup, relevance ranking, `DeletePrevWord`, `PointInRoundRect`, **12h/24h + seconds formatting**, **°C↔°F conversion**, **Weather city URL-encoding**, **`version.txt` semver compare**, **Dec→Jan / Jan→Dec / leap-year Feb navigation**, **custom optics clamping**, **full v7.0 `settings.ini` round-trip + out-of-range clamping**, **zero clipping in Settings & Calendar Popover layouts at 100/125/150% DPI**, and D3D11/D2D offscreen render |
| Preview PNG exports & visual audit | **PASS** | Exit `0` for all 4: `blast-ui-shell-preview.png` (`939,994` B), `blast-ui-shell-preview-light.png` (`947,783` B), `blast-ui-settings-preview.png` (`734,826` B), `build/v70-dpi150.png` (`1,922,259` B). Caught & fixed tofu MDL2 glyph rendering on `Reset Optics` / `Hot-Reload glass.hlsl` / `Reset Widget Positions`, rebuilt, re-rendered, and re-inspected visually |
| Live idle CPU, RAM, handles & click-through | **PASS** | With cursor in empty desktop: **`IDLE_CPU_PCT=0.13%`** (`CPU_DELTA_S=0.062s` over 3s), **`RAM_MB=80.8 MB`**, **`HANDLES=878`**. All 11 top-level shell classes registered. Empirical Dock click-through: `DOCK_FAR_TRANSP=True`, `DOCK_CORNER_AIR_TRANSP=True`, **`DOCK_PILL_CLEARED_MS=24`**, `DOCK_PILL_TRANSP=False`, `DOCK_BACK_TRANSP=True`, `WIDGET_AIR_TRANSP=True`, `WIDGET_CARD_TRANSP=False`, `LEFTOVER=0` |
| Live `settings.ini` custom round-trip | **PASS** | Wrote custom v7.0 values (`darkMode=0`, `presetIdx=3`, `clock24h=0`, `showSeconds=1`, `weatherFahrenheit=1`, `weatherCity=Tokyo`, `dockScale=1.180`, `dockAutoHide=1`, custom optics `4.100/8.000/0.220/13.500`), launched live shell, exited via `WM_CLOSE` (`RT_LEFTOVER=0`), confirmed `RT_ALL_FIELDS_PERSISTED=True` |
| `build/BLAST-UI-Setup.exe` | **PASS** | `2,467,346` B; SHA-256 `a5962c97614b2746f473bed906ff440cf38df6b02d8e21932731d3b5f30af301` |
| Silent install → self-test → silent uninstall | **PASS** | `INSTALL_EXIT=0`, `INSTALLED_EXISTS=True`, `INSTALLED_FILEVER=7.0.0.0`, `PRODVER=7.0.0`, `INSTALLED_SELFTEST=0`, `UNINSTALL_EXIT=0`, `DIR_EXISTS_AFTER=False`, `RUN_REG_PRESENT=False` |
| Release ZIPs & `SHA256SUMS.txt` | **PASS** | `BLAST-UI-Portable-v7.0.0.zip` (`318,951` B, `48c4fc34013366e90ccfd55b868505864e45b38e5b21e1ef2a2543fba2ec622a`); MIT source package hash published in `SHA256SUMS.txt` on the v7.0.0 GitHub Release |
| Website JS syntax checks | **PASS** | `node --check docs/glass.js` exit `0`; `node --check` on extracted inline `<script>` from `docs/index.html` exit `0` |

## 4. Known Untested / Environment-Dependent Items

- **Physical DDC/CI brightness slider**: compile/init path verified; actual hardware brightness requires an external DDC/CI-capable monitor (`dxva2.lib`).
- **Live WinHTTP network calls (`wttr.in` weather city fetch & `blast-ui.vercel.app/version.txt` update check)**: URL-encoding, parser, and semver comparison verified via `--self-test`; live captive-portal / offline / update-available UI branches were not mocked over the wire.
- **Interactive UI driving of Settings tabs, sliders, Dock Auto-Hide slide animation, Calendar Popover prev/next clicks, and HKCU Startup toggle write/delete**: compiled cleanly, layout bounds validated via `--self-test`, visually inspected on Dark/Light/Settings/DPI150 renders, and `RUN_REG_PRESENT=False` confirmed clean host state — manual interactive driving was not automated.
- **Hotkey fallback (`Alt+Space` → `Ctrl+Alt+Space`)**: fallback branch compiled and verified in source; live collision injection (claiming `Alt+Space` from a second test process) was not run.
- **Live Vercel browser audit** (desktop + `390×844` mobile, 3-way preview switcher `Dark Mode` / `Light Mode` / `Settings`, WebGL 2 FPS HUD) is pending parent's Vercel redeployment.
