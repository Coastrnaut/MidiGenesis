# Feature Specification: Checks batch: performance report checks

**Feature Branch**: `feat/mg-852-checks-performance`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-852 (R6-276) Checks batch: performance report checks. Why: theme T34 (Portable C++
tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people and agents using the
MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: unchanged verdicts in C++. Acceptance: every listed
CTest name still exists and passes on main, each negative test still fails on its planted defect, the parity record
shows identical verdicts for all 7 ported scripts, `git ls-files` no longer lists them or their harnesses, and
governance.r6_repo_check_batch_parity passes; tests named here pass. Failure that must be detectable: a verdict
differs."

## Context

The owner asked (2026-12-04) that repository tooling be portable C++ with CMake and CTest; Python stays only for
experiments. MG-836 (R6-260) created the `mg_repo_check` program that hosts repository checks as subcommands. This
batch moves the seven Round 3 performance report checkers (MG-542..MG-551) into it. They validate the JSON reports that
the studio benchmarks write (schema, host metadata, required rows, statistics consistency, budget labels, personal
data) and the MG-551 performance gate that compares a benchmark run with the recorded baselines.

| Old script | New subcommand | CTest names (unchanged) |
|---|---|---|
| studio baseline report checker (MG-542) | `perf-baseline` | `perf.studio_baseline_checker`, `perf.studio_baseline_record`, `perf.studio_baseline_smoke` |
| frame-budget report checker (MG-544) | `frame-budget` | `perf.frame_budget_checker`, `perf.frame_budget_record`, `perf.frame_budget_smoke` |
| interaction-latency report checker (MG-545/547) | `interaction-latency` | `perf.interaction_latency_checker`, `perf.interaction_latency_record`, `perf.interaction_latency_fix_record`, `perf.interaction_latency_smoke` |
| workspace-scale report checker (MG-546) | `workspace-scale` | `perf.workspace_scale_checker`, `perf.workspace_scale_record`, `perf.workspace_scale_smoke` |
| memory-budget report checker (MG-548) | `memory-budget` | `perf.memory_budget_checker`, `perf.memory_budget_record`, `perf.memory_budget_smoke` |
| startup/resume report checker (MG-550) | `startup-resume` | `perf.startup_resume_checker`, `perf.startup_resume_record`, `perf.startup_resume_smoke` |
| performance gate, run and check (MG-551) | `performance-gate` | `perf.performance_gate_checker`, `perf.performance_gate_record`, `perf.performance_gate_rerun_record` |

None of the seven scripts has a separate Python negative harness: their negative cases are the planted fixture reports
under `tests/fixtures/perf` that each script's own `--selftest` mode runs; those stay as fixtures and run in the C++
self-test modes. The `*_smoke` tests (studio benchmarks on the offscreen platform) keep their benchmark run and call
the C++ checker instead of the script. The MG-551 benchmark runner (`scripts/run-performance-gate.ps1`) keeps its role
until MG-864 replaces it; it calls the new `performance-gate run` and `check` subcommands.

## Clarifications

### Session 2026-12-05

- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Recorded reports and fixtures get the same verdicts in C++ (Priority: P1)

A developer or agent runs the Release test suite and the performance report checks run as `mg_repo_check` subcommands
under their old CTest names, with the same exit codes, `ERROR ...` lines and pass lines as the Python scripts gave.

**Why this priority**: it is the purpose of the feature: the checks move without losing a test or changing a verdict.

**Independent Test**: `ctest --preset windows-msvc-release -R "^perf\.(studio_baseline|frame_budget|interaction_latency|workspace_scale|memory_budget|startup_resume|performance_gate)_(checker|record|fix_record|rerun_record)$"`
passes (16 tests), and the parity record shows equal verdicts for old and new on every recorded report.

**Acceptance Scenarios**:

1. **Given** the two recorded MG-542 baseline runs, **When** `perf.studio_baseline_record` runs (baseline mode),
   **Then** it passes and prints `perf_baseline_check: OK n=2`.
2. **Given** the recorded frame-budget, interaction-latency (original and drag-release fix), workspace-scale,
   memory-budget and startup/resume reports, **When** their `*_record` tests run in record mode, **Then** each passes
   and prints the same pass line as before (`frame_budget_check: OK rows=18`, `interaction_latency_check: OK rows=15`
   and `rows=18`, `workspace_scale_check: OK sizes=2 plans=N`, `memory_budget_check: OK rows=16`,
   `startup_resume_check: OK rows=15`).
3. **Given** the two recorded MG-551 gate summaries, **When** `perf.performance_gate_record` and
   `perf.performance_gate_rerun_record` run, **Then** each passes and prints `performance_gate: OK metrics=60 ...`.
4. **Given** the fixture folder `tests/fixtures/perf`, **When** each `*_checker` test runs the subcommand's fixture
   self-test, **Then** it prints the same summary line with the same case count as before
   (`perf_baseline_check: selftest OK cases=12`, `frame_budget_check: selftest OK cases=10`,
   `interaction_latency_check: selftest OK cases=18`, `workspace_scale_check: selftest OK cases=10`,
   `memory_budget_check: selftest OK cases=8`, `startup_resume_check: selftest OK cases=10`,
   `performance_gate: selftest OK cases=6`).
5. **Given** a benchmark run folder, **When** `performance-gate run` runs on it, **Then** it writes `gate.json` and
   `gate.md` byte-identical to what the Python gate wrote for the same folder, prints the same summary line and exits
   with the same code (0 complete without regressions, 1 regressions or missing metrics).

---

### User Story 2 - Over-budget and malformed reports still fail (Priority: P1)

A developer whose report claims a budget it misses, hides a regression, drops a row or leaks a personal path sees the
check refuse it exactly as before: performance thresholds keep their strength.

**Why this priority**: a port that silently accepts an over-budget report removes the protection the checks exist for.

**Independent Test**: the `*_checker` tests pass, and the subcommands' planted cases (run by
`governance.r6_repo_check_helpers`) refuse every over-budget report.

