# BLAST UI by Udaykiran Jammula

Rebranded distribution of the MIT-licensed **Liquid Glass shader**, **WebGL 2 demos**, **original native Direct3D 11 Glass Shader Host (`BLAST UI.exe`)**, and **Inno Setup 6 installer (`BLAST-UI-Setup.exe`)** derived from [BubuOS](https://github.com/Hellomyfriend19/BubuOS) (v1.8.0, MIT License).

> **Important Scope Notice (Closed-Source Upstream Desktop Shell):**  
> Per upstream `NOTICE.md`, only `shader/`, `examples/`, `tools/`, `docs/glass.js`, and `docs/index.html` are MIT-licensed. The upstream BubuOS Windows taskbar-replacement shell (`*.cpp`, `*.h`, `build.bat`, `installer/BubuOS.iss`, `docs/BubuOS-Setup.exe`, `docs/BackgroundVideo.mp4`, and `docs/*.jpg`) is **closed-source and NOT covered by MIT**.  
> `build\BLAST UI.exe` in this package is an **original MIT-licensed native Direct3D 11 Glass Shader Host** (`src/main.cpp`) that runs the real MIT-licensed `shader/glass.hlsl` natively on Windows — it does **not** patch, copy, or redistribute `BubuOS-Setup.exe`, and it is **not** the closed-source taskbar-replacement shell. See [NOTICE.md](NOTICE.md) and [VERIFICATION-REPORT.md](VERIFICATION-REPORT.md).

## Identity

| Field | Value |
|---|---|
| Product Name | `BLAST UI` |
| Developer / Company | `Udaykiran Jammula` |
| Full Identity | `BLAST UI by Udaykiran Jammula` |
| Live Website | https://blast-ui.vercel.app (also https://blast-ui-morax.vercel.app) |
| Minimal WebGL 2 Example | https://blast-ui.vercel.app/example.html |
| Native Executable | `build\BLAST UI.exe` (MIT Direct3D 11 Liquid Glass Studio, v2.0.0) |
| Installer | `[BLAST-UI-Setup.exe](https://github.com/Udaykiranjammula-alpha/BLAST-UI/releases/download/v2.0.0/BLAST-UI-Setup.exe) (Inno Setup 6.7.3, v2.0.0.0) |
| Installer SHA-256 | `3d408dd092c75c183e36e5383d5c0e1f042f6e0e726810bdf688a5f849c247b6` |
| Upstream Shader Basis | BubuOS `1.8.0` (`3fd858d5a5d1ab0b87217a80344f5d6ed0316f98`, MIT License) |
| License | MIT (see [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md)) |

## What Is Included

- `src/main.cpp` — Original MIT-licensed Win32 + Direct3D 11 Glass Shader Host (drag glass, keys `1`–`4` presets: Slab / Water drop / Frosted / Prism, right-click menu, live `glass.hlsl` hot-reload, About dialog, `--self-test` GPU/WARP verification flag)
- `shader/glass.hlsl` — Rebranded header, **unchanged** HLSL liquid-glass shader math (Direct3D 11, `VSMain` + `PSMain`)
- `build/glass_vs.cso`, `build/glass_ps.cso` — Compiled DXBC shader bytecode (identical SHA-256 to upstream shader)
- `build/BLAST-UI.res` — Compiled Windows resource file (`assets/blast-ui.ico` + `VERSIONINFO`)
- `build/BLAST UI.exe` — Compiled native Direct3D 11 Glass Shader Host
- `build/BLAST-UI-Setup.exe` — Compiled Inno Setup 6 installer (Desktop & Start Menu shortcuts, clean uninstall)
- `docs/glass.js`, `docs/index.html`, `docs/blast-ui-icon.png` — Rebranded interactive WebGL 2 liquid-glass playground
- `examples/web.html` — Minimal WebGL 2 shader example (with `Flow` UBO + `gSdf` binding fix)
- `tools/build_web.py` — HLSL → WebGL 2 translation script (verified runnable with `glslangValidator` 16.7.0 + `spirv-cross`)
- `assets/blast-ui.ico`, `assets/blast-ui-icon.png` — Original multi-resolution icon (`16`–`256` px, 32-bpp)
- `resources/BLAST-UI.rc`, `installer/BLAST-UI.iss`, `BLAST-UI-BUILD.bat` — Complete one-command build & packaging pipeline
- `BUILD-INSTRUCTIONS.md`, `VERIFICATION-REPORT.md` — Build guide and honest verification report

## Quick Start

### Build Everything (One Command)
```bat
BLAST-UI-BUILD.bat
```
Builds `glass_vs.cso`, `glass_ps.cso`, `BLAST-UI.res`, `BLAST UI.exe`, and `BLAST-UI-Setup.exe` inside `build/`.

### Run Automated Shader Host Self-Test
```bat
"build\BLAST UI.exe" --self-test
```

### Preview the WebGL 2 Demo
```bat
python -m http.server 8080
```
Open `http://localhost:8080/docs/index.html` or `http://localhost:8080/examples/web.html`.

## Credits

- **BLAST UI** rebranding, native D3D11 shader host, icon, build pipeline, installer, and docs: **Udaykiran Jammula**
- Original MIT-licensed liquid-glass shader and web demo: **[hellomyfriend19](https://github.com/Hellomyfriend19/BubuOS)** (Copyright © 2026)
- Independent project, not affiliated with or endorsed by Microsoft.

