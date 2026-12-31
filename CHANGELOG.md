# Changelog — BLAST UI by Udaykiran Jammula

## 7.0.0 — 2026-12-31

### Added
- **Dedicated Native Liquid-Glass Settings Window (`BLAST UI Settings` / `sSettings`)**: Accessible from Menu Bar (`BLAST UI → Preferences…`), Quick Panel header gear button (keeping Windows Settings reachable in the bottom action row), Quick Search (`BLAST UI Settings` / `Preferences`), Dock right-click menu, and System Tray. Cross-process click-through air outside the rounded card, draggable header, close button, and 3 crisp segmented tabs:
  - **Optics:** Preset chips (`Clear`, `Liquid`, `Frosted`, `Prism`), live **Refraction**, **Blur**, **Tint Opacity**, and **Edge Strength** sliders, **Dark / Light Glass Mode** toggle, **Reset Optics**, and **Hot-Reload `glass.hlsl`** button.
  - **Dock & Shell:** **Dock Size** (`Small` / `Medium` / `Large`), **Dock Auto-Hide** toggle (slides down when idle and springs back when cursor touches bottom edge), **Hide Windows Taskbar** toggle (watchdog-protected), and **Launch at Windows Startup** toggle (`HKCU\Software\Microsoft\Windows\CurrentVersion\Run\BLAST UI`, zero admin rights, cleanly deleted when disabled).
  - **Clock, Weather & Widgets:** **12h / 24h Clock** toggle, **Show Seconds** toggle, **°C / °F** toggle, editable **Weather City** input (`Ctrl+A`/`Ctrl+V`/`Ctrl+Backspace`, blank = Auto) + **Refresh Weather**, per-widget visibility toggles (Clock, Status, Calendar, Weather), and **Reset Widget Positions**.
  - **Persistent Live Info Footer:** Displays GPU name, capture mode (`DXGI Live` / `Ambient Fallback`), shader status, `v7.0.0`, active search hotkey binding, and async **Check for Updates** button (WinHTTP fetch against `https://blast-ui.vercel.app/version.txt` with semver comparison).
- **Interactive Menu Bar Clock → Calendar Popover (`sCalendar`)**: Clickable Menu Bar clock (slot `8`) opens a frosted Liquid-Glass Calendar & Date Popover with `‹` / `›` month navigation, `Today` jump button, accurate leap-year 6-row month grid, live clock with seconds, and system uptime summary.
- **Global Hotkey Fallback**: Checks `RegisterHotKey` return values and gracefully falls back from `Alt+Space` to `Ctrl+Alt+Space` when claimed by another app, surfacing the live binding in Shortcuts, Tray/Context menus, Settings footer, and a glass toast.
- **Real-Time Custom Optics Override**: Added `ScaleOpticsBlur()` / `ScaleOpticsTint()` / `ClampOptics()` and applied user Refraction/Blur/Tint/Edge sliders cleanly across Menu Bar, Dock, Dock Tooltip, Widgets, Quick Panel, Quick Search, Calendar Popover, Settings, and Toast (zero hardcoded presets overriding slider values).
- **Full `settings.ini` Persistence Round-Trip**: Persists and safely clamps all new fields (`clock24h`, `showSeconds`, `weatherFahrenheit`, `weatherCity`, `dockScale`, `dockAutoHide`, `optRefraction`, `optBlur`, `optTint`, `optEdge`, `autoStart`) atomically alongside existing widget positions & toggles.
- **Dedicated Settings Preview Mode**: Added `--preview-shot-settings <path>` exporting `docs/blast-ui-settings-preview.png` showcasing the native Settings window alongside the interactive Calendar Popover.
- **Expanded `--self-test` Suite**: Verifies `12h/24h` + seconds clock formatting, `°C ↔ °F` conversion, Weather city URL-encoding, `version.txt` semver comparison, Dec→Jan / Jan→Dec / leap-year Feb navigation, custom optics clamping, full `settings.ini` round-trip + out-of-range clamping, and zero clipping/overlap in **Settings** and **Calendar Popover** at `100%`, `125%`, and `150%` DPI.
- **3-Way Preview Switcher on `docs/index.html`**: Added **Settings** preview tab (`blast-ui-settings-preview.png`) alongside **Dark Mode** / **Light Mode**, updated `What's New in v7.0`, Shortcuts, FAQ, sizes, SHA-256, and `docs/version.txt`.

