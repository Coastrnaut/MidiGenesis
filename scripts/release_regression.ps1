<#
.SYNOPSIS
  MG-297 offline release regression: full native build, tests, package and offline no-network proof, one manifest.
.DESCRIPTION
  Steps (fixed order): configure, build-debug, build-release, test-release, core-configure, core-build, core-test,
  package, package-check, offline-smoke, evidence-map.
  Debug is built but its tests are not run (owner decision); the manifest says so.
  Each step's raw output goes to <OutDir>/<step>.log (cmd redirection keeps the tools' bytes); the manifest records
  command, status, exit code, SHA-256 of the log, duration and finish time, plus source revision, dirty flag and
  tool versions. A step passes only on exit code 0; after a failure every later step is recorded as skipped and the
  verdict is "failed". The package is built and extracted in a fresh temporary directory removed at the end
  unless -KeepPackage (build/release-regression/<run-id>, untracked). The tool never writes the ledger, the owner review or CI configuration, and never contacts
  the network (offline-smoke proves the programs do not either).
.EXAMPLE
  powershell -NoProfile -ExecutionPolicy Bypass -File scripts/release_regression.ps1
  powershell -NoProfile -ExecutionPolicy Bypass -File scripts/release_regression.ps1 -RequireCompleteMapping
#>
[CmdletBinding()]
param(
    [string]$OutDir = '',
    [switch]$RequireCompleteMapping,
    [switch]$KeepPackage,
    [int]$Jobs = 16
)
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
Set-Location $repo

$runId = (Get-Date).ToUniversalTime().ToString('yyyyMMddTHHmmssZ')
if (-not $OutDir) { $OutDir = Join-Path $repo ".autonomy/evidence/MG-297/$runId" }
New-Item -ItemType Directory -Force $OutDir | Out-Null
$OutDir = (Resolve-Path $OutDir).Path
# Temporary work lives in the (untracked) build tree so no log or report carries a user-profile temp path.
$tmp = Join-Path $repo "build/release-regression/$runId"
New-Item -ItemType Directory -Force $tmp | Out-Null
$cpackDir = Join-Path $tmp 'cpack'
$buildDir = Join-Path $repo 'build/windows-msvc'

function Get-ToolVersion([string]$exe, [string[]]$exeArgs) {
    try { return ((& $exe @exeArgs 2>&1 | Select-Object -First 1) | Out-String).Trim() } catch { return 'unavailable' }
}
function Get-Zip { Get-ChildItem -Path $cpackDir -Filter 'MidiGenesis-*-win64.zip' -ErrorAction SilentlyContinue | Select-Object -First 1 }
function Get-CacheValue([string]$name) {
    $cache = Join-Path $buildDir 'CMakeCache.txt'
    if (-not (Test-Path $cache)) { return '' }
    $line = Select-String -Path $cache -Pattern "^${name}:[A-Z]+=(.*)$" | Select-Object -First 1
    if ($line) { return $line.Matches[0].Groups[1].Value } else { return '' }
}
function Get-McpExe {
    $exe = Get-ChildItem -Path $buildDir -Recurse -Filter 'midigenesis_mcp.exe' -ErrorAction SilentlyContinue |
        Where-Object { $_.FullName -match '[\\/]Release[\\/]' } | Select-Object -First 1
    if ($exe) { return $exe.FullName } else { return 'midigenesis_mcp.exe-not-built' }
}

$mapArgs = @('python', '-I', 'scripts/evidence_map.py', 'check', '--out', (Join-Path $OutDir 'evidence-map.json'), '--md', (Join-Path $OutDir 'evidence-map.md'))
if ($RequireCompleteMapping) { $mapArgs += '--release' }

# Commands are script blocks so that paths produced by earlier steps (package ZIP, MCP server) resolve when run.
$steps = [ordered]@{
    'configure'      = { @('cmake', '--preset', 'windows-msvc') }
    'build-debug'    = { @('cmake', '--build', '--preset', 'windows-msvc-debug', '-j', "$Jobs") }
    'build-release'  = { @('cmake', '--build', '--preset', 'windows-msvc-release', '-j', "$Jobs") }
    'test-release'   = { @('ctest', '--preset', 'windows-msvc-release') }
    'core-configure' = { @('cmake', '--preset', 'windows-msvc-core') }
    'core-build'     = { @('cmake', '--build', '--preset', 'windows-msvc-core-debug', '-j', "$Jobs") }
    'core-test'      = { @('ctest', '--preset', 'windows-msvc-core-debug') }
    'package'        = { @('cpack', '--config', 'build/windows-msvc/CPackConfig.cmake', '-C', 'Release', '-B', $cpackDir) }
    'package-check'  = { $z = Get-Zip; @('cmake', "-DMG_PKG_ZIP=$(if ($z) { $z.FullName } else { 'package-zip-missing.zip' })",
                                        "-DMG_PKG_MANIFEST=$(Join-Path $OutDir 'package-manifest.json')", '-DMG_PKG_LAUNCH=ON', '-P', 'cmake/check_package.cmake') }
    'offline-smoke'  = { $z = Get-Zip; @('python', '-I', 'scripts/offline_probe.py', 'smoke', '--package-zip', $(if ($z) { $z.FullName } else { 'package-zip-missing.zip' }),
                                        '--mcp', (Get-McpExe), '--qt-bin', (Get-CacheValue 'MG_QT_BIN_DIR'), '--out', (Join-Path $OutDir 'offline-smoke.json')) }
    'evidence-map'   = { $mapArgs }
}

