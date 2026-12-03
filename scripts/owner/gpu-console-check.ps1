<#
.SYNOPSIS
  MG-429 / MG-544 hardware OpenGL check, run by the owner at the PHYSICAL CONSOLE of a machine with a GPU driver.

.DESCRIPTION
  Refuses to run in a Remote Desktop session (Remote Desktop gives Qt only a software OpenGL, so the result would not
  be hardware evidence). Prints the GPU(s) and driver versions, then runs on the real windows platform plugin:
    - roll_render_bench --frames 60      (raster vs OpenGL paint of the same draw list, image comparison)
    - test_layered_roll_accel            (refusal rules, hit-test parity, context-loss fallback)
    - frame_budget_bench --frames 120 --runs 3 and scripts/frame_budget_check.py --record
  QT_OPENGL=desktop is set so Qt uses the installed GPU driver and never silently loads its software fallback; if the
  renderer reported is still a software one (llvmpipe, GDI Generic, Microsoft Basic Render), the run is labelled
  software_gl and is NOT hardware evidence.
  Evidence: .autonomy/evidence/MG-429/owner-<UTC timestamp>/ (summary.md, raw logs, frame-budget.json). Nothing is
  downloaded, installed or changed on the system. Safe to run again: every run writes a new folder.

  What it proves: how the accelerated roll path performs and renders on this GPU and driver, measured, not assumed.
  What it does not prove: other GPUs or drivers, presentation latency (compositor/display), or any listening result.

.PARAMETER BuildDir
  Configured and built (Release) CMake build folder. Default: build\windows-msvc in the repository.
.PARAMETER DryRun
  Print the plan and the session/GPU facts, run nothing, write nothing. Also allowed over Remote Desktop.
.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\owner\gpu-console-check.ps1
#>
[CmdletBinding()]
param(
    [string]$BuildDir = '',
    [string]$EvidenceRoot = '',
    [int]$Frames = 60,
    [int]$BudgetFrames = 120,
    [int]$BudgetRuns = 3,
    [switch]$DryRun
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'owner-common.ps1')

$repo = Get-OwnerRepoRoot
if (-not $BuildDir) { $BuildDir = Join-Path $repo 'build\windows-msvc' }
$session = Test-OwnerRemoteSession
$facts = Get-OwnerHostFacts

Write-Host "MG-429 GPU console check"
Write-Host ("Session: SM_REMOTESESSION={0}, SESSIONNAME='{1}' -> {2}" -f $session.SmRemoteSession, $session.SessionName, $(if ($session.Remote) { 'REMOTE DESKTOP' } else { 'local console' }))
Write-Host "OS: $($facts.Os)"
Write-Host "CPU: $($facts.Cpu)"
foreach ($g in $facts.Gpus) { Write-Host "GPU: $($g.Name) | driver $($g.DriverVersion) | $($g.DriverDate) | $($g.Status)" }

if ($DryRun) {
    Write-Host "DRY RUN: would refuse here: $($session.Remote)"
    Write-Host "DRY RUN: build folder $(ConvertTo-OwnerRedacted $BuildDir)"
    foreach ($t in 'roll_render_bench', 'test_layered_roll_accel', 'frame_budget_bench') {
        $p = Find-OwnerTestProgram -BuildDir $BuildDir -Name $t
        Write-Host ("DRY RUN: {0}: {1}" -f $t, $(if ($p) { (ConvertTo-OwnerRedacted $p.Exe) + ' ' + $p.Program } else { 'not built (build Release first)' }))
    }
    Write-Host "DRY RUN: would set QT_OPENGL=desktop and QT_QPA_PLATFORM=windows, write .autonomy/evidence/MG-429/owner-<timestamp>/"
    Write-Host "gpu-console-check: DRY RUN OK"
    exit 0
}

if ($session.Remote) {
    Write-Host "REFUSED: this is a Remote Desktop session. Remote Desktop provides only a software OpenGL renderer, so the"
    Write-Host "result would not be hardware evidence. Sign in at the machine's own keyboard and screen and run this again."
    exit 3
}
if (-not (Find-OwnerTestProgram -BuildDir $BuildDir -Name 'roll_render_bench')) {
    Write-Host "Release tools not found under $(ConvertTo-OwnerRedacted $BuildDir). Build first:"
    Write-Host "  cmake --preset windows-msvc; cmake --build --preset windows-msvc-release -j 16"
    exit 2
}

$out = New-OwnerEvidenceDir -Id 'MG-429' -Root $EvidenceRoot
$log = Join-Path $out 'console.log'
$commit = (& git -C $repo rev-parse HEAD 2>$null)
Write-OwnerLog $log "# MG-429 GPU console check $((Get-Date).ToUniversalTime().ToString('yyyy-MM-ddTHH:mm:ssZ')) at commit $commit"
Write-OwnerLog $log "session: SM_REMOTESESSION=$($session.SmRemoteSession) SESSIONNAME=$($session.SessionName) (local console)"
Write-OwnerLog $log "os: $($facts.Os)"
Write-OwnerLog $log "cpu: $($facts.Cpu)"
foreach ($g in $facts.Gpus) { Write-OwnerLog $log "gpu: $($g.Name) | driver $($g.DriverVersion) | $($g.DriverDate)" }

$s = Invoke-OwnerRenderBenchmarks -BuildDir $BuildDir -OutDir $out -Log $log -Frames $Frames -BudgetFrames $BudgetFrames `
    -BudgetRuns $BudgetRuns -ExtraEnvironment @{ 'QT_OPENGL' = 'desktop' }

$label = if ($s.software_gl) { 'software_gl (NOT hardware evidence)' } elseif ($s.renderer -eq 'unknown') { 'renderer not reported (no OpenGL context?)' } else { 'hardware GL' }
$md = @(
    "# MG-429 GPU console check (owner run)", "",
    "- Commit: $commit", "- Session: local console (SM_REMOTESESSION=$($session.SmRemoteSession))",
    "- OS: $($facts.Os)", "- CPU: $($facts.Cpu)"
) + @($facts.Gpus | ForEach-Object { "- GPU: $($_.Name), driver $($_.DriverVersion)" }) + @(
    "- OpenGL renderer reported by the benchmark: $($s.renderer) -> $label",
    "- roll_render_bench: $($s.roll_render_bench); test_layered_roll_accel: $($s.layered_roll_accel); frame_budget_bench: $($s.frame_budget)",
    "", "Raw output: roll-render-bench.log, layered-roll-accel.log, frame-budget.log, frame-budget.json, console.log.",
    "Not covered: other GPUs/drivers, presentation latency, listening. Read the numbers in the logs; nothing is inferred."
)
Set-Content -LiteralPath (Join-Path $out 'summary.md') -Value (ConvertTo-OwnerRedacted ($md -join "`n")) -Encoding UTF8
Write-Host ""
Write-Host "Evidence written to $(ConvertTo-OwnerRedacted $out)"
Write-Host "gpu-console-check: DONE ($label)"
exit 0
