# MG-865 (R6-289) parity record

Base revision of the old files: `8e7b5db132b1`. Run by `.autonomy/evidence/MG-865/parity_run.py` before the replaced files were deleted. Scratch paths are shown as `<SCRATCH>` (out/mg865/parity in the slot), the slot as `<SLOT>`.

## Part A: the check (scripts/owner_scripts_check.py -> mg_repo_check owner-scripts)

Old: the Python check copied into a tree built from the base revision (its root is that tree; the current-tree case includes its PowerShell parse and dry runs). New: `mg_repo_check owner-scripts --root <tree built from the working copy without the replaced files>`. Defect lines: `ERROR ` lines, sorted; owner script names replaced by their role (`<gpu-console>`, `<midi-device>`), because the old rule names the PowerShell file and the new rule the CMake file that replaces it. Hyper-V lines are compared verbatim.

Result: 14/14 cases with equal verdicts (exit, defect count, defect digest).

| Case | Old exit | New exit | Old defects | New defects | Same defect lines |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| self-test | 0 | 0 | 0 | 0 | yes |
| hyperv_invoke_expression | 1 | 1 | 1 | 1 | yes |
| hyperv_profile_path | 1 | 1 | 1 | 1 | yes |
| hyperv_unguarded_remove_vm | 1 | 1 | 1 | 1 | yes |
| hyperv_download_not_gated | 1 | 1 | 1 | 1 | yes |
| hyperv_no_license_precondition | 1 | 1 | 1 | 1 | yes |
| hyperv_no_turnoff | 1 | 1 | 1 | 1 | yes |
| hyperv_no_dryrun | 1 | 1 | 1 | 1 | yes |
| gpu_late_refusal | 1 | 1 | 1 | 1 | yes |
| gpu_software_gl | 1 | 1 | 1 | 1 | yes |
| midi_kind_unlabelled | 1 | 1 | 1 | 1 | yes |
| doc_misses_gpu_check | 1 | 1 | 1 | 1 | yes |
| gpu_script_missing | 1 | 1 | 1 | 1 | yes |

### owner-scripts / current-tree

Old defect lines:
```text
(none)
```
New defect lines:
```text
(none)
```
Old last line: `owner_scripts_check: OK (4 scripts parsed, policy rules and dry runs passed)`  
New last line: `owner_scripts_check: OK (5 CMake owner scripts portable with dry runs, hyperv-clean-vm.ps1 safety rules, guides current)`

### owner-scripts / self-test

Old defect lines:
```text
(none)
```
New defect lines:
```text
(none)
```
Old last line: `owner_scripts_check: self-test OK`  
New last line: `owner-scripts self-test: OK (24 cases)`

### owner-scripts / hyperv_invoke_expression

Old defect lines:
```text
ERROR hyperv-clean-vm.ps1: uses Invoke-Expression
```
New defect lines:
```text
ERROR hyperv-clean-vm.ps1: uses Invoke-Expression
```
Old last line: `ERROR hyperv-clean-vm.ps1: uses Invoke-Expression`  
New last line: `ERROR hyperv-clean-vm.ps1: uses Invoke-Expression`

### owner-scripts / hyperv_profile_path

Old defect lines:
```text
ERROR hyperv-clean-vm.ps1: contains a user-profile path
```
New defect lines:
```text
ERROR hyperv-clean-vm.ps1: contains a user-profile path
```
Old last line: `ERROR hyperv-clean-vm.ps1: contains a user-profile path`  
New last line: `ERROR hyperv-clean-vm.ps1: contains a user-profile path`

### owner-scripts / hyperv_unguarded_remove_vm

Old defect lines:
```text
ERROR hyperv-clean-vm.ps1: 'Remove-VM' outside a Step block (line 26)
```
New defect lines:
```text
ERROR hyperv-clean-vm.ps1: 'Remove-VM' outside a Step block (line 26)
```
Old last line: `ERROR hyperv-clean-vm.ps1: 'Remove-VM' outside a Step block (line 26)`  
New last line: `ERROR hyperv-clean-vm.ps1: 'Remove-VM' outside a Step block (line 26)`

