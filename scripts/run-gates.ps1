<#
.SYNOPSIS
  Windows-native gate runner (MG-007): configure/build/test with raw log capture, hashes and resume.
.DESCRIPTION
  Each run writes .autonomy/evidence/<Feature>/<RunId>/{<step>.log, manifest.json}.
  -Resume <RunId> re-runs only steps that are missing or failed; passed steps keep their evidence.
  A step is recorded as passed only if its process exit code is 0. Nothing is ever marked passed
  without a log file whose SHA-256 is recorded in the manifest.
.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts/run-gates.ps1 -Feature MG-001
  powershell -ExecutionPolicy Bypass -File scripts/run-gates.ps1 -Feature MG-014 -Steps build-debug,test-debug -TestRegex test_midi
  powershell -ExecutionPolicy Bypass -File scripts/run-gates.ps1 -Feature MG-001 -Resume 20261129T120000Z
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][ValidatePattern('^MG-\d{3}$')][string]$Feature,
    [string[]]$Steps = @('configure', 'build-debug', 'test-debug', 'build-release', 'test-release'),
    [string]$TestRegex = '',
    [string]$Resume = ''
)
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
Set-Location $repo

$known = [ordered]@{
    'configure'     = @('cmake', '--preset', 'windows-msvc')
    'build-debug'   = @('cmake', '--build', '--preset', 'windows-msvc-debug', '-j', '24')
    'test-debug'    = @('ctest', '--preset', 'windows-msvc-debug')
    'build-release' = @('cmake', '--build', '--preset', 'windows-msvc-release', '-j', '24')
    'test-release'  = @('ctest', '--preset', 'windows-msvc-release')
    'core-configure'= @('cmake', '--preset', 'windows-msvc-core')
    'core-build'    = @('cmake', '--build', '--preset', 'windows-msvc-core-debug', '-j', '24')
    'core-test'     = @('ctest', '--preset', 'windows-msvc-core-debug')
    'core-build-release' = @('cmake', '--build', '--preset', 'windows-msvc-core-release', '-j', '24')
    'core-test-release'  = @('ctest', '--preset', 'windows-msvc-core-release')
    'install'       = @('cmake', '--build', '--preset', 'windows-msvc-install')
    'stage'         = @('cmd', '/c', '(if exist build\stage rmdir /s /q build\stage) & cmake --install build/windows-msvc --config Release --prefix "%CD%\build\stage"')
    'package-check' = @('python', '-I', 'scripts/check_package.py', 'build/stage', '--manifest', 'build/package-manifest.json', '--launch')
    'cpack'         = @('cpack', '--config', 'build/windows-msvc/CPackConfig.cmake', '-C', 'Release')
    'zip-check'     = @('python', '-I', 'scripts/check_package.py', '--zip', 'build/windows-msvc/package/MidiGenesis-0.1.0-win64.zip', '--manifest', 'build/zip-manifest.json', '--launch')
    'preflight'     = @('powershell', '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', 'scripts/preflight.ps1')
    'repro'         = @('powershell', '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', 'scripts/check-repro.ps1')
    'ledger'        = @('python', '-I', 'scripts/ledger.py', 'validate')
    'fail-probe'    = @('cmd', '/c', 'exit', '7')
}
$Steps = @($Steps | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })
foreach ($s in $Steps) { if (-not $known.Contains($s)) { throw "Unknown step '$s'. Known: $($known.Keys -join ', ')" } }

$runId = if ($Resume) { $Resume } else { (Get-Date).ToUniversalTime().ToString('yyyyMMddTHHmmssZ') }
$runDir = Join-Path $repo ".autonomy/evidence/$Feature/$runId"
New-Item -ItemType Directory -Force $runDir | Out-Null
$manifestPath = Join-Path $runDir 'manifest.json'

$head = (git rev-parse HEAD).Trim()
$dirty = [bool](git status --porcelain --untracked-files=no)
if ($Resume -and (Test-Path $manifestPath)) {
    $manifest = Get-Content $manifestPath -Raw | ConvertFrom-Json
    if ($manifest.source_revision -ne $head) { throw "Resume refused: run $runId tested $($manifest.source_revision) but HEAD is $head (stale source)." }
    $stepResults = [System.Collections.ArrayList]@($manifest.steps)
} else {
    $stepResults = [System.Collections.ArrayList]@()
}