### Fixed & Improved
- **Tighter Click-Through Responsiveness & Idle CPU Efficiency**: Added adaptive approach-zone polling (`12ms` when cursor approaches within `48px` of any shell window or bottom edge vs `33ms` open / `80ms` idle), clearing `WS_EX_TRANSPARENT` on the Dock pill in **`24 ms`** empirically (down from `80 ms` worst-case) while achieving **`0.13%` idle CPU** (`80.8 MB` RAM). Cached `activeTitle` DirectWrite width measurement and bumped idle DXGI capture throttle to `200ms`.
- **Settings Button Icon Rendering**: Rendered MDL2 glyphs on `Reset Optics`, `Hot-Reload glass.hlsl`, and `Reset Widget Positions` using `gfx.fIconSm` separately from `Segoe UI` labels so no tofu boxes ever appear.
- **Compact Clock Widget Font**: Added `fClockSm` (`29pt`) so `12:30:45 PM` and `23:59:59` fit crisply inside the Clock widget without clipping when `Show Seconds` or `12h` mode is enabled.

## 6.0.0 — 2026-12-31

### Fixed
- **CRITICAL — Live widget clipping bug**: Unified all widget/panel/search/dock dimensions into single-source-of-truth logical constants in `src/shell_core.hpp` (`kWidgetPadLogical`, `kWidgetClockW/H`, `kWidgetStatusW/H`, `kWidgetCalW/H`, `kWidgetWeatherW/H`, `kPanelWinW/H`, `kSearchWinW/H`) used identically by `InitWidgetLayout()`, `RenderWidgetWin()`, `SavePreviewBmp()`, and `--self-test` — fixing live cutoff in `Status` (`CPU`/`RAM`/`BAT`), `Weather` (`detail`), 6-row `Calendar` months, and `Clock` date-pill spacing at 100%, 125%, and 150% DPI
- **Click-through transparent air**: Implemented real cross-process click-through (`WS_EX_LAYERED | WS_EX_TRANSPARENT` toggled dynamically by cursor hit-test alongside `WM_NCHITTEST` → `HTTRANSPARENT`) outside the glass pill / magnified icons / tooltip on the Dock, and outside the rounded glass card bounds on all 4 Widgets, Quick Panel, and Quick Search (Toast is always `HTTRANSPARENT`) — verified with real mouse clicks passing straight through Dock air and rounded widget corners to underlying processes with zero shadow clipping
- **Graceful `CloseMainWindow()` shutdown**: Added `WM_CLOSE` → `PostQuitMessage(0)` handling in both `MenuProc` and `DockProc` so closing from taskbar/automation triggers full `Cleanup()` (saves `settings.ini`, removes tray icon, stops watchdog) with zero leftover processes
- **Headless CLI `settings.ini` guard**: Added `isLiveShell` flag so `--self-test` and `--preview-shot*` never overwrite `%APPDATA%\BLAST UI\settings.ini` during `Cleanup()`
- **DXGI capture retry storm & idle CPU burn**: Added exponential backoff (`3s → 60s`) and permanent-error stop for `DuplicateOutput` on `DXGI_ERROR_UNSUPPORTED` / `E_ACCESSDENIED` / `E_NOTIMPL`; switched `CaptureDesktop()` to the canonical `fi.LastPresentTime.QuadPart != 0` check (ignoring cursor-only pointer updates) with idle throttling (`150ms` idle vs `16ms` active); switched main loop to a per-surface dirty bitmask and cached `StrokeGlassRim()` / `FillSpecularTop()` gradient brushes — slashing measured idle CPU from `39–84%` to `10–13%` of 1 core on a busy desktop
- **Saved `darkMode` & System Tray polish**: Stopped `TogglePanel()` from clobbering persisted `darkMode` with `IsSystemDarkMode()`; fixed System Tray left-click double-toggle after `WA_INACTIVE`; fixed `CMD_DOCK_OPEN` for `#search`/`#panel` and added `PostMessageW(owner, WM_NULL, 0, 0)` in `ShowDockIconMenu()`
- **Quick Search & DPI hardening**: Trimmed whitespace in `ScoreSearchMatch()` / `UpdateSearchResults()`; aligned `ToggleSearch()` window enumeration limit (`10`) and icon caching with the main loop; scaled widget `(x, y)` proportionally, resized `sToast`, and re-filled fallback wallpaper on `WM_DISPLAYCHANGE` / `WM_DPICHANGED`; wrote `settings.ini` atomically via `.tmp` + `MoveFileExW`
- **DRY dock tooltip geometry**: Unified `RenderDock()` onto `GetDockTooltipRect()` directly
- **Font scaling on high DPI**: Added `ShellGfx::CreateFonts(scale)` so DirectWrite font sizes scale proportionally with `dpr` at 100%, 125%, and 150% DPI (including `--preview-shot-dpi150` and live `WM_DPICHANGED`)
- **WebGL 2 FPS HUD cold-frame spike**: Guarded `docs/index.html` WebGL 2 FPS readout with warmup frames and outlier-frame filtering so it never flashes `1–4 FPS` on initial scroll-reveal
- **Stale comment cleanup**: Updated `src/shell_core.hpp` line 2 comment (`v5.0` → `v6.0.0`)

