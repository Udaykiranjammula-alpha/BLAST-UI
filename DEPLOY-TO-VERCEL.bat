@echo off
setlocal
echo ============================================================
echo   BLAST UI by Udaykiran Jammula - Deploy to Vercel (Full)
echo ============================================================
echo.
cd /d "%~dp0"
where vercel >nul 2>nul
if errorlevel 1 (
    set "VC=npx --yes vercel@latest"
) else (
    set "VC=vercel"
)
echo [INFO] Deploying BLAST UI (including BLAST-UI-Setup.exe and ZIP package)...
call %VC% deploy --prod --yes --scope morax --project blast-ui
exit /b %errorlevel%
