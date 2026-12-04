# Implementation Plan: Gate workflow preset, job limits and the gate manifest in CMake

**Branch**: `feat/mg-841-gate-workflow-preset` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/841-mg-841-gate-workflow-preset-job-limits-and-the-gate-man/spec.md`

## Summary

A `gate` workflow preset makes the batch gate one standard command, `cmake --workflow --preset gate`. The workflow
configures a tiny driver project (`build/gate`, no compiler languages) and runs its CTest suite: one test that pins
and checks the run (`gate.prepare`) and one test per gate step (`gate.<step>`), chained with CTest fixtures so a
failing step stops every later one. Each test runs `cmake -P cmake/gate.cmake`, which runs the step with
`execute_process` into the raw step log, hashes it with `file(SHA256)` and rewrites the gate manifest with the exact
keys and key order of `scripts/run-gates.ps1`. gate.cmake also runs whole gates directly (`-DGATE_ACTION=run`), and
offers the repro and preflight steps without PowerShell. Build job limits come from `CMAKE_BUILD_PARALLEL_LEVEL`
(gate default 24, as before) and new `agent-release` build and test presets with 8 jobs. run-gates.ps1 stays the gate
runner (lead override); the wrapper switch is prepared and the real shadow gate is handed to the lead.

## Technical Context

**Language/Version**: CMake script language (CMake >= 3.25 for presets; `cmake_language(EXIT)` used when CMake >= 3.29,
otherwise a fatal error with exit 1), CTest; no C++ product code changes.

**Primary Dependencies**: CMake, CTest, Git (all already required). Python only in the existing
`governance.run_gates_worktree` harness, which already drives the PowerShell runner.

**Storage**: files: `.autonomy/evidence/<feature>/<run id>/{<step>.log, manifest.json}`; driver state in `build/gate/`.

**Testing**: CTest: `governance.run_gates_worktree` (extended), `governance.r6_gate_workflow_manifest_equal`,
`governance.r6_gate_workflow_resume` (new, `cmake -P` drivers under `tests/r6/gate_workflow/`).

**Target Platform**: Windows x64 today; the tooling itself is portable (no Win32, `cmd`, PowerShell).

**Project Type**: build tooling (presets and CMake scripts).

**Performance Goals**: the gate adds under 10 s of driver overhead (driver configure without languages takes about 3 s).

**Constraints**: offline, no download, no product source change, Qt-free core untouched, B6 (no core preset builds in
the slot; tests build no product tree), never touch slot-2 or run run-gates.ps1 for real gates.

**Scale/Scope**: about 600 lines of CMake script, 3 tests, 1 preset file change.

## Constitution Check

- I Native Windows toolchain: unchanged; gate steps still call the MSVC presets. PASS.
- II Offline, deterministic core: no network, no download, no core change. PASS.
- V Test-first, evidence: the three named tests are written first and fail before gate.cmake exists; the manifest
  keeps command, exit code, log hash, environment and source revision. PASS. Debug: the owner's 2026-12-04 decision
  removed Debug from the local gate (CI keeps it); this feature keeps that step list.
- VII Provenance and license: no third-party code. PASS.
- Workflow: commits scoped, no push, no tag. PASS.

## Design

### Workflow preset (CMakePresets.json)

- configure preset `gate`: `binaryDir` `${sourceDir}/build/gate`, no generator (CMake default), no host condition,
  cache variables `MIDIGENESIS_GATE_DRIVER=ON` and the gate inputs read from the environment:
  `MG_GATE_FEATURE`, `MG_GATE_STEPS`, `MG_GATE_RESUME`, `MG_GATE_COMMIT`, `MG_GATE_WORKTREE`, `MG_GATE_TEST_REGEX`
  (`$env{...}`; empty when unset; re-read on every workflow run because a workflow always configures).
- test preset `gate`: configure preset `gate`, configuration `Release` (multi-config generators need one), jobs 1,
  verbose output, `noTestsAction` error.
- workflow preset `gate`: steps configure `gate`, test `gate`.
- job limits: build preset `agent-release` (windows-msvc, Release, `jobs` 8) and test preset `agent-release`
  (inherits windows-msvc-release, `jobs` 8); the gate's build steps use `-j <CMAKE_BUILD_PARALLEL_LEVEL or 24>`.

A workflow preset requires every step to use the same configure preset, so the six steps cannot be six workflow steps
over two configure presets (windows-msvc and windows-msvc-core); the driver project runs them as CTest tests.

### Driver (top-level CMakeLists.txt, first lines)

`if(MIDIGENESIS_GATE_DRIVER)`: `project(MidiGenesisGate LANGUAGES NONE)`, `include(cmake/gate.cmake)` (function mode),
`gate_driver_register()`, `return()`, placed before the product `project()` so no compiler is searched. The function
validates the feature id (`^MG-[0-9][0-9][0-9]+$`, else FATAL_ERROR at configure: no evidence written), computes a
run id (UTC `%Y%m%dT%H%M%SZ`) unless resuming, decides the step list (resume: the recorded `requested_steps`, else
`MG_GATE_STEPS` split on `,`/`;`, else the six default steps), and registers:
- `gate.prepare`: `cmake -DGATE_ACTION=prepare ... -P gate.cmake`, FIXTURES_SETUP `gate_prepare`.
- `gate.<step>` for each step in order: `-DGATE_ACTION=step -DGATE_STEP=<step>`, FIXTURES_REQUIRED `gate_prepare`
  plus the fixtures of all previous steps, FIXTURES_SETUP `gate_<step>`, TIMEOUT 14400, RUN_SERIAL.

### cmake/gate.cmake

Function mode (included) and script mode (`cmake -P`). Script-mode actions:
- `prepare`: resolve the invoking checkout (`GATE_REPO`, default: the repository root of the script), worktree mode
  (`GATE_WORKTREE` = `ON`/`1` for `<repo>/.claude/worktrees/gate`, or a path; or `GATE_COMMIT` alone), pin the
  worktree (git `rev-parse --verify --quiet <rev>^{commit}`, `worktree add --detach`, common-dir check, refuse tracked
  changes, `checkout -q --detach`), copy back a resumed run directory that only exists in the invoking checkout,
  check resume (stale source, step list equal), capture `source_revision`, `worktree_dirty` and the environment once,
  and write a state file (`GATE_STATE`, CMake `set()` lines) used by every step.
- `step`: include the state, load the existing manifest (BOM tolerated), skip a passed step with an existing log
  (`[skip] <s> already passed in run <id>`), else run it, record it, rewrite the manifest, mirror the run directory.
  Exit code: the step's.
- `run`: `prepare` then every step in-process, stopping at the first failure (the direct runner, and what the
  run-gates.ps1 wrapper will call after the switch).
- `repro`, `preflight`, `probe`: internal actions used as step commands (see below).

Step table (names and recorded command strings identical to run-gates.ps1 for the shared steps):
configure, build-debug, test-debug, build-release, test-release, core-configure, core-build, core-test,
core-build-release, core-test-release, install, stage, cpack, preflight, repro, ledger, package-check, zip-check,
pass-probe, fail-probe. Build steps record `-j <N>` with N from `CMAKE_BUILD_PARALLEL_LEVEL` or 24. `GATE_TEST_REGEX`
appends `-R <rx>` to steps whose name contains `test` (as before). Commands run with `${CMAKE_COMMAND}` /
`${CMAKE_CTEST_COMMAND}`; the recorded string keeps the short `cmake`/`ctest` spelling. `stage` removes `build/stage`
with `file(REMOVE_RECURSE)` then runs `cmake --install`. `ledger`, `package-check`, `zip-check` call the Python found on
PATH (unchanged tools). Probes: `pass-probe` exits 0 and `fail-probe` exits 7, both through `cmake -P gate.cmake`
with no output, so their logs are empty like the old probes.

Logs: `execute_process(... OUTPUT_FILE <log> ERROR_FILE <log>)` (same file: combined, raw bytes). A missing log
records the step as failed.

Manifest writer: string(JSON) objects serialise with sorted keys (jsoncpp), so the writer builds the text in the
required order itself, with a JSON string escaper; string(JSON) is used only to read manifests. Layout: UTF-8 without
BOM, two-space indentation. Keys (contract `contracts/gate-manifest.md`): feature, run_id, source_revision,
worktree_dirty, kind, environment{os, machine, cmake, git, powershell[, cxx_compiler, qt6_dir]}, requested_steps,
steps[{name, command, exit_code, log, log_sha256, duration_s, finished_utc}][, gate_worktree]. Environment values:
os from `cmake_host_system_information` (OS_NAME OS_RELEASE OS_VERSION), machine from `PROCESSOR_IDENTIFIER` when set
else PROCESSOR_DESCRIPTION, cmake/git first line of `--version`, powershell `"not used (cmake -P gate runner)"`,
cxx_compiler/qt6_dir: the matching `CMakeCache.txt` line of `build/windows-msvc` or null, present only when the cache
exists at prepare time. Times: `string(TIMESTAMP)` with `%s`/`%f` for duration (2 decimals) and ISO
`%Y-%m-%dT%H:%M:%S.%fZ` for finished_utc.

Repro (`GATE_ACTION=repro`): two `cmake --build --preset windows-msvc-release --clean-first -j N` runs, SHA-256 of
`build/windows-msvc/src/Release/mg_core.lib` and `build/windows-msvc/Release/midigenesis.exe`, IDENTICAL/DIFFERENT
lines, `reproducible: PASS|FAIL`, exit 0/1 (same output as check-repro.ps1).

Preflight (`GATE_ACTION=preflight`): CMake >= 3.25, git found, then a probe project configured in a temporary
directory with `project(LANGUAGES CXX)`, C++20 feature present, and `include(MidiGenesisQt)` (the project's own Qt
discovery); prints a JSON-like report and exits 1 with the problems listed when any is missing; `GATE_OUT` writes the
report to a file.

### Python harness change (governance.run_gates_worktree)

A second test class runs the same worktree scenarios against `cmake -P cmake/gate.cmake -DGATE_ACTION=run`, compares
the old and new manifests of the same probe steps on the same private repository (key order at every level, step
names, exit codes, log paths, log hashes), and runs `ledger.py record` on a temporary copy (copied `scripts/ledger.py`
plus a minimal ledger) to prove it accepts the new manifest and its checks equal the manifest steps.

### New CTest drivers (tests/r6/gate_workflow/)

- `compare_manifests.cmake`: compares two manifests (flattened key sequence read from the text in file order, step
  names, exit codes, logs; log hashes compared when `STRICT_LOGS`; each log re-hashed against its manifest). Used by
  the test and by the lead's shadow-gate comparison.
- `manifest_equal_test.cmake` (`governance.r6_gate_workflow_manifest_equal`): shape (key order, steps reduced to
  one marker) of a new worktree-mode probe manifest vs the golden fixture `fixtures/run-gates-ps1-gate-manifest.json`,
  a byte copy of a real run-gates.ps1 batch-gate manifest (MG-663; provenance in `fixtures/README.md`); two new runs of
  the same probe steps compared strictly (log hashes and commands included); default-step command strings vs those of the recorded gate manifest; negative cases: a
  reordered key, a missing key and a tampered log are each detected.
- `resume_test.cmake` (`governance.r6_gate_workflow_resume`): private git repository with copies of
  CMakeLists.txt's driver head, CMakePresets.json and gate.cmake; interrupted run resumed (step action only for the
  first step, then `run`); failed run resumed with the recorded list; different list refused; stale source refused;
  `cmake --workflow --preset gate` end to end (fail at fail-probe, later steps not run, resume via `MG_GATE_RESUME`
  skips the passed step); default list: `ctest --preset gate -N` lists gate.prepare plus the six steps in order;
  missing feature id fails at configure; step actions: repro on a temporary languages-free project whose target
  writes a fixed file (PASS, exit 0) and one that writes a time stamp (FAIL, exit 1), via `GATE_REPRO_PRESET`,
  `GATE_REPRO_DIR` and `GATE_REPRO_TARGETS` overrides (defaults: windows-msvc-release and the two product binaries);
  preflight on this host (exit 0 with the compiler, CMake, Git and Qt kit found, or exit 1 naming the missing tool).

### Run-gates.ps1, check-repro.ps1, preflight.ps1

Unchanged in this feature (lead override: run-gates.ps1 stays the gate runner until the lead switches). The prepared
switch (a three-line run-gates.ps1 wrapper calling `cmake -DGATE_ACTION=run -P cmake/gate.cmake` and removal of
check-repro.ps1/preflight.ps1) is written in `.autonomy/evidence/MG-841/shadow-gate.md` for the lead to apply after a
passing shadow gate.

## Project Structure

### Documentation (this feature)

```text
specs/841-mg-841-gate-workflow-preset-job-limits-and-the-gate-man/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/gate-manifest.md, contracts/gate-inputs.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
CMakePresets.json                     # gate configure/test/workflow presets, agent-release presets
CMakeLists.txt                        # driver branch before project()
cmake/gate.cmake                      # runner, manifest writer, repro, preflight, driver registration
tests/governance/CMakeLists.txt       # the two new tests
tests/scripts/test_run_gates_worktree.py   # parity class (new runner, old-vs-new, ledger record)
tests/r6/gate_workflow/               # compare_manifests.cmake, manifest_equal_test.cmake, resume_test.cmake, fixtures/
.autonomy/evidence/MG-841/            # test evidence, shadow-gate.md
```

**Structure Decision**: tooling only; no src/ or include/ change.

## Assumptions

- A1: Gate inputs come from environment variables because `cmake --workflow` accepts no `-D` arguments.
- A2: The manifest is written UTF-8 without BOM and with LF; ledger.py reads `utf-8-sig`, so both encodings work.
- A3: The `powershell` environment key stays (key compatibility); its value says PowerShell was not used.
- A4: Run ids keep one-second resolution; the driver computes the id at configure, so a workflow run has one id.
- A5: The feature id must be set; there is no default feature (a default would write junk evidence).
- A6: Equality ignores times, run ids and environment values; commands are compared for the real six steps
  (identical strings), not for probes (the old probes use `cmd`, which the portable rule forbids).
- A7: run-gates.ps1 is unchanged here; the wrapper switch is prepared for the lead (lead override, reversible).
- A8: The real shadow gate is run by the lead between scheduled gates; this feature only prepares its commands.

## Known issues

- The real shadow gate (old and new runner on one commit with the full six steps) is not run in the slot (lead safety
  rule); until the lead runs it, equality is proven on probe steps and on the recorded command strings only.
- Analyze U1 (MEDIUM): an unwritable step log is handled by the rule "no log file, no pass" (the step is recorded as
  failed) but has no dedicated test; producing an unwritable path portably in a test is not reliable.
- Analyze D1 (MEDIUM, documented): the constitution names Debug and Release builds per gate; the owner's 2026-12-04
  decision moved Debug to CI only, and this feature keeps that step list (Clarification Q1).
- Converge (LOW): gate.cmake also has a `commands` action (dry listing of the command each step records; used by
  governance.r6_gate_workflow_manifest_equal); the copy-back of a resumed run that exists only in the invoking
  checkout (recreated gate worktree) mirrors run-gates.ps1 but has no dedicated test.
- Full Release suite: governance.r6_premerge_freshness failed once under -j 8 load and passes alone (not touched here).
