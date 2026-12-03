<#
.SYNOPSIS
  Measures configure, clean, no-op and incremental build times and the ctest time of one preset in a fresh
  binary directory, and records the host conditions (CPU load, concurrent compiler processes) with every timing (MG-639).

.DESCRIPTION
  Every step is timed with a wall clock; nothing is estimated. While a step runs, a sampler records the CPU load
  and the number of cl.exe / link.exe / MSBuild.exe processes on the host every 10 seconds, so a timing taken on a
  loaded machine says so. Results go to <OutDir>/<Label>.json and a raw log per step. Every command runs at
  below-normal priority (lead policy 2026-12-03; default -j 8). -SourceRoot measures another checkout (e.g. a clone
  at an earlier revision) with this script.

  The binary directory must be new or already belong to this script: it is never the preset's own build tree.
  The incremental steps update the modification time of one tracked file (content unchanged).

.EXAMPLE
  scripts/build_timing.ps1 -Preset windows-msvc -BinaryDir build/timing-full -Label full-after -OutDir out/timing
#>
param(
    [Parameter(Mandatory = $true)][ValidateSet('windows-msvc', 'windows-msvc-core')][string]$Preset,
    [Parameter(Mandatory = $true)][string]$BinaryDir,
    [Parameter(Mandatory = $true)][string]$Label,
    [Parameter(Mandatory = $true)][string]$OutDir,
    [string]$Steps = 'configure,clean-build,noop-build,touch-test,touch-core,touch-ast,ctest-list,ctest',
    [int]$Jobs = 8,
    [string]$SourceRoot = '',
    [ValidateSet('Release', 'Debug')][string]$Config = 'Release',
    [string]$Target = '',
    [string[]]$ConfigureArgs = @(),
    [string]$TestTouchFile = 'tests/core_standalone/main.cpp',
    [string]$CoreTouchFile = 'src/core/random.cpp',
    [string]$HeaderTouchFile = 'include/midigenesis/mgl/ast.h'
)
$ErrorActionPreference = 'Stop'
# Lead policy 2026-12-03: builds and tests at below-normal priority so the lead's gate keeps the CPU. A process created
# by a below-normal process gets below-normal priority by default, so every cmake/MSBuild/cl/ctest child inherits it
# (same effect as `start /belownormal`).
[System.Diagnostics.Process]::GetCurrentProcess().PriorityClass = [System.Diagnostics.ProcessPriorityClass]::BelowNormal
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
if ($SourceRoot) { $root = (Resolve-Path $SourceRoot).Path }
Set-Location $root
if (-not [System.IO.Path]::IsPathRooted($BinaryDir)) { $BinaryDir = Join-Path $root $BinaryDir }
if (-not [System.IO.Path]::IsPathRooted($OutDir)) { $OutDir = Join-Path $root $OutDir }
foreach ($own in @('build/windows-msvc', 'build/windows-msvc-core', 'build/windows-msvc-vs2022', 'build/windows-msvc-core-vs2022')) {
    if ((Join-Path $root $own) -eq $BinaryDir.TrimEnd('\', '/')) { throw "refusing the preset's own build tree $own" }
}
New-Item -ItemType Directory -Force $OutDir | Out-Null
$stepList = $Steps.Split(',') | ForEach-Object { $_.Trim() } | Where-Object { $_ }
$config = $Config
$buildArgs = @('--build', $BinaryDir, '--config', $config, '-j', "$Jobs")
if ($Target) { $buildArgs += @('--target', $Target) }

function Get-HostSample {
    $load = (Get-CimInstance Win32_Processor | Measure-Object -Property LoadPercentage -Average).Average
    $procs = Get-Process cl, link, MSBuild -ErrorAction SilentlyContinue
    [pscustomobject]@{
        cpu_load_percent = [math]::Round([double]$load, 1)
        cl = @($procs | Where-Object { $_.Name -eq 'cl' }).Count
        link = @($procs | Where-Object { $_.Name -eq 'link' }).Count
        msbuild = @($procs | Where-Object { $_.Name -eq 'MSBuild' }).Count
    }
}

function Invoke-TimedStep([string]$name, [string]$exe, [string[]]$arguments) {
    $log = Join-Path $OutDir "$Label-$name.log"
    $sampler = Start-Job -ScriptBlock {
        while ($true) {
            $load = (Get-CimInstance Win32_Processor | Measure-Object -Property LoadPercentage -Average).Average
            $procs = Get-Process cl, link, MSBuild -ErrorAction SilentlyContinue
            '{0}|{1}|{2}|{3}' -f $load, @($procs | Where-Object { $_.Name -eq 'cl' }).Count,
                @($procs | Where-Object { $_.Name -eq 'link' }).Count, @($procs | Where-Object { $_.Name -eq 'MSBuild' }).Count
            Start-Sleep -Seconds 10
        }
    }
    $before = Get-HostSample
    $started = Get-Date
    $sw = [System.Diagnostics.Stopwatch]::StartNew()
    # cmd redirects the output itself, so a native stderr line never becomes a PowerShell error; the process runs at
    # the below-normal priority this script set for itself (inherited by every child).
    $quoted = ($arguments | ForEach-Object { '"' + $_ + '"' }) -join ' '
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = $env:ComSpec
    $psi.Arguments = '/d /s /c ""' + $exe + '" ' + $quoted + ' > "' + $log + '" 2>&1"'
    $psi.UseShellExecute = $false
    $psi.WorkingDirectory = $root
    $proc = [System.Diagnostics.Process]::Start($psi)
    $proc.WaitForExit()
    $code = $proc.ExitCode
    $sw.Stop()
    $after = Get-HostSample
    Stop-Job $sampler | Out-Null
    $samples = @(Receive-Job $sampler | ForEach-Object {
            $p = "$_".Split('|'); [pscustomobject]@{ load = [double]$p[0]; cl = [int]$p[1]; link = [int]$p[2]; msbuild = [int]$p[3] } })
    Remove-Job $sampler -Force | Out-Null
    $summary = [ordered]@{
        step = $name
        command = "$exe $($arguments -join ' ')"
        exit_code = $code
        started_utc = $started.ToUniversalTime().ToString('yyyy-MM-ddTHH:mm:ssZ')
        seconds = [math]::Round($sw.Elapsed.TotalSeconds, 1)
        host_before = $before
        host_after = $after
        samples = $samples.Count
        cpu_load_mean = if ($samples.Count) { [math]::Round(($samples | Measure-Object load -Average).Average, 1) } else { $null }
        cpu_load_max = if ($samples.Count) { ($samples | Measure-Object load -Maximum).Maximum } else { $null }
        cl_max = if ($samples.Count) { ($samples | Measure-Object cl -Maximum).Maximum } else { $null }
        msbuild_max = if ($samples.Count) { ($samples | Measure-Object msbuild -Maximum).Maximum } else { $null }
        log = (Split-Path $log -Leaf)
    }
    "{0,-18} exit={1} {2,8:N1} s  load mean {3}% max {4}%  cl max {5}" -f $name, $code, $summary.seconds,
        $summary.cpu_load_mean, $summary.cpu_load_max, $summary.cl_max | Write-Host
    return [pscustomobject]$summary
}

function Touch-File([string]$rel) {
    $p = Join-Path $root $rel
    if (-not (Test-Path $p)) { throw "touch file not found: $rel" }
    (Get-Item $p).LastWriteTime = Get-Date
}

$results = @()
$cmake = (Get-Command cmake).Source
$ctest = (Get-Command ctest).Source
$ctestFilter = @()
if ($Preset -eq 'windows-msvc-core') { $ctestFilter = @('-E', '^(governance|docs)\.') }
foreach ($s in $stepList) {
    switch ($s) {
        'configure' {
            if (Test-Path (Join-Path $BinaryDir 'CMakeCache.txt')) { throw "$BinaryDir is not fresh: the configure step measures a new tree" }
            $results += Invoke-TimedStep 'configure' $cmake (@('--preset', $Preset, '-B', $BinaryDir) + $ConfigureArgs)
        }
        'clean-build' { $results += Invoke-TimedStep 'clean-build' $cmake $buildArgs }
        'noop-build' { $results += Invoke-TimedStep 'noop-build' $cmake $buildArgs }
        'touch-test' {
            Touch-File $TestTouchFile
            $results += Invoke-TimedStep 'touch-test' $cmake $buildArgs
        }
        'touch-core' {
            Touch-File $CoreTouchFile
            $results += Invoke-TimedStep 'touch-core' $cmake $buildArgs
        }
        'touch-ast' {
            Touch-File $HeaderTouchFile
            $results += Invoke-TimedStep 'touch-ast' $cmake $buildArgs
        }
        'ctest-list' { $results += Invoke-TimedStep 'ctest-list' $ctest (@('--test-dir', $BinaryDir, '-C', $config, '-N') + $ctestFilter) }
        'ctest' {
            $results += Invoke-TimedStep 'ctest' $ctest (@('--test-dir', $BinaryDir, '-C', $config, '-j', "$Jobs",
                    '--timeout', '600', '--output-on-failure', '--no-tests=error') + $ctestFilter)
        }
        default { throw "unknown step $s" }
    }
    $last = $results[-1]
    if ($last.exit_code -ne 0 -and $last.step -in @('configure', 'clean-build')) {
        Write-Host "stopping: $($last.step) failed (exit $($last.exit_code))"
        break
    }
}

$slnx = Get-ChildItem $BinaryDir -Filter '*.slnx' -ErrorAction SilentlyContinue | Select-Object -First 1
$projects = $null; $autogen = $null
if ($slnx) {
    $text = Get-Content $slnx.FullName -Raw
    $projects = ([regex]::Matches($text, 'Path="[^"]+\.vcxproj"')).Count
    $autogen = ([regex]::Matches($text, 'Path="[^"]+_autogen(_timestamp_deps)?\.vcxproj"')).Count
}
$cacheStatus = $null
$cache = Join-Path $BinaryDir 'CMakeCache.txt'
if (Test-Path $cache) {
    $m = Select-String -Path $cache -Pattern '^MG_COMPILER_CACHE_STATUS:[A-Z]+=(.*)$' | Select-Object -First 1
    if ($m) { $cacheStatus = $m.Matches[0].Groups[1].Value }
}
$report = [ordered]@{
    label = $Label
    preset = $Preset
    configuration = $config
    target = $Target
    configure_args = ($ConfigureArgs -join ' ')
    jobs = $Jobs
    priority = 'belownormal'
    source_revision = (git -C $root rev-parse HEAD)
    source_dirty = [bool](git -C $root status --porcelain --untracked-files=no)
    binary_dir = $BinaryDir
    logical_processors = [int](Get-CimInstance Win32_ComputerSystem).NumberOfLogicalProcessors
    vs_projects = $projects
    autogen_projects = $autogen
    compiler_cache_status = $cacheStatus
    steps = $results
}
$json = Join-Path $OutDir "$Label.json"
$report | ConvertTo-Json -Depth 6 | Set-Content -Encoding utf8 $json
Write-Host "wrote $json (projects=$projects autogen=$autogen)"
if (@($results | Where-Object { $_.exit_code -ne 0 }).Count) { exit 1 }
