# Licensing & Attribution Notice — BLAST UI

**BLAST UI by Udaykiran Jammula** incorporates and rebrands only the **MIT-licensed** components from the upstream [BubuOS repository](https://github.com/Hellomyfriend19/BubuOS) (tag `1.8.0`, commit `3fd858d5a5d1ab0b87217a80344f5d6ed0316f98`):

- `shader/glass.hlsl` — Direct3D 11 liquid-glass HLSL shader
- `docs/glass.js` — WebGL 2 translation of `shader/glass.hlsl` (`PSMain`)
- `docs/index.html` — Interactive WebGL 2 glass shader showcase page
- `examples/web.html` — Minimal WebGL 2 shader usage example
- `tools/build_web.py` — HLSL-to-WebGL 2 translation helper script

Upstream MIT copyright notice (preserved verbatim in [LICENSE](LICENSE)):

> Copyright (c) 2026 hellomyfriend19

BLAST UI rebranding modifications, new icon assets (`assets/blast-ui.ico`, `assets/blast-ui-icon.png`, `docs/blast-ui-icon.png`), native Direct3D 11 glass shader host (`src/main.cpp` → `BLAST UI.exe`), build script (`BLAST-UI-BUILD.bat`), resource file (`resources/BLAST-UI.rc`), Inno Setup script (`installer/BLAST-UI.iss` → `BLAST-UI-Setup.exe`), and documentation updates:

> Copyright (c) 2026 Udaykiran Jammula (MIT License)

## What Is NOT Covered by MIT (Not Included or Modified)

Per the upstream `NOTICE.md`, the MIT License **does not cover**:

- The native BubuOS Windows desktop application and its installer (`docs/BubuOS-Setup.exe`)
- The upstream background video (`docs/BackgroundVideo.mp4`)
- Upstream screenshots, artwork, and icon images in `docs/` (`icon.png`, `screenshot.jpg`, `readme/*`)

The native Windows C++ application source code (`*.cpp`, `*.h`, `build.bat`, `installer/BubuOS.iss`, `gen_res.py`, etc.) is **not published** in the upstream GitHub repository. Accordingly, this BLAST UI package **does not modify, patch, repackage, or redistribute** any closed-source upstream binary, video, or screenshot.
