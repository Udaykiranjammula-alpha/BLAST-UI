# Contributing to BLAST UI

Thank you for contributing to **BLAST UI by Udaykiran Jammula**!

## Development Workflow
1. Fork and clone the repository.
2. Run `BLAST-UI-BUILD.bat` on Windows (requires Visual Studio Build Tools with C++, Windows 10/11 SDK, and Inno Setup 6) to verify:
   - `build\glass_vs.cso` & `build\glass_ps.cso`
   - `build\BLAST-UI.res`
   - `build\BLAST UI.exe`
   - `build\BLAST-UI-Setup.exe`
3. Run `"build\BLAST UI.exe" --self-test` and confirm exit code `0`.
4. Preview `docs/index.html` and `docs/example.html` with `python -m http.server 8080` and confirm zero console errors.

## Licensing Rules
- Preserve `LICENSE` (`Copyright (c) 2026 hellomyfriend19`) and `NOTICE.md`.
- Do **not** commit or redistribute closed-source upstream binaries (`BubuOS-Setup.exe`), videos, or screenshots from upstream `docs/`.
- Keep all contributions compatible with the MIT License.
