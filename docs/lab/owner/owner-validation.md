# Owner validation scripts

Some checks need the owner's hardware, an administrator account or the owner's own eyes and ears. The owner checks
are CMake scripts in `cmake/owner/` (run with `cmake -P`; MG-865 moved them from PowerShell), except the Hyper-V
clean-VM check `docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1`, the one PowerShell exception. They make those runs repeatable and
write their evidence to `.autonomy/evidence/<ID>/owner-<UTC timestamp>/` (a new folder per run; older evidence is
never overwritten; the user's profile folder is replaced by `%USERPROFILE%` in every file). None of them contacts a
music or model provider or downloads anything (the Hyper-V script downloads only behind `-AcceptDownload`).

Every CMake owner script takes its options as `-D<NAME>=<value>` before `-P`, and `-DDRY_RUN=ON` prints the plan,
starts no program and writes nothing. Exit codes: 0 success or dry run, 1 refused or failed, 2 tools not built
(pending: build first), 3 refused Remote Desktop session, 4 skipped (the DAW is not installed; nothing was started).
A skipped or pending run is never a pass.

In CTest, `governance.owner_scripts` (`mg_repo_check owner-scripts`) checks the scripts' safety and portability rules
and the guides, and `governance.r6_owner_tools_cmake` runs every dry run and refusal against a stand-in program, so
no DAW, device or GPU is needed there.

Build first (Release only is enough):

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
```

## cmake/owner/gpu_console_check.cmake (MG-429, MG-544)

Run it **at the machine's own keyboard and screen**, not over Remote Desktop: it refuses a Remote Desktop session
(session name `RDP-*`, exit 3), because Remote Desktop gives Qt only a software OpenGL.

```powershell
cmake -P cmake/owner/gpu_console_check.cmake
cmake -DDRY_RUN=ON -P cmake/owner/gpu_console_check.cmake
```

It prints the OS and CPU (CMake's host query), sets `QT_OPENGL=desktop` and runs `roll_render_bench --frames 60`,
`test_layered_roll_accel` and `frame_budget_bench` (3 runs of 120 frames, checked with
`mg_repo_check frame-budget --record`) on the windows platform plugin. The GPU and driver are read
from the renderer line the benchmark prints. Options: `BUILD_DIR`, `EVIDENCE_ROOT`, `FRAMES`, `BUDGET_FRAMES`,
`BUDGET_RUNS`.

- Proves: how the accelerated roll path renders and performs on this GPU and driver, measured.
- Does not prove: other GPUs or drivers, display or compositor latency. If the renderer is still a software one
  (llvmpipe, GDI Generic, Microsoft Basic Render), the summary says `software_gl` and it is not hardware evidence.

## hyperv-clean-vm.ps1 (MG-123, MG-299, MG-351)

Run it **as administrator** on a Windows edition with Hyper-V enabled, after building the package
(`cpack --config build/windows-msvc/CPackConfig.cmake -C Release`). Try `-DryRun` first.

```powershell
powershell -ExecutionPolicy Bypass -File docs\lab\engineering\owner-tools\hyperv-clean-vm.ps1 -DryRun
powershell -ExecutionPolicy Bypass -File docs\lab\engineering\owner-tools\hyperv-clean-vm.ps1 -AcceptDownload -AcceptEvaluationLicense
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

## cmake/owner/midi_device_check.cmake (MG-521, MG-523)

Connect the USB MIDI device, then list the ports:

```powershell
cmake -P cmake/owner/midi_device_check.cmake
```

There is no interactive prompt: run it again with the port names from the list. The output phrase plays an 8-note
phrase; write what the device did into `OBSERVED`. With an input port it listens for `LISTEN_SECONDS` (default 20)
while you play keys. With a cable from the device's MIDI out back to its in, or MIDI thru, add `-DROUND_TRIP=ON` to
check that every message comes back in order. It uses `midi_roundtrip_probe`, which drives the studio's own MIDI input
and output services.

```powershell
cmake -DKIND=physical -DOUTPUT_PORT="<output name>" -DOBSERVED="8 rising notes heard" -P cmake/owner/midi_device_check.cmake
cmake -DKIND=physical -DINPUT_PORT="<input name>" -P cmake/owner/midi_device_check.cmake
```

For a virtual loopback port (for example loopMIDI with a port named `MG Loop`):

```powershell
cmake -DKIND=virtual -DOUTPUT_PORT="MG Loop" -DINPUT_PORT="MG Loop" -DROUND_TRIP=ON -P cmake/owner/midi_device_check.cmake
```

- Proves: the studio's Windows MIDI code opens, sends to and receives from that port on this machine.
- Does not prove: other devices or drivers, sound quality, or timing under full studio load. A `KIND=virtual` run is
  never physical-device evidence; `KIND` accepts only `physical` and `virtual`.

## DAW import runners (MG-104, MG-295, MG-526)

`cmake/owner/reaper_import.cmake` (REAPER) and `cmake/owner/ableton_import.cmake` (Ableton Live, actions `stage`,
`wait`, `cleanup`) run the DAW import checks; the steps are in `docs/guides/professional.md`, section
"Reference: DAW compatibility (MG-104)". Without the DAW they report `SKIPPED` (exit 4) and start nothing.

## Shared helpers

`cmake/owner/owner_common.cmake` holds the shared functions (evidence folders, redaction, runner lookup). It only
defines functions. `hyperv-clean-vm.ps1` carries its own copies of the helpers it needs.

## What moved to CMake loses (MG-865)

Standard CMake cannot reproduce a few Windows-only behaviours of the former PowerShell scripts; they are documented
instead of faked: the Remote Desktop check reads the session name only (no `SM_REMOTESESSION` system call); the GPU
names and driver versions come from the benchmark's renderer line, not an operating-system query; the MIDI check has
no interactive prompts; the REAPER runner does not minimize REAPER or answer its MIDI import question (see the DAW
guide); the Live clean-up does not check for a running Live.