### owner-scripts / hyperv_download_not_gated

Old defect lines:
```text
ERROR hyperv-clean-vm.ps1: download must depend on -AcceptDownload
```
New defect lines:
```text
ERROR hyperv-clean-vm.ps1: download must depend on -AcceptDownload
```
Old last line: `ERROR hyperv-clean-vm.ps1: download must depend on -AcceptDownload`  
New last line: `ERROR hyperv-clean-vm.ps1: download must depend on -AcceptDownload`

### owner-scripts / hyperv_no_license_precondition

Old defect lines:
```text
ERROR hyperv-clean-vm.ps1: -AcceptEvaluationLicense must be a precondition
```
New defect lines:
```text
ERROR hyperv-clean-vm.ps1: -AcceptEvaluationLicense must be a precondition
```
Old last line: `ERROR hyperv-clean-vm.ps1: -AcceptEvaluationLicense must be a precondition`  
New last line: `ERROR hyperv-clean-vm.ps1: -AcceptEvaluationLicense must be a precondition`

### owner-scripts / hyperv_no_turnoff

Old defect lines:
```text
ERROR hyperv-clean-vm.ps1: must remove the network adapter and cut power with Stop-VM -TurnOff
```
New defect lines:
```text
ERROR hyperv-clean-vm.ps1: must remove the network adapter and cut power with Stop-VM -TurnOff
```
Old last line: `ERROR hyperv-clean-vm.ps1: must remove the network adapter and cut power with Stop-VM -TurnOff`  
New last line: `ERROR hyperv-clean-vm.ps1: must remove the network adapter and cut power with Stop-VM -TurnOff`

### owner-scripts / hyperv_no_dryrun

Old defect lines:
```text
ERROR hyperv-clean-vm.ps1: must offer -DryRun
```
New defect lines:
```text
ERROR hyperv-clean-vm.ps1: must offer -DryRun
```
Old last line: `ERROR hyperv-clean-vm.ps1: must offer -DryRun`  
New last line: `ERROR hyperv-clean-vm.ps1: must offer -DryRun`

### owner-scripts / gpu_late_refusal

Old defect lines:
```text
ERROR <gpu-console>: must refuse a Remote Desktop session before running any benchmark
```
New defect lines:
```text
ERROR <gpu-console>: must refuse a Remote Desktop session before running any benchmark
```
Old last line: `ERROR gpu-console-check.ps1: must refuse a Remote Desktop session before running any benchmark`  
New last line: `ERROR cmake/owner/gpu_console_check.cmake: must refuse a Remote Desktop session before running any benchmark`

### owner-scripts / gpu_software_gl

Old defect lines:
```text
ERROR <gpu-console>: must set QT_OPENGL=desktop (no silent software OpenGL)
```
New defect lines:
```text
ERROR <gpu-console>: must set QT_OPENGL=desktop (no silent software OpenGL)
```
Old last line: `ERROR gpu-console-check.ps1: must set QT_OPENGL=desktop (no silent software OpenGL)`  
New last line: `ERROR cmake/owner/gpu_console_check.cmake: must set QT_OPENGL=desktop (no silent software OpenGL)`

### owner-scripts / midi_kind_unlabelled

Old defect lines:
```text
ERROR <midi-device>: runs must be labelled physical or virtual
```
New defect lines:
```text
ERROR <midi-device>: runs must be labelled physical or virtual
```
Old last line: `ERROR midi-device-check.ps1: runs must be labelled physical or virtual`  
New last line: `ERROR cmake/owner/midi_device_check.cmake: runs must be labelled physical or virtual`

### owner-scripts / doc_misses_gpu_check

Old defect lines:
```text
ERROR owner-validation.md does not describe <gpu-console>
```
New defect lines:
```text
ERROR owner-validation.md does not describe <gpu-console>
```
Old last line: `ERROR owner-validation.md does not describe gpu-console-check.ps1`  
New last line: `ERROR owner-validation.md does not describe cmake/owner/gpu_console_check.cmake`