### Added
- **Persistent Settings (`%APPDATA%\BLAST UI\settings.ini`)**: Saves & restores widget positions (clamped inside monitor bounds), master + per-widget visibility, Dark Mode, Quiet Mode, and Glass Style across restarts without persisting taskbar-hidden state unsafely
- **System Tray Icon (`Shell_NotifyIcon`)**: Quick actions menu (Search, Quick Panel, Toggle Widgets, Reset Layout, Glass Styles submenu, Reload `glass.hlsl`, Show Taskbar, About, Quit) with `TaskbarCreated` recovery
- **Spring-Animated Glass Toast Banner**: Top-center frosted glass toast overlay for Glass Style switches, `glass.hlsl` hot-reload (success/error), copied math results, resetting widgets, toggling Dark/Quiet/Taskbar, and Weather refresh
- **Upgraded Quick Search**: `Ctrl+V` paste, `Ctrl+C` copy math/query, `Ctrl+A` select-all with visual highlight, `Ctrl+Backspace` word delete (`DeletePrevWord`), Start Menu `.lnk` deduplication (`DeduplicateSearchEntries`), relevance scoring (`ScoreSearchMatch`: exact > prefix > word-boundary > substring), and live open windows (`Switch to window`)
- **Dock Right-Click Menu**: Context actions (`Open New`, `Focus`/`Restore`, `Minimize`, `Close`) for live running Windows windows
- **Idle-Aware Frame Throttling & Cached Rim Gradients**: Dirty-flag driven main loop using `MsgWaitForMultipleObjects` + cached `ID2D1GradientStopCollection`s per `ID2D1DeviceContext`
- **Dynamic Display/DPI Handling**: `WM_DISPLAYCHANGE` and `WM_DPICHANGED` rescale `dpr`, fonts, monitor bounds, surfaces, dock, and clamped widget positions
- **Expanded `--self-test` & Interactive Light/Dark Preview Switcher**: Asserts zero widget clipping (including 6-row August 2026 calendar) at 100%/125%/150% DPI, Start Menu dedup, search ranking, `DeletePrevWord`, `PointInRoundRect`, and INI round-trip; exports both Dark (`docs/blast-ui-shell-preview.png`) & Light (`docs/blast-ui-shell-preview-light.png`) WIC PNGs with an interactive switcher on `docs/index.html`, plus `build/v60-dpi150.png`

## 5.1.0 — 2026-12-31

