<#
.SYNOPSIS
  MG-129: run a `midigenesis campaign` invocation while sampling measured process CPU and (if nvidia-smi exists)
  device GPU utilization once per interval, then write a CSV of samples and a measurement summary JSON.

.DESCRIPTION
  Start a campaign:   .\scripts\run-campaign.ps1 -Config campaign.json -Dir out\camp [-MaxJobs N] -OutDir meas -Label phase1
  Resume a campaign:  .\scripts\run-campaign.ps1 -Resume -Dir out\camp -OutDir meas -Label phase2
  Everything reported is measured; nothing is estimated or extrapolated. The engine is CPU-only, so GPU
  utilization is expected to be near zero. nvidia-smi values are device-wide (they include other processes).
  No network access, no downloads.
#>
[CmdletBinding()]
param(
    [string]$Config,
    [Parameter(Mandatory = $true)][string]$Dir,
    [int]$MaxJobs = -1,
    [switch]$Resume,
    [string]$Exe,
    [string]$OutDir = '.',
    [string]$Label = 'campaign',
    [int]$IntervalMs = 1000
)
$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
if (-not $Exe) {
    foreach ($c in @('build\windows-msvc\Release\midigenesis.exe', 'build\windows-msvc\Debug\midigenesis.exe',
                     'build\windows-msvc-core\Release\midigenesis.exe', 'build\windows-msvc-core\Debug\midigenesis.exe')) {
        $p = Join-Path $repo $c
        if (Test-Path $p) { $Exe = $p; break }
    }
}
if (-not $Exe -or -not (Test-Path $Exe)) { throw "midigenesis.exe not found; build first or pass -Exe" }
if (-not $Resume -and -not $Config) { throw "-Config is required unless -Resume is given" }
New-Item -ItemType Directory -Force $OutDir | Out-Null
$OutDir = (Resolve-Path $OutDir).Path

$cliArgs = @('campaign')
if ($Resume) { $cliArgs += @('--resume', "`"$Dir`"") } else { $cliArgs += @("`"$Config`"", '--dir', "`"$Dir`"") }
if ($MaxJobs -ge 0) { $cliArgs += @('--max-jobs', "$MaxJobs") }

$nvsmi = Get-Command nvidia-smi -ErrorAction SilentlyContinue
$gpuName = $null
if ($nvsmi) { try { $gpuName = (& $nvsmi.Source --query-gpu=name --format=csv,noheader | Select-Object -First 1).Trim() } catch { $gpuName = $null } }
$cores = [Environment]::ProcessorCount
$csvPath = Join-Path $OutDir "$Label-samples.csv"
$stdoutPath = Join-Path $OutDir "$Label-stdout.log"
$stderrPath = Join-Path $OutDir "$Label-stderr.log"
$rows = New-Object System.Collections.Generic.List[string]
$rows.Add('utc,elapsed_s,process_cpu_s,cpu_percent_of_machine,cpu_percent_of_one_core,working_set_mib,gpu_util_percent,gpu_mem_used_mib')