**Acceptance Scenarios**:

1. **Given** each planted negative fixture of `tests/fixtures/perf` (missing journey or row, inconsistent statistics,
   missing metadata, wrong budget label, missing overlay commands, unverified effects, missing v2 store row or mode,
   cap violated, bad slope, wrong p95, promised speed, missing recovery phase, table scan, pruned history, non-empty
   write-ahead log, wrong memory ratio flag, missing host, missing metric, false target claim, hidden regression),
   **When** the matching subcommand checks it in smoke and in record mode, **Then** it is refused with exit 1 and the
   same `ERROR <file>: <reason>` lines as the Python script printed.
2. **Given** a Debug baseline report, **When** `perf-baseline` checks it, **Then** smoke mode accepts it and baseline
   mode refuses it (`a baseline must come from a Release build`).
3. **Given** a valid baseline report with a profile-like path planted in its metadata, **When** `perf-baseline` checks
   it, **Then** it is refused (`report contains a personal path or e-mail address`).
4. **Given** a report whose measured value is over its budget but labelled as meeting it (frame p95 above 16.7 ms with
   `meets_16_7` true, interaction p95 above 100 ms with `meets_100` true, workspace memory retained per version in a
   recorded report, a capped history above its cap, a gate value above `baseline x 1.5 + 5 ms` not flagged as a
   regression), **When** the matching subcommand checks it, **Then** it exits 1.
5. **Given** an unreadable or non-JSON report, **When** a subcommand checks it, **Then** it exits 2 with
   `ERROR <file>: unreadable (...)`; **Given** no report, **When** a report subcommand runs, **Then** it exits 2.

---

### User Story 3 - The Python scripts are gone and the batch is recorded (Priority: P2)

The lead merging the batch sees that the seven scripts are no longer tracked, that no test name was lost and that the
parity record shows equal verdicts.

**Why this priority**: it closes the port; without it two implementations could drift apart.