### owner-scripts / gpu_script_missing

Old defect lines:
```text
ERROR missing <gpu-console>
```
New defect lines:
```text
ERROR missing <gpu-console>
```
Old last line: `ERROR missing scripts/owner/gpu-console-check.ps1`  
New last line: `ERROR missing cmake/owner/gpu_console_check.cmake`

### New rules without an old counterpart (new check only)

| Case | Exit | Defect lines |
|---|---|---|
| stray_ps1_in_daw | 1 | ERROR scripts/daw/run_reaper_import.ps1: PowerShell file outside the hyperv-clean-vm.ps1 exception |
| cmake_calls_powershell | 1 | ERROR cmake/owner/owner_common.cmake: calls PowerShell |
| cmake_downloads | 1 | ERROR cmake/owner/ableton_import.cmake: downloads or uploads a file |
| reaper_no_dry_run | 1 | ERROR cmake/owner/reaper_import.cmake: must offer DRY_RUN ending with 'reaper_import: DRY RUN OK' |
| daw_guide_names_deleted | 1 | ERROR daw-compatibility.md does not describe cmake/owner/reaper_import.cmake<br>ERROR daw-compatibility.md names the deleted scripts/daw/run_reaper_import.ps1 |
| hyperv_dot_sources_deleted_helper | 1 | ERROR hyperv-clean-vm.ps1: dot-sources the deleted owner-common.ps1 |

Not carried over: the old check's PowerShell parse of every script and the dry runs of `hyperv-clean-vm.ps1` (new test code starts no PowerShell; the Hyper-V script is owner-only). The dry runs of the CMake scripts run in CTest `governance.r6_owner_tools_cmake`.

## Part B: the runners (PowerShell -> cmake -P)

Same scratch inputs for both sides; `mg_owner_standin` plays REAPER (it records each start and, in mode `reaper-done`, writes the done marker like the import script); APPDATA points at a scratch folder.

