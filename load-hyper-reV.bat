@echo off
REM ==========================================================================
REM  Loader (fixed): quoted paths, size checks, existing-backup reuse,
REM  automatic rollback. Takes effect on next reboot.
REM  Undo at any time: fix-boot.bat
REM ==========================================================================
setlocal EnableExtensions
title hyper-reV load

net session >nul 2>&1
if errorlevel 1 (
    echo [!] Run as administrator.
    pause
    exit /b 1
)

set "SRC=%~dp0"
if not exist "%SRC%uefi-boot.efi" set "SRC=%~dp0build\hv\"
if not exist "%SRC%uefi-boot.efi" goto missing
if not exist "%SRC%hyperv-attachment.dll" goto missing

mountvol Z: /S >nul 2>&1
if errorlevel 1 (
    echo [-] mountvol Z: /S failed.
    pause
    exit /b 1
)

set "BOOT=Z:\EFI\Microsoft\Boot"
if not exist "%BOOT%\bootmgfw.efi" (
    echo [-] %BOOT%\bootmgfw.efi not found - run fix-boot.bat first.
    goto fail
)

set "CUR=0"
for %%F in ("%BOOT%\bootmgfw.efi") do set "CUR=%%~zF"
for %%F in ("%BOOT%\bootmgfw.original.efi") do set "BAK=%%~zF"
echo [i] bootmgfw.efi        : %CUR% bytes
if defined BAK echo [i] bootmgfw.original : %BAK% bytes

REM under 500 KB means it is already our uefi-boot.efi
if %CUR% LSS 500000 (
    if defined BAK (
        echo [i] hyper-reV is already installed on the ESP. Nothing to do.
        goto done
    )
    echo [-] bootmgfw.efi is tiny and there is no backup. Run fix-boot.bat first.
    goto fail
)

if defined BAK goto install

echo [*] Backing up original bootmgfw.efi ...
attrib -s -h -r "%BOOT%\bootmgfw.efi" >nul 2>&1
copy /y "%BOOT%\bootmgfw.efi" "%BOOT%\bootmgfw.original.efi" >nul
if errorlevel 1 goto rollback
for %%F in ("%BOOT%\bootmgfw.original.efi") do set "BAK=%%~zF"
if %BAK% LSS 500000 (
    echo [-] backup came out tiny - aborting, nothing changed.
    goto rollback
)

:install
echo [*] Installing uefi-boot.efi ...
attrib -s -h -r "%BOOT%\bootmgfw.efi" >nul 2>&1
copy /y "%SRC%uefi-boot.efi" "%BOOT%\bootmgfw.efi" >nul
if errorlevel 1 goto rollback

echo [*] Installing hyperv-attachment.dll ...
copy /y "%SRC%hyperv-attachment.dll" "%BOOT%\hyperv-attachment.dll" >nul
if errorlevel 1 goto rollback

bcdedit /set hypervisorlaunchtype auto >nul
echo.
echo [+] hyper-reV will load at next boot.
echo     If Windows does not start, run fix-boot.bat from Windows or WinRE.
goto done

:rollback
echo [-] install failed - rolling back ...
if exist "%BOOT%\bootmgfw.original.efi" copy /y "%BOOT%\bootmgfw.original.efi" "%BOOT%\bootmgfw.efi" >nul 2>&1
if exist "%BOOT%\bootmgfw.original.efi" del /f /q "%BOOT%\bootmgfw.original.efi" >nul 2>&1
echo [-] original loader restored. Nothing was changed.
goto fail

:missing
echo [-] uefi-boot.efi / hyperv-attachment.dll not found next to this script.
goto fail

:done
mountvol Z: /D >nul 2>&1
pause
exit /b 0

:fail
mountvol Z: /D >nul 2>&1
pause
exit /b 1
