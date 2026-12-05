# Feature Specification: Performance, timing and campaign runners as CMake scripts

**Feature Branch**: `feat/mg-864-perf-timing-campaign-cmake`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-864 (R6-288). Performance, timing and campaign runners as CMake scripts. Why: theme
T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people and agents
using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: perf, timing and campaign runs are portable
CMake commands. Acceptance: each CMake runner produces a report the R6-276 checks accept, with the same fields minus
the dropped host sampling; the guides name the new commands and their docs checks pass; tests named here pass. Failure
that must be detectable: a report is rejected or a guide is stale."

## Context

Three measurement runners are Windows PowerShell scripts today:

- the **performance gate runner** (MG-551): runs every benchmark of the gate manifest
  (`docs/lab/engineering/rounds/round3/performance/gate-manifest.json`) into a new run folder, then compares the run
  with the recorded baselines through `mg_repo_check performance-gate run` and validates the summary with
  `mg_repo_check performance-gate check` (the R6-276 checks, MG-852);
- the **build timing runner** (MG-639): times configure, clean, no-op and incremental builds and the ctest run of one
  preset in a fresh binary folder and writes a JSON report per label;
- the **campaign runner** (MG-129): runs one `midigenesis campaign` invocation (start or resume), keeps its output
  logs and writes a measurement summary JSON.

The owner's portable tooling rule (standard C++20 plus CMake and CTest; no PowerShell, cmd, Win32 or COM in new
tooling) moves them to `cmake -P` scripts: `cmake/perf_gate.cmake`, `cmake/build_timing.cmake` and
`cmake/campaign.cmake`. What only an operating-system API can measure is dropped and the guides say so: host CPU-load
sampling and concurrent compiler process counts (build timing), per-interval process CPU and working-set sampling and
`nvidia-smi` GPU probing (campaign), and the below-normal priority the timing script set for itself (the caller's
priority is inherited instead). Everything else the old reports held stays, under the same field names.

## Clarifications

### Session 2026-12-05

- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Performance gate run from CMake (Priority: P1)

An engineer or agent runs the performance gate as `cmake -P cmake/perf_gate.cmake` and gets a new run folder whose
reports, `commands.txt`, `revision.txt`, `gate.json` and `gate.md` the R6-276 performance-gate checks accept.

**Why this priority**: the performance gate is the only runner whose output is checked by a registered CTest
(`perf.performance_gate_record`), and the PowerShell runner is the last non-portable step in it.

**Independent Test**: CTest `governance.r6_perf_runner_cmake` runs the gate runner against a scratch build folder whose
benchmark programs are a stand-in that writes the recorded baseline reports, then runs the R6-276 check on the result.

**Acceptance Scenarios**:

1. **Given** a build folder where every manifest benchmark can be started, **When** the gate runner runs, **Then** it
   creates a new folder `run-<UTC stamp>[-quick]` under the output parent, starts each benchmark once with the
   manifest arguments (`{out}` and `{revision}` substituted) on the Qt platform the manifest names, records one line
   per benchmark in `commands.txt` (`-> exit <code> in <seconds> s`), and `mg_repo_check performance-gate check` on
   the written `gate.json` exits 0.
2. **Given** a benchmark that is hosted by a consolidated test runner rather than built as its own program, **When**
   the gate runner runs, **Then** it starts the runner with the benchmark's program name first, so the benchmark is
   measured instead of being reported as a missing executable.
3. **Given** a benchmark that runs longer than its manifest `timeout_s`, **When** the gate runner runs, **Then** the
   benchmark is stopped, `commands.txt` says `TIMEOUT after <n> s`, a partial report is renamed `<file>.partial`, and
   its metrics are reported as not measured (never as a pass).
4. **Given** a benchmark program that cannot be found, or a report excluded with `ONLY`, **When** the gate runner runs,
   **Then** `commands.txt` says `-> missing executable` or `skipped (ONLY)` and the gate still runs with those metrics
   not measured.
5. **Given** an output parent that already holds the run folder name, **When** the gate runner runs, **Then** it
   refuses with exit 2 and starts nothing.
6. **Given** the run finished, **When** the runner exits, **Then** its exit code is 2 when the gate check rejects
   `gate.json`, otherwise the exit code of the gate run (0 ok, 1 regression).

---

