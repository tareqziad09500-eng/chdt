@echo off
REM Runs the hypercall self-test against the running game and keeps the window open.
setlocal
cd /d "%~dp0"
set "EXE=%~dp0build\Release\HVR-cheat.exe"
if not exist "%EXE%" if exist "%~dp0HVR-cheat.exe" set "EXE=%~dp0HVR-cheat.exe"
if not exist "%EXE%" (
    echo HVR-cheat.exe not found in build\Release. Run build.bat first.
    pause
    exit /b 1
)
"%EXE%" --hv-selftest
echo.
echo exit code: %errorlevel%
pause