function Get-ToolVersion([string]$exe, [string[]]$exeArgs) {
    try { return ((& $exe @exeArgs 2>&1 | Select-Object -First 1) | Out-String).Trim() } catch { return 'unavailable' }
}
$env_info = [ordered]@{
    os           = [System.Environment]::OSVersion.VersionString
    machine      = $env:PROCESSOR_IDENTIFIER
    cmake        = Get-ToolVersion 'cmake' @('--version')
    git          = Get-ToolVersion 'git' @('--version')
    powershell   = $PSVersionTable.PSVersion.ToString()
}
$cache = Join-Path $repo 'build/windows-msvc/CMakeCache.txt'
if (Test-Path $cache) {
    $env_info.cxx_compiler = ((Select-String -Path $cache -Pattern '^CMAKE_CXX_COMPILER:' | Select-Object -First 1).Line)
    $env_info.qt6_dir = ((Select-String -Path $cache -Pattern '^Qt6_DIR:' | Select-Object -First 1).Line)
}

foreach ($s in $Steps) {
    $prev = $stepResults | Where-Object { $_.name -eq $s } | Select-Object -First 1
    if ($prev -and $prev.exit_code -eq 0 -and (Test-Path (Join-Path $repo $prev.log))) {
        Write-Host "[skip] $s already passed in run $runId"
        continue
    }
    if ($prev) { $stepResults.Remove($prev) }
    $cmd = [System.Collections.ArrayList]@($known[$s])
    if ($TestRegex -and $s -like '*test*') { [void]$cmd.Add('-R'); [void]$cmd.Add($TestRegex) }
    $log = Join-Path $runDir "$s.log"
    Write-Host "[run ] $($cmd -join ' ')"
    $sw = [System.Diagnostics.Stopwatch]::StartNew()
    # cmd redirection keeps the tools' raw output bytes (PowerShell 5.1 '*>' would re-encode to UTF-16).
    $line = ($cmd | ForEach-Object { if ($_ -match '\s') { '"' + $_ + '"' } else { $_ } }) -join ' '
    cmd /c "$line > `"$log`" 2>&1"
    $code = $LASTEXITCODE
    $sw.Stop()
    $rel = $log.Substring($repo.Length).TrimStart('\', '/') -replace '\\', '/'
    [void]$stepResults.Add([ordered]@{
        name = $s; command = ($cmd -join ' '); exit_code = $code; log = $rel
        log_sha256 = (Get-FileHash -Algorithm SHA256 $log).Hash.ToLowerInvariant()
        duration_s = [math]::Round($sw.Elapsed.TotalSeconds, 2)
        finished_utc = (Get-Date).ToUniversalTime().ToString('o')
    })
    # Persist after every step so an interruption never loses completed evidence.
    [ordered]@{ feature = $Feature; run_id = $runId; source_revision = $head; worktree_dirty = $dirty
                kind = 'native-windows'; environment = $env_info; steps = $stepResults } |
        ConvertTo-Json -Depth 6 | Set-Content -Encoding utf8 $manifestPath
    Write-Host ("[{0}] {1} exit={2} ({3}s)" -f ($(if ($code -eq 0) { ' ok ' } else { 'FAIL' })), $s, $code, [math]::Round($sw.Elapsed.TotalSeconds, 1))
    if ($code -ne 0) { Write-Host "Gate failed at '$s'. Resume after fixing: powershell -ExecutionPolicy Bypass -File scripts/run-gates.ps1 -Feature $Feature -Resume $runId"; exit $code }
}
[ordered]@{ feature = $Feature; run_id = $runId; source_revision = $head; worktree_dirty = $dirty
            kind = 'native-windows'; environment = $env_info; steps = $stepResults } |
    ConvertTo-Json -Depth 6 | Set-Content -Encoding utf8 $manifestPath
Write-Host "All steps passed. Manifest: $manifestPath"
exit 0
