<#
.SYNOPSIS
  MG-521 / MG-523 guided MIDI device check with the studio's own Windows MIDI path (WinMM services).

.DESCRIPTION
  Uses the Release tool midi_roundtrip_probe (tests/tools/midi_roundtrip_probe.cpp), which drives the same
  MidiInputService / MidiOutputService the studio uses for Transport > MIDI devices.
    1. Lists the MIDI input and output ports Windows reports (opens nothing).
    2. The owner chooses an output and/or an input (by number, or -OutputPort / -InputPort by name).
    3. Output: plays a fixed 8-note phrase on the chosen output, then the safe reset. The owner says what was heard
       or seen on the device (recorded as the owner's own observation).
    4. Input: listens for -ListenSeconds while the owner plays keys; every received message is logged.
    5. Optional round trip (-RoundTrip): output and input connected by a cable, a device's MIDI thru, or a virtual
       loopback port such as loopMIDI: every scheduled message must come back in order, latency is printed.
  -Kind says what was connected: 'physical' (a USB or DIN MIDI device) or 'virtual' (a loopback port; NOT device
  evidence). Evidence: .autonomy/evidence/MG-521/owner-<UTC>/ (input) and MG-523/owner-<UTC>/ (output). Nothing is
  downloaded or installed and no song is changed. Safe to repeat: every run writes new folders.

  What it proves: the studio's Windows MIDI code opens, sends to and receives from the named port on this machine.
  What it does not prove: other devices or drivers, sound quality, or timing under the full studio load.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\owner\midi-device-check.ps1
.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\owner\midi-device-check.ps1 -Kind virtual -OutputPort "MG Loop" -InputPort "MG Loop" -RoundTrip -NoPrompt
#>
[CmdletBinding()]
param(
    [ValidateSet('physical', 'virtual')][string]$Kind = 'physical',
    [string]$OutputPort = '',
    [string]$InputPort = '',
    [int]$ListenSeconds = 20,
    [switch]$RoundTrip,
    [switch]$NoPrompt,
    [string]$BuildDir = '',
    [string]$EvidenceRoot = '',
    [switch]$DryRun
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'owner-common.ps1')

$repo = Get-OwnerRepoRoot
if (-not $BuildDir) { $BuildDir = Join-Path $repo 'build\windows-msvc' }
$probe = Find-OwnerTestProgram -BuildDir $BuildDir -Name 'midi_roundtrip_probe'
$qtBin = Get-OwnerQtBin -BuildDir $BuildDir

if ($DryRun) {
    Write-Host "DRY RUN: kind $Kind; probe: $(if ($probe) { (ConvertTo-OwnerRedacted $probe.Exe) + ' ' + $probe.Program } else { 'not built (build Release first)' })"
    Write-Host "DRY RUN: steps: list ports -> choose -> output phrase -> listen $ListenSeconds s -> round trip: $([bool]$RoundTrip)"
    Write-Host "DRY RUN: evidence would go to .autonomy/evidence/MG-521/owner-<timestamp>/ and MG-523/owner-<timestamp>/"
    Write-Host "midi-device-check: DRY RUN OK"
    exit 0
}
if (-not $probe) {
    Write-Host "mg_qt_tests.exe with the midi_roundtrip_probe program not found under $(ConvertTo-OwnerRedacted $BuildDir). Build first:"
    Write-Host "  cmake --preset windows-msvc; cmake --build --preset windows-msvc-release -j 16 --target mg_qt_tests"
    exit 2
}
if ($qtBin) { $env:PATH = $qtBin + ';' + $env:PATH; $env:QT_PLUGIN_PATH = Join-Path $qtBin '..\plugins' }

function Invoke-Probe([string[]]$ProbeArgs) {
    $lines = @(& $probe.Exe $probe.Program @ProbeArgs 2>&1 | ForEach-Object { $s = [string]$_; Write-Host $s; $s })
    return [pscustomobject]@{ ExitCode = $LASTEXITCODE; Lines = $lines }
}

function Select-Port([string]$Label, [string[]]$Names, [string]$Given) {
    if ($Given) {
        if ($Names -notcontains $Given) { throw "The $Label port '$Given' is not in the list Windows reports." }
        return $Given
    }
    if ($NoPrompt -or $Names.Count -eq 0) { return '' }
    $answer = Read-Host "Number of the $Label port to use (Enter = skip)"
    if (-not $answer) { return '' }
    $i = [int]$answer
    if ($i -lt 0 -or $i -ge $Names.Count) { throw "No $Label port number $i." }
    return $Names[$i]
}

$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMddTHHmmssZ')
$inDir = New-OwnerEvidenceDir -Id 'MG-521' -Root $EvidenceRoot -Stamp $stamp
$outDir = New-OwnerEvidenceDir -Id 'MG-523' -Root $EvidenceRoot -Stamp $stamp
$log = Join-Path $outDir 'midi-device-check.log'
$commit = (& git -C $repo rev-parse HEAD 2>$null)
$facts = Get-OwnerHostFacts
Write-OwnerLog $log "# MG-521/MG-523 MIDI device check $stamp at commit $commit"
Write-OwnerLog $log "kind: $Kind $(if ($Kind -eq 'virtual') { '(virtual loopback port: NOT physical device evidence)' } else { '(physical device named by the owner)' })"
Write-OwnerLog $log "os: $($facts.Os)"

Write-OwnerLog $log "## ports (API enumeration, nothing opened)"
$list = Invoke-Probe @('--list')
$list.Lines | ForEach-Object { Add-Content -LiteralPath $log -Value (ConvertTo-OwnerRedacted $_) -Encoding UTF8 }
$ins = @($list.Lines | Where-Object { $_ -match '^\s+in\[\d+\] ' } | ForEach-Object { $_ -replace '^\s+in\[\d+\] ', '' })
$outs = @($list.Lines | Where-Object { $_ -match '^\s+out\[\d+\] ' } | ForEach-Object { $_ -replace '^\s+out\[\d+\] ', '' })

$outName = Select-Port 'output' $outs $OutputPort
$inName = Select-Port 'input' $ins $InputPort
$results = [ordered]@{ kind = $Kind; output = $outName; input = $inName; output_play = 'not run'; owner_heard = 'not asked'; listen = 'not run'; roundtrip = 'not run' }

if ($outName -and -not $RoundTrip) {
    Write-OwnerLog $log "## output: phrase to '$outName'"
    $r = Invoke-Probe @('--out', $outName)
    $r.Lines | ForEach-Object { Add-Content -LiteralPath $log -Value (ConvertTo-OwnerRedacted $_) -Encoding UTF8 }
    $results.output_play = "exit $($r.ExitCode)"
    if (-not $NoPrompt) {
        $results.owner_heard = Read-Host "What did the device do? (for example: 8 rising notes heard; nothing; wrong sound)"
        Write-OwnerLog $log "owner observation: $($results.owner_heard)"
    }
}
if ($inName -and -not $RoundTrip -and -not $NoPrompt) {
    Write-OwnerLog $log "## input: listening $ListenSeconds s on '$inName' (play some keys)"
    $r = Invoke-Probe @('--in', $inName, '--listen', "$ListenSeconds")
    $r.Lines | ForEach-Object { Add-Content -LiteralPath (Join-Path $inDir 'listen.log') -Value (ConvertTo-OwnerRedacted $_) -Encoding UTF8 }
    $results.listen = "exit $($r.ExitCode); " + (($r.Lines | Where-Object { $_ -like 'RESULT*' }) -join ' ')
    Write-OwnerLog $log "listen: $($results.listen)"
}
if ($RoundTrip) {
    if (-not ($outName -and $inName)) { throw "-RoundTrip needs both an output and an input port." }
    Write-OwnerLog $log "## round trip: '$outName' -> '$inName'"
    $r = Invoke-Probe @('--out', $outName, '--in', $inName)
    $r.Lines | ForEach-Object { Add-Content -LiteralPath (Join-Path $outDir 'roundtrip.log') -Value (ConvertTo-OwnerRedacted $_) -Encoding UTF8 }
    $results.roundtrip = "exit $($r.ExitCode); " + (($r.Lines | Where-Object { $_ -like 'RESULT*' }) -join ' ')
    Write-OwnerLog $log "roundtrip: $($results.roundtrip)"
}

$md = @("# MG-521/MG-523 MIDI device check (owner run $stamp)", "", "- Commit: $commit", "- OS: $($facts.Os)",
    "- Kind: $Kind$(if ($Kind -eq 'virtual') { ' - virtual loopback port, not a physical device' })",
    "- Output port: $(if ($outName) { $outName } else { 'none chosen' }); playback: $($results.output_play); owner observation: $($results.owner_heard)",
    "- Input port: $(if ($inName) { $inName } else { 'none chosen' }); listen: $($results.listen)",
    "- Round trip: $($results.roundtrip)", "",
    "Raw output: midi-device-check.log, roundtrip.log (MG-523 folder), listen.log (MG-521 folder).")
$text = ConvertTo-OwnerRedacted ($md -join "`n")
Set-Content -LiteralPath (Join-Path $outDir 'summary.md') -Value $text -Encoding UTF8
Set-Content -LiteralPath (Join-Path $inDir 'summary.md') -Value $text -Encoding UTF8
Copy-Item -LiteralPath $log -Destination (Join-Path $inDir 'midi-device-check.log')
Write-Host "Evidence: $(ConvertTo-OwnerRedacted $inDir) and $(ConvertTo-OwnerRedacted $outDir)"
Write-Host "midi-device-check: DONE"
exit 0