$sw = [Diagnostics.Stopwatch]::StartNew()
$startUtc = (Get-Date).ToUniversalTime().ToString('yyyy-MM-ddTHH:mm:ssZ')
$proc = Start-Process -FilePath $Exe -ArgumentList $cliArgs -NoNewWindow -PassThru -RedirectStandardOutput $stdoutPath -RedirectStandardError $stderrPath
$null = $proc.Handle   # keep a handle so exit code and CPU time remain readable after exit
$prevCpu = 0.0; $prevT = 0.0
$cpuPct = @(); $gpuUtil = @(); $gpuMem = @(); $lastCpu = 0.0; $peakWs = 0.0
while (-not $proc.HasExited) {
    Start-Sleep -Milliseconds $IntervalMs
    try { $proc.Refresh(); $cpu = $proc.TotalProcessorTime.TotalSeconds; $ws = $proc.WorkingSet64 / 1MB } catch { break }
    if ($proc.HasExited) { break }
    $t = $sw.Elapsed.TotalSeconds
    $dt = $t - $prevT
    $one = if ($dt -gt 0) { 100.0 * ($cpu - $prevCpu) / $dt } else { 0.0 }
    $mach = $one / $cores
    $prevCpu = $cpu; $prevT = $t; $lastCpu = $cpu
    if ($ws -gt $peakWs) { $peakWs = $ws }
    $gu = ''; $gm = ''
    if ($nvsmi) {
        try {
            $line = (& $nvsmi.Source --query-gpu=utilization.gpu,memory.used --format=csv,noheader,nounits | Select-Object -First 1)
            $parts = $line.Split(',') | ForEach-Object { $_.Trim() }
            $gu = [double]$parts[0]; $gm = [double]$parts[1]
            $gpuUtil += $gu; $gpuMem += $gm
        } catch { $gu = ''; $gm = '' }
    }
    $cpuPct += $mach
    $rows.Add(('{0},{1:F3},{2:F3},{3:F2},{4:F2},{5:F1},{6},{7}' -f (Get-Date).ToUniversalTime().ToString('o'), $t, $cpu, $mach, $one, $ws, $gu, $gm))
}
$proc.WaitForExit()
$sw.Stop()
$wall = $sw.Elapsed.TotalSeconds
$finalCpu = $null
try { $finalCpu = $proc.TotalProcessorTime.TotalSeconds } catch { $finalCpu = $null }
$exitCode = $proc.ExitCode
[IO.File]::WriteAllLines($csvPath, $rows)

function Stat($values) {
    if (-not $values -or $values.Count -eq 0) { return $null }
    $m = ($values | Measure-Object -Average -Maximum)
    return [ordered]@{ mean = [math]::Round($m.Average, 3); max = [math]::Round($m.Maximum, 3); samples = $values.Count }
}
$reportPath = Join-Path $Dir 'campaign_report.json'
$campaignReport = $null
if (Test-Path $reportPath) { $campaignReport = Get-Content $reportPath -Raw | ConvertFrom-Json }

$summary = [ordered]@{
    schema                 = 'midigenesis.campaign-measurement'
    label                  = $Label
    startedUtc             = $startUtc
    command                = "midigenesis " + ($cliArgs -join ' ')
    exitCode               = $exitCode
    wallSecondsMeasuredByScript = [math]::Round($wall, 3)
    processCpuSecondsAtExit = if ($null -ne $finalCpu) { [math]::Round($finalCpu, 3) } else { $null }
    averageCpuPercentOfMachineOverWall = if ($null -ne $finalCpu -and $wall -gt 0) { [math]::Round(100.0 * $finalCpu / $wall / $cores, 3) } else { $null }
    logicalProcessors      = $cores
    sampleIntervalMs       = $IntervalMs
    cpuPercentOfMachineSamples = Stat $cpuPct
    peakWorkingSetMiBSampled = [math]::Round($peakWs, 1)
    nvidiaSmiAvailable     = [bool]$nvsmi
    gpuName                = $gpuName
    gpuUtilPercentSamples  = Stat $gpuUtil
    gpuMemUsedMiBSamples   = Stat $gpuMem
    campaignReport         = if ($campaignReport) { [ordered]@{
        status = $campaignReport.status; stopReason = $campaignReport.stopReason
        jobsCompleted = $campaignReport.jobsCompleted; jobsTotal = $campaignReport.jobsTotal; jobsRunThisSession = $campaignReport.jobsRunThisSession
        resumed = $campaignReport.resumed; session = $campaignReport.session; totals = $campaignReport.totals } } else { $null }
    notes = @(
        'All values are measured during this run; nothing is extrapolated.',
        'CPU samples are deltas of the campaign process TotalProcessorTime per interval; samples are taken only while the process runs, so a run shorter than one interval has no samples.',
        'GPU values come from nvidia-smi and are device-wide (all processes). The MidiGenesis engine does not use the GPU.'
    )
}
$summaryPath = Join-Path $OutDir "$Label-summary.json"
$summary | ConvertTo-Json -Depth 8 | Out-File -Encoding utf8 $summaryPath
Get-Content $stdoutPath | Write-Host
Write-Host "measurement summary: $summaryPath"
Write-Host ("wall_s={0:F3} exit={1} cpu_mean%={2} gpu_mean%={3}" -f $wall, $exitCode, $summary.cpuPercentOfMachineSamples.mean, $summary.gpuUtilPercentSamples.mean)
exit $exitCode