### Fixed
- **Dark Mode Liquid Glass washed-out contrast**: Passed explicit smoked obsidian glass tints (`kDarkGlassTint` / `kDarkCardTint`) and calibrated `kitStrength` / `frostedOpacity` across Menu Bar, Dock, Widgets, Quick Panel (outer shell + inactive tiles + cards), Quick Search, and Dock tooltips — eliminating milky lavender blowout behind `Quiet Mode`, `Taskbar`, `Now Playing`, sliders, and search rows
- **Outer micro-bezel edge separation**: Added a delicate `1px` outer bezel stroke inside `StrokeGlassRim()` and dialed down redundant `FillSpecularTop()` wash in Dark Mode so every panel, widget, and pill reads as crisp 3D physical glass in both Dark & Light Mode
- **Quick Panel media button hit-test mismatch**: Extracted shared `GetPanelMediaBtnRect()` helper so hover & click regions match the rendered Prev / Play-Pause / Next buttons pixel-for-pixel (fixing `ix + innerW - 96 + i*29` vs `-94 + i*28` drift and full-card Y hit zone)
- **Weather widget detail alignment & `Live` dot overlap**: Added left-aligned `fDetail` DirectWrite font so humidity/wind (`48% · 12 km/h`) aligns flush beneath `Clear sky`, and measured `"Live"` width dynamically for the green status dot
- **Dock hover tooltip lift offset & corner padding**: Included magnification `lift` in `tipY` so tooltip clearance stays uniform when hovered, and bumped dock horizontal `padX` from `18` to `22` px
- **`--preview-shot` / `--preview-shot-light` PNG format mismatch**: Added native WIC PNG encoder (`SaveBgraAsPng`) so `.png` output paths write real PNG files instead of raw BMP bytes
- **Windows 11 Terminal dock matching**: Mapped `windowsterminal.exe` to pinned `powershell.exe` in `MatchesPinnedUwpTitle()` with a matching `--self-test` assertion
- **Stale comment cleanup**: Removed outdated `v4.0` inline comment in `src/main.cpp` and bumped `WinHttpOpen` user agent to `BLAST-UI/5.1`

### Improved
- **System Status radial gauges**: Added subtle dark/frosted inner discs behind `CPU` / `RAM` / `BAT` percentages for razor-sharp legibility over bright wallpaper highlights
- **Quick Panel Now Playing & Sliders**: Thicker `4.5px` progress bar with glowing scrubber dot, `11px` bordered recessed capsule tracks, and deeper smoked obsidian `Settings` / `Task Mgr` action pills
- **Quick Search header**: Replaced redundant top-right `Tab filter` hint with a dynamic result counter pill (`Math + 3` / `6 results`)
- **Deeper ambient fallback wallpaper**: Refined oceanic sapphire-indigo-aurora palette for dramatic Liquid Glass contrast

## 5.0.0 — 2026-12-31

### Added
- **Directional Specular Liquid Glass Rims (`StrokeGlassRim`)**: Replaced uniform flat borders with multi-stop diagonal linear-gradient rims (bright top-left specular, translucent sides, cool ice-cyan caustic bottom-right) plus richer oceanic/indigo/coral fallback silk wallpaper
- **Custom Glossy Squircle Dock Icons**: Bespoke layered Direct2D artwork for **Settings** (anodized brushed-aluminum gear), **Search** (sapphire glass lens with reflection sheen), and **Quick Panel** (royal violet Control Center with twin mini toggle switches), plus subtle grounded icon shadows and extra indicator-dot clearance on magnified hover
- **3-Ring Radial System Status Gauges**: Replaced skinny horizontal bars with rounded-cap Direct2D `ID2D1PathGeometry` circular arcs for `CPU`, `RAM` (with live `used/total GB` readout), and `BAT` (or `UPTIME` on desktop AC power)
- **Redesigned Quick Panel v5.0**: Added `v5.0` glass pill badge, chevron hint on `Glass Style`, live animated **Now Playing** progress bar, **collision-free Brightness (sun-gold) & Sound (sky-blue) capsule sliders** with sculpted thumb knobs & right-aligned tabular percentages, and icon-badged bottom action pills with refined translucent ruby glass `Quit` button
- **Redesigned Quick Search v5.0**: Replaced opaque solid blue math bar with a **luminous frosted sapphire Liquid-Glass card** (`12` + `= 15% of 80` subtitle + `Copy` keycap), crisp category pill badges on every row, and real mini keyboard keycap badges (`↑↓`, `Enter`, `Tab`, `Esc`) in the footer
- **Clock, Calendar & Weather Widget Polish**: Centered frosted date pill on Clock, `THU 31` pill + muted weekend columns + glowing circular today badge on Calendar, and right-aligned green dot `Live` indicator + radial solar halo + humidity/wind detail line (`%t|%C|%h|%w`) on Weather
- **Menu Bar Polish**: Glossy squircle `B` prism mark, right-to-left anchored layout, **real drawn Battery glyph** with charge-level colors, subtle vertical divider before clock, and active highlight pills for open Search/Panel
- **Expanded `--self-test` Suite**: Added assertions for `ParseWeatherPayload` (4-field, 2-field, malformed), `MatchesPinnedUwpTitle`, `GaugeSweepDeg`, and `ClampBatteryPct`

