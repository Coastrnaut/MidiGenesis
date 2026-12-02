<#
.SYNOPSIS
  MG-295 / MG-104 / MG-526: stage, wait for and clean up the Ableton Live import check.

.DESCRIPTION
  Live runs MIDI Remote Scripts only when the user selects them as a Control Surface in Settings > Link, Tempo & MIDI,
  so the run has three steps around that one selection (done by the operator, by hand or by UI automation):

    -Action Stage    copies scripts/daw/ableton/MidiGenesisCheck with config.json (the results folder) into a user
                     Remote Scripts folder: -ScriptHome Preferences (default) is Live's local
                     "Preferences\User Remote Scripts"; -ScriptHome UserLibrary is "<User Library>\Remote Scripts"
                     (read from Live's Library.cfg). Use UserLibrary only when that folder is not cloud-synced: the
                     2026-12-02 run used Preferences because the User Library sits in a OneDrive-synced Documents
                     folder, and the run must upload nothing. Stage also builds -ProjectDir: a copy of Live's built-in
                     DefaultLiveSet.als plus the MIDI files of the input manifest (sha256-checked). The operator opens
                     that Set, so the files appear under the Browser's Current Project. Only these two folders are
                     created (plus the Remote Scripts parent if it was missing); all are recorded in the run log.
    -Action Wait     waits for the script's done marker (ableton-done.txt) in -OutDir, at most -TimeoutSeconds
                     (capped at 1800 = 30 minutes).
    -Action Cleanup  removes the staged script folder (and its parent when Stage created it and it is now empty) and
                     -ProjectDir, and reports any Ableton Live process still running.

  Live itself is started and closed by the operator (closing must answer "Don't Save"); nothing here saves a Set,
  edits Live preferences, downloads anything or contacts the network. Log lines replace the user-profile path with
  %USERPROFILE% so the log can be committed.

.EXAMPLE
  powershell -NoProfile -File scripts/daw/run_ableton_import.ps1 -Action Stage -Inputs <run>\inputs -ProjectDir <scratch>\proj -OutDir <evidence>
#>
param(
    [Parameter(Mandatory = $true)][ValidateSet('Stage', 'Wait', 'Cleanup')][string]$Action,
    [Parameter(Mandatory = $true)][string]$OutDir,
    [string]$Inputs = '',
    [string]$ProjectDir = '',
    [ValidateSet('Preferences', 'UserLibrary')][string]$ScriptHome = 'Preferences',
    [string]$UserLibrary = '',
    [string]$LiveVersion = '12.4.16',
    [string]$DefaultSet = 'C:\ProgramData\Ableton\Live 12 Standard\Resources\Builtin\Templates\DefaultLiveSet.als',
    [string[]]$Modes = @('session', 'arrangement'),
    [int]$TimeoutSeconds = 1800
)
$ErrorActionPreference = 'Stop'
if ($TimeoutSeconds -gt 1800) { throw 'TimeoutSeconds is capped at 1800' }
New-Item -ItemType Directory -Force $OutDir | Out-Null
$OutDir = (Resolve-Path $OutDir).Path
$log = Join-Path $OutDir 'ableton-run.log'
function Get-Scrubbed([string]$s) { return $s.Replace($env:USERPROFILE, '%USERPROFILE%').Replace($env:USERPROFILE.Replace('\', '/'), '%USERPROFILE%') }
function Write-RunLog([string]$m) {
    $line = '{0:yyyy-MM-ddTHH:mm:ss} {1} {2}' -f (Get-Date), $Action, (Get-Scrubbed $m)
    Add-Content -Path $log -Value $line -Encoding utf8
    Write-Output $line
}

$prefs = Join-Path $env:APPDATA "Ableton\Live $LiveVersion\Preferences"
if ($ScriptHome -eq 'Preferences') {
    $remote = Join-Path $prefs 'User Remote Scripts'
} else {
    if (-not $UserLibrary) {
        [xml]$x = Get-Content -Raw (Join-Path $prefs 'Library.cfg')
        $proj = $x.Ableton.ContentLibrary.UserLibrary.LibraryProject
        $UserLibrary = Join-Path ($proj.ProjectPath.Value -replace '/', '\') $proj.ProjectName.Value
    }
    $remote = Join-Path $UserLibrary 'Remote Scripts'
}
$target = Join-Path $remote 'MidiGenesisCheck'
$marker = Join-Path $OutDir 'ableton-stage.json'

switch ($Action) {
    'Stage' {
        if (Test-Path $target) { throw "already staged: $target (run -Action Cleanup first)" }
        if (-not $Inputs -or -not $ProjectDir) { throw '-Inputs and -ProjectDir are required for Stage' }
        if (Test-Path $ProjectDir) { throw "project folder exists: $ProjectDir" }
        $manifest = Get-Content -Raw (Join-Path $Inputs 'manifest.json') | ConvertFrom-Json
        $createdRemote = -not (Test-Path $remote)
        New-Item -ItemType Directory -Force $target | Out-Null
        Write-RunLog ("created {0}{1}" -f $target, $(if ($createdRemote) { ' (and its parent)' } else { '' }))
        Copy-Item (Join-Path $PSScriptRoot 'ableton\MidiGenesisCheck\__init__.py') $target
        New-Item -ItemType Directory -Force $ProjectDir | Out-Null
        Copy-Item $DefaultSet (Join-Path $ProjectDir 'MidiGenesisCheck.als')
        Write-RunLog "created $ProjectDir with a copy of Live's built-in DefaultLiveSet.als (MidiGenesisCheck.als)"
        $names = @()
        foreach ($p in $manifest.files.PSObject.Properties) {
            if ($p.Name -notlike '*.mid') { continue }
            $src = Join-Path $Inputs $p.Name
            $sha = (Get-FileHash -Algorithm SHA256 $src).Hash.ToLowerInvariant()
            if ($sha -ne $p.Value) { throw "sha256 mismatch: $($p.Name)" }
            Copy-Item $src $ProjectDir
            $names += $p.Name
        }
        $config = [ordered]@{ out_dir = ($OutDir -replace '\\', '/'); modes = $Modes; files = @($names | Sort-Object)
                              browser_root = 'current_project'; browser_path = @() }
        $config | ConvertTo-Json -Depth 4 | Set-Content -Encoding utf8 (Join-Path $target 'config.json')
        [ordered]@{ target = (Get-Scrubbed $target); project = (Get-Scrubbed $ProjectDir); script_home = $ScriptHome
                    created_remote_parent = $createdRemote; files = $names.Count } |
            ConvertTo-Json | Set-Content -Encoding utf8 $marker
        Remove-Item (Join-Path $OutDir 'ableton-done.txt') -ErrorAction SilentlyContinue
        Write-RunLog "staged script and config.json; $($names.Count) MIDI files (sha256 verified); modes $($Modes -join ',')"
    }
    'Wait' {
        $done = Join-Path $OutDir 'ableton-done.txt'
        $sw = [System.Diagnostics.Stopwatch]::StartNew()
        Write-RunLog "waiting for the done marker (cap $TimeoutSeconds s)"
        while (-not (Test-Path $done) -and $sw.Elapsed.TotalSeconds -lt $TimeoutSeconds) { Start-Sleep -Seconds 2 }
        if (Test-Path $done) {
            Write-RunLog "done marker after $([math]::Round($sw.Elapsed.TotalSeconds, 1)) s"
            Get-Content $done | ForEach-Object { Write-RunLog "script: $_" }
            exit 0
        }
        Write-RunLog 'timeout: no done marker'
        exit 1
    }
    'Cleanup' {
        $createdRemote = $false
        if (Test-Path $marker) { $createdRemote = [bool](Get-Content -Raw $marker | ConvertFrom-Json).created_remote_parent }
        if (Test-Path $target) { Remove-Item -Recurse -Force $target; Write-RunLog "removed $target" }
        else { Write-RunLog "nothing to remove at $target" }
        if ($ProjectDir -and (Test-Path $ProjectDir)) { Remove-Item -Recurse -Force $ProjectDir; Write-RunLog "removed $ProjectDir" }
        if ($createdRemote -and (Test-Path $remote) -and -not (Get-ChildItem -Force $remote)) {
            Remove-Item -Force $remote; Write-RunLog "removed empty $remote (created by Stage)"
        }
        $projLeft = [bool]($ProjectDir -and (Test-Path $ProjectDir))
        Write-RunLog ("staged script folder present: {0}; project folder present: {1}" -f (Test-Path $target), $projLeft)
        $live = @(Get-Process | Where-Object { $_.ProcessName -like 'Ableton Live*' })
        Write-RunLog "Ableton Live processes running: $($live.Count)"
        if ($live.Count) { exit 1 }
    }
}
