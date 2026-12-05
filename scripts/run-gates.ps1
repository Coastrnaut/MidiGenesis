<#
.SYNOPSIS
  Windows-native gate runner (MG-007): configure/build/test with raw log capture, hashes and resume.
.DESCRIPTION
  Default steps (owner, 2026-12-04): configure, build-release, test-release, core-configure, core-build-release,
  core-test-release. The local gate no longer compiles Debug (CI does); build-debug and test-debug stay available
  as optional steps.
  Each run writes .autonomy/evidence/<Feature>/<RunId>/{<step>.log, manifest.json}.
  -Resume <RunId> re-runs only steps that are missing or failed; passed steps keep their evidence. It reuses the step
  list recorded in that run's manifest (requested_steps); -Steps given with -Resume must name the same list.
  A step is recorded as passed only if its process exit code is 0. Nothing is ever marked passed
  without a log file whose SHA-256 is recorded in the manifest.

  Gate worktree (owner, 2026-12-04): with -GateWorktree, -Worktree <path> or -Commit <rev> every step runs in a
  persistent detached gate worktree (default .claude/worktrees/gate of this checkout) pinned at -Commit (default: the
  current `main`). Its build trees persist, so successive gates are incremental, and main can move on while a gate
  runs. The worktree is moved to the pinned commit with `git checkout --detach` only when it has no tracked changes.
  The run directory is mirrored after every step into THIS checkout's .autonomy/evidence/<Feature>/<RunId> (untracked
  until the lead commits it); its manifest names the pinned commit as source_revision, so `ledger.py record` in this
  checkout uses it directly. -Resume <RunId> re-pins the worktree at the run's recorded commit, whatever main is now.
.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts/run-gates.ps1 -Feature MG-001
  powershell -ExecutionPolicy Bypass -File scripts/run-gates.ps1 -Feature MG-640 -GateWorktree
  powershell -ExecutionPolicy Bypass -File scripts/run-gates.ps1 -Feature MG-640 -Commit 03d7afbf -Worktree D:\gate
  powershell -ExecutionPolicy Bypass -File scripts/run-gates.ps1 -Feature MG-640 -GateWorktree -Resume 20261204T120000Z
  powershell -ExecutionPolicy Bypass -File scripts/run-gates.ps1 -Feature MG-014 -Steps build-release,test-release -TestRegex test_midi
  powershell -ExecutionPolicy Bypass -File scripts/run-gates.ps1 -Feature MG-001 -Resume 20261129T120000Z
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][ValidatePattern('^MG-\d{3}$')][string]$Feature,
    [string[]]$Steps = @('configure', 'build-release', 'test-release', 'core-configure', 'core-build-release', 'core-test-release'),
    [string]$TestRegex = '',
    [string]$Resume = '',
    [switch]$GateWorktree,
    [string]$Worktree = '',
    [string]$Commit = ''
)
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$mainRepo = $repo          # the checkout that receives the evidence (and where `ledger.py record` runs)
$useGateWorktree = [bool]($GateWorktree -or $Worktree -or $Commit)
Set-Location $repo

