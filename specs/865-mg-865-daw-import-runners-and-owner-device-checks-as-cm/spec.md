# Feature Specification: DAW import runners and owner device checks as CMake scripts

**Feature Branch**: `feat/mg-865-oracle-wiring`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-865 (R6-289). DAW import runners and owner device checks as CMake scripts. Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: owner checks run from CMake scripts; only the Hyper-V check stays PowerShell. Acceptance: the owner scripts parse and their dry-run mode prints the planned steps without starting REAPER, Live or the studio; scripts/owner and scripts/daw hold no .ps1 except hyperv-clean-vm.ps1; the guides name the new commands; tests named here pass. Failure that must be detectable: a dry run starts a program, or a guide names a deleted script."

## Context

The owner runs four hands-on checks on their own machine that agents and CI cannot run for real:

- the **REAPER import run** (MG-104/MG-295/MG-526): REAPER imports every exported MIDI file once and writes one
  report per file, later compared by CTest `governance.daw_reaper_reports`;
- the **Ableton Live import run** (MG-295): a Live MIDI Remote Script is staged, the owner selects it in Live, the run
  waits for the script's done file, then everything staged is removed; reports are compared by CTest
  `governance.daw_ableton_reports`;
- the **GPU console check** (MG-429/MG-544): render benchmarks on the real windows platform at the physical console,
  refused over Remote Desktop;
- the **MIDI device check** (MG-521/MG-523): the studio's MIDI path lists, plays to, listens on and round-trips a named
  port.

Today these are Windows PowerShell scripts (plus a shared PowerShell helper file), checked by a Python script
(CTests `governance.owner_scripts` and `governance.owner_scripts_selftest`). The owner's portable tooling rule
(standard C++20 plus CMake and CTest; no PowerShell, cmd, Win32 or COM in new code) moves them to CMake scripts run as
`cmake -P cmake/owner/<name>.cmake`. The Hyper-V clean-VM check (`scripts/owner/hyperv-clean-vm.ps1`) is the one
owner-only exception and stays PowerShell. The REAPER Lua script and the Live Remote Script stay in the languages the
DAWs run.

## Clarifications

### Session 2026-12-04

- Q: Who runs the real DAW and device checks? → A: The owner, as today; agents only dry-run them.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Owner runs the DAW import runners from CMake (Priority: P1)

The owner, with REAPER or Ableton Live installed, runs the import runner as a CMake script and gets the same reports,
done marker handling, timeouts and clean-up as before, with no PowerShell.

**Why this priority**: the DAW import evidence (MG-104/MG-295/MG-526) is the most-used owner check and the runner
must keep working after the PowerShell files are deleted.

**Independent Test**: CTest `governance.r6_owner_tools_cmake` runs both runners against a stand-in program and a
scratch Live preferences folder (no DAW needed) and checks the outcome of each step.

**Acceptance Scenarios**:

1. **Given** a jobs file and a REAPER path that exists, **When** the owner runs the REAPER runner, **Then** REAPER is
   started once as `<reaper> -nosplash -new <import script>` with the job list passed in the environment, the run
   ends when REAPER exits or the timeout (at most 300 s) stops it, and the runner exits 0 only when the import script
   wrote its done marker; otherwise it exits 1 and logs the outcome (`exited <code>` or `timeout`).
2. **Given** a REAPER path that does not exist or is not given, **When** the runner runs, **Then** it starts nothing,
   prints `SKIPPED` with the reason, and exits with the skipped code 4 (never 0).
3. **Given** a timeout above 300 s for REAPER or above 1800 s for Live, **When** the runner runs, **Then** it refuses
   before starting or staging anything (exit 1).
4. **Given** an inputs folder with `manifest.json` and Live's built-in default set present, **When** the owner runs the
   Live runner with action `stage`, **Then** the Remote Script and its `config.json` are copied into the user Remote
   Scripts folder, a scratch project folder holds a copy of the default set and the sha256-verified MIDI files, and a
   stage record is written; **When** action `wait` runs, **Then** it exits 0 once `ableton-done.txt` appears and 1 at
   the timeout; **When** action `cleanup` runs, **Then** the staged script folder and the project folder are removed.
5. **Given** a MIDI file whose sha256 differs from the manifest, an already staged script, or an existing project
   folder, **When** `stage` runs, **Then** it refuses (exit 1) and creates nothing.
6. **Given** Live's default set is absent (Live not installed), **When** `stage` runs, **Then** it stages nothing,
   prints `SKIPPED` and exits 4.

---

### User Story 2 - Owner runs the GPU console and MIDI device checks from CMake (Priority: P1)

The owner runs the GPU console check and the MIDI device check as CMake scripts with the same refusals, evidence
folders and redaction.

**Why this priority**: two owner-pending real-validation sub-gates (MG-429, MG-521/MG-523) depend on them.

