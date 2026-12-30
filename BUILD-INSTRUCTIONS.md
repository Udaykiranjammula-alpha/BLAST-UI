# Build Instructions — BLAST UI by Udaykiran Jammula

## Installed Local Toolchain (Verified)

| Tool | Location | Purpose |
|---|---|---|
| Visual Studio Build Tools (`14.44.35207`) | `F:\app\ZOR-LENS\.tools\vsbuildtools` | Compiles `src\main.cpp` → `build\BLAST UI.exe` |
| Windows 10 SDK (`10.0.26100.0`) | `C:\Program Files (x86)\Windows Kits\10` | `fxc.exe` (HLSL → DXBC) & `rc.exe` (`BLAST-UI.rc` → `.res`) |
| Inno Setup 6 (`6.7.3`) | `%LOCALAPPDATA%\Programs\Inno Setup 6\ISCC.exe` | Compiles `installer\BLAST-UI.iss` → `build\BLAST-UI-Setup.exe` |
| `glslangValidator.exe` (`16.7.0`) | `%LOCALAPPDATA%\BLAST-UI-Tools\bin` (on User PATH) | HLSL → SPIR-V for `tools\build_web.py` |
| `spirv-cross.exe` | `%LOCALAPPDATA%\BLAST-UI-Tools\bin` (on User PATH) | SPIR-V → WebGL 2 GLSL for `tools\build_web.py` |
| Python 3.13 | System PATH | Runs `tools\build_web.py` and local HTTP preview server |

## 1. One-Command Full Build

From `BLAST-UI/`, run:

```bat
BLAST-UI-BUILD.bat
```

Outputs produced in `build/`:
- `glass_vs.cso` (`vs_5_0`, entry `VSMain`)
- `glass_ps.cso` (`ps_5_0`, entry `PSMain`)
- `BLAST-UI.res` (multi-resolution `blast-ui.ico` + `VERSIONINFO`)
- `BLAST UI.exe` (native Direct3D 11 Glass Shader Host, MIT License)
- `BLAST-UI-Setup.exe` (Inno Setup 6 installer with Desktop & Start Menu shortcuts)

## 2. Regenerate `docs/glass.js` (Optional)

Both `glslangValidator.exe` and `spirv-cross.exe` are installed in `%LOCALAPPDATA%\BLAST-UI-Tools\bin` (and added to User PATH).

```bat
BLAST-UI-BUILD.bat --regen-web-shader
```

> **Note:** Upstream `shader/glass.hlsl` (`main`, `PSMain`) does not include the `Flow` metaball uniform block that the prebuilt `docs/glass.js` contains for merging the slab and drop in `docs/index.html`. By default, `BLAST-UI-BUILD.bat` preserves the `Flow`-enabled `docs/glass.js` and only overwrites it if you explicitly pass `--regen-web-shader`.

## 3. Run & Verify

- **Automated D3D11 smoke test:**
  ```bat
  "build\BLAST UI.exe" --self-test
  ```
  Exits `0` after creating a D3D11 (or WARP) device, binding `glass_vs.cso`/`glass_ps.cso`, rendering one frame, and confirming non-empty pixel output.

- **Interactive native app:** Double-click `build\BLAST UI.exe` (or install via `build\BLAST-UI-Setup.exe`). Drag the glass slab, press `1`–`4` for presets, right-click for menu, press `F1` for About, or edit/save `glass.hlsl` next to the EXE for live hot-reload.

- **WebGL 2 browser demo:**
  ```bat
  python -m http.server 8080
  ```
  Open `http://localhost:8080/docs/index.html` or `http://localhost:8080/examples/web.html`.