### Fixed
- **UWP duplicate dock entry**: Matched `ApplicationFrameHost.exe` titles (`Settings`, `Calculator`, etc.) via `MatchesPinnedUwpTitle()` so opening Windows Settings no longer creates a duplicate icon in the dock
- **Per-frame Direct2D brush churn**: Added cached `ID2D1SolidColorBrush` per `ID2D1DeviceContext` (`solidBrushCache`, properly released in `SavePreviewBmp` and `Cleanup`)
- **Dark Mode Quick Panel contrast**: Switched Dark Mode inactive tiles & cards to smoked obsidian tinted glass so white labels stay razor-sharp over bright wallpaper ribbons
- **Quick Search glyph readability**: Replaced tiny `↵` glyphs inside keycaps with crisp `Copy` and `Enter` text

## 4.0.0 — 2026-12-31

### Added
- **Quick Panel Overhaul (Separate Liquid-Glass Drop Tiles)**
  - Replaced flat rounded rectangles inside one dark box with **6 separate translucent liquid-glass drop tiles** rendered individually through `shader/glass.hlsl` (`uK.x = 7.0`/`6.0`) with top specular gradients, hover lift glow, and distinct circular MDL2 icon orbs
  - Added **Wi-Fi** status tile (`InternetGetConnectedState`), **Dark Mode**, **Quiet Mode**, **Taskbar**, **Widgets**, and **Glass Style** tiles
  - Added **Now Playing** mini glass card detecting Spotify / YouTube / VLC / Media Player titles with working **Prev / Play-Pause / Next** media keys (`SendInput`)
  - Added **Brightness** slider (DDC/CI hardware control via `dxva2.lib` with graceful software fallback readout) alongside the Core Audio **Sound** slider & clickable mute button
  - Added smooth **liquid-spring** open/close animation (`SpringFloat`)
- **4 Individual Draggable & Snapping Desktop Widgets**
  - Split Clock, System Status, **live leap-year-accurate Calendar** (no longer preview-only!), and optional async **Weather** widget (`wttr.in` over WinHTTP with honest offline fallback) into separate glass windows
  - Added **individual dragging** with **magnetic edge & sibling snapping** (`SnapWidgetPos`) and smooth spring settling on release
- **Glass Dock with Live Running Windows**
  - Added live enumeration of visible top-level Windows windows (`EnumerateRunningWindows`, skipping cloaked UWP & tool windows) separated by a glass divider pill
  - Real icon extraction (`WM_GETICON` / `GCLP_HICON` / `SHGetFileInfoW`), click-to-focus/restore/minimize, active indicator dots & elongated blue focus pill, dynamic dock width resizing
  - Upgraded hover tooltips to authentic `shader/glass.hlsl` speech-bubble liquid glass (`uI.x = 3.0`, `uK.x = 9.0`/`9.3`) with DirectWrite-measured widths
