<#
.SYNOPSIS
  Native Windows toolchain preflight (MG-002). Discovers Visual Studio via vswhere, MSVC, Windows SDK,
  CMake, Git and Qt kits without hardcoded developer paths; writes a JSON report.
.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts/preflight.ps1 -Out .autonomy/toolchain.json
#>
param([string]$Out = '')
$ErrorActionPreference = 'Stop'
$report = [ordered]@{ generated_utc = (Get-Date).ToUniversalTime().ToString('o'); ok = $true; problems = @() }
function Add-Problem([string]$m) { $script:report.ok = $false; $script:report.problems += $m }

if (-not [Environment]::Is64BitOperatingSystem) { Add-Problem 'Windows x64 required' }
$report.os = [Environment]::OSVersion.VersionString

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (Test-Path $vswhere) {
    $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $report.visual_studio = [ordered]@{
        path = $vsPath
        version = (& $vswhere -latest -products * -property catalog_productDisplayVersion)
        name = (& $vswhere -latest -products * -property displayName)
    }
    if ($vsPath) {
        $msvc = Get-ChildItem (Join-Path $vsPath 'VC\Tools\MSVC') -Directory -ErrorAction SilentlyContinue | Sort-Object Name -Descending | Select-Object -First 1
        $report.msvc_toolset = if ($msvc) { $msvc.Name } else { $null }
        if (-not $msvc) { Add-Problem 'MSVC x64 tools not found in Visual Studio installation' }
    } else { Add-Problem 'No Visual Studio with C++ x64 tools found' }
} else { Add-Problem 'vswhere.exe not found (install Visual Studio 2022/2026 with Desktop development with C++)' }

$sdkRoot = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10\Include'
$report.windows_sdks = @(Get-ChildItem $sdkRoot -Directory -ErrorAction SilentlyContinue | ForEach-Object Name)
if ($report.windows_sdks.Count -eq 0) { Add-Problem 'Windows 10/11 SDK not found' }

foreach ($tool in 'cmake', 'git') {
    $cmd = Get-Command $tool -ErrorAction SilentlyContinue
    $report[$tool] = if ($cmd) { ((& $tool --version) | Select-Object -First 1) } else { $null }
    if (-not $cmd) { Add-Problem "$tool not on PATH" }
}
if ($report.cmake -match '(\d+)\.(\d+)') { if ([int]$Matches[1] -lt 3 -or ([int]$Matches[1] -eq 3 -and [int]$Matches[2] -lt 25)) { Add-Problem 'CMake >= 3.25 required' } }

# Qt kits: explicit env first, then default installer root on the system drive.
$kits = @()
foreach ($v in @($env:QTDIR, $env:MIDIGENESIS_QT_DIR)) { if ($v -and (Test-Path (Join-Path $v 'lib\cmake\Qt6\Qt6Config.cmake'))) { $kits += $v } }
$qtRoot = Join-Path $env:SystemDrive 'Qt'
if (Test-Path $qtRoot) {
    $kits += Get-ChildItem $qtRoot -Directory -Filter '6.*' | ForEach-Object { Get-ChildItem $_.FullName -Directory } |
        Where-Object { Test-Path (Join-Path $_.FullName 'lib\cmake\Qt6\Qt6Config.cmake') } | ForEach-Object FullName
}
$report.qt_kits = @($kits | ForEach-Object {
    $abi = if ($_ -match 'mingw') { 'mingw (refused)' } elseif ($_ -match 'msvc20\d\d_64') { 'msvc-x64' } else { 'unknown' }
    [ordered]@{ path = $_; abi = $abi; windeployqt = (Test-Path (Join-Path $_ 'bin\windeployqt.exe')) }
})
if (-not ($report.qt_kits | Where-Object { $_.abi -eq 'msvc-x64' })) { Add-Problem 'No Qt 6 MSVC x64 kit found (core-only preset still works)' }

$gpu = Get-CimInstance Win32_VideoController -ErrorAction SilentlyContinue | ForEach-Object Name
$report.gpus = @($gpu)
$report.optional_gpu_note = 'GPU is optional; the core requires none.'
$report.wsl_used = $false
$report.disk_free_gb = [math]::Round((Get-PSDrive ($env:SystemDrive.TrimEnd(':'))).Free / 1GB)

$json = $report | ConvertTo-Json -Depth 5
if ($Out) { $json | Set-Content -Encoding utf8 $Out; Write-Host "wrote $Out" } else { $json }
if (-not $report.ok) { exit 1 }
exit 0