**Independent Test**: `git ls-files scripts/` lists none of the seven files; `governance.r6_repo_check_batch_parity`
passes.

**Acceptance Scenarios**:

1. **Given** the merged branch, **When** `git ls-files` runs, **Then** none of `scripts/frame_budget_check.py`,
   `scripts/interaction_latency_check.py`, `scripts/memory_budget_check.py`, `scripts/perf_baseline_check.py`,
   `scripts/performance_gate.py`, `scripts/startup_resume_check.py`, `scripts/workspace_scale_check.py` is listed.
2. **Given** the CTest test list before and after the port, **When** the two lists are compared, **Then** they hold
   exactly the same names (diff recorded in the evidence).
3. **Given** the batch parity record, **When** `governance.r6_repo_check_batch_parity` runs, **Then** every
   registration of this batch has a record with equal old and new verdicts, no recorded name is lost, and it prints
   `batch parity: OK`.
4. **Given** a record whose old and new verdicts differ for a case, **When** the parity check runs, **Then** it fails
   (the existing planted case of the parity check).

### Edge Cases

- A report that is valid JSON but not an object (a list or a number) is refused, not a crash with a different exit code.
- A report value of the wrong type (a string where a number is expected, `true` where an integer is expected) gets the
  same verdict as in Python, including Python's rule that a boolean counts as an integer where the script used a plain
  integer test.
- A planted case that would make the Python script raise (for example a row that is not an object in the workspace
  scale report) exits 1 as Python's uncaught exception did, with no `ERROR` line on standard output.
- Paths with a trailing separator for `performance-gate run` name the run by its last folder, as before.
- The fixture self-tests find their fixtures from the repository root when run by the shared helper self-test.

### Traceability

| Scenario | Test or evidence |
|---|---|
| US1-1 | `perf.studio_baseline_record` |
| US1-2 | `perf.frame_budget_record`, `perf.interaction_latency_record`, `perf.interaction_latency_fix_record`, `perf.workspace_scale_record`, `perf.memory_budget_record`, `perf.startup_resume_record` |
| US1-3 | `perf.performance_gate_record`, `perf.performance_gate_rerun_record` |
| US1-4 | the seven `*_checker` tests (`perf.studio_baseline_checker`, `perf.performance_gate_checker`, ...) |
| US1-5 | `.autonomy/evidence/MG-852/parity.md` (gate run cases, sha256 of both outputs) |
| US2-1..3 | `*_checker` tests; parity cases in `parity.md` |
| US2-4 | planted cases in `governance.r6_repo_check_helpers`; `.autonomy/evidence/MG-852/red-planted.log` |
| US2-5 | parity cases `unreadable` and `no-report` in `parity.md` |
| US3-1 | `git ls-files` output in `parity.md` |
| US3-2 | `.autonomy/evidence/MG-852/ctest-names.diff` |
| US3-3, US3-4 | `governance.r6_repo_check_batch_parity` |

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the seven scripts MUST be replaced by one `mg_repo_check` subcommand (table in Context) taking the
  same options the tests and runners pass (`REPORT ... [--record | --smoke]`, `--baseline` for `perf-baseline`,
  `--selftest FIXTURE_DIR`; `performance-gate run RUN_DIR`, `check GATE_JSON`, `--manifest`, `--contaminated
  REPORT=REASON`).
- **FR-002**: Each subcommand MUST give the same verdict as its script for every input of the parity set: the same exit
  code (0 valid, 1 violations, 2 unreadable or usage; no new exit code is introduced), the same `ERROR` lines in the
  same order and the same pass line.
- **FR-003**: Performance thresholds MUST keep their current values and strength: 16.7 and 33 ms frame targets, the
  100 ms input target, the memory retention and estimate-factor rules, the capped-history rule, the workspace memory
  ratio 1.25, the gate regression rules (time `> baseline x 1.5 + 5 ms`, memory `> baseline x 1.25 + 16 MiB`), the
  record-mode run and frame counts and the Release-only rule for recorded reports.