### User Story 2 - Build timing from CMake (Priority: P1)

An engineer runs `cmake -P cmake/build_timing.cmake` with a preset, a fresh binary folder, a label and an output
folder and gets `<label>.json` plus one log per step with the same fields as before, minus host sampling.

**Why this priority**: build timing is the evidence of every build-speed decision (MG-639 and the owner's speed
rules).

**Independent Test**: CTest `governance.r6_perf_runner_cmake` times a tiny fixture project (configure, clean build,
no-op build, touch build, ctest list, ctest) and compares the report's field names with the recorded field list.

**Acceptance Scenarios**:

1. **Given** a preset (`windows-msvc` or `windows-msvc-core`), a new binary folder and the default step list, **When**
   the timing runner runs, **Then** each step runs once, wall-clock timed, its combined output goes to
   `<label>-<step>.log`, and `<label>.json` holds `label, preset, configuration, target, configure_args, jobs,
   priority, source_revision, source_dirty, binary_dir, logical_processors, vs_projects, autogen_projects,
   compiler_cache_status, steps`, each step holding `step, command, exit_code, started_utc, seconds, log`.
2. **Given** a binary folder that is the preset's own build tree, a configure step on a folder that already holds a
   CMake cache, an unknown step name, an unknown preset or a missing touch file, **When** the timing runner runs, **Then** it refuses with
   exit 2 and builds nothing.
3. **Given** a failing configure or clean-build step, **When** the timing runner runs, **Then** it stops after that
   step, still writes the report, and exits 1; any other failed step also gives exit 1.

---

### User Story 3 - Campaign run from CMake (Priority: P2)

An engineer runs `cmake -P cmake/campaign.cmake` to start or resume a `midigenesis campaign` and gets its stdout and
stderr logs and `<label>-summary.json`.

**Why this priority**: campaign measurement evidence (MG-129) is reproduced rarely, but the runner must survive the
PowerShell deletion.

**Independent Test**: CTest `governance.r6_perf_runner_cmake` starts a small fixture campaign with a job cap, resumes
it, and compares the summary field names with the recorded field list.

**Acceptance Scenarios**:

1. **Given** a campaign configuration and a campaign folder, **When** the campaign runner runs, **Then** it starts
   `midigenesis campaign <config> --dir <dir> [--max-jobs N]` once, writes `<label>-stdout.log`,
   `<label>-stderr.log` and `<label>-summary.json` (`schema, label, startedUtc, command, exitCode,
   wallSecondsMeasuredByScript, logicalProcessors, campaignReport, notes`), prints the campaign output, and exits with
   the campaign's exit code.
2. **Given** `RESUME=ON` and an existing campaign folder, **When** the campaign runner runs, **Then** it runs
   `midigenesis campaign --resume <dir>` and the summary's `campaignReport` shows the resumed session.
3. **Given** no configuration without `RESUME`, or no `midigenesis` program found, **When** the campaign runner runs,
   **Then** it refuses with exit 2 and starts nothing.
4. **Given** a campaign that runs longer than the runner's timeout, **When** the campaign runner runs, **Then** the
   campaign is stopped, the summary's `exitCode` is null with a note that it was stopped at the timeout, and the
   runner exits 1.

---

### User Story 4 - Guides, deletion and parity (Priority: P1)

The build and campaign guides and the performance gate notes name the new commands, state what was dropped, and name
none of the deleted PowerShell scripts; the three PowerShell files are gone and their parity is recorded.

**Why this priority**: the named failure of this feature is a stale guide.

**Independent Test**: CTest `governance.r6_perf_runner_cmake` checks the guide text; CTest
`governance.r6_repo_check_batch_parity` checks the batch parity record (every replaced file deleted, old and new
verdicts equal on the current tree); CTest `docs.check` keeps the guides' links valid.

**Acceptance Scenarios**:

1. **Given** the guides `docs/guides/build.md` and `docs/guides/campaigns.md` and the performance gate notes
   `docs/lab/engineering/rounds/round3/research/performance-gate.md`, **When**
   the runner test reads them, **Then** each names its `cmake [-D<option>=<value> ...] -P cmake/<runner>.cmake` command, states the dropped host
   sampling, and none names `run-performance-gate.ps1`, `build_timing.ps1` or `run-campaign.ps1`.
