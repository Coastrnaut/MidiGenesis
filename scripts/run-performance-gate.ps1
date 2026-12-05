<#
.SYNOPSIS
  MG-551 performance gate: runs every benchmark of docs/lab/engineering/rounds/round3/performance/gate-manifest.json from the Release build
  into a new run folder, then compares the run with the recorded baselines (mg_repo_check performance-gate run; MG-852).
.PARAMETER Quick
  Reduced counts for a fast reproduction check; the folder name and commands.txt say "quick" and the values are not
  comparable with full-run baselines.
.NOTES
  Each benchmark runs on the Qt platform its manifest entry names (offscreen unless a real OpenGL context is needed;
  the frame-budget widget is then kept off the desktop) and is killed after its timeout_s (default 600 s); a killed
  benchmark's metrics are reported as not measured.
.PARAMETER Out
  Parent folder for the run (default .autonomy/evidence/MG-551). A run folder that already exists is never reused.
.PARAMETER Only
  Comma-separated report names (studio, frame, interaction, scale, memory, startup) to run; the others are reported
  as not measured.
#>
param(
    [switch]$Quick,
    [string]$Out = ".autonomy/evidence/MG-551",
    [string]$Only = "",
    [string]$Build = "build/windows-msvc/Release"
)
$ErrorActionPreference = "Stop"
$repo = Split-Path -Parent $PSScriptRoot
Set-Location $repo
$manifest = Get-Content -Raw -Encoding UTF8 "docs/lab/engineering/rounds/round3/performance/gate-manifest.json" | ConvertFrom-Json
$stamp = (Get-Date).ToUniversalTime().ToString("yyyyMMddTHHmmssZ")
$name = if ($Quick) { "run-$stamp-quick" } else { "run-$stamp" }
$dir = Join-Path $Out $name
if (Test-Path $dir) { throw "run folder $dir exists; refusing to overwrite" }
New-Item -ItemType Directory -Path $dir | Out-Null
$revision = (git rev-parse --short HEAD).Trim()
$dirty = (git status --porcelain --untracked-files=no | Measure-Object).Count
$revText = if ($dirty -gt 0) { "$revision+working-tree" } else { $revision }
Set-Content -Encoding utf8 (Join-Path $dir "revision.txt") $revText
$qt = $env:MG_QT_BIN
if (-not $qt) { $qt = "C:\Qt\6.11.1\msvc2022_64\bin" }
if (Test-Path $qt) { $env:PATH = "$qt;$env:PATH" }
$commands = @("# MG-551 performance gate $name, revision $revText, build $Build, mode " + $(if ($Quick) { "quick" } else { "full" }))
$selected = @()
if ($Only) { $selected = $Only.Split(",") | ForEach-Object { $_.Trim() } }
foreach ($prop in $manifest.reports.PSObject.Properties) {
    $key = $prop.Name
    $r = $prop.Value
    if ($selected.Count -gt 0 -and $selected -notcontains $key) { $commands += "$key skipped (-Only)"; continue }
    $exe = Join-Path $Build ($r.bench + ".exe")
    $outFile = Join-Path $dir $r.file
    $argsList = if ($Quick) { $r.quick_args } else { $r.args }
    $argv = @($argsList | ForEach-Object { $_.Replace("{out}", $outFile).Replace("{revision}", $revText) })
    $log = Join-Path $dir ($key + ".log")
    if ($r.platform) { $env:QT_QPA_PLATFORM = $r.platform } else { Remove-Item Env:QT_QPA_PLATFORM -ErrorAction SilentlyContinue }
    $line = "$($r.bench) $($argv -join ' ')" + $(if ($r.platform) { "  (QT_QPA_PLATFORM=$($r.platform))" } else { "" })
    if (-not (Test-Path $exe)) { $commands += "$line -> missing executable"; continue }
    $timeout = if ($r.timeout_s) { [int]$r.timeout_s } else { 600 }
    $t0 = Get-Date
    $p = Start-Process -FilePath $exe -ArgumentList $argv -NoNewWindow -PassThru `
        -RedirectStandardOutput $log -RedirectStandardError "$log.err"
    $null = $p.Handle  # keeps the exit code readable after the process ends
    if (-not $p.WaitForExit($timeout * 1000)) {
        Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
        $p.WaitForExit()
        $secs = [math]::Round(((Get-Date) - $t0).TotalSeconds, 1)
        $commands += "$line -> TIMEOUT after $timeout s (killed after $secs s); its metrics are not measured"
        if (Test-Path $outFile) { Move-Item $outFile "$outFile.partial" }
    } else {
        $secs = [math]::Round(((Get-Date) - $t0).TotalSeconds, 1)
        $commands += "$line -> exit $($p.ExitCode) in $secs s"
    }
    Set-Content -Encoding utf8 (Join-Path $dir "commands.txt") $commands
}
Remove-Item Env:QT_QPA_PLATFORM -ErrorAction SilentlyContinue
Set-Content -Encoding utf8 (Join-Path $dir "commands.txt") $commands
$repoCheck = Join-Path $Build "mg_repo_check.exe"
& $repoCheck performance-gate --root $repo run $dir
$gateExit = $LASTEXITCODE
& $repoCheck performance-gate --root $repo check (Join-Path $dir "gate.json")
$checkExit = $LASTEXITCODE
Add-Content -Encoding utf8 (Join-Path $dir "commands.txt") "performance_gate run -> exit $gateExit; check -> exit $checkExit"
Write-Output "gate folder: $dir (run exit $gateExit, check exit $checkExit)"
if ($checkExit -ne 0) { exit 2 }
exit $gateExit