- **FR-004**: `performance-gate run` MUST write `gate.json` and `gate.md` byte-identical to the Python gate for the
  same run folder and manifest; `check` MUST refuse a summary with missing host metadata, a missing or duplicated
  manifest metric, a target claim that disagrees with its value, a hidden regression or a personal path.
- **FR-005**: Every CTest name of the batch (16 checker and record tests, 6 smoke tests) MUST keep its name, pass
  expression and timeout (120 s for checker/record tests, 900 s for smoke tests); the `ctest -N` list of the Release
  preset MUST be identical before and after, with the diff recorded in `.autonomy/evidence/MG-852/ctest-names.diff`.
- **FR-006**: The planted negative fixtures under `tests/fixtures/perf` MUST stay and MUST still be refused; each
  subcommand MUST also register planted over-budget cases in the shared helper self-test
  (`governance.r6_repo_check_helpers`).
- **FR-007**: Before a script is deleted, the subcommand MUST be run beside it on every recorded report and every
  fixture of its tests in each mode, and both verdicts (exit code, number of `ERROR` lines, digest of the lines) MUST be
  recorded in `.autonomy/evidence/MG-852/parity.md` and in the batch parity record; a script MUST be deleted in the
  same commit that switches its registrations.
- **FR-008**: Callers of the deleted scripts (the six smoke drivers, the MG-551 runner and the owner GPU check
  scripts) MUST call the subcommands instead; no tracked file may still invoke a deleted script.
- **FR-009**: The new code MUST be portable standard C++20 plus CMake and CTest: no Windows-only headers or calls, no
  `cmd` or `powershell` in the new code or its CMake, Qt-free, offline (zero outbound connections, 0 USD, per
  Clarifications), no process start, no download.
- **FR-010**: Evidence files MUST contain no user home path or e-mail address.

### Key Entities

- **Performance report**: a JSON file written by one studio benchmark (schema id, host metadata, rows or journeys with
  per-run statistics and budget labels).
- **Gate summary**: `gate.json` of an MG-551 run (hosts, loads, metrics with value, baseline, regression flag, target
  results and comparison label, regressions, missing metrics, blockers, completeness).
- **Gate manifest**: `docs/lab/engineering/rounds/round3/performance/gate-manifest.json` (reports, metrics with
  selectors, baselines and targets, baseline host, blockers).
- **Parity record**: `tests/repo_check/parity/r6-276.json` plus `.autonomy/evidence/MG-852/parity.md`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of parity cases (every recorded report and fixture in each mode, for all 7 scripts) show identical
  old and new verdicts; 0 differences.
- **SC-002**: The five named tests (`perf.studio_baseline_checker`, `perf.studio_baseline_record`,
  `perf.performance_gate_checker`, `perf.performance_gate_record`, `governance.r6_repo_check_batch_parity`) and the
  other 11 checker/record tests of the batch pass in the Release preset.
- **SC-003**: 0 of the 7 scripts remain tracked; the CTest name list diff before and after is empty.
- **SC-004**: Every planted over-budget report is refused (0 accepted).
- **SC-005**: `gate.json` and `gate.md` from `performance-gate run` on a recorded run folder are byte-identical to the
  Python output (sha256 equal).

## Assumptions

- The recorded reports under `.autonomy/evidence/MG-542..MG-551/` and the fixtures under `tests/fixtures/perf` are the
  parity set; no report is re-measured (no timing claim comes from CTest).
- Smoke tests run studio benchmarks offscreen through CTest only; the slot never runs Qt binaries directly.
- MG-864 later replaces the PowerShell benchmark runner; this feature only points it at the new subcommand.
- Historical docs that name the old scripts (research write-ups, inventories, plans) stay as written. Live
  instructions outside docs/lab (runner, owner scripts) are updated; docs/lab outside docs/lab/engineering is
  research-owned, so the owner guide `docs/lab/owner/owner-validation.md` (one mention of the frame-budget script) is
  handed to the research session rather than edited here.
