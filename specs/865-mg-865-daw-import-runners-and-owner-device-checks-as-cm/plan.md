# Implementation Plan: DAW import runners and owner device checks as CMake scripts

**Branch**: `feat/mg-865-oracle-wiring` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/865-mg-865-daw-import-runners-and-owner-device-checks-as-cm/spec.md`

## Summary

Move the four owner hands-on tools (REAPER import runner, Ableton Live import runner, GPU console check, MIDI device
check) from Windows PowerShell to standard CMake scripts under `cmake/owner/`, run as `cmake -P`. The shared
PowerShell helper file is replaced by `cmake/owner/owner_common.cmake`; the functions `hyperv-clean-vm.ps1` used from
it are inlined into that script (the one PowerShell exception). `scripts/owner_scripts_check.py` becomes the
`mg_repo_check owner-scripts` subcommand (CTest names unchanged), and a new CMake-script CTest
`governance.r6_owner_tools_cmake` runs every dry run and every negative path of the new scripts against a stand-in
program, a scratch Live preferences folder and an empty build folder. Parity is recorded before each deletion.

## Technical Context

**Language/Version**: CMake 3.25+ script mode (installed 4.4; `cmake_language(EXIT)` used when available, 3.29+),
C++20 (mg_repo_check subcommand, stand-in program); Lua (REAPER script, unchanged language); Python 2/3 as run by Live
(Remote Script, unchanged language).
**Primary Dependencies**: mg_repo_check (MG-836) with mg_core's Qt-free JSON reader; std::regex.
**Storage**: files only (evidence folders, staged Remote Script, logs).
**Testing**: CTest (`governance.owner_scripts`, `governance.owner_scripts_selftest`, `governance.r6_owner_tools_cmake`).
**Target Platform**: Windows x64 owner machine (the scripts are portable CMake; DAW paths are Windows defaults that can
be overridden).
**Project Type**: repository tooling (owner scripts, tests, docs); no src/ change.
**Performance Goals**: `governance.r6_owner_tools_cmake` under 60 s; `governance.owner_scripts` under 10 s.
**Constraints**: no `powershell`, `cmd`, windows.h, Win32, COM or .NET in new code; no `file(DOWNLOAD)`; offline;
Qt-free; no user home paths in committed files.
**Scale/Scope**: 4 owner scripts + 1 common module, 1 repo-check subcommand, 1 stand-in, 1 test driver, 3 docs, 2 code
references (release_docs_check.py, final_reconcile.py).

## Constitution Check

- I Native Windows toolchain: CMake + MSVC only; no WSL/MinGW. PASS.
- II Offline, deterministic core: no network, no download; core untouched. PASS.
- III Safe optional integrations: DAWs are optional, absent DAW reports `SKIPPED` (exit 4), never a pass. PASS.
- V Test-first: the three named tests are written to fail before the scripts exist (test-first tasks). PASS.
- VI Honest quality: documented losses (Assumptions) instead of silent ones; stand-in runs are labelled as such and
  never count as DAW evidence. PASS.
- VII Privacy: redaction of `%USERPROFILE%`, `%LOCALAPPDATA%`, `%APPDATA%` and `\Users\<name>` in logs and evidence;
  user paths never committed. PASS.
- No attribution, MIT preserved. PASS.

## Design

### Owner scripts (`cmake/owner/`)

- `owner_common.cmake` (include only): `owner_say` (message NOTICE), `owner_exit(code)` (cmake_language(EXIT) or
  FATAL_ERROR fallback), `owner_redact`, `owner_log(file text)` (redacted, appended, echoed), `owner_evidence_dir(out ID
  ROOT STAMP)` (new `owner-<stamp>[-n]` folder), `owner_utc_stamp`, `owner_qt_bin(out BUILD_DIR)` (CMakeCache
  `MG_QT_BIN_DIR`), `owner_find_runners(out BUILD_DIR)` (Release `mg_core_tests`, `mg_qt_tests`, `mg_studio_tests`
  via file(GLOB_RECURSE), no process), `owner_find_program(out BUILD_DIR NAME)` (runs `<runner> --list`; real runs
  only), `owner_bool`.
- `reaper_import.cmake`: options `REAPER`, `JOBS`, `OUT_DIR`, `RENDER`, `TIMEOUT` (default 300, refused above 300),
  `DRY_RUN`. Order: timeout cap (exit 1) -> `REAPER` given and existing, else `SKIPPED` exit 4 -> `JOBS`/`OUT_DIR`
  required (exit 1) -> dry run prints plan, exit 0 -> sets `MG_REAPER_JOBS` (absolute), `MG_REAPER_DONE`,
  `MG_REAPER_RENDER` with set(ENV) -> `execute_process(<REAPER> -nosplash -new <lua> WORKING_DIRECTORY OUT_DIR
  TIMEOUT)`; log `reaper-run.log` with UTC time; outcome `done` when the done file exists (exit 0), otherwise
  `exited <rc>` or `timeout` (exit 1); done file lines echoed as `script: ...`.
- `reaper_import_check.lua`: after the done marker, opens an empty scratch project written beside the done file with
  `Main_openProject("noprompt:" .. path)` so nothing prompts, then `Main_OnCommand(40004)` (File: Quit). Guarded by
  pcall; `MG_REAPER_NO_QUIT=1` keeps REAPER open for manual inspection.
- `ableton_import.cmake`: options `ACTION` (stage|wait|cleanup), `OUT_DIR`, `INPUTS`, `PROJECT_DIR`, `SCRIPT_HOME`
  (Preferences|UserLibrary), `USER_LIBRARY`, `LIVE_VERSION` (12.4.16), `DEFAULT_SET`, `MODES` (session;arrangement),
  `TIMEOUT` (1800 cap), `DRY_RUN`. Remote Scripts folder from `$ENV{APPDATA}/Ableton/Live <ver>/Preferences/User
  Remote Scripts` or `<User Library>/Remote Scripts` (Library.cfg read with regex). Stage checks, in order: target not
  staged, `INPUTS`/`PROJECT_DIR` given, project folder absent, default set present (else `SKIPPED` exit 4), manifest
  readable, every `.mid` sha256 equal (all before creating anything); then copies `__init__.py`, writes `config.json`
  (string(JSON)), copies the default set as `MidiGenesisCheck.als` and the files, writes `ableton-stage.json`, removes
  a stale done file. Wait polls the done file every 2 s with `cmake -E sleep` until `TIMEOUT` (no process polling).
  Cleanup removes target, project folder and the Remote Scripts parent when stage created it and it is empty; prints a
  reminder that Live must be closed with "Don't Save" (no process check).
- `gpu_console_check.cmake`: options `BUILD_DIR`, `EVIDENCE_ROOT`, `FRAMES`, `BUDGET_FRAMES`, `BUDGET_RUNS`, `DRY_RUN`.
  Session remote when `$ENV{SESSIONNAME}` matches `^RDP-`. Host facts from `cmake_host_system_information` (OS name,
  release, version; processor name). Dry run: prints facts, would-refuse flag, runner list, `DRY RUN OK`; starts
  nothing. Real run: remote -> `REFUSED` exit 3 (before any program lookup); no runner -> exit 2; else evidence dir
  `MG-429/owner-<stamp>`, env `QT_QPA_PLATFORM=windows`, `QT_OPENGL=desktop`, PATH and `QT_PLUGIN_PATH` from the Qt bin,
  runs `roll_render_bench --frames`, `test_layered_roll_accel`, `frame_budget_bench --out --frames --runs` with
  execute_process TIMEOUT, then `python -I scripts/frame_budget_check.py <report> --record` when Python is found;
  summary.md labels software renderers (llvmpipe, softpipe, GDI Generic, Basic Render, SwiftShader, WARP).
- `midi_device_check.cmake`: options `KIND` (physical|virtual, else exit 1), `OUTPUT_PORT`, `INPUT_PORT`,
  `LISTEN_SECONDS` (20), `ROUND_TRIP`, `OBSERVED` (owner's observation text; replaces the interactive prompt),
  `BUILD_DIR`, `EVIDENCE_ROOT`, `DRY_RUN`. Dry run prints steps, starts nothing. Real run: probe missing -> exit 2;
  evidence dirs MG-521 and MG-523 with one stamp; `--list`; given ports must be in the list (exit 1); output phrase
  (`--out`), listen (`--in --listen`) when an input is given and no round trip, round trip (`--out --in`); summary.md
  in both folders. Without ports it records the list and prints how to choose ports.

### Repository check (`tools/repo_check/checks/owner_scripts.cpp`)

`mg_repo_check owner-scripts` prints one `ERROR <text>` line per defect and `owner_scripts_check: OK (...)` when clean
(exit 0/1, 2 on unreadable root). Rules:
1. The five `cmake/owner/*.cmake` files exist; `scripts/owner/hyperv-clean-vm.ps1` exists.
2. No `.ps1` under `scripts/owner/` or `scripts/daw/` except `hyperv-clean-vm.ps1`; the deleted files and
   `scripts/owner_scripts_check.py` are absent.
3. CMake portability per script (comments stripped): no `powershell`, `pwsh`, `cmd`/`cmd.exe` as a command, `windows.h`,
   `file(DOWNLOAD`, `file(UPLOAD`; no user-profile path (`[a-z]:[\\/]users[\\/]<name>`).
4. Every runner/check script (not the common module) handles `DRY_RUN` and prints `<name>: DRY RUN OK`.
5. GPU: `REFUSED` appears before the first benchmark start (`owner_run_benchmarks`) and `QT_OPENGL` is set to
   `desktop`. MIDI: `physical|virtual` validation present. REAPER: timeout cap 300 and `SKIPPED`; Ableton: cap 1800 and
   `SKIPPED`.
6. hyperv-clean-vm.ps1: the old rules unchanged (Invoke-Expression, profile path, `-AcceptDownload`,
   `-AcceptEvaluationLicense`, network adapter removal and `Stop-VM -TurnOff`, `-DryRun`, guarded actions inside Step
   blocks) and no dot-sourcing of a deleted helper.
7. Docs: `docs/lab/owner/owner-validation.md` names each of the four `cmake/owner/<name>.cmake` and
   `hyperv-clean-vm.ps1`; `docs/guides/daw-compatibility.md` names `cmake/owner/reaper_import.cmake` and
   `cmake/owner/ableton_import.cmake`; neither names a deleted script.
Self-test: planted trees for each rule (TempTree), plus the old planted cases.

### Tests

- `tests/repo_check/batches/r6-289.cmake`: `governance.owner_scripts` (mg_add_repo_check owner-scripts, pass text
  `owner_scripts_check: OK`), `governance.owner_scripts_selftest` (same check, `--self-test`, pass text
  `owner-scripts self-test: OK`), `governance.r6_owner_tools_cmake` (cmake -P `tests/repo_check/drivers/r6-289-owner-tools.cmake`
  with `MG_STANDIN=$<TARGET_FILE:mg_owner_standin>`, work folder under the build tree, TIMEOUT 300).
- `tests/repo_check/drivers/owner_standin.cpp` -> target `mg_owner_standin` (standard C++ only): appends its arguments
  to `$MG_STANDIN_MARKER`; mode `$MG_STANDIN_MODE` = `reaper-done` (writes `done 0` to `$MG_REAPER_DONE`), `exit`
  (no done), `sleep` (sleeps 10 s).
- The driver runs the scenarios of User Stories 1-3 and prints `owner tools cmake: OK (<n> cases)` or one `FAIL` line
  per case and a fatal error.
- Parity record `tests/repo_check/parity/r6-289.json` for the owner-scripts check (batch parity).

### Files touched

New: `cmake/owner/{owner_common,reaper_import,ableton_import,gpu_console_check,midi_device_check}.cmake`,
`tools/repo_check/checks/owner_scripts.cpp`, `tests/repo_check/batches/r6-289.cmake`,
`tests/repo_check/drivers/r6-289-owner-tools.cmake`, `tests/repo_check/drivers/owner_standin.cpp`,
`tests/repo_check/parity/r6-289.json`, `.autonomy/evidence/MG-865/*`.
Changed: `scripts/daw/reaper_import_check.lua`, `scripts/daw/ableton/MidiGenesisCheck/__init__.py` (comments),
`scripts/owner/hyperv-clean-vm.ps1` (inlined helpers), `tests/governance/CMakeLists.txt` (registrations moved),
`docs/guides/daw-compatibility.md`, `docs/lab/owner/owner-validation.md`, `docs/lab/engineering/release/packaging.md`,
`scripts/release_docs_check.py` (self-test fixture file list and mutation strings), `scripts/final_reconcile.py`
(owner check sources).
Deleted: `scripts/daw/run_reaper_import.ps1`, `scripts/daw/run_ableton_import.ps1`,
`scripts/owner/gpu-console-check.ps1`, `scripts/owner/midi-device-check.ps1`, `scripts/owner/owner-common.ps1`,
`scripts/owner_scripts_check.py`.

### Parity

`.autonomy/evidence/MG-865/parity_run.py` (evidence only, `python -I`, run before deletion) runs:
- the old Python check (copied into planted trees so its root is the tree) and `mg_repo_check owner-scripts` on the
  current tree and on each planted negative case (hyperv rules identical text; gpu/midi/doc rules compared with the
  script file name normalised to its role, documented);
- each PowerShell runner beside its CMake successor on dry runs and negative paths in a scratch folder under `out/`
  (stand-in REAPER, scratch APPDATA, empty build folder, `SESSIONNAME=RDP-Tcp#0`).
Results: `parity.md` (both verdicts, intended differences listed) and `tests/repo_check/parity/r6-289.json`.
`ctest -N` names before/after and their diff go to the evidence folder: the switch commit loses and renames no name;
over the whole feature the only difference is the added `governance.r6_owner_tools_cmake`.

## Assumptions

- Exit code 4 means skipped (DAW absent); 2 means tools not built (pending); 3 refused remote session; 1 refused or
  failed; 0 success. Documented in the owner guide.
- Dry runs do not run `<runner> --list` (that would start a program); they list the runners found.
- `OBSERVED` replaces the interactive "what did the device do" prompt; with no ports given the MIDI check lists ports
  and stops.
- The release docs check self-test keeps its cases with the new paths; the committed generated
  `final-reconciliation.json/md` are not regenerated here (only `final_reconcile.py verify` runs in CTest; the lead
  regenerates release reports).
- `docs/lab/eng-support/tools/rp172_run.py` (research-owned) still names the deleted Python check; it is left to the
  research session and noted.

## Known issues

- Losses accepted by the portable rule (see spec Assumptions): REAPER window minimizing and import-dialog answering,
  Live process check at clean-up, OS GPU driver facts, `SM_REMOTESESSION`, interactive prompts, and the PowerShell
  parse and dry run of `hyperv-clean-vm.ps1` in CTest.
- The REAPER quit path and the Live paths cannot be exercised without the DAWs; they are covered by stand-in runs and
  stay owner-verified.
- Analyze (MEDIUM): US2 scenario 4 (tools built: evidence folder, redaction, QT_OPENGL, software label) needs the
  Release benchmark/probe programs and a GPU or MIDI port; CTest covers it statically (owner-scripts rules for
  QT_OPENGL and the refusal order) and the refusal/not-built cases (no evidence written); the full path stays
  owner-verified.
- Analyze (LOW): FR-016 (no credentials) holds by construction (no script reads secrets); no dedicated test.

## Project Structure

```text
cmake/owner/                 owner CMake scripts (new)
tools/repo_check/checks/     owner_scripts.cpp (new)
tests/repo_check/batches/    r6-289.cmake (new)
tests/repo_check/drivers/    r6-289-owner-tools.cmake, owner_standin.cpp (new)
tests/repo_check/parity/     r6-289.json (new)
scripts/daw/, scripts/owner/ Lua, Remote Script and hyperv-clean-vm.ps1 remain
```

**Structure Decision**: repository tooling inside the existing mg_repo_check and tests/repo_check layout.

## Complexity Tracking

None.
