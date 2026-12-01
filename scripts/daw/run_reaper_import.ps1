<#
.SYNOPSIS
  MG-104 / MG-295 / MG-526: one headless-as-possible REAPER run that imports every listed MIDI file.

.DESCRIPTION
  Starts the given reaper.exe ONCE with `-nosplash -new scripts/daw/reaper_import_check.lua`, minimized, with the job
  list passed through environment variables. While it runs, a watcher (Win32 messages only, no mouse or keyboard
  input) does three things and logs each one:
    * minimizes every REAPER top-level window it sees, so the owner's screen stays clear;
    * answers REAPER's "MIDI file import" dialog (shown by Insert Media for multi-track files): it ticks
      "Expand N MIDI tracks to new REAPER tracks", "Import MIDI tempo map ..." and "Import N MIDI markers ..." and
      presses OK. Those are the settings a user picks to bring a full song in; the log records the original state;
    * logs (and leaves alone) any other window, such as the evaluation-licence notice.
  The run ends when the script writes its done marker (REAPER is then terminated: nothing is saved) or after
  -TimeoutSeconds (default 300), whichever comes first. REAPER is always killed at the end.

  Nothing is downloaded. Paths are passed as arguments; nothing inside the REAPER folder except reaper.exe is run.

.EXAMPLE
  powershell -NoProfile -File scripts/daw/run_reaper_import.ps1 -Reaper <portable>\reaper.exe -Jobs jobs.tsv -OutDir out
#>
param(
    [Parameter(Mandatory = $true)][string]$Reaper,
    [Parameter(Mandatory = $true)][string]$Jobs,
    [Parameter(Mandatory = $true)][string]$OutDir,
    [string]$Render = '',
    [int]$TimeoutSeconds = 300
)
$ErrorActionPreference = 'Stop'
if ($TimeoutSeconds -gt 300) { throw 'TimeoutSeconds is capped at 300' }
$script = Join-Path $PSScriptRoot 'reaper_import_check.lua'
New-Item -ItemType Directory -Force $OutDir | Out-Null
$log = Join-Path $OutDir 'reaper-run.log'
$done = Join-Path $OutDir 'reaper-done.txt'
Remove-Item $done -ErrorAction SilentlyContinue
function Write-RunLog([string]$m) { $line = '{0:HH:mm:ss.fff} {1}' -f (Get-Date), $m; Add-Content -Path $log -Value $line -Encoding utf8; Write-Output $line }

Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;
public static class MgWin {
    public delegate bool EnumProc(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc f, IntPtr l);
    [DllImport("user32.dll")] public static extern bool EnumChildWindows(IntPtr p, EnumProc f, IntPtr l);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetClassName(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr h);
    [DllImport("user32.dll")] public static extern bool ShowWindowAsync(IntPtr h, int cmd);
    [DllImport("user32.dll")] public static extern IntPtr SendMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
    public static string Text(IntPtr h) { var s = new StringBuilder(512); GetWindowText(h, s, 512); return s.ToString(); }
    public static string Cls(IntPtr h) { var s = new StringBuilder(256); GetClassName(h, s, 256); return s.ToString(); }
    public static List<IntPtr> Top(uint pid) {
        var r = new List<IntPtr>();
        EnumWindows((h, l) => { uint p; GetWindowThreadProcessId(h, out p); if (p == pid && IsWindowVisible(h)) r.Add(h); return true; }, IntPtr.Zero);
        return r;
    }
    public static List<IntPtr> Children(IntPtr parent) {
        var r = new List<IntPtr>();
        EnumChildWindows(parent, (h, l) => { r.Add(h); return true; }, IntPtr.Zero);
        return r;
    }
}
'@

$env:MG_REAPER_JOBS = (Resolve-Path $Jobs).Path
$env:MG_REAPER_DONE = $done
$env:MG_REAPER_RENDER = $Render
Write-RunLog "start $Reaper -nosplash -new $script (timeout $TimeoutSeconds s)"
$psi = New-Object System.Diagnostics.ProcessStartInfo
$psi.FileName = $Reaper
$psi.Arguments = "-nosplash -new `"$script`""
$psi.UseShellExecute = $true
$psi.WindowStyle = [System.Diagnostics.ProcessWindowStyle]::Minimized
$psi.WorkingDirectory = $OutDir
$p = [System.Diagnostics.Process]::Start($psi)
$sw = [System.Diagnostics.Stopwatch]::StartNew()
$seen = @{}
$BM_GETCHECK = 0x00F0; $BM_SETCHECK = 0x00F1; $BM_CLICK = 0x00F5
$outcome = 'timeout'
while ($sw.Elapsed.TotalSeconds -lt $TimeoutSeconds) {
    if ($p.HasExited) { $outcome = "exited $($p.ExitCode)"; break }
    if (Test-Path $done) { $outcome = 'done'; break }
    foreach ($h in [MgWin]::Top([uint32]$p.Id)) {
        $title = [MgWin]::Text($h)
        $kids = [MgWin]::Children($h)
        $texts = @($kids | ForEach-Object { [MgWin]::Text($_) } | Where-Object { $_ })
        $key = "$h|$title"
        if (-not $seen.ContainsKey($key)) {
            $seen[$key] = $true
            Write-RunLog ("window '{0}' class={1} controls=[{2}]" -f $title, [MgWin]::Cls($h), (($texts | Select-Object -First 12) -join ' | '))
        }
        $expand = $kids | Where-Object { $t = [MgWin]::Text($_); $t -like 'Expand * MIDI tracks*' -or $t -like 'Import MIDI tempo map*' }
        if ($expand) {
            foreach ($c in $kids) {
                $t = [MgWin]::Text($c)
                if ($t -like 'Expand * MIDI tracks*' -or $t -like 'Import MIDI tempo map*' -or $t -like 'Import * MIDI markers*') {
                    $was = [int][MgWin]::SendMessage($c, $BM_GETCHECK, [IntPtr]::Zero, [IntPtr]::Zero)
                    [void][MgWin]::SendMessage($c, $BM_SETCHECK, [IntPtr]1, [IntPtr]::Zero)
                    Write-RunLog "  import dialog: '$t' was $was, set 1"
                }
            }
            $ok = $kids | Where-Object { [MgWin]::Text($_) -eq 'OK' } | Select-Object -First 1
            if ($ok) { [void][MgWin]::SendMessage($ok, $BM_CLICK, [IntPtr]::Zero, [IntPtr]::Zero); Write-RunLog '  import dialog: OK pressed' }
            continue
        }
        if (-not [MgWin]::IsIconic($h)) { [void][MgWin]::ShowWindowAsync($h, 6) }
    }
    Start-Sleep -Milliseconds 200
}
Write-RunLog "outcome $outcome after $([math]::Round($sw.Elapsed.TotalSeconds, 1)) s"
if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force; Write-RunLog 'reaper terminated (nothing saved)' }
if (Test-Path $done) { Get-Content $done | ForEach-Object { Write-RunLog "script: $_" } }
if ($outcome -ne 'done') { exit 1 }
exit 0