- **Interactive Top Menu Bar**
  - Added animated **hover pill highlights**, real Win32 **dropdown menus** (`BLAST UI`, `Widgets`, `Help`), clickable status icons, mouse-wheel volume control on the menu bar, Quiet Mode indicator, and clean Dark/Light glass palette adaptation
- **Quick Search (`Alt+Space`) Upgrade**
  - Added **visible blinking text caret** positioned accurately via DirectWrite `MeasureTextWidth`
  - Added clickable **`All` / `Apps` / `Actions` filter pills** (`Tab` to cycle), clickable hover result rows, real extracted `.exe` icons & color-coded MDL2 badges, keyboard hint footer, smart app suggestions below math results, and smooth liquid-spring open/close animation
- **Expanded `--self-test` Suite**
  - Verifies math evaluator edge cases (`2^10`, reject bare `42`, reject `10/0`), leap-year calendar math, spring physics convergence, widget magnetic snapping, search filtering, AND D3D11/D2D offscreen composite rendering

### Fixed
- **Critical `shader/glass.hlsl` multi-window refraction bug**: changed `uvBase = px * invSize` to `uvBase = (uB.zw + px) * invSize` (matching `ThumbGlass()`) so every floating overlay window refracts the **actual** desktop behind it instead of the top-left corner
- **Critical fullscreen auto-hide bug**: updated `IsFullscreenAppActive()` to use `IsZoomed()` + `DWMWA_EXTENDED_FRAME_BOUNDS` so normal maximized apps (Chrome, Edge, VS Code, Electron) no longer trigger fullscreen auto-hide and keep the desktop shell visible
- Tuned outer container `kitStrength` (`uK.z`) so Quick Panel, Quick Search, Menu Bar, and Widgets render as genuinely translucent frosted liquid glass instead of opaque gray rectangles
- Fixed Quick Panel bottom action pill padding (`qph = 468`, `panH = 504`) and Quick Search contrast over bright wallpaper ribbons

## 3.0.0 — 2026-12-30

### Added
- **Full Native Liquid Glass Desktop Shell (`src/shell_core.hpp`, `src/glass_renderer.hpp`, `src/main.cpp` → `BLAST UI.exe`, 245,760 B)**
  - Separate DirectComposition per-pixel transparent click-through glass windows with `WDA_EXCLUDEFROMCAPTURE`
  - **DXGI Desktop Duplication** live screen capture with graceful ambient wallpaper fallback
  - **Top Liquid-Glass Menu Bar** with `B` monogram, active window title, clickable menu links, MDL2 Wi-Fi/Volume/Search icons, Battery %, and live clock
  - **Floating Bottom Glass Dock** using authentic `shader/glass.hlsl` Dock kit layer (`uK.x = 1.0`), real Windows icons + crisp glass badges, macOS-style magnification curve, launch bounce, hover tooltip pills, active dots, and right-click context menu
  - **Draggable Desktop Widgets**: Clock & Date, live System Status (CPU & RAM %), and Calendar (`DECEMBER 2026`)
  - **Quick Panel (Control Center)** using dark liquid-glass kit layer (`uK.x = 3.0`): real Windows Dark Mode toggle, safe Taskbar hide/restore toggle, Widgets toggle, Glass Style selector (`Clear` / `Liquid` / `Frosted` / `Prism`), real Windows Master Volume Slider (Core Audio COM), and quick actions
  - **Quick Search (`Alt+Space`)** Spotlight bar with instant math evaluator (`15% of 80 = 12`, `sqrt(144) = 12`) and live Start Menu `.lnk` + action launcher
  - **Taskbar Safety Watchdog** (`--watchdog <pid>`) automatically restores `Shell_TrayWnd` on exit or crash
  - **Fullscreen Game Auto-Hide** hides shell bars while fullscreen apps run
  - **`--preview-shot <path.bmp>`** exported the real rendered shell screenshot (`docs/blast-ui-shell-preview.png`)
- **Website & GitHub README v3.0** showcasing the real rendered `BLAST UI.exe` desktop shell screenshot and direct GitHub Release `v3.0.0` downloads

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