$known = [ordered]@{
    'configure'     = @('cmake', '--preset', 'windows-msvc')
    'build-debug'   = @('cmake', '--build', '--preset', 'windows-msvc-debug', '-j', '24')
    'test-debug'    = @('ctest', '--preset', 'windows-msvc-debug', '--repeat', 'until-pass:2')
    'build-release' = @('cmake', '--build', '--preset', 'windows-msvc-release', '-j', '24')
    'test-release'  = @('ctest', '--preset', 'windows-msvc-release', '--repeat', 'until-pass:2')
    'core-configure'= @('cmake', '--preset', 'windows-msvc-core')
    'core-build'    = @('cmake', '--build', '--preset', 'windows-msvc-core-debug', '-j', '24')
    'core-test'     = @('ctest', '--preset', 'windows-msvc-core-debug', '--repeat', 'until-pass:2')
    'core-build-release' = @('cmake', '--build', '--preset', 'windows-msvc-core-release', '-j', '24')
    'core-test-release'  = @('ctest', '--preset', 'windows-msvc-core-release', '--repeat', 'until-pass:2')
    'install'       = @('cmake', '--build', '--preset', 'windows-msvc-install')
    'stage'         = @('cmd', '/c', '(if exist build\stage rmdir /s /q build\stage) & cmake --install build/windows-msvc --config Release --prefix "%CD%\build\stage"')
    'package-check' = @('cmake', '-DMG_PKG_PREFIX=build/stage', '-DMG_PKG_MANIFEST=build/package-manifest.json', '-DMG_PKG_LAUNCH=ON', '-P', 'cmake/check_package.cmake')
    'cpack'         = @('cpack', '--config', 'build/windows-msvc/CPackConfig.cmake', '-C', 'Release')
    'zip-check'     = @('cmake', '-DMG_PKG_ZIP=build/windows-msvc/package/MidiGenesis-0.1.0-win64.zip', '-DMG_PKG_MANIFEST=build/zip-manifest.json', '-DMG_PKG_LAUNCH=ON', '-P', 'cmake/check_package.cmake')
    'preflight'     = @('powershell', '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', 'scripts/preflight.ps1')
    'repro'         = @('powershell', '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', 'scripts/check-repro.ps1')
    'ledger'        = @('python', '-I', 'scripts/ledger.py', 'validate')
    'fail-probe'    = @('cmd', '/c', 'exit', '7')
    # Prints a ctest --repeat until-pass:2 log with one flaky pass (self-test of the known-flaky list; no build tool).
    'flaky-probe'   = @('cmd', '/c', 'echo 1/2 Test #1: probe.flaky ....***Failed    0.03 sec& echo     Start 1: probe.flaky& echo     Test #1: probe.flaky ....   Passed    0.03 sec& echo 2/2 Test #2: probe.steady ....   Passed    0.01 sec& echo 100 percent tests passed, 0 tests failed out of 2')
    'pass-probe'    = @('cmd', '/c', 'exit', '0')
}
# Test steps run ctest with --repeat until-pass:2 (owner 2026-12-04): a failure is rerun once; a test that passes only
# on the rerun counts as passed and is listed in known-flaky.txt next to the step logs (one name per line, empty when
# none) for a follow-up fix; a test that fails twice still fails the step. The manifest shape is unchanged.
$flakySteps = @('test-debug', 'test-release', 'core-test', 'core-test-release', 'flaky-probe')
$Steps = @($Steps | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })
foreach ($s in $Steps) { if (-not $known.Contains($s)) { throw "Unknown step '$s'. Known: $($known.Keys -join ', ')" } }

$runId = if ($Resume) { $Resume } else { (Get-Date).ToUniversalTime().ToString('yyyyMMddTHHmmssZ') }
$mainRunDir = Join-Path $mainRepo ".autonomy/evidence/$Feature/$runId"

