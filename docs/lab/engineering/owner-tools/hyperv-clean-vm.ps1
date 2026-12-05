<#
.SYNOPSIS
  MG-123 / MG-299 clean-Windows install and launch checks and the MG-351 hard power-off test in a disposable
  Hyper-V VM. Run by the owner, as administrator. Try it first with -DryRun (prints every step, changes nothing).

.DESCRIPTION
  1. Windows image: uses -IsoPath, or downloads Microsoft's official Windows 11 Enterprise evaluation ISO from the
     Microsoft Evaluation Center ONLY when -AcceptDownload is given (every redirect must stay on a microsoft.com host;
     the SHA-256 is recorded and compared with -IsoSha256 when given). -AcceptEvaluationLicense is always required:
     the VM is set up unattended, which skips the license page, so you confirm here that you accept the Windows
     evaluation license terms.
  2. Disposable VM: the image is applied offline into a new VHDX (no Windows Setup, no network needed), a local
     test account with a random password (kept in memory only, never written to evidence) is created by an unattend
     file, and a Generation 2 VM with Secure Boot and NO network adapter is created. Nothing in the VM can reach any
     network; files go in and out through PowerShell Direct.
  3. Copies in the release ZIP (and -InstallerPath when a release has an installer; this project currently ships a
     ZIP only), plus midigenesis_ws.exe and the mg_qt_tests.exe runner (workspace_powerloss_child helper) for step 5.
  4. MG-123 / MG-299 checks in the clean VM: no Qt, Visual Studio, Python or VC++ redistributable present; ZIP
     SHA-256 equal inside the VM; extract; with PATH reduced to System32: `midigenesis.exe --version`, `catalog`;
     the studio (default shell and --shell=classic) started with --smoke-test in the signed-in desktop session.
  5. MG-351 hard power-off: the helper commits versions to a workspace and prints an ACK after each commit; the host
     reads the ACKs live and calls Stop-VM -TurnOff (virtual power cut, no guest shutdown) mid-write. After a fresh
     boot: the workspace opens, `midigenesis_ws validate` passes, every ACKed version id is in
     `midigenesis_ws history`, and a new save works. Repeated -PowerCycles times on fresh workspace files.
  6. Collects logs into .autonomy/evidence/MG-123/owner-<UTC>/ (summary and raw logs; MG-299 and MG-351 folders get
     their parts), then removes the VM and its disk unless -KeepVm. The downloaded ISO stays under -VmRoot\iso for
     reuse. Running it again creates a new VM and new evidence folders; an older VM of this script is removed only with
     -Recreate.

  What it proves: the ZIP starts on a clean Windows 11 without developer tools; acknowledged saves survive a virtual
  power cut of the guest (the guest's own caches are lost).
  What it does not prove: physical drive caches (the VHDX lives on the host, whose cache survives a guest power cut),
  other Windows editions/languages, the studio's interactive workflows (create, play, export) - do those by hand in
  the VM with -KeepVm (see docs/lab/owner/owner-validation.md), or any listening result.

.EXAMPLE
  # As administrator, from the repository root, after building Release and running cpack:
  powershell -ExecutionPolicy Bypass -File scripts\owner\hyperv-clean-vm.ps1 -DryRun
  powershell -ExecutionPolicy Bypass -File scripts\owner\hyperv-clean-vm.ps1 -AcceptDownload -AcceptEvaluationLicense
#>
[CmdletBinding()]
param(
    [string]$ZipPath = '',
    [string]$InstallerPath = '',
    [string]$InstallerArguments = '',
    [string]$IsoPath = '',
    [string]$IsoUrl = 'https://go.microsoft.com/fwlink/?LinkId=2382600&clcid=0x409&culture=en-us&country=us',
    [string]$IsoSha256 = '',
    [switch]$AcceptDownload,
    [switch]$AcceptEvaluationLicense,
    [string]$VmName = 'mg-clean-vm',
    [string]$VmRoot = 'C:\mg-vm',
    [int]$ImageIndex = 1,
    [int]$MemoryGB = 4,
    [int]$PowerCycles = 3,
    [int]$SavesPerCycle = 600,
    [int]$BootTimeoutMinutes = 45,
    [string]$BuildDir = '',
    [string]$EvidenceRoot = '',
    [switch]$KeepVm,
    [switch]$Recreate,
    [switch]$DryRun
)
$ErrorActionPreference = 'Stop'
# Helpers formerly dot-sourced from scripts/owner/owner-common.ps1 (deleted by MG-865: the other owner checks are
# CMake scripts in cmake/owner/; this script is the one PowerShell exception). Functions only; nothing downloads.
function Get-OwnerRepoRoot {
    # docs/lab/engineering/owner-tools/ (moved from scripts/owner/ by MG-869, owner request 2026-12-05): four levels up
    return (Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path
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

$repo = Get-OwnerRepoRoot
if (-not $BuildDir) { $BuildDir = Join-Path $repo 'build\windows-msvc' }
$script:Log = $null
$script:Problems = New-Object System.Collections.Generic.List[string]
# Kept byte-identical after the move to docs/lab/engineering/owner-tools (MG-869): VMs made before the move carry it.
$VmMarker = 'Created by MidiGenesis scripts/owner/hyperv-clean-vm.ps1 (disposable)'
$GuestUser = 'mgtest'
$AllowedDownloadHost = '(^|\.)microsoft\.com$'

function Say([string]$Text) {
    if ($script:Log) { Write-OwnerLog $script:Log $Text } else { Write-Host (ConvertTo-OwnerRedacted $Text) }
}
# Every action that changes anything goes through Step: in -DryRun it is only printed.
function Step([string]$What, [scriptblock]$Do) {
    if ($DryRun) { Write-Host "DRY RUN: $(ConvertTo-OwnerRedacted $What)"; return $null }
    Say "STEP: $What"
    return (& $Do)
}

# ------------------------------------------------------------------------------------------------ preconditions
$facts = [ordered]@{}
$facts.admin = Test-OwnerAdmin
$facts.hyperv = [bool](Get-Command Get-VM -ErrorAction SilentlyContinue)
if (-not $ZipPath) {
    $z = Get-ChildItem -LiteralPath (Join-Path $BuildDir 'package') -Filter 'MidiGenesis-*-win64.zip' -ErrorAction SilentlyContinue |
        Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if ($z) { $ZipPath = $z.FullName }
}
$wsExe = Find-OwnerBuildTool -BuildDir $BuildDir -Name 'midigenesis_ws'
# The power-loss helper is a program of the mg_qt_tests runner (run as `mg_qt_tests.exe workspace_powerloss_child ...`);
# the runner also needs Qt6Test.dll, which the release package does not ship.
$child = Find-OwnerTestProgram -BuildDir $BuildDir -Name 'workspace_powerloss_child'
$childExe = if ($child) { $child.Exe } else { '' }
$qtBinDir = Get-OwnerQtBin -BuildDir $BuildDir
$qtTestDll = if ($qtBinDir) { Join-Path $qtBinDir 'Qt6Test.dll' } else { '' }
$pre = @(
    @('running as administrator', $facts.admin),
    @('Hyper-V PowerShell module available', $facts.hyperv),
    @('-AcceptEvaluationLicense given', [bool]$AcceptEvaluationLicense),
    @("release ZIP found ($ZipPath)", [bool]($ZipPath -and (Test-Path -LiteralPath $ZipPath))),
    @("midigenesis_ws.exe built ($wsExe)", [bool]$wsExe),
    @("mg_qt_tests.exe with workspace_powerloss_child built ($childExe)", [bool]$childExe),
    @("Qt6Test.dll found ($qtTestDll)", [bool]($qtTestDll -and (Test-Path -LiteralPath $qtTestDll))),
    @("Windows image: $(if ($IsoPath) { "-IsoPath $IsoPath" } elseif ($AcceptDownload) { "download from $IsoUrl" } else { 'none (give -IsoPath or -AcceptDownload)' })", [bool]($IsoPath -or $AcceptDownload)),
    @("installer: $(if ($InstallerPath) { $InstallerPath } else { 'none (this project ships a ZIP only)' })", $true)
)
Write-Host "MidiGenesis clean-VM check: preconditions"
$missing = 0
foreach ($p in $pre) {
    Write-Host ("  [{0}] {1}" -f $(if ($p[1]) { 'ok' } else { 'MISSING' }), (ConvertTo-OwnerRedacted $p[0]))
    if (-not $p[1]) { $missing++ }
}
if ($PowerCycles -lt 1 -or $PowerCycles -gt 20) { throw '-PowerCycles must be 1..20' }
if ($SavesPerCycle -lt 50 -or $SavesPerCycle -gt 900) { throw '-SavesPerCycle must be 50..900 (history must list every save)' }
if ($missing -gt 0 -and -not $DryRun) { Write-Host "Stopping: fix the MISSING items above (or try -DryRun)."; exit 2 }

# ------------------------------------------------------------------------------------------------ evidence
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMddTHHmmssZ')
if (-not $DryRun) {
    $ev123 = New-OwnerEvidenceDir -Id 'MG-123' -Root $EvidenceRoot -Stamp $stamp
    $ev299 = New-OwnerEvidenceDir -Id 'MG-299' -Root $EvidenceRoot -Stamp $stamp
    $ev351 = New-OwnerEvidenceDir -Id 'MG-351' -Root $EvidenceRoot -Stamp $stamp
    $script:Log = Join-Path $ev123 'host.log'
    Say "# MidiGenesis clean-VM run $stamp at commit $((& git -C $repo rev-parse HEAD 2>$null))"
    Say "host: $((Get-OwnerHostFacts).Os)"
}

# ------------------------------------------------------------------------------------------------ 1. image
function Resolve-OfficialUrl([string]$Url) {
    $u = $Url
    for ($i = 0; $i -lt 10; $i++) {
        $uri = [Uri]$u
        if ($uri.Scheme -ne 'https' -or $uri.Host -notmatch $AllowedDownloadHost) { throw "Refusing download: $u is not an https microsoft.com address" }
        $req = [Net.HttpWebRequest]::Create($uri)
        $req.Method = 'HEAD'
        $req.AllowAutoRedirect = $false
        $resp = $req.GetResponse()
        $code = [int]$resp.StatusCode
        $loc = $resp.Headers['Location']
        $resp.Close()
        if ($code -ge 300 -and $code -lt 400 -and $loc) { $u = ([Uri]::new($uri, $loc)).AbsoluteUri; continue }
        return $u
    }
    throw 'Refusing download: too many redirects'
}
$iso = Step "obtain the Windows evaluation image ($(if ($IsoPath) { $IsoPath } else { "download $IsoUrl into $VmRoot\iso after -AcceptDownload" }))" {
    if ($IsoPath) { $path = (Resolve-Path -LiteralPath $IsoPath).Path }
    else {
        $dir = Join-Path $VmRoot 'iso'
        New-Item -ItemType Directory -Force -Path $dir | Out-Null
        $final = Resolve-OfficialUrl $IsoUrl
        $name = [IO.Path]::GetFileName(([Uri]$final).AbsolutePath)
        if ($name -notmatch '\.iso$') { throw "Refusing download: $final is not an .iso" }
        $path = Join-Path $dir $name
        if (-not (Test-Path -LiteralPath $path)) {
            Say "downloading $final"
            Start-BitsTransfer -Source $final -Destination ($path + '.part')
            Move-Item -LiteralPath ($path + '.part') -Destination $path
        } else { Say "reusing the image downloaded earlier: $path" }
        Say "image URL: $final"
    }
    $sha = Get-OwnerSha256 $path
    Say "image: $path size $((Get-Item -LiteralPath $path).Length) SHA-256 $sha"
    if ($IsoSha256 -and $sha -ne $IsoSha256.ToLowerInvariant()) { throw "Image SHA-256 $sha does not match -IsoSha256" }
    $path
}

# ------------------------------------------------------------------------------------------------ 2. disk and VM
function New-GuestPassword {
    $bytes = New-Object byte[] 18
    [Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($bytes)
    return 'Mg' + (([Convert]::ToBase64String($bytes)) -replace '[^A-Za-z0-9]', 'x') + '7a'
}
function New-UnattendXml([string]$Password) {
    $pw = [Security.SecurityElement]::Escape($Password)
    $c = 'processorArchitecture="amd64" publicKeyToken="31bf3856ad364e35" language="neutral" versionScope="nonSxS"'
    return @"
<?xml version="1.0" encoding="utf-8"?>
<unattend xmlns="urn:schemas-microsoft-com:unattend" xmlns:wcm="http://schemas.microsoft.com/WMIConfig/2002/State">
  <settings pass="specialize">
    <component name="Microsoft-Windows-Shell-Setup" $c><ComputerName>MG-CLEAN</ComputerName></component>
  </settings>
  <settings pass="oobeSystem">
    <component name="Microsoft-Windows-International-Core" $c>
      <InputLocale>en-US</InputLocale><SystemLocale>en-US</SystemLocale><UILanguage>en-US</UILanguage><UserLocale>en-US</UserLocale>
    </component>
    <component name="Microsoft-Windows-Shell-Setup" $c>
      <OOBE><HideEULAPage>true</HideEULAPage><HideOEMRegistrationScreen>true</HideOEMRegistrationScreen><HideOnlineAccountScreens>true</HideOnlineAccountScreens><HideWirelessSetupInOOBE>true</HideWirelessSetupInOOBE><ProtectYourPC>3</ProtectYourPC></OOBE>
      <UserAccounts><LocalAccounts><LocalAccount wcm:action="add"><Name>$GuestUser</Name><Group>Administrators</Group><Password><Value>$pw</Value><PlainText>true</PlainText></Password></LocalAccount></LocalAccounts></UserAccounts>
      <AutoLogon><Enabled>true</Enabled><Username>$GuestUser</Username><LogonCount>999</LogonCount><Password><Value>$pw</Value><PlainText>true</PlainText></Password></AutoLogon>
      <TimeZone>UTC</TimeZone>
    </component>
  </settings>
</unattend>
"@
}
$password = New-GuestPassword
# The SecureString is built with .NET instead of ConvertTo-SecureString: that cmdlet lives in Microsoft.PowerShell.Security,
# which Windows PowerShell cannot autoload when it inherits a PowerShell 7 PSModulePath (pwsh terminal, CI runner), and the
# -DryRun must work there too.
$securePassword = New-Object System.Security.SecureString
foreach ($ch in $password.ToCharArray()) { $securePassword.AppendChar($ch) }
$securePassword.MakeReadOnly()
$cred = New-Object System.Management.Automation.PSCredential("$GuestUser", $securePassword)
$vhd = Join-Path (Join-Path $VmRoot $VmName) "$VmName.vhdx"

Step "remove an earlier VM named $VmName only if it carries this script's marker and -Recreate was given" {
    $old = Get-VM -Name $VmName -ErrorAction SilentlyContinue
    if ($old) {
        if (-not $Recreate) { throw "A VM named $VmName exists. Pass -Recreate to remove it (only VMs made by this script are removed)." }
        if ($old.Notes -ne $VmMarker) { throw "The VM $VmName was not created by this script; it is left alone. Use another -VmName." }
        if ($old.State -ne 'Off') { Stop-VM -VM $old -TurnOff -Force }
        $disks = @($old | Get-VMHardDiskDrive | ForEach-Object { $_.Path })
        Remove-VM -VM $old -Force
        foreach ($d in $disks) { if ($d -like "$VmRoot*") { Remove-Item -LiteralPath $d -Force -ErrorAction SilentlyContinue } }
    }
} | Out-Null

Step "create a 64 GB dynamic VHDX at $vhd and apply image index $ImageIndex offline (EFI + MSR + Windows partitions, bcdboot, unattend)" {
    New-Item -ItemType Directory -Force -Path (Split-Path $vhd) | Out-Null
    if (Test-Path -LiteralPath $vhd) { throw "$vhd exists; pass -Recreate or remove it." }
    New-VHD -Path $vhd -SizeBytes 64GB -Dynamic | Out-Null
    $disk = Mount-VHD -Path $vhd -Passthru | Get-Disk
    $isoImage = $null
    try {
        Initialize-Disk -Number $disk.Number -PartitionStyle GPT
        $efi = New-Partition -DiskNumber $disk.Number -Size 260MB -GptType '{c12a7328-f81f-11d2-ba4b-00a0c93ec93b}'
        Format-Volume -Partition $efi -FileSystem FAT32 -NewFileSystemLabel 'System' -Confirm:$false | Out-Null
        New-Partition -DiskNumber $disk.Number -Size 16MB -GptType '{e3c9e316-0b5c-4db8-817d-f92df00215ae}' | Out-Null
        $win = New-Partition -DiskNumber $disk.Number -UseMaximumSize -GptType '{ebd0a0a2-b9e5-4433-87c0-68b6b72699c7}'
        Format-Volume -Partition $win -FileSystem NTFS -NewFileSystemLabel 'Windows' -Confirm:$false | Out-Null
        $efi | Add-PartitionAccessPath -AssignDriveLetter
        $win | Add-PartitionAccessPath -AssignDriveLetter
        $s = (Get-Partition -DiskNumber $disk.Number -PartitionNumber $efi.PartitionNumber).DriveLetter
        $w = (Get-Partition -DiskNumber $disk.Number -PartitionNumber $win.PartitionNumber).DriveLetter
        $isoImage = Mount-DiskImage -ImagePath $iso -PassThru
        $isoDrive = ($isoImage | Get-Volume).DriveLetter
        $wim = @("${isoDrive}:\sources\install.wim", "${isoDrive}:\sources\install.esd") | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
        if (-not $wim) { throw 'The image has no sources\install.wim or install.esd' }
        $img = Get-WindowsImage -ImagePath $wim -Index $ImageIndex
        Say "applying: $($img.ImageName) ($($img.Version))"
        Expand-WindowsImage -ImagePath $wim -Index $ImageIndex -ApplyPath "${w}:\" | Out-Null
        & "${w}:\Windows\System32\bcdboot.exe" "${w}:\Windows" /s "${s}:" /f UEFI | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "bcdboot failed ($LASTEXITCODE)" }
        New-Item -ItemType Directory -Force -Path "${w}:\Windows\Panther" | Out-Null
        Set-Content -LiteralPath "${w}:\Windows\Panther\unattend.xml" -Value (New-UnattendXml $password) -Encoding UTF8
    } finally {
        if ($isoImage) { Dismount-DiskImage -ImagePath $iso | Out-Null }
        Dismount-VHD -Path $vhd
    }
} | Out-Null

Step "create Generation 2 VM $VmName ($MemoryGB GB, 2 vCPU, Secure Boot, NO network adapter, no checkpoints, guest services on)" {
    $vm = New-VM -Name $VmName -Generation 2 -MemoryStartupBytes ([int64]$MemoryGB * 1GB) -VHDPath $vhd -Path $VmRoot
    Set-VM -VM $vm -ProcessorCount 2 -CheckpointType Disabled -AutomaticCheckpointsEnabled $false -Notes $VmMarker
    Set-VMFirmware -VM $vm -EnableSecureBoot On -SecureBootTemplate MicrosoftWindows
    Get-VMNetworkAdapter -VM $vm | Remove-VMNetworkAdapter
    Enable-VMIntegrationService -VM $vm -Name 'Guest Service Interface'
    if (@(Get-VMNetworkAdapter -VM $vm).Count -ne 0) { throw 'The VM still has a network adapter' }
} | Out-Null

function Wait-Guest {
    $deadline = (Get-Date).AddMinutes($BootTimeoutMinutes)
    while ((Get-Date) -lt $deadline) {
        try {
            $s = New-PSSession -VMName $VmName -Credential $cred -ErrorAction Stop
            $ready = Invoke-Command -Session $s -ScriptBlock { param($u) [bool](Get-Process explorer -IncludeUserName -ErrorAction SilentlyContinue | Where-Object { $_.UserName -like "*\$u" }) } -ArgumentList $GuestUser
            if ($ready) { return $s }
            Remove-PSSession $s
        } catch { }
        Start-Sleep -Seconds 10
    }
    throw "The VM did not reach a signed-in desktop within $BootTimeoutMinutes minutes"
}

$session = Step "start the VM and wait (up to $BootTimeoutMinutes min) for PowerShell Direct and the auto-signed-in desktop of the test account" {
    Start-VM -Name $VmName
    Wait-Guest
}

# ------------------------------------------------------------------------------------------------ 3. copy in
$zipSha = if ($ZipPath -and (Test-Path -LiteralPath $ZipPath)) { Get-OwnerSha256 $ZipPath } else { '' }
Step "copy the release ZIP (SHA-256 $zipSha)$(if ($InstallerPath) { ', the installer' }), midigenesis_ws.exe, mg_qt_tests.exe and Qt6Test.dll into C:\mg\in" {
    Invoke-Command -Session $session -ScriptBlock { New-Item -ItemType Directory -Force -Path C:\mg\in, C:\mg\out | Out-Null }
    Copy-Item -ToSession $session -LiteralPath $ZipPath -Destination 'C:\mg\in\package.zip'
    if ($InstallerPath) { Copy-Item -ToSession $session -LiteralPath $InstallerPath -Destination ('C:\mg\in\' + (Split-Path $InstallerPath -Leaf)) }
    Copy-Item -ToSession $session -LiteralPath $wsExe -Destination 'C:\mg\in\midigenesis_ws.exe'
    Copy-Item -ToSession $session -LiteralPath $childExe -Destination 'C:\mg\in\mg_qt_tests.exe'
    Copy-Item -ToSession $session -LiteralPath $qtTestDll -Destination 'C:\mg\in\Qt6Test.dll'
} | Out-Null

# ------------------------------------------------------------------------------------------------ 4. clean install
$installCheck = {
    param($ZipSha, $User, $InstallerName, $InstallerArgs)
    $r = [ordered]@{}
    $os = Get-CimInstance Win32_OperatingSystem
    $r.os = "$($os.Caption) $($os.Version) build $($os.BuildNumber)"
    $r.network_adapters = @(Get-NetAdapter -ErrorAction SilentlyContinue).Count
    $r.qt_present = (Test-Path 'C:\Qt') -or [bool]$env:QTDIR
    $r.visual_studio_present = Test-Path 'C:\Program Files\Microsoft Visual Studio'
    $r.python_on_path = [bool](Get-Command python.exe -ErrorAction SilentlyContinue | Where-Object { $_.Source -notlike '*WindowsApps*' })
    $r.vcredist_registered = Test-Path 'HKLM:\SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\X64'
    $r.zip_sha256_in_vm = (Get-FileHash C:\mg\in\package.zip -Algorithm SHA256).Hash.ToLowerInvariant()
    $r.zip_sha256_matches = $r.zip_sha256_in_vm -eq $ZipSha
    Expand-Archive C:\mg\in\package.zip -DestinationPath C:\mg\zip -Force
    $bin = Get-ChildItem C:\mg\zip -Recurse -Filter midigenesis.exe | Select-Object -First 1 | ForEach-Object DirectoryName
    $r.bin = $bin
    $env:PATH = 'C:\Windows\System32;C:\Windows;C:\Windows\System32\WindowsPowerShell\v1.0'
    foreach ($v in 'QTDIR', 'QT_PLUGIN_PATH', 'QT_QPA_PLATFORM_PLUGIN_PATH', 'QML2_IMPORT_PATH') { Remove-Item "Env:$v" -ErrorAction SilentlyContinue }
    $o = & "$bin\midigenesis.exe" --version 2>&1; $r.cli_version_exit = $LASTEXITCODE; $r.cli_version = ($o -join ' ')
    $o = & "$bin\midigenesis.exe" catalog 2>&1; $r.cli_catalog_exit = $LASTEXITCODE; $r.cli_catalog_lines = @($o).Count
    # The studio runs in the signed-in desktop session (a scheduled task for the auto-signed-in account), not in this
    # remoting session, so it uses the real windows platform plugin.
    foreach ($shell in @('default', 'classic')) {
        $argsText = if ($shell -eq 'classic') { '--shell=classic --smoke-test' } else { '--smoke-test' }
        $outFile = "C:\mg\out\studio-$shell.txt"
        $cmd = "set PATH=C:\Windows\System32;C:\Windows&& start `"`" /wait `"$bin\midigenesis_studio.exe`" $argsText & echo !ERRORLEVEL! > `"$outFile.exit`""
        $action = New-ScheduledTaskAction -Execute 'cmd.exe' -Argument "/v:on /c $cmd"
        $principal = New-ScheduledTaskPrincipal -UserId $User -LogonType Interactive
        Register-ScheduledTask -TaskName "mg-studio-$shell" -Action $action -Principal $principal -Force | Out-Null
        Start-ScheduledTask -TaskName "mg-studio-$shell"
        $t0 = Get-Date
        while (-not (Test-Path "$outFile.exit") -and ((Get-Date) - $t0).TotalSeconds -lt 120) { Start-Sleep -Seconds 1 }
        $r["studio_${shell}_exit"] = if (Test-Path "$outFile.exit") { (Get-Content "$outFile.exit" -Raw).Trim() } else { 'timeout' }
        Unregister-ScheduledTask -TaskName "mg-studio-$shell" -Confirm:$false
    }
    if ($InstallerName) {
        $p = Start-Process -FilePath "C:\mg\in\$InstallerName" -ArgumentList $InstallerArgs -Wait -PassThru
        $r.installer_exit = $p.ExitCode
    } else { $r.installer_exit = 'no installer provided' }
    $r.app_errors = @(Get-WinEvent -FilterHashtable @{ LogName = 'Application'; Level = 2 } -MaxEvents 50 -ErrorAction SilentlyContinue |
            Where-Object { $_.Message -match 'midigenesis' } | ForEach-Object { $_.TimeCreated.ToString('s') + ' ' + $_.ProviderName + ': ' + ($_.Message -split "`n")[0] })
    [pscustomobject]$r
}
$install = Step "MG-123/MG-299: clean-machine facts, ZIP hash in the VM, extract, CLI --version and catalog with a System32-only PATH, studio --smoke-test (default and classic shell) in the desktop session" {
    $res = Invoke-Command -Session $session -ScriptBlock $installCheck -ArgumentList $zipSha, $GuestUser, $(if ($InstallerPath) { Split-Path $InstallerPath -Leaf } else { '' }), $InstallerArguments
    $res | Select-Object * -ExcludeProperty PSComputerName, RunspaceId, PSShowComputerName | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $ev123 'clean-install.json') -Encoding UTF8
    Copy-Item -FromSession $session -Path 'C:\mg\out\*' -Destination $ev123
    $res
}
if ($install) {
    $ok = ($install.zip_sha256_matches -and $install.cli_version_exit -eq 0 -and $install.cli_catalog_exit -eq 0 -and
        $install.studio_default_exit -eq '0' -and $install.studio_classic_exit -eq '0' -and -not $install.qt_present -and
        -not $install.visual_studio_present -and $install.network_adapters -eq 0)
    Say "clean install: $(if ($ok) { 'PASS' } else { 'FAIL' }) (details in clean-install.json)"
    if (-not $ok) { $script:Problems.Add('clean install checks failed') }
    Copy-Item -LiteralPath (Join-Path $ev123 'clean-install.json') -Destination $ev299
}

# ------------------------------------------------------------------------------------------------ 5. power cut
Step "MG-351: prepare C:\mg\pl\bin (copy of the extracted package bin + midigenesis_ws.exe + mg_qt_tests.exe + Qt6Test.dll)" {
    Invoke-Command -Session $session -ScriptBlock {
        $bin = Get-ChildItem C:\mg\zip -Recurse -Filter midigenesis.exe | Select-Object -First 1 | ForEach-Object DirectoryName
        New-Item -ItemType Directory -Force -Path C:\mg\pl | Out-Null
        Copy-Item -Path $bin -Destination C:\mg\pl\bin -Recurse -Force
        Copy-Item C:\mg\in\midigenesis_ws.exe, C:\mg\in\mg_qt_tests.exe, C:\mg\in\Qt6Test.dll -Destination C:\mg\pl\bin
    }
} | Out-Null

$cycles = New-Object System.Collections.Generic.List[object]
for ($cycle = 1; $cycle -le $PowerCycles; $cycle++) {
    $cutAfter = Get-Random -Minimum 5 -Maximum 120
    $res = Step "MG-351 cycle ${cycle}: run the helper ($SavesPerCycle saves into C:\mg\pl\ws$cycle), read ACKs live, Stop-VM -TurnOff after about $cutAfter ACKs, boot, verify" {
        $wsDir = "C:\mg\pl\ws$cycle"
        Invoke-Command -Session $session -ScriptBlock { param($d) New-Item -ItemType Directory -Force -Path $d | Out-Null } -ArgumentList $wsDir
        $job = Invoke-Command -Session $session -AsJob -ScriptBlock {
            param($d, $n)
            & C:\mg\pl\bin\mg_qt_tests.exe workspace_powerloss_child "$d\workspace.sqlite" $n 2>&1 | ForEach-Object { [string]$_ }
        } -ArgumentList $wsDir, $SavesPerCycle
        $acks = New-Object System.Collections.Generic.List[string]
        $done = $false
        $t0 = Get-Date
        while (-not $done -and $acks.Count -lt $cutAfter -and ((Get-Date) - $t0).TotalSeconds -lt 300) {
            foreach ($line in @(Receive-Job -Job $job)) {
                if ($line -like 'ACK *') { $acks.Add($line) }
                if ($line -eq 'DONE') { $done = $true }
            }
            Start-Sleep -Milliseconds 20
        }
        Stop-VM -Name $VmName -TurnOff -Force
        $cutAt = (Get-Date).ToUniversalTime().ToString('o')
        Remove-Job -Job $job -Force -ErrorAction SilentlyContinue
        Remove-PSSession -Session $session -ErrorAction SilentlyContinue
        Start-VM -Name $VmName
        $script:session = Wait-Guest
        $verify = Invoke-Command -Session $script:session -ScriptBlock {
            param($d)
            $o = [ordered]@{}
            $ready = & C:\mg\pl\bin\mg_qt_tests.exe workspace_powerloss_child "$d\workspace.sqlite" 0 2>&1
            $o.reopen_exit = $LASTEXITCODE; $o.reopen = ($ready -join ' ')
            $v = & C:\mg\pl\bin\midigenesis_ws.exe validate $d --json 2>&1
            $o.validate_exit = $LASTEXITCODE; $o.validate = ($v -join "`n")
            $h = & C:\mg\pl\bin\midigenesis_ws.exe history $d --limit 1000 --json 2>&1
            $o.history_exit = $LASTEXITCODE; $o.history = ($h -join "`n")
            $n = & C:\mg\pl\bin\mg_qt_tests.exe workspace_powerloss_child "$d\workspace.sqlite" 1 2>&1
            $o.new_save_exit = $LASTEXITCODE; $o.new_save = ($n -join ' ')
            [pscustomobject]$o
        } -ArgumentList $wsDir
        $missingAcks = @($acks | Where-Object { $f = $_ -split ' '; -not $verify.history.Contains('"' + $f[2] + '"') })
        [pscustomobject]@{
            cycle = $cycle; cut_at_utc = $cutAt; acks_seen_by_host = $acks.Count; last_ack_seen = $(if ($acks.Count) { $acks[$acks.Count - 1] } else { '' })
            helper_finished_before_cut = $done; reopen_exit = $verify.reopen_exit; reopen = $verify.reopen
            validate_exit = $verify.validate_exit; history_exit = $verify.history_exit; acked_versions_missing = $missingAcks.Count
            new_save_exit = $verify.new_save_exit
            verdict = $(if ($done) { 'inconclusive (all saves finished before the cut)' } elseif ($verify.reopen_exit -eq 0 -and $verify.validate_exit -eq 0 -and $missingAcks.Count -eq 0 -and $verify.new_save_exit -eq 0) { 'pass' } else { 'FAIL' })
            validate_output = $verify.validate
        }
    }
    if ($res) {
        $session = $script:session
        $cycles.Add($res)
        Say ("cycle {0}: acks seen {1}, missing {2}, validate exit {3}, new save exit {4} -> {5}" -f $res.cycle, $res.acks_seen_by_host, $res.acked_versions_missing, $res.validate_exit, $res.new_save_exit, $res.verdict)
        if ($res.verdict -eq 'FAIL') { $script:Problems.Add("power cut cycle $cycle failed") }
    }
}
if (-not $DryRun) { $cycles | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $ev351 'power-cut.json') -Encoding UTF8 }

# ------------------------------------------------------------------------------------------------ 6. collect, clean up
Step "collect guest logs into the evidence folders and write summary.md files" {
    $md = @("# Clean-VM run $stamp (owner run of docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1)", "",
        "- VM: Hyper-V Generation 2, Secure Boot, no network adapter, image $iso (index $ImageIndex)",
        "- ZIP SHA-256: $zipSha", "- Clean install: see clean-install.json (MG-123/MG-299)",
        "- Power cuts: $($cycles.Count) cycles, verdicts: $(($cycles | ForEach-Object { $_.verdict }) -join ', ') (MG-351 power-cut.json)",
        "- Problems: $(if ($script:Problems.Count) { $script:Problems -join '; ' } else { 'none' })", "",
        "Limits: a Hyper-V TurnOff cuts the guest (its caches are lost); the VHDX is on the host, whose cache and drive",
        "are not cut. Interactive studio workflows (create, play, export) are not automated here.")
    $text = ConvertTo-OwnerRedacted ($md -join "`n")
    foreach ($d in $ev123, $ev299, $ev351) { Set-Content -LiteralPath (Join-Path $d 'summary.md') -Value $text -Encoding UTF8 }
    Get-ChildItem -LiteralPath $ev123, $ev299, $ev351 -File | ForEach-Object {
        if ($_.Extension -in '.json', '.md', '.log', '.txt') { Set-Content -LiteralPath $_.FullName -Value (ConvertTo-OwnerRedacted (Get-Content -LiteralPath $_.FullName -Raw)) -Encoding UTF8 }
    }
} | Out-Null

if (-not $KeepVm) {
    Step "remove the VM $VmName and its disk (the ISO under $VmRoot\iso is kept)" {
        if ($session) { Remove-PSSession -Session $session -ErrorAction SilentlyContinue }
        Stop-VM -Name $VmName -TurnOff -Force -ErrorAction SilentlyContinue
        Remove-VM -Name $VmName -Force
        Remove-Item -LiteralPath (Split-Path $vhd) -Recurse -Force -ErrorAction SilentlyContinue
    } | Out-Null
} else {
    Step "keep the VM $VmName for manual checks: you choose a new password for $GuestUser at a prompt (typed by you, never stored)" {
        $pw = Read-Host -AsSecureString "Choose a password for the VM account $GuestUser"
        Invoke-Command -Session $session -ScriptBlock { param($u, $p) Set-LocalUser -Name $u -Password $p } -ArgumentList $GuestUser, $pw
        Remove-PSSession -Session $session -ErrorAction SilentlyContinue
        Say "VM $VmName kept and running; connect with Hyper-V Manager (vmconnect) and sign in as $GuestUser."
    } | Out-Null
}

if ($DryRun) { Write-Host "hyperv-clean-vm: DRY RUN OK (nothing was changed)"; exit 0 }
Say "hyperv-clean-vm: $(if ($script:Problems.Count) { 'FINISHED WITH PROBLEMS' } else { 'DONE' }) - evidence in $ev123, $ev299, $ev351"
exit $(if ($script:Problems.Count) { 1 } else { 0 })
