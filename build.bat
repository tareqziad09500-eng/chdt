@echo off
REM Builds sw3yx-launcher and sw3yx-cheat (x64 Release) into HVR\build\Release.
REM vswhere locates the VS install, so no hardcoded path is needed.
setlocal EnableExtensions

set "PROJ=%~dp0"
set "VSWHERE=C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" set "VSWHERE=C:\Program Files\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo ERROR: vswhere.exe not found. Install Visual Studio with "Desktop development with C++".
    exit /b 1
)

set "VSTXT=%TEMP%\hvr_vs_path.txt"
"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%VSTXT%"
set /p VS=<"%VSTXT%"
del "%VSTXT%" >nul 2>&1

if not defined VS (
    echo ERROR: no Visual Studio with the C++ toolset found.
    exit /b 1
)

set "MSBUILD=%VS%\MSBuild\Current\Bin\amd64\MSBuild.exe"
if not exist "%MSBUILD%" (
    echo ERROR: MSBuild not found at "%MSBUILD%"
    exit /b 1
)

echo Using "%VS%"
echo.

"%MSBUILD%" "%PROJ%launcher\HVR-launcher.vcxproj" /p:Configuration=Release /p:Platform=x64 /m /v:minimal
if errorlevel 1 goto fail

"%MSBUILD%" "%PROJ%cheat\HVR-cheat.vcxproj" /p:Configuration=Release /p:Platform=x64 /m /v:minimal
if errorlevel 1 goto fail

echo.
echo BUILD SUCCEEDED
echo   %PROJ%build\Release\sw3yx-launcher.exe
echo   %PROJ%build\Release\sw3yx-cheat.exe
exit /b 0

:fail
echo.
echo BUILD FAILED
exit /b 1
