# Owner validation scripts

Some checks need the owner's hardware, an administrator account or the owner's own eyes and ears. The scripts in
`scripts/owner/` make those runs repeatable and write their evidence to
`.autonomy/evidence/<ID>/owner-<UTC timestamp>/` (a new folder per run; older evidence is never overwritten; the
user's profile folder is replaced by `%USERPROFILE%` in every file). None of them contacts a music or model provider.
Each one has a `-DryRun` switch that prints the plan and changes nothing. `governance.owner_scripts`
(`scripts/owner_scripts_check.py`) parses the scripts, checks their safety rules and runs the dry runs in CTest.

Build first (Release only is enough):

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
```

## gpu-console-check.ps1 (MG-429, MG-544)

Run it **at the machine's own keyboard and screen**, not over Remote Desktop: it refuses a Remote Desktop session
(exit 3), because Remote Desktop gives Qt only a software OpenGL.

```powershell
powershell -ExecutionPolicy Bypass -File scripts\owner\gpu-console-check.ps1
```

It prints the GPU and driver version, sets `QT_OPENGL=desktop` and runs `roll_render_bench --frames 60`,
`test_layered_roll_accel` and `frame_budget_bench` (3 runs of 120 frames, checked with
`frame_budget_check.py --record`) on the windows platform plugin.

- Proves: how the accelerated roll path renders and performs on this GPU and driver, measured.
- Does not prove: other GPUs or drivers, display or compositor latency. If the renderer is still a software one
  (llvmpipe, GDI Generic, Microsoft Basic Render), the summary says `software_gl` and it is not hardware evidence.

## hyperv-clean-vm.ps1 (MG-123, MG-299, MG-351)

Run it **as administrator** on a Windows edition with Hyper-V enabled, after building the package
(`cpack --config build/windows-msvc/CPackConfig.cmake -C Release`). Try `-DryRun` first.

```powershell
powershell -ExecutionPolicy Bypass -File scripts\owner\hyperv-clean-vm.ps1 -DryRun
powershell -ExecutionPolicy Bypass -File scripts\owner\hyperv-clean-vm.ps1 -AcceptDownload -AcceptEvaluationLicense
```

- `-AcceptDownload` lets it download Microsoft's Windows 11 Enterprise evaluation ISO from the Microsoft Evaluation
  Center (every redirect must stay on an https microsoft.com host; the SHA-256 is recorded). Without it, give your
  own image with `-IsoPath`. `-AcceptEvaluationLicense` is always needed: the VM is set up unattended, which skips the
  Windows license page, so you accept the evaluation terms by passing it.
- The image is applied offline into a new disk; the VM has **no network adapter**; a test account `mgtest` gets a
  random password that exists only in memory. Files go in and out through PowerShell Direct.
- In the VM: checks that no Qt, Visual Studio, Python or VC++ redistributable is present, compares the ZIP SHA-256,
  extracts it and, with a System32-only PATH, runs `midigenesis.exe --version` and `catalog` and starts the studio
  with `--smoke-test` (default shell and `--shell=classic`) in the signed-in desktop session. With `-InstallerPath`
  and `-InstallerArguments` it also runs an installer (this project currently ships a ZIP only).
- MG-351: `workspace_powerloss_child` commits versions and prints an ACK after each commit; the host reads the ACKs
  live and cuts the VM's power with `Stop-VM -TurnOff` mid-write, boots it again and checks that the workspace opens,
  `midigenesis_ws validate` passes, every ACKed version id is in `midigenesis_ws history`, and a new save
  works. `-PowerCycles` (default 3) repeats this on fresh workspace files. A cycle where all saves finished before the
  cut is reported as inconclusive, not as a pass.
- Afterwards the VM and its disk are removed (the ISO stays in `-VmRoot\iso`). With `-KeepVm` it stays running and
  you choose a password for `mgtest` at a prompt, so you can do the interactive part of the clean-install procedure
  (`docs/lab/engineering/licenses-review/packaging-review.md`: create a project, generate, play, export MIDI) by hand.
- Proves: the ZIP starts on a clean Windows 11 without developer tools; acknowledged saves survive a power cut of the
  guest, whose own caches are lost.
- Does not prove: physical drive caches (the virtual disk lives on the host, which keeps running), other Windows
  editions or languages, or the interactive studio workflows unless you do them with `-KeepVm`.

## midi-device-check.ps1 (MG-521, MG-523)

Connect the USB MIDI device, then:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\owner\midi-device-check.ps1
```

It lists the MIDI ports Windows reports, asks which output and input to use, plays an 8-note phrase on the output
(you type what the device did), then listens for 20 seconds while you play keys. With a cable from the device's
MIDI out back to its in, or MIDI thru, add `-RoundTrip` to check that every message comes back in order. It uses
`midi_roundtrip_probe`, which drives the studio's own MIDI input and output services.

For a virtual loopback port (for example loopMIDI with a port named `MG Loop`):

```powershell
powershell -ExecutionPolicy Bypass -File scripts\owner\midi-device-check.ps1 -Kind virtual -OutputPort "MG Loop" -InputPort "MG Loop" -RoundTrip -NoPrompt
```

- Proves: the studio's Windows MIDI code opens, sends to and receives from that port on this machine.
- Does not prove: other devices or drivers, sound quality, or timing under full studio load. A `-Kind virtual` run is
  never physical-device evidence.

## Shared helpers

`owner-common.ps1` holds the shared functions (evidence folders, redaction, Remote Desktop detection, the benchmark
runner). It only defines functions.
