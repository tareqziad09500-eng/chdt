@echo off
REM ==========================================================================
REM  HVR boot repair - restores the original Windows bootmgfw.efi.
REM  Right click -> "Run as administrator".
REM  Touches only the EFI System Partition; no user data is modified.
REM ==========================================================================
setlocal EnableExtensions
title HVR boot repair

net session >nul 2>&1
if errorlevel 1 (
    echo [!] This file must be run as administrator.
    echo     Right click fix-boot.bat -^> Run as administrator.
    pause
    exit /b 1
)

echo [*] Mounting EFI System Partition as Z: ...
mountvol Z: /S >nul 2>&1
if errorlevel 1 (
    echo [-] mountvol Z: /S failed. Run fix-boot.bat from an elevated prompt,
    echo     or mount the ESP manually with diskpart ^(assign letter=Z^).
    pause
    exit /b 1
)

set "ESP=Z:\EFI\Microsoft\Boot"
if not exist "%ESP%\bootmgfw.efi" if not exist "%ESP%\bootmgfw.original.efi" set "ESP=Z:\EFI\Boot"

if not exist "%ESP%\bootmgfw.original.efi" if not exist "%ESP%\bootmgfw.efi" goto rebuild

set "BSIZE=0"
if exist "%ESP%\bootmgfw.efi" for %%F in ("%ESP%\bootmgfw.efi") do set "BSIZE=%%~zF"
echo [i] bootmgfw.efi        : %BSIZE% bytes
if exist "%ESP%\bootmgfw.original.efi" for %%F in ("%ESP%\bootmgfw.original.efi") do echo [i] bootmgfw.original : %%~zF bytes

REM The real Windows loader is ~1.5-3 MB. Anything under 500 KB is not it
REM (hyper-reV's uefi-boot.efi is ~24 KB).
if %BSIZE% GEQ 500000 (
    echo [+] bootmgfw.efi already looks like the real Windows loader.
    goto cleanup
)

if exist "%ESP%\bootmgfw.original.efi" goto dorestore
goto rebuild

:dorestore
echo [*] Restoring original bootmgfw.efi from backup ...
attrib -s -h -r "%ESP%\bootmgfw.efi" >nul 2>&1
copy /y "%ESP%\bootmgfw.original.efi" "%ESP%\bootmgfw.efi" >nul
if errorlevel 1 goto fail
echo [+] restored.
goto cleanup

:rebuild
echo [*] No usable backup found - rebuilding boot files with bcdboot ...
if not exist "%SystemRoot%\System32\bcdboot.exe" goto fail
"%SystemRoot%\System32\bcdboot.exe" C:\Windows /s Z: /f UEFI
if errorlevel 1 goto fail
echo [+] bcdboot done.
goto cleanup

:cleanup
if exist "%ESP%\hyperv-attachment.dll" del /f /q "%ESP%\hyperv-attachment.dll" >nul 2>&1
attrib -s -h -r "%ESP%\bootmgfw.efi" >nul 2>&1
mountvol Z: /D >nul 2>&1
echo.
echo [+] Done. Reboot - Windows will start from its own loader again.
pause
exit /b 0

:fail
echo.
echo [-] Repair failed. Use a Windows recovery prompt and run:
echo     mountvol Z: /S
echo     copy /y "%ESP%\bootmgfw.original.efi" "%ESP%\bootmgfw.efi"
echo     bcdboot C:\Windows /s Z: /f UEFI
pause
exit /b 1
