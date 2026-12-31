@echo off
setlocal enabledelayedexpansion

echo ============================================================
echo   BLAST UI by Udaykiran Jammula - Full Build Script
echo ============================================================
echo.

set "ROOT=%~dp0"
set "SHADER=%ROOT%shader\glass.hlsl"
set "OUTDIR=%ROOT%build"
if not exist "%OUTDIR%" mkdir "%OUTDIR%"

rem Add local BLAST-UI-Tools bin if present (glslangValidator + spirv-cross)
if exist "%LOCALAPPDATA%\BLAST-UI-Tools\bin" (
    set "PATH=%LOCALAPPDATA%\BLAST-UI-Tools\bin;%PATH%"
)

rem 1. Locate Windows SDK x64 fxc.exe and rc.exe
set "FXC="
for /f "delims=" %%F in ('where fxc.exe 2^>nul') do if not defined FXC set "FXC=%%F"
if not defined FXC (
    for /f "delims=" %%F in ('dir /b /s "C:\Program Files (x86)\Windows Kits\10\bin\fxc.exe" 2^>nul ^| findstr /i "\\x64\\fxc.exe"') do set "FXC=%%F"
)
if not defined FXC (
    echo [ERROR] fxc.exe not found. Install Windows 10/11 SDK.
    exit /b 1
)

echo [INFO] Compiling VSMain (vs_5_0)...
"%FXC%" /nologo /T vs_5_0 /E VSMain /O3 /Fo "%OUTDIR%\glass_vs.cso" "%SHADER%"
if errorlevel 1 exit /b 1

echo [INFO] Compiling PSMain (ps_5_0)...
"%FXC%" /nologo /T ps_5_0 /E PSMain /O3 /Fo "%OUTDIR%\glass_ps.cso" "%SHADER%"
if errorlevel 1 exit /b 1

rem 2. Compile Windows resource (icon + VERSIONINFO)
set "RC="
for /f "delims=" %%R in ('where rc.exe 2^>nul') do if not defined RC set "RC=%%R"
if not defined RC (
    for /f "delims=" %%R in ('dir /b /s "C:\Program Files (x86)\Windows Kits\10\bin\rc.exe" 2^>nul ^| findstr /i "\\x64\\rc.exe"') do set "RC=%%R"
)
set "WININC="
for /d %%D in ("C:\Program Files (x86)\Windows Kits\10\Include\10.*") do set "WININC=%%D"
if not defined RC (
    echo [ERROR] rc.exe not found. Install Windows 10/11 SDK.
    exit /b 1
)
echo [INFO] Compiling Windows resource (BLAST-UI.rc)...
"%RC%" /nologo /i "%WININC%\um" /i "%WININC%\shared" /i "%WININC%\ucrt" /fo "%OUTDIR%\BLAST-UI.res" "%ROOT%resources\BLAST-UI.rc"
if errorlevel 1 exit /b 1

rem 3. Build native Direct3D 11 shader host: BLAST UI.exe
set "VCVARS="
set "VSWHERE=C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" set "VSWHERE=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :novcvars
for /f "usebackq tokens=*" %%I in (`"%VSWHERE%" -all -products * -property installationPath`) do (
    if exist "%%I\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%%I\VC\Auxiliary\Build\vcvars64.bat"
)
:novcvars
if not defined VCVARS (
    echo [ERROR] Visual Studio Build Tools vcvars64.bat not found.
    exit /b 1
)
echo [INFO] Building BLAST UI.exe (MSVC C++17 / Direct3D 11)...
call "%VCVARS%" >nul 2>&1
if errorlevel 1 exit /b 1
cl.exe /nologo /O2 /EHsc /std:c++17 /W3 /MD /DUNICODE /D_UNICODE "%ROOT%src\main.cpp" /Fo"%OUTDIR%\main.obj" /Fe"%OUTDIR%\BLAST UI.exe" /link /SUBSYSTEM:WINDOWS "%OUTDIR%\BLAST-UI.res" d3d11.lib dxgi.lib d2d1.lib dwrite.lib dcomp.lib d3dcompiler.lib dwmapi.lib comctl32.lib ole32.lib uuid.lib windowscodecs.lib wininet.lib winhttp.lib dxva2.lib user32.lib gdi32.lib shell32.lib advapi32.lib
if errorlevel 1 exit /b 1

rem 4. Optional: regenerate docs/glass.js only when explicitly requested with --regen-web-shader
if /i "%~1"=="--regen-web-shader" (
    echo [INFO] Regenerating docs\glass.js via tools\build_web.py...
    python "%ROOT%tools\build_web.py"
    if errorlevel 1 exit /b 1
) else (
    where glslangValidator >nul 2>nul
    set "HG=!errorlevel!"
    where spirv-cross >nul 2>nul
    set "HS=!errorlevel!"
    if "!HG!"=="0" if "!HS!"=="0" (
        echo [INFO] glslangValidator and spirv-cross available. Keeping Flow-enabled docs\glass.js [pass --regen-web-shader to overwrite].
    )
)

rem 5. Build Inno Setup 6 installer: BLAST-UI-Setup.exe
set "ISCC="
if exist "%LOCALAPPDATA%\Programs\Inno Setup 6\ISCC.exe" set "ISCC=%LOCALAPPDATA%\Programs\Inno Setup 6\ISCC.exe"
if not defined ISCC if exist "C:\Program Files (x86)\Inno Setup 6\ISCC.exe" set "ISCC=C:\Program Files (x86)\Inno Setup 6\ISCC.exe"
if not defined ISCC if exist "%ProgramFiles%\Inno Setup 6\ISCC.exe" set "ISCC=%ProgramFiles%\Inno Setup 6\ISCC.exe"
if not defined ISCC for /f "delims=" %%C in ('where iscc.exe 2^>nul') do if not defined ISCC set "ISCC=%%C"
if not defined ISCC goto :noiscc
echo [INFO] Compiling installer\BLAST-UI.iss with Inno Setup 6...
"%ISCC%" /Q "%ROOT%installer\BLAST-UI.iss"
if errorlevel 1 exit /b 1
goto :donebuild
:noiscc
echo [WARN] Inno Setup 6 ISCC.exe not found; skipping BLAST-UI-Setup.exe.
:donebuild

echo.
echo [SUCCESS] Built artifacts in %OUTDIR%:
if exist "%OUTDIR%\glass_vs.cso"       echo   - glass_vs.cso
if exist "%OUTDIR%\glass_ps.cso"       echo   - glass_ps.cso
if exist "%OUTDIR%\BLAST-UI.res"       echo   - BLAST-UI.res
if exist "%OUTDIR%\BLAST UI.exe"       echo   - BLAST UI.exe
if exist "%OUTDIR%\BLAST-UI-Setup.exe" echo   - BLAST-UI-Setup.exe
exit /b 0