**Independent Test**: CTest `governance.r6_owner_tools_cmake` runs both checks against an empty build folder and a
scratch evidence root.

**Acceptance Scenarios**:

1. **Given** a Remote Desktop session (session name starting `RDP-`), **When** the GPU check runs for real, **Then**
   it prints `REFUSED` and exits 3 before looking for or starting any benchmark, and writes no evidence.
2. **Given** a build folder without the Release test runners, **When** the GPU check or the MIDI check runs for real,
   **Then** it prints that the tools are not built with the build command and exits 2 (pending), writing no evidence.
3. **Given** a MIDI check run with a kind other than `physical` or `virtual`, **When** it runs, **Then** it refuses
   (exit 1).
4. **Given** the tools are built, **When** the checks run for real, **Then** evidence goes to a new
   `.autonomy/evidence/<ID>/owner-<UTC timestamp>/` folder (never overwriting an earlier one) with the user profile
   paths replaced by `%USERPROFILE%`-style placeholders; the GPU check sets `QT_OPENGL=desktop` and the windows
   platform plugin and labels a software renderer as not hardware evidence.

---

### User Story 3 - Dry runs start nothing (Priority: P1)

Agents and the owner can see what a check would do without starting REAPER, Live, the studio, a benchmark or a probe.

**Why this priority**: the named failure of this feature is a dry run that starts a program.

**Independent Test**: CTest `governance.r6_owner_tools_cmake` gives each script's dry run a stand-in program that
records every start, and checks the record stays empty and no evidence or staged file appears.

**Acceptance Scenarios**:

1. **Given** each owner CMake script with `DRY_RUN=ON`, **When** it runs, **Then** it prints its planned steps and a
   final `<name>: DRY RUN OK` line, exits 0, starts no program and writes no file.
2. **Given** the REAPER dry run with the stand-in as REAPER, **When** it runs, **Then** the stand-in's start record is
   absent afterwards.

---

### User Story 4 - The owner script check guards the new layout (Priority: P2)

A repository check keeps the owner tooling honest: CTest `governance.owner_scripts` and
`governance.owner_scripts_selftest` keep their names and now run the `mg_repo_check owner-scripts` subcommand.

**Why this priority**: it is the regression guard for every rule above and for the guides.

**Independent Test**: `mg_repo_check owner-scripts --self-test` detects every planted defect.

**Acceptance Scenarios**:

1. **Given** the current tree, **When** `governance.owner_scripts` runs, **Then** it prints `owner_scripts_check: OK`.
2. **Given** a `.ps1` file in `scripts/owner/` or `scripts/daw/` other than `hyperv-clean-vm.ps1`, **When** the check
   runs, **Then** it reports the file (exit 1).
3. **Given** an owner CMake script that calls `powershell`, `cmd`, downloads a file, contains a user profile path, or
   lacks its dry run, or a GPU script that benchmarks before the Remote Desktop refusal or does not set
   `QT_OPENGL=desktop`, or a MIDI script without the `physical`/`virtual` rule, **When** the check runs, **Then** each
   is reported.
4. **Given** `hyperv-clean-vm.ps1` with Invoke-Expression, a user profile path, a guarded action outside a Step block,
   a download not behind `-AcceptDownload`, no `-AcceptEvaluationLicense` precondition, no network adapter removal or
   power cut, or no `-DryRun`, **When** the check runs, **Then** each is reported (the same rules as before).
5. **Given** the owner guide or the DAW compatibility guide naming a deleted script, or not naming one of the new
   commands, **When** the check runs, **Then** it is reported.

### Edge Cases

- REAPER asks to save on quit: the import script replaces the scratch project without a prompt before quitting; if
  REAPER still does not exit, the timeout stops it and nothing is saved.
- REAPER's multi-track MIDI import question: the CMake runner does not drive windows; the owner sets the import
  preference once (or answers by hand); the guide says so.
- Live is still open at clean-up: the runner does not poll processes; it reminds the owner to close Live with
  "Don't Save" first.
- MIDI device check without ports given: it lists the ports and stops with how to choose them (there is no interactive
  prompt).
- Evidence folder for the same second already exists: a `-2`, `-3` suffix is added.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The REAPER runner, the Live runner, the GPU console check and the MIDI device check MUST run as
  `cmake -P cmake/owner/<name>.cmake` scripts with options passed as `-D<NAME>=<value>` before `-P`.
- **FR-002**: Every owner CMake script MUST offer `DRY_RUN=ON` that prints the planned steps and a final
  `<name>: DRY RUN OK` line, exits 0, starts no program and writes no file.
- **FR-003**: A runner whose DAW is absent MUST print `SKIPPED` with the reason and exit 4; a check whose tools are not
  built MUST exit 2 with the build command; none of them may report success without the DAW or device result.
