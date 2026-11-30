<#
.SYNOPSIS
  Reproducible-build check (MG-004): clean-rebuilds Release twice in the same build tree and compares
  SHA-256 of the produced binaries. /Brepro removes timestamps; identical inputs must yield identical bytes.
#>
param([string]$Preset = 'windows-msvc-release')
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
Set-Location $repo
$targets = @('build/windows-msvc/src/Release/mg_core.lib', 'build/windows-msvc/Release/midigenesis.exe')
$hashes = @()
foreach ($i in 1, 2) {
    cmd /c "cmake --build --preset $Preset --clean-first -j 24 > NUL 2>&1"
    if ($LASTEXITCODE -ne 0) { Write-Host "build $i failed"; exit 1 }
    $hashes += , @($targets | ForEach-Object { (Get-FileHash -Algorithm SHA256 $_).Hash })
}
$ok = $true
for ($t = 0; $t -lt $targets.Count; $t++) {
    $same = $hashes[0][$t] -eq $hashes[1][$t]
    if (-not $same) { $ok = $false }
    Write-Host ("{0} {1}`n  build1 {2}`n  build2 {3}" -f ($(if ($same) { 'IDENTICAL' } else { 'DIFFERENT' })), $targets[$t], $hashes[0][$t], $hashes[1][$t])
}
if ($ok) { Write-Host 'reproducible: PASS'; exit 0 } else { Write-Host 'reproducible: FAIL'; exit 1 }