if ($useGateWorktree) {
    if (-not $Worktree) { $Worktree = Join-Path $mainRepo '.claude/worktrees/gate' }
    $Worktree = [System.IO.Path]::GetFullPath($Worktree)
    # -Resume: the run's own commit is the pin, regardless of where main is now.
    $resumeManifest = @((Join-Path $Worktree ".autonomy/evidence/$Feature/$runId/manifest.json"),
                        (Join-Path $mainRunDir 'manifest.json')) | Where-Object { $Resume -and (Test-Path $_) } | Select-Object -First 1
    $resumeRev = if ($resumeManifest) { (Get-Content $resumeManifest -Raw | ConvertFrom-Json).source_revision } else { '' }
    if (-not $Commit) { $Commit = if ($resumeRev) { $resumeRev } else { 'main' } }
    $pinned = (git -C $mainRepo rev-parse --verify --quiet "$Commit^{commit}" | Out-String).Trim()
    if ($LASTEXITCODE -ne 0 -or -not $pinned) { throw "Gate worktree: '$Commit' is not a commit of $mainRepo" }
    if ($resumeRev -and $resumeRev -ne $pinned) { throw "Resume refused: run $runId tested $resumeRev but -Commit is $pinned (stale source)." }
    if (-not (Test-Path $Worktree)) {
        git -C $mainRepo worktree add --detach $Worktree $pinned | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "Gate worktree: git worktree add failed for $Worktree" }
        Write-Host "[gate] created gate worktree $Worktree at $pinned (first build there is cold)"
    } else {
        $common = { param($p) [System.IO.Path]::GetFullPath([System.IO.Path]::Combine($p, (git -C $p rev-parse --git-common-dir | Out-String).Trim())).TrimEnd('\', '/') }
        if ((& $common $Worktree) -ne (& $common $mainRepo)) { throw "Gate worktree: $Worktree is not a worktree of $mainRepo" }
        $current = (git -C $Worktree rev-parse HEAD | Out-String).Trim()
        if ($current -ne $pinned) {
            if (git -C $Worktree status --porcelain --untracked-files=no) {
                throw "Gate worktree: $Worktree has tracked changes; refusing to move it from $current to $pinned"
            }
            git -C $Worktree checkout -q --detach $pinned
            if ($LASTEXITCODE -ne 0) { throw "Gate worktree: checkout of $pinned failed in $Worktree" }
        }
        Write-Host "[gate] gate worktree $Worktree at $pinned (incremental build trees kept)"
    }
    $repo = $Worktree
    Set-Location $repo
    # A resumed run whose directory only survives in the main checkout (e.g. a recreated worktree) is copied back.
    $wtRunDir = Join-Path $repo ".autonomy/evidence/$Feature/$runId"
    if ($Resume -and -not (Test-Path (Join-Path $wtRunDir 'manifest.json')) -and (Test-Path (Join-Path $mainRunDir 'manifest.json'))) {
        New-Item -ItemType Directory -Force $wtRunDir | Out-Null
        Copy-Item -Path (Join-Path $mainRunDir '*') -Destination $wtRunDir -Recurse -Force
    }
}
function Sync-Evidence {
    # Mirror the gate worktree's run directory into the main checkout (same relative paths, so logs and hashes match).
    if (-not $useGateWorktree) { return }
    New-Item -ItemType Directory -Force $mainRunDir | Out-Null
    Copy-Item -Path (Join-Path $runDir '*') -Destination $mainRunDir -Recurse -Force
}
$runDir = Join-Path $repo ".autonomy/evidence/$Feature/$runId"
New-Item -ItemType Directory -Force $runDir | Out-Null
$manifestPath = Join-Path $runDir 'manifest.json'

$head = (git rev-parse HEAD).Trim()
$gateWorktreeField = $null
if ($useGateWorktree) {
    $gateWorktreeField = if ($repo.StartsWith($mainRepo, [System.StringComparison]::OrdinalIgnoreCase)) {
        $repo.Substring($mainRepo.Length).TrimStart('\', '/') -replace '\\', '/' } else { $repo -replace '\\', '/' }
}
$dirty = [bool](git status --porcelain --untracked-files=no)
if ($Resume -and (Test-Path $manifestPath)) {
    $manifest = Get-Content $manifestPath -Raw | ConvertFrom-Json
    if ($manifest.source_revision -ne $head) { throw "Resume refused: run $runId tested $($manifest.source_revision) but HEAD is $head (stale source)." }
    $stepResults = [System.Collections.ArrayList]@($manifest.steps)
    # -Resume reuses the run's own step list (requested_steps; older manifests: the steps they recorded), so a resume
    # without -Steps never falls back to the default list. An explicit -Steps must name the same list.
    $recordedSteps = if ($manifest.requested_steps) { @($manifest.requested_steps) } else { @($manifest.steps | ForEach-Object { $_.name }) }
    if ($PSBoundParameters.ContainsKey('Steps')) {
        if (($Steps -join ',') -ne ($recordedSteps -join ',')) {
            throw "Resume refused: run $runId was started with steps '$($recordedSteps -join ',')' but -Steps is '$($Steps -join ',')'. Omit -Steps to resume the run as started."
        }
    } else {
        $Steps = $recordedSteps
        foreach ($s in $Steps) { if (-not $known.Contains($s)) { throw "Resume refused: run $runId names unknown step '$s'" } }
        Write-Host "[resume] run $runId steps: $($Steps -join ',')"
    }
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

function Update-KnownFlaky {
    # Counted result line failed ("n/N Test #k: name ...***Failed") and the uncounted retry line of the same test
    # number Passed ("    Test #k: name ...   Passed"): that test is flaky. Rebuilt from every test-step log of the run.
    $names = [System.Collections.Generic.List[string]]::new()
    foreach ($ts in $flakySteps) {
        $lp = Join-Path $runDir "$ts.log"
        if (-not (Test-Path $lp)) { continue }
        $failed = @{}; $retryPassed = @{}
        foreach ($ln in [System.IO.File]::ReadAllLines($lp)) {
            if ($ln -match '^\s*\d+/\d+\s+Test\s+#(\d+):\s+(\S+)\s.*\*\*\*') { $failed[$Matches[1]] = $Matches[2] }
            elseif ($ln -match '^\s*Test\s+#(\d+):\s+(\S+)\s+\.*\s+Passed\s+[\d.]+\s+sec') { $retryPassed[$Matches[1]] = $Matches[2] }
        }
        foreach ($k in $failed.Keys) {
            if ($retryPassed[$k] -eq $failed[$k] -and -not $names.Contains($failed[$k])) { $names.Add($failed[$k]) }
        }
    }
    $sorted = @($names | Sort-Object)
    $text = if ($sorted.Count) { ($sorted -join "`n") + "`n" } else { '' }
    [System.IO.File]::WriteAllText((Join-Path $runDir 'known-flaky.txt'), $text, (New-Object System.Text.UTF8Encoding($false)))
    if ($sorted.Count) { Write-Host "[flaky] $($sorted -join ' ')" }
}

function Write-Manifest {
    $m = [ordered]@{ feature = $Feature; run_id = $runId; source_revision = $head; worktree_dirty = $dirty
                     kind = 'native-windows'; environment = $env_info; requested_steps = @($Steps); steps = $stepResults }
    if ($useGateWorktree) { $m.gate_worktree = $gateWorktreeField }
    $m | ConvertTo-Json -Depth 6 | Set-Content -Encoding utf8 $manifestPath
    Sync-Evidence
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
    if ($flakySteps -contains $s) { Update-KnownFlaky }
    # Persist after every step so an interruption never loses completed evidence.
    Write-Manifest
    Write-Host ("[{0}] {1} exit={2} ({3}s)" -f ($(if ($code -eq 0) { ' ok ' } else { 'FAIL' })), $s, $code, [math]::Round($sw.Elapsed.TotalSeconds, 1))
    if ($code -ne 0) {
        $resumeHint = if ($useGateWorktree) { " -Worktree `"$repo`" -Resume $runId" } else { " -Resume $runId" }
        Write-Host "Gate failed at '$s'. Resume after fixing: powershell -ExecutionPolicy Bypass -File scripts/run-gates.ps1 -Feature $Feature$resumeHint"
        exit $code
    }
}
Write-Manifest
if ($useGateWorktree) {
    $mainManifest = Join-Path $mainRunDir 'manifest.json'
    $relManifest = $mainManifest.Substring($mainRepo.Length).TrimStart('\', '/') -replace '\\', '/'
    Write-Host "All steps passed at $head in the gate worktree. Manifest (main checkout): $mainManifest"
    Write-Host "Record: python -I scripts/ledger.py record $Feature $relManifest"
} else {
    Write-Host "All steps passed. Manifest: $manifestPath"
}
exit 0
