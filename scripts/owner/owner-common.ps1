# Shared helpers for the owner validation scripts in scripts/owner/ (dot-sourced; defines functions only).
# Nothing here downloads, installs or changes system settings. Evidence goes to
# .autonomy/evidence/<ID>/owner-<UTC timestamp>/ (a new folder per run; existing evidence is never overwritten).
Set-StrictMode -Version 2.0

function Get-OwnerRepoRoot {
    return (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
}

function New-OwnerEvidenceDir {
    param([Parameter(Mandatory = $true)][string]$Id, [string]$Root = '', [string]$Stamp = '')
    if (-not $Root) { $Root = Join-Path (Get-OwnerRepoRoot) '.autonomy\evidence' }
    if (-not $Stamp) { $Stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMddTHHmmssZ') }
    $dir = Join-Path (Join-Path $Root $Id) ("owner-" + $Stamp)
    $n = 1
    while (Test-Path -LiteralPath $dir) { $n++; $dir = Join-Path (Join-Path $Root $Id) ("owner-" + $Stamp + "-" + $n) }
    New-Item -ItemType Directory -Path $dir -Force | Out-Null
    return $dir
}

# Replace the user's profile folder and machine-specific roots by placeholders so evidence files can be committed.
function ConvertTo-OwnerRedacted {
    param([AllowEmptyString()][string]$Text)
    if ($null -eq $Text) { return '' }
    $out = $Text
    foreach ($pair in @(@($env:USERPROFILE, '%USERPROFILE%'), @($env:LOCALAPPDATA, '%LOCALAPPDATA%'), @($env:APPDATA, '%APPDATA%'))) {
        if ($pair[0]) {
            $out = $out.Replace($pair[0], $pair[1]).Replace($pair[0].Replace('\', '/'), $pair[1])
        }
    }
    if ($env:USERNAME) { $out = $out -replace ('(?i)\\Users\\' + [regex]::Escape($env:USERNAME) + '(\\|\b)'), '\Users\%USERNAME%$1' }
    return $out
}

function Write-OwnerLog {
    param([Parameter(Mandatory = $true)][string]$Path, [AllowEmptyString()][string]$Text = '')
    $line = ConvertTo-OwnerRedacted $Text
    Write-Host $line
    Add-Content -LiteralPath $Path -Value $line -Encoding UTF8
}

# True when this process runs in a Remote Desktop (Terminal Services client) session.
function Test-OwnerRemoteSession {
    if (-not ('MgOwner.Native' -as [type])) {
        Add-Type -Namespace MgOwner -Name Native -MemberDefinition '[DllImport("user32.dll")] public static extern int GetSystemMetrics(int index);'
    }
    $sm = [MgOwner.Native]::GetSystemMetrics(0x1000)  # SM_REMOTESESSION
    $name = [string]$env:SESSIONNAME
    return [pscustomobject]@{ Remote = ($sm -ne 0 -or $name -like 'RDP-*'); SmRemoteSession = $sm; SessionName = $name }
}

function Test-OwnerAdmin {
    $id = [Security.Principal.WindowsIdentity]::GetCurrent()
    return (New-Object Security.Principal.WindowsPrincipal($id)).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

# Qt bin folder of the configured build (CMakeCache MG_QT_BIN_DIR), or '' when not found.
function Get-OwnerQtBin {
    param([Parameter(Mandatory = $true)][string]$BuildDir)
    $cache = Join-Path $BuildDir 'CMakeCache.txt'
    if (-not (Test-Path -LiteralPath $cache)) { return '' }
    $line = Select-String -LiteralPath $cache -Pattern '^MG_QT_BIN_DIR:[A-Z]+=(.+)$' | Select-Object -First 1
    if ($line) { return ($line.Matches[0].Groups[1].Value -replace '/', '\') }
    return ''
}

function Get-OwnerHostFacts {
    $os = Get-CimInstance Win32_OperatingSystem -ErrorAction SilentlyContinue
    $cpu = Get-CimInstance Win32_Processor -ErrorAction SilentlyContinue | Select-Object -First 1
    $gpus = @(Get-CimInstance Win32_VideoController -ErrorAction SilentlyContinue | ForEach-Object {
            [pscustomobject]@{ Name = $_.Name; DriverVersion = $_.DriverVersion; DriverDate = [string]$_.DriverDate; Status = $_.Status }
        })
    return [pscustomobject]@{
        Os = if ($os) { "$($os.Caption) $($os.Version) build $($os.BuildNumber)" } else { 'unknown' }
        Cpu = if ($cpu) { $cpu.Name.Trim() } else { 'unknown' }
        Gpus = $gpus
    }
}

function Get-OwnerSha256 {
    param([Parameter(Mandatory = $true)][string]$Path)
    # .NET instead of Get-FileHash: Windows PowerShell started from PowerShell 7 inherits its PSModulePath and cannot
    # autoload Get-FileHash (Microsoft.PowerShell.Utility), and the owner scripts must work from either shell.
    $stream = [System.IO.File]::OpenRead($ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Path))
    try {
        $sha = [System.Security.Cryptography.SHA256]::Create()
        try { $bytes = $sha.ComputeHash($stream) } finally { $sha.Dispose() }
    } finally { $stream.Dispose() }
    return -join ($bytes | ForEach-Object { $_.ToString('x2') })
}

# Release build tool (tests/tools or tests/gui target) by name under the build folder, or '' when it is not built.
function Find-OwnerBuildTool {
    param([Parameter(Mandatory = $true)][string]$BuildDir, [Parameter(Mandatory = $true)][string]$Name)
    $hit = Get-ChildItem -LiteralPath $BuildDir -Recurse -Filter ($Name + '.exe') -ErrorAction SilentlyContinue |
        Where-Object { $_.DirectoryName -match '\\Release$' } | Select-Object -First 1
    if ($hit) { return $hit.FullName }
    return ''
}

# Test and tool programs under tests/ are linked into the consolidated runners (mg_core_tests, mg_qt_tests,
# mg_studio_tests) and run as `<runner> <program> [args]`. Returns @{ Exe = runner path; Program = name } for the Release
# runner that holds $Name, or $null when it is not built.
function Find-OwnerTestProgram {
    param([Parameter(Mandatory = $true)][string]$BuildDir, [Parameter(Mandatory = $true)][string]$Name)
    foreach ($runner in 'mg_core_tests', 'mg_qt_tests', 'mg_studio_tests') {
        $exe = Find-OwnerBuildTool -BuildDir $BuildDir -Name $runner
        if ($exe -and (@(& $exe --list 2>$null) -contains $Name)) { return [pscustomobject]@{ Exe = $exe; Program = $Name } }
    }
    return $null
}

# MG-429 / MG-544 render benchmarks on the real windows platform plugin (never offscreen). Writes raw logs and the
# frame-budget report into $OutDir and returns a summary. $Mode labels the run (console-hardware-gl, remote-desktop).
function Invoke-OwnerRenderBenchmarks {
    param([Parameter(Mandatory = $true)][string]$BuildDir, [Parameter(Mandatory = $true)][string]$OutDir,
          [Parameter(Mandatory = $true)][string]$Log, [int]$Frames = 60, [int]$BudgetFrames = 120, [int]$BudgetRuns = 3,
          [hashtable]$ExtraEnvironment = @{}, [int]$BudgetTimeoutSec = 1800)
    $qtBin = Get-OwnerQtBin -BuildDir $BuildDir
    $envs = @{ 'QT_QPA_PLATFORM' = 'windows' }
    if ($qtBin) { $envs['PATH'] = $qtBin + ';' + $env:PATH; $envs['QT_PLUGIN_PATH'] = (Join-Path $qtBin '..\plugins') }
    foreach ($k in $ExtraEnvironment.Keys) { $envs[$k] = $ExtraEnvironment[$k] }
    $summary = [ordered]@{ roll_render_bench = 'not built'; layered_roll_accel = 'not built'; frame_budget = 'not built'; renderer = 'unknown'; software_gl = $null }

    $bench = Find-OwnerTestProgram -BuildDir $BuildDir -Name 'roll_render_bench'
    if ($bench) {
        Write-OwnerLog $Log "## roll_render_bench --frames $Frames (windows platform)"
        $r = Invoke-OwnerProcess -Exe $bench.Exe -Arguments @($bench.Program, '--frames', "$Frames") -Environment $envs -TimeoutSec 1800
        Set-Content -LiteralPath (Join-Path $OutDir 'roll-render-bench.log') -Value (ConvertTo-OwnerRedacted $r.Output) -Encoding UTF8
        Write-OwnerLog $Log (ConvertTo-OwnerRedacted $r.Output)
        $summary.roll_render_bench = "exit $($r.ExitCode)"
        $m = [regex]::Match($r.Output, 'renderer ([^,]+(?:\([^)]*\))?)')
        if ($m.Success) { $summary.renderer = $m.Groups[1].Value.Trim() }
    }
    $accel = Find-OwnerTestProgram -BuildDir $BuildDir -Name 'test_layered_roll_accel'
    if ($accel) {
        Write-OwnerLog $Log "## test_layered_roll_accel (windows platform)"
        $r = Invoke-OwnerProcess -Exe $accel.Exe -Arguments @($accel.Program) -Environment $envs -TimeoutSec 900
        Set-Content -LiteralPath (Join-Path $OutDir 'layered-roll-accel.log') -Value (ConvertTo-OwnerRedacted $r.Output) -Encoding UTF8
        Write-OwnerLog $Log (ConvertTo-OwnerRedacted $r.Output)
        $summary.layered_roll_accel = "exit $($r.ExitCode)"
    }
    $fb = Find-OwnerTestProgram -BuildDir $BuildDir -Name 'frame_budget_bench'
    if ($fb) {
        $report = Join-Path $OutDir 'frame-budget.json'
        Write-OwnerLog $Log "## frame_budget_bench --frames $BudgetFrames --runs $BudgetRuns (windows platform)"
        $r = Invoke-OwnerProcess -Exe $fb.Exe -Arguments @($fb.Program, '--out', $report, '--frames', "$BudgetFrames", '--runs', "$BudgetRuns") -Environment $envs -TimeoutSec $BudgetTimeoutSec
        Set-Content -LiteralPath (Join-Path $OutDir 'frame-budget.log') -Value (ConvertTo-OwnerRedacted $r.Output) -Encoding UTF8
        Write-OwnerLog $Log (ConvertTo-OwnerRedacted $r.Output)
        $summary.frame_budget = "exit $($r.ExitCode)"
        # MG-852: the frame-budget report checker is the mg_repo_check subcommand frame-budget (was a Python script).
        $checker = Find-OwnerBuildTool -BuildDir $BuildDir -Name 'mg_repo_check'
        if ($checker -and (Test-Path -LiteralPath $report)) {
            $c = Invoke-OwnerProcess -Exe $checker -Arguments @('frame-budget', '--root', (Get-OwnerRepoRoot), $report, '--record') -TimeoutSec 120
            Write-OwnerLog $Log "mg_repo_check frame-budget --record: exit $($c.ExitCode) $($c.Output.Trim())"
            $summary.frame_budget += "; checker exit $($c.ExitCode)"
        }
    }
    $summary.software_gl = [bool]($summary.renderer -match '(?i)llvmpipe|softpipe|GDI Generic|Basic Render|SwiftShader|WARP')
    return [pscustomobject]$summary
}

# Run an executable with arguments and extra environment variables; returns exit code and combined output.
function Invoke-OwnerProcess {
    param([Parameter(Mandatory = $true)][string]$Exe, [string[]]$Arguments = @(), [hashtable]$Environment = @{}, [int]$TimeoutSec = 600)
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = $Exe
    $psi.Arguments = ($Arguments | ForEach-Object { if ($_ -match '[\s"]') { '"' + ($_ -replace '"', '\"') + '"' } else { $_ } }) -join ' '
    $psi.UseShellExecute = $false
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $psi.CreateNoWindow = $false
    foreach ($k in $Environment.Keys) { $psi.EnvironmentVariables[$k] = [string]$Environment[$k] }
    $p = [System.Diagnostics.Process]::Start($psi)
    $outTask = $p.StandardOutput.ReadToEndAsync()
    $errTask = $p.StandardError.ReadToEndAsync()
    if (-not $p.WaitForExit($TimeoutSec * 1000)) {
        try { $p.Kill() } catch { }
        return [pscustomobject]@{ ExitCode = -1; Output = $outTask.Result + $errTask.Result + "`n(timed out after $TimeoutSec s)" }
    }
    $p.WaitForExit()
    return [pscustomobject]@{ ExitCode = $p.ExitCode; Output = ($outTask.Result + $errTask.Result) }
}
