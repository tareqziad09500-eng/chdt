@echo off
REM ==========================================================================
REM  Pre-flight: saves the real bootmgfw.efi into HVR\work\bootmgfw.efi so we
REM  can check whether hyper-reV's signatures match this Windows build.
REM  Read-only on the ESP. Run as administrator.
REM ==========================================================================
setlocal EnableExtensions
title HVR preflight

net session >nul 2>&1
if errorlevel 1 (
    echo [!] Run as administrator.
    pause
    exit /b 1
)

set "OUT=%~dp0work"
if not exist "%OUT%" mkdir "%OUT%"

mountvol Z: /S >nul 2>&1
if errorlevel 1 (
    echo [-] mountvol Z: /S failed.
    pause
    exit /b 1
)

set "B=Z:\EFI\Microsoft\Boot"
set "SRC="
if exist "%B%\bootmgfw.original.efi" set "SRC=%B%\bootmgfw.original.efi"
if not defined SRC if exist "%B%\bootmgfw.efi" set "SRC=%B%\bootmgfw.efi"

if not defined SRC (
    echo [-] no bootmgfw found on ESP.
    goto end
)

copy /y "%SRC%" "%OUT%\bootmgfw.efi" >nul
echo [i] source            : %SRC%
if exist "%B%\bootmgfw.efi" for %%F in ("%B%\bootmgfw.efi") do echo [i] bootmgfw.efi    : %%~zF bytes
if exist "%B%\bootmgfw.original.efi" for %%F in ("%B%\bootmgfw.original.efi") do echo [i] bootmgfw.original : %%~zF bytes
if exist "%B%\hyperv-attachment.dll" echo [i] hyperv-attachment.dll : present on ESP
if not exist "%B%\hyperv-attachment.dll" echo [i] hyperv-attachment.dll : absent
if exist "%B%\bootmgfw.original.efi" echo [i] state : hyper-reV installed
if not exist "%B%\bootmgfw.original.efi" echo [i] state : clean (original bootmgfw.efi)
for %%F in ("%OUT%\bootmgfw.efi") do echo [i] saved to work\bootmgfw.efi (%%~zF bytes)

:end
mountvol Z: /D >nul 2>&1
pause