| Case | Old exit | New exit | Old key line | New key line | Left behind | Difference |
|---|---|---|---|---|---|---|
| gpu dry run (console) | 0 | 0 | gpu-console-check: DRY RUN OK | gpu-console-check: DRY RUN OK | no evidence | same |
| gpu real run, Remote Desktop session | 3 | 3 | REFUSED: this is a Remote Desktop session. Remote Desktop provides only a software OpenGL renderer, so the | REFUSED: this is a Remote Desktop session. Remote Desktop provides only a software OpenGL renderer, so the | no evidence | same |
| gpu real run, tools not built | 3 | 2 | REFUSED: this is a Remote Desktop session. Remote Desktop provides only a software OpenGL renderer, so the | Release tools not found under <SCRATCH>/b/emptybuild (roll_render_bench not found). Build first: | no evidence | intended difference (accepted loss): the old script also asked Windows (SM_REMOTESESSION), which reports this host as remote even with SESSIONNAME=Console, so it refused (exit 3); the new script reads only SESSIONNAME (no Win32), finds no RDP- name and reports the missing tools (exit 2). In a real Remote Desktop session Windows sets SESSIONNAME=RDP-Tcp#N, which the new script refuses (row above) |
| midi dry run | 0 | 0 | midi-device-check: DRY RUN OK | midi-device-check: DRY RUN OK | no evidence | same |
| midi real run, probe not built | 2 | 2 | mg_qt_tests.exe with the midi_roundtrip_probe program not found under <SCRATCH>\b\emptybuild. Build first: | mg_qt_tests with the midi_roundtrip_probe program not found under <SCRATCH>/b/emptybuild. Build first: | no evidence | same |
| midi kind other than physical/virtual | 1 | 1 | parameter 'Kind'. The argument "usb" does not belong to the set "physical,virtual" specified by the ValidateSet | midi-device-check: KIND must be physical or virtual (got 'usb') | no evidence | same |
| reaper: stand-in writes the done marker and exits | 1 | 0 | 21:56:57.720 outcome exited 0 after 0.4 s | 02:56:57Z outcome done after 0 s | started old True, new True | intended: the old runner checks 'process exited' before 'done marker' (REAPER never exited by itself, the runner killed it), so a fast exit after the marker counts as failure; the new import script quits REAPER itself, so the done marker decides |
| reaper: exits without done marker | 1 | 1 | 21:56:59.525 outcome exited 0 after 0.2 s | 02:56:59Z outcome exited 0 after 0 s | started old True, new True | same |
| reaper: timeout (2 s) while REAPER runs | 1 | 1 | 21:57:02.936 outcome timeout after 2.1 s | 02:57:05Z outcome timeout after 2 s | started old True, new True | same |
| reaper: timeout above the 300 s cap | 1 | 1 | TimeoutSeconds is capped at 300 | reaper_import: TIMEOUT is capped at 300 seconds (got '301') | started old False, new False | same |
| reaper: REAPER not installed | 1 | 4 | <SLOT>\scripts\daw\run_reaper_import.ps1 : Exception calling "Start" with "1" | reaper_import: SKIPPED (REAPER not found: <SCRATCH>/b/no-such-reaper.exe; nothing started) | started old False, new False | intended: the old runner throws (exit 1); the new one reports SKIPPED (exit 4) and starts nothing |
| live stage | 0 | 0 | 2026-12-04T21:57:07 Stage staged script and config.json; 1 MIDI files (sha256 verified); modes session,arrangement | 2026-12-05T02:57:14Z stage staged script and config.json; 1 MIDI files (sha256 verified); modes session,arrangement | old: script staged True, project True; new: script staged True, project True | same |
| live stage when already staged | 1 | 1 | already staged: <SCRATCH>\b\appdata\Ableton\Live | ableton_import: already staged: %APPDATA%/Ableton/Live 12.4.16/Preferences/User Remote Scripts/MidiGenesisCheck (run ACTION=cleanup first) |  | same |
| live wait, no done marker (1 s) | 1 | 1 | 2026-12-04T21:57:10 Wait timeout: no done marker | 2026-12-05T02:57:15Z wait timeout: no done marker |  | same |
| live wait, done marker present | 0 | 0 | 2026-12-04T21:57:11 Wait done marker after 0.1 s | 2026-12-05T02:57:15Z wait done marker after 0 s |  | same |
| live cleanup | 0 | 0 | 2026-12-04T21:57:11 Cleanup staged script folder present: False; project folder present: False | 2026-12-05T02:57:15Z cleanup staged script folder present: false; project folder present: false | old: script staged False, project False, Remote Scripts parent False; new: script staged False, project False, Remote Scripts parent False | same exit; the new runner does not look for a running Live (no process polling) and says so |
| live stage, sha256 mismatch | 1 | 1 | sha256 mismatch: a.mid | ableton_import: sha256 mismatch: a.mid | old: script staged True, project True; new: script staged False, project False | same exit; intended: the old runner had already created the staged folder and project; the new one checks every sha256 first and creates nothing |
| live stage, project folder exists | 1 | 1 | project folder exists: <SCRATCH>\b\proj-old-4 | ableton_import: project folder exists: <SCRATCH>/b/proj-new-4 | old: script staged False, project -; new: script staged False, project - | same |
| live wait, timeout above the 1800 s cap | 1 | 1 | TimeoutSeconds is capped at 1800 | ableton_import: TIMEOUT is capped at 1800 seconds (got '1801') |  | same |
| live stage, Live not installed (no default Set) | 1 | 4 | Copy-Item : Cannot find path | ableton_import: SKIPPED (Ableton Live not found: no default Set at <SCRATCH>/b/no-live/DefaultLiveSet.als; nothing staged) | old: script staged True, project True; new: script staged False, project False | intended: the old runner fails after creating the staged folder (exit 1); the new one reports SKIPPED (exit 4) and stages nothing |

Dry runs of the REAPER and Live runners exist only in the new scripts (the PowerShell runners had none); they are covered by `governance.r6_owner_tools_cmake` (stand-in start record absent).
