---

description: "Task list for MG-841 (R6-265) gate workflow preset, job limits and the gate manifest in CMake"
---

# Tasks: Gate workflow preset, job limits and the gate manifest in CMake

**Input**: Design documents from `specs/841-mg-841-gate-workflow-preset-job-limits-and-the-gate-man/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: required (preamble S5, test-first). Named tests: `governance.run_gates_worktree`,
`governance.r6_gate_workflow_manifest_equal`, `governance.r6_gate_workflow_resume`.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Create tests/r6/gate_workflow/ with fixtures/README.md stating provenance of the golden manifest
- [X] T002 Copy the recorded run-gates.ps1 gate manifest (.autonomy/evidence/MG-663/20261204T175918Z/manifest.json, six owner steps, worktree mode) byte for byte into tests/r6/gate_workflow/fixtures/run-gates-ps1-gate-manifest.json (no PowerShell in the CMake test; the live old-vs-new probe comparison runs in governance.run_gates_worktree), and the six default command strings from the recorded gate manifest .autonomy/evidence/MG-663/20261204T175918Z/manifest.json into tests/r6/gate_workflow/fixtures/default-step-commands.txt

## Phase 2: Foundational (tests first, all must fail before Phase 3)

- [X] T003 [P] Write tests/r6/gate_workflow/compare_manifests.cmake (OLD, NEW, STRICT_LOGS, REPO_OLD, REPO_NEW; flattened key sequence from file text, step names, exit codes, logs, optional log hashes, each log re-hashed against its manifest; exit 1 naming the first difference)
- [X] T004 [P] Write tests/r6/gate_workflow/manifest_equal_test.cmake: new probe run vs the golden fixture (US2-1), default command strings (US1-4 with CMAKE_BUILD_PARALLEL_LEVEL unset and set to 8), negative cases reordered key, missing key, tampered log (US2-3, US2-4)
- [X] T005 [P] Write tests/r6/gate_workflow/resume_test.cmake: interrupted run resumed (US3-1), failed run resumed with the recorded list (US3-2), different list refused (US3-3), stale source refused (US3-4), workflow end to end with fail-probe and MG_GATE_RESUME (US1-2), default list of six in order via ctest -N (US1-1), missing feature id fails at configure (US1-3), unknown step refused, repro PASS/FAIL on temporary projects and preflight (US4-4)
- [X] T006 Extend tests/scripts/test_run_gates_worktree.py with a class running the worktree scenarios on cmake -P cmake/gate.cmake (US4-1..3), the live old-vs-new probe comparison (US2-1) and ledger.py record on a temporary ledger copy accepting the new manifest with checks equal to its steps (US2-2)
- [X] T007 Register governance.r6_gate_workflow_manifest_equal and governance.r6_gate_workflow_resume in tests/governance/CMakeLists.txt (cmake -P drivers, TIMEOUT 600); re-run `cmake --preset windows-msvc`; confirm the three tests fail (red) because cmake/gate.cmake does not exist; save the red log to .autonomy/evidence/MG-841/red-phase.log

## Phase 3: User Story 1 - one standard command (P1)

**Goal**: `cmake --workflow --preset gate` runs the six steps in order and stops at a failure.
**Independent Test**: resume_test.cmake workflow and default-list cases.

- [X] T008 [US1] Implement the step table, step runner (raw combined log, file(SHA256), duration, finished_utc), and the `run`, `prepare`, `step` and `probe` actions in cmake/gate.cmake; build steps use `-j` from CMAKE_BUILD_PARALLEL_LEVEL (default 24); GATE_TEST_REGEX appends -R to test steps
- [X] T009 [US1] Implement driver registration (gate_driver_register: feature id `^MG-[0-9][0-9][0-9]+$` else FATAL_ERROR, run id, step list, gate.prepare + gate.<step> tests chained with fixtures, TIMEOUT 14400, RUN_SERIAL) in cmake/gate.cmake and the driver branch before project() in CMakeLists.txt
- [X] T010 [US1] Add the `gate` configure, test and workflow presets and the `agent-release` build and test presets (jobs 8) to CMakePresets.json

## Phase 4: User Story 2 - the same manifest (P1)

**Goal**: manifest keys/order/fields identical to run-gates.ps1; ledger record accepts it.
**Independent Test**: manifest_equal_test.cmake and the parity class of test_run_gates_worktree.py.

- [X] T011 [US2] Implement the ordered manifest writer with JSON string escaping in cmake/gate.cmake (keys per contracts/gate-manifest.md; environment os, machine, cmake, git, powershell, cxx_compiler and qt6_dir only when build/windows-msvc/CMakeCache.txt exists at prepare; gate_worktree only in worktree mode)

## Phase 5: User Story 3 - resume (P2)

**Goal**: resume skips passed steps, reuses the recorded list, refuses mismatches and stale source.
**Independent Test**: resume_test.cmake resume cases.

- [X] T012 [US3] Implement resume in cmake/gate.cmake: manifest reading with BOM tolerance, recorded requested_steps (older manifests: step names), explicit list must match, stale source refusal, skip passed steps with logs, replace failed entries

## Phase 6: User Story 4 - worktree, repro, preflight (P2)

**Goal**: pinned gate worktree with mirrored evidence; repro and preflight without PowerShell.
**Independent Test**: test_run_gates_worktree.py parity class, resume_test.cmake repro/preflight cases.

- [X] T013 [US4] Implement worktree mode in cmake/gate.cmake (rev-parse --verify, worktree add --detach, common-dir check, tracked-changes refusal, checkout --detach, resume re-pin at the run's commit, copy-back of a run only in the invoking checkout, mirror after every step, Record hint)
- [X] T014 [US4] Implement the repro action (GATE_REPRO_PRESET/DIR/TARGETS overrides) and the preflight action (CMake >= 3.25, git, probe project with LANGUAGES CXX, C++20, MidiGenesisQt.cmake; GATE_OUT report) in cmake/gate.cmake

## Phase 7: Polish & Cross-Cutting

- [X] T015 Portability check of the new files: no powershell, cmd, windows.h, COM or .NET in cmake/gate.cmake, tests/r6/gate_workflow/*, the gate presets (grep, recorded in evidence)
- [X] T016 Write .autonomy/evidence/MG-841/shadow-gate.md: exact old and new commands on one commit in a gate worktree, the comparison command (compare_manifests.cmake), the evidence plan, and the prepared run-gates.ps1 wrapper and check-repro.ps1/preflight.ps1 removal for the lead's switch
- [ ] T017 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.run_gates_worktree|governance\.r6_gate_workflow_manifest_equal|governance\.r6_gate_workflow_resume)"` gives Total Tests: 3; save to .autonomy/evidence/MG-841/count-check.log
- [ ] T018 Run the named tests (below-normal priority, -j 8) and save .autonomy/evidence/MG-841/named-tests.log
- [ ] T019 Core-release build and tests: skipped (B6, gate covers); state in evidence README
- [ ] T020 Merge main, configure, build windows-msvc-release and run the full Release ctest (-j 8, below normal; rerun load timeouts alone) into .autonomy/evidence/MG-841/release-full.log
- [ ] T021 Write .autonomy/evidence/MG-841/README.md (command, exit code, log sha256, revision for each log); checklist count 0; P9 report

## Dependencies

- Phase 1 -> Phase 2 (red) -> US1 (T008-T010) -> US2 (T011) -> US3 (T012) -> US4 (T013-T014) -> Polish.
- T008, T011-T014 edit the same file (cmake/gate.cmake) and are sequential; T003-T005 are disjoint files ([P]).

## Parallel Example

T003, T004 and T005 can be written in parallel (three files).

## Implementation Strategy

MVP is US1+US2 (the workflow writing the same manifest); US3 and US4 complete parity with run-gates.ps1.