2. **Given** the batch parity record for this feature, **When** `governance.r6_repo_check_batch_parity` runs, **Then**
   it passes: the three PowerShell files no longer exist and every recorded case has equal old and new verdicts.
3. **Given** the CTest list before and after the switch, **When** compared, **Then** it differs only by the added
   `governance.r6_perf_runner_cmake`.

### Edge Cases

- A benchmark killed at its timeout leaves a partial report: renamed `.partial`, never read as a measurement.
- A run with uncommitted tracked changes labels its revision `<sha>+working-tree`.
- A campaign shorter than any sampling interval: no sampling exists any more, so nothing is missing.
- A path given with backslashes on the command line is normalised before it reaches JSON text.
- No Qt bin folder found: the runner still starts the benchmarks with the inherited PATH and logs it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The performance gate runner MUST be a `cmake -P` script that reads the gate manifest, runs each selected
  benchmark with its manifest arguments, Qt platform and timeout (default 600 s), and writes `revision.txt`,
  `commands.txt`, the reports and the gate summary into a new run folder.
- **FR-002**: The gate runner MUST call `mg_repo_check performance-gate --root <repo> run <dir>` and
  `... check <dir>/gate.json` and exit 2 when the check fails, otherwise with the run's exit code.
- **FR-003**: The gate runner MUST start a benchmark built as its own program when present, otherwise the consolidated
  test runner that lists the benchmark (`<runner> --list`) with the program name as first argument.
- **FR-004**: The build timing runner MUST be a `cmake -P` script with the options preset, binary folder, label,
  output folder, steps, jobs, source root, configuration, target, configure arguments and the three touch files, the
  same step names and defaults as before, and a report with the fields of User Story 2.
- **FR-005**: The campaign runner MUST be a `cmake -P` script with the options configuration, campaign folder, job cap,
  resume, program, output folder, label and timeout, and a summary with the fields of User Story 3.
- **FR-006**: All three runners MUST run programs with a timeout, take wall-clock times from CMake timestamps, contact
  no network (zero outbound connections, 0 USD; Clarifications Q1), download nothing and use no shell, PowerShell
  or operating-system specific call.
- **FR-007**: Usage errors and refusals MUST exit 2 before any program starts; a failed measured step exits 1.
- **FR-008**: The guides MUST name the new commands, state the dropped host sampling, and name no deleted script.
- **FR-009**: The three PowerShell runners MUST be deleted in the same commit that switches their callers, after
  parity runs recorded in `.autonomy/evidence/MG-864/parity.md`.
- **FR-010**: CTest `governance.r6_perf_runner_cmake` MUST cover every acceptance scenario above that needs no real
  benchmark, build tree or GPU, including the negative ones.

### Key Entities

- **Gate run folder**: `revision.txt`, `commands.txt`, per-benchmark report and log files, `gate.json`, `gate.md`.
- **Timing report**: `<label>.json` with run fields and one entry per step.
- **Campaign summary**: `<label>-summary.json` with the run fields and a subset of the campaign's own report.
- **Parity record**: the batch record under `tests/repo_check/parity/` plus `.autonomy/evidence/MG-864/parity.md`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A gate run produced by the CMake runner from recorded reports is accepted by the performance-gate check
  (exit 0) in `governance.r6_perf_runner_cmake`.
- **SC-002**: The timing report and the campaign summary hold exactly the recorded field lists (old fields minus the
  dropped host-sampling fields), checked in `governance.r6_perf_runner_cmake`.
- **SC-003**: 0 references to the three deleted scripts remain in guides, CMake files, tests and tools.
- **SC-004**: `governance.r6_perf_runner_cmake`, `governance.r6_repo_check_batch_parity` and `docs.check` pass; the
  full Release ctest passes.
- **SC-005**: The CTest name list differs from the base commit only by `governance.r6_perf_runner_cmake`.

## Assumptions

- The R6-276 checks are the `mg_repo_check performance-gate` subcommands (MG-852); the timing and campaign reports
  have no R6-276 checker, so their acceptance is the recorded field list.
- Research-owned files under `docs/lab/` outside `docs/lab/engineering/` that name the old scripts are not edited and
  are listed in the final report.
- No product source under `src/` changes (P2 boundary).
- Agents and CTest never start the real Qt benchmarks; the stand-in covers the runner logic.
