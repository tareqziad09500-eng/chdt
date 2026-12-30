# Builds hyper-reV for this machine: submodules -> EDK-II libs -> uefi-boot + hyperv-attachment.
# Run as a normal user. Only load-hyper-reV.bat needs admin.
#
#   powershell -ExecutionPolicy Bypass -File build-hv.ps1
#   powershell -ExecutionPolicy Bypass -File build-hv.ps1 -Arch AMD
#
# The usermode debugger is intentionally not built: it pulls keystone/CLI11 and
# this project talks to the hypervisor directly. Only two artifacts matter.
param(
    [ValidateSet('Auto', 'INTEL', 'AMD')] [string]$Arch = 'Auto',
    [switch]$SkipSubmodules,
    [switch]$SkipEdk
)

$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$hv   = [IO.Path]::GetFullPath((Join-Path $here '..\hyper-reV'))
$out  = Join-Path $here 'build\hv'

if (-not (Test-Path (Join-Path $hv 'hyperv-attachment'))) {
    throw "hyper-reV not found at $hv. Clone it next to HVR first."
}

function Find-Nasm {
    $candidates = @( @(
        (Get-Command nasm.exe -ErrorAction SilentlyContinue).Source,
        (Join-Path $env:ProgramFiles 'NASM\nasm.exe'),
        (Join-Path ${env:ProgramFiles(x86)} 'NASM\nasm.exe'),
        'C:\mingw64\bin\nasm.exe'
    ) | Where-Object { $_ -and (Test-Path $_) } )

    if ($candidates.Count -eq 0) { throw 'NASM not found. Install it (winget install NASM.NASM).' }
    $env:NASM_PREFIX = (Split-Path -Parent $candidates[0]).TrimEnd('\') + '\'
    Write-Host "NASM  : $($candidates[0])"
}

function Find-MSBuild {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path $vswhere)) { throw 'vswhere.exe missing. Install VS with Desktop development with C++.' }

    $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $vs) { throw 'No Visual Studio C++ toolset found.' }

    $msbuild = Join-Path $vs 'MSBuild\Current\Bin\amd64\MSBuild.exe'
    if (-not (Test-Path $msbuild)) { throw "MSBuild not found at $msbuild" }
    Write-Host "VS    : $vs"
    return $msbuild
}

function Resolve-Arch {
    if ($Arch -ne 'Auto') { return $Arch }
    $vendor = (Get-ItemProperty 'HKLM:\HARDWARE\DESCRIPTION\System\CentralProcessor\0').VendorIdentifier
    if ($vendor -match 'AMD') { return 'AMD' }
    return 'INTEL'
}

function Set-Arch([string]$which) {
    $path = Join-Path $hv 'hyperv-attachment\src\arch\current.hpp'
    $text = Get-Content $path -Raw
    $text = $text -replace '(?m)^\s*//?\s*#define ARCH_INTEL', '//#define ARCH_INTEL'
    $text = $text -replace '(?m)^\s*//?\s*#define ARCH_AMD',   '//#define ARCH_AMD'
    if ($which -eq 'AMD') { $text = $text -replace '//#define ARCH_AMD', '#define ARCH_AMD' }
    else                   { $text = $text -replace '//#define ARCH_INTEL', '#define ARCH_INTEL' }
    Set-Content $path -Value $text -NoNewline
    Write-Host "arch  : $which"
}

# MSVC 19.4x cannot parse `cstd::same_as<struct ::slat_violation>` inside the
# arch_backend concept. The type is already declared in defs.hpp, so the
# elaborated-type-specifier is redundant. Patch is one-way and idempotent.
function Patch-Sources {
    $path = Join-Path $hv 'hyperv-attachment\src\arch\arch.hpp'
    $text = Get-Content $path -Raw
    if ($text -match 'same_as<struct ::slat_violation>') {
        $text = $text -replace 'cstd::same_as<struct ::slat_violation>', 'cstd::same_as<::slat_violation>'
        Set-Content $path -Value $text -NoNewline
        Write-Host 'patched arch.hpp (MSVC concept parse)'
    }
}

function Build([string]$msbuild, [string]$project) {
    # v145 in the attachment project is VS 18; VS 2022's v143 builds the same
    # code. SolutionDir is passed because OutDir is $(SolutionDir)\build\$(Configuration).
    # Trailing backslash doubled: PowerShell/CRT would otherwise treat \" as a
    # literal quote and fold the remaining switches into SolutionDir (path has
    # a space on this machine).
    $sol = $hv.TrimEnd('\')
    & $msbuild $project /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v143 `
        "/p:SolutionDir=$sol\\" /m /v:minimal /nologo
    if ($LASTEXITCODE -ne 0) { throw "build failed: $project" }
}

Find-Nasm
$msbuild = Find-MSBuild
Set-Arch (Resolve-Arch)
Patch-Sources

if (-not $SkipSubmodules) {
    Write-Host 'submodules...'
    Push-Location $hv
    try {
        git submodule update --init --depth 1
        git -C vendor/visual-uefi submodule update --init --depth 1 edk2 openssl
    } finally { Pop-Location }
}

if (-not $SkipEdk) {
    Write-Host 'EDK-II libraries...'
    & $msbuild (Join-Path $hv 'vendor\visual-uefi\EDK-II\EDK-II.sln') `
        /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v143 /m /v:minimal /nologo
    if ($LASTEXITCODE -ne 0) { throw 'EDK-II build failed' }
}

Write-Host 'hyper-reV modules...'
Build $msbuild (Join-Path $hv 'hyperv-attachment\hyperv-attachment.vcxproj')
Build $msbuild (Join-Path $hv 'uefi-boot\uefi-boot.vcxproj')

New-Item -ItemType Directory -Force -Path $out | Out-Null
foreach ($f in 'uefi-boot.efi', 'hyperv-attachment.dll') {
    $src = Join-Path $hv "build\Release\$f"
    if (-not (Test-Path $src)) { throw "missing build output: $src" }
    Copy-Item $src $out -Force
}
Copy-Item (Join-Path $here 'load-hyper-reV.bat') $out -Force   # quoted, rollback-safe loader

Write-Host ''
Write-Host "artifacts: $out"
Write-Host 'next: run build\hv\load-hyper-reV.bat as administrator, then reboot.'
Write-Host 'then: build\Release\HVR-cheat.exe --hv-selftest with the game running.'