- **FR-004**: The REAPER runner MUST cap its timeout at 300 s and the Live runner at 1800 s, refusing larger values.
- **FR-005**: The REAPER import script MUST quit REAPER itself after writing its done marker, without saving a project.
- **FR-006**: The Live runner MUST verify every MIDI file's sha256 against the manifest before creating anything and
  MUST remove what it staged at clean-up.
- **FR-007**: The GPU check MUST refuse a Remote Desktop session (exit 3) before any benchmark and MUST set
  `QT_OPENGL=desktop`; the MIDI check MUST label every run `physical` or `virtual`.
- **FR-008**: Evidence of real runs MUST go to a new `owner-<UTC timestamp>` folder per run with user profile paths
  redacted; logs of the DAW runners MUST redact the user profile path.
- **FR-009**: `scripts/owner/` and `scripts/daw/` MUST hold no `.ps1` file except `scripts/owner/hyperv-clean-vm.ps1`,
  which MUST keep working without the deleted shared helper file. Deleted: `scripts/daw/run_reaper_import.ps1`,
  `scripts/daw/run_ableton_import.ps1`, `scripts/owner/gpu-console-check.ps1`, `scripts/owner/midi-device-check.ps1`,
  `scripts/owner/owner-common.ps1` and `scripts/owner_scripts_check.py`.
- **FR-010**: The new scripts MUST use standard CMake only: no `powershell`, `cmd`, Win32, COM or .NET calls, no
  download, no network; the Qt-free core is untouched and no product source (src/) changes.
- **FR-011**: `mg_repo_check owner-scripts` MUST check the rules of FR-002, FR-007, FR-009 and FR-010 on the CMake
  scripts, the existing safety rules of `hyperv-clean-vm.ps1`, and that the owner guide and the DAW compatibility
  guide name every new command and no deleted script; CTests `governance.owner_scripts` (pass text
  `owner_scripts_check: OK`) and `governance.owner_scripts_selftest` keep their names and run it.
- **FR-012**: CTest `governance.r6_owner_tools_cmake` MUST run every acceptance scenario of User Stories 1-3 without a
  DAW, a device or a GPU, and prints `owner tools cmake: OK` when every case holds.
- **FR-013**: Before each PowerShell or Python file is deleted, its replacement MUST be run beside it on the current
  tree and on every planted negative case, with both verdicts recorded in `.autonomy/evidence/MG-865/parity.md`; the
  file is deleted in the same commit that switches its CTest registration, and the `ctest -N` name list MUST be
  identical before and after the switch commit (no name lost or renamed); over the whole feature the only difference
  is the one added test `governance.r6_owner_tools_cmake` (diff recorded in `.autonomy/evidence/MG-865/ctest-names.diff`).
- **FR-014**: The guides (`docs/guides/daw-compatibility.md`, `docs/lab/owner/owner-validation.md`) and the release
  packaging table (`docs/lab/engineering/release/packaging.md`) MUST name the new commands.
- **FR-015**: Real DAW and device runs stay with the owner; agents and CTest run only dry runs and stand-in runs.
  No script contacts a provider or the network, and the feature spends 0 USD.
- **FR-016**: No owner script reads, asks for or writes credentials; evidence and logs hold no credentials.

### Key Entities

- **Owner CMake script**: one `cmake/owner/*.cmake` file; options, dry run, exit codes 0 ok, 1 refused/failed,
  2 tools not built, 3 refused remote session, 4 skipped (DAW absent). Codes 0-3 keep the meaning they had in the PowerShell scripts; 4 is new for the honest
  skip.
- **Parity record**: per replaced file, old and new exit codes and defect lines per case.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The three named tests (`governance.owner_scripts`, `governance.owner_scripts_selftest`,
  `governance.r6_owner_tools_cmake`) pass in the Release suite; the full Release suite passes.
- **SC-002**: 0 dry runs start a program (stand-in start record absent in every dry-run case).
- **SC-003**: 0 `.ps1` files under `scripts/owner/` and `scripts/daw/` other than `hyperv-clean-vm.ps1`.
- **SC-004**: 0 references to a deleted script in the two guides and the packaging table.
- **SC-005**: The parity record lists every replaced file with equal verdicts or a stated, intended difference; the
  `ctest -N` name diff of the switch commit is empty and the feature diff is exactly the added
  `governance.r6_owner_tools_cmake`.

## Assumptions

- The owner runs the real DAW and device checks; agents only dry-run them (and run them against stand-ins in CTest).
- Offline only, zero outbound connections, 0 USD.
- Losses of Windows-only behaviour that standard CMake cannot reproduce are accepted and documented: REAPER window
  minimizing and import-dialog answering, the Live process check at clean-up, the GPU driver facts from the operating
  system (OS and CPU come from CMake's host query; the renderer from the benchmark), the `SM_REMOTESESSION` API (the
  session name is used), interactive port prompts, and the PowerShell parse and dry run of `hyperv-clean-vm.ps1` in
  CTest (new test code may not start PowerShell; the static safety rules stay).