$head = (git rev-parse HEAD).Trim()
$dirty = [bool](git status --porcelain --untracked-files=no)
$envInfo = [ordered]@{
    os = [System.Environment]::OSVersion.VersionString
    cmake = Get-ToolVersion 'cmake' @('--version')
    ctest = Get-ToolVersion 'ctest' @('--version')
    cpack = Get-ToolVersion 'cpack' @('--version')
    python = Get-ToolVersion 'python' @('--version')
    git = Get-ToolVersion 'git' @('--version')
    powershell = $PSVersionTable.PSVersion.ToString()
}
$notes = @('debug tests skipped by owner decision (Debug is built)',
           'package built and extracted in a temporary directory under build/release-regression (untracked), removed unless -KeepPackage',
           'MCP server is not shipped in the package; offline-smoke runs the Release build-tree server (origin recorded)',
           "evidence map mode: $(if ($RequireCompleteMapping) { 'release' } else { 'default' })")
$results = [System.Collections.ArrayList]@()
$failed = $null

function Save-Manifest([string]$verdict) {
    [ordered]@{ schema = 'midigenesis.release-regression'; version = 1; feature = 'MG-297'; run_id = $runId
                source_revision = $head; worktree_dirty = $dirty; kind = 'native-windows'; environment = $envInfo
                notes = $notes; steps = $results; verdict = $verdict } |
        ConvertTo-Json -Depth 6 | Set-Content -Encoding utf8 (Join-Path $OutDir 'manifest.json')
}
function Get-RepoRelative([string]$p) {
    if ($p.StartsWith($repo, [System.StringComparison]::OrdinalIgnoreCase)) { return ($p.Substring($repo.Length).TrimStart('\', '/') -replace '\\', '/') }
    return ($p -replace '\\', '/')
}

foreach ($name in $steps.Keys) {
    $cmd = @(& $steps[$name])
    $display = ($cmd | ForEach-Object { if ($_.StartsWith($tmp, [System.StringComparison]::OrdinalIgnoreCase)) { '<tmp>' + $_.Substring($tmp.Length) } else { Get-RepoRelative $_ } }) -join ' '
    if ($failed) {
        [void]$results.Add([ordered]@{ name = $name; command = $display; status = 'skipped'; exit_code = $null; log = $null
                                       log_sha256 = $null; duration_s = 0; finished_utc = $null })
        continue
    }
    $log = Join-Path $OutDir "$name.log"
    Write-Host "[run ] $name"
    $sw = [System.Diagnostics.Stopwatch]::StartNew()
    $tempSteps = @('package', 'package-check', 'offline-smoke')
    $savedTemp = $env:TEMP; $savedTmp = $env:TMP
    if ($tempSteps -contains $name) { $env:TEMP = $tmp; $env:TMP = $tmp }
    $line = ($cmd | ForEach-Object { if ($_ -match '\s') { '"' + $_ + '"' } else { $_ } }) -join ' '
    cmd /c "$line > `"$log`" 2>&1"
    $code = $LASTEXITCODE
    $env:TEMP = $savedTemp; $env:TMP = $savedTmp
    $sw.Stop()
    $status = if ($code -eq 0) { 'passed' } else { 'failed' }
    [void]$results.Add([ordered]@{ name = $name; command = $display; status = $status; exit_code = $code; log = (Get-RepoRelative $log)
                                   log_sha256 = (Get-FileHash -Algorithm SHA256 $log).Hash.ToLowerInvariant()
                                   duration_s = [math]::Round($sw.Elapsed.TotalSeconds, 2)
                                   finished_utc = (Get-Date).ToUniversalTime().ToString('o') })
    Write-Host ("[{0}] {1} exit={2} ({3}s)" -f $(if ($code -eq 0) { ' ok ' } else { 'FAIL' }), $name, $code, [math]::Round($sw.Elapsed.TotalSeconds, 1))
    if ($code -ne 0) { $failed = $name }
    Save-Manifest $(if ($failed) { 'failed' } else { 'running' })
}

$verdict = if ($failed) { 'failed' } else { 'clean' }
Save-Manifest $verdict
if (-not $KeepPackage) { Remove-Item -Recurse -Force $tmp -ErrorAction SilentlyContinue } else { Write-Host "package kept in $tmp" }
if ($failed) {
    Write-Host "release regression: FAILED at $failed (log $(Get-RepoRelative (Join-Path $OutDir "$failed.log")))"
    exit 1
}
Write-Host "release regression: clean (manifest $(Get-RepoRelative (Join-Path $OutDir 'manifest.json')))"
exit 0
