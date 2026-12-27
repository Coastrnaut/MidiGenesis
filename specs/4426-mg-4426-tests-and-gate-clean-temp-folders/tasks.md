# Tasks: Tests and the gate clean up their temporary folders (MG-4426)

**Input**: specs/4426-mg-4426-tests-and-gate-clean-temp-folders/ (spec.md, plan.md, research.md, data-model.md,
contracts/run-folders.md, quickstart.md)

**Tests**: requested: one planted folder for each rule that keeps a folder (SC-003). Every planted folder is made by the
test in its own work folder; a protected name is put together at run time. A box is ticked only with the test run named beside it.

## Phase 1: Setup

- [ ] T001 Planted program tests/core_standalone/temp_root_probe.cpp in mg_core_tests: `leave` (files, a read-only file, a folder; returns the given code), `exit` (same, ends with the normal exit call from inside the folder), `die` (same, ends at once without clean-up), `hold <file>` (waits until <file> exists), `parent <file>` (starts `hold <file>` as a child and dies)

## Phase 2: Foundational

- [ ] T002 tests/support/mg_temp_root.h: name `mgt-<6 hex of runner and program>-<process, base 36>[-<n>]`, note `mg-run`, hold and exclusive ask for Windows and for Linux/macOS

## Phase 3: User Story 1 - A test leaves nothing behind (Priority: P1)

**Goal**: the temporary folder looks as before after each run.

**Independent Test**: tests/governance/temp_root_test.cmake, part 1.

- [ ] T003 [US1] Cases in tests/governance/temp_root_test.cmake: `leave` with code 0 and 1, `exit`, read-only file, `MG_KEEP_TEMP=1` (folder there, path printed), missing temporary folder (program still runs), `--list` makes no folder
- [ ] T004 [US1] tests/support/mg_test_runner_main.cpp: make the run folder before the program starts, remove it at the end of the process (FR-001, FR-002, FR-006, FR-007, FR-008)

## Phase 4: User Story 2 - A killed test is cleaned up by its next run (Priority: P1)

**Goal**: exactly the own left-overs go.

**Independent Test**: tests/governance/temp_root_test.cmake, part 2.

- [ ] T005 [US2] Cases: after `die` the next run removes the folder; a run that still holds keeps its folder; a dead parent with a running child keeps it, and the run after the child's end removes it; the left-over of another program, a folder without a note, a folder whose note names another program, and a plain folder with a similar name stay; eight runs started at the same moment all succeed; the run folder lies in the folder the caller set
- [ ] T006 [US2] tests/support/mg_temp_root.h: sweep (FR-003, FR-004, FR-005)
- [ ] T007 [US2] tests/support/mg_test_main.h: `QtTestIsolation` removes the Qt user data folders of swept runs by their exact names; planted program tests/qt/temp_root_qt_probe.cpp, case in tests/governance/temp_root_test.cmake (FR-009)

## Phase 5: User Story 3 - The gate leaves nothing behind (Priority: P2)

**Goal**: one folder per gate, gone after a pass.

**Independent Test**: tests/r6/gate_workflow/temp_test.cmake with planted gates in a made-up repository.

- [x] T008 [US3] Cases in tests/r6/gate_workflow/temp_test.cmake: passing gate (its step sees the run folder, afterwards gone); failing gate (kept); earlier gate folder free and 2 hours old (gone); free and new (stays); 2 hours old and held (stays); without a note (stays); 25 hours old `mg` entry (gone), the same with a `.git` or a protected name (stays); `MG_GATE_PRUNE_TEMP=0` and `MG_KEEP_TEMP=1` — 30 checks passed 2026-12-23
- [x] T009 [US3] cmake/gate.cmake: make, hold, use and remove the run folder; remove those of earlier gates; the two exceptions of the 24 hour rule (FR-010 to FR-014) — the run of T008
- [x] T010 [US3] The other tests of the gate still pass with the changed script (tests/r6/gate_workflow/, tests/governance/gate_*_test.cmake) — 2026-12-23: known_flaky, manifest_equal, quiet, resume, unknown_option, redact_home, build_manifest, pinned_script, preset_family_manifest, family_parity, waiver and tier_gate passed

## Phase 6: User Story 4 - The comparison tests stop leaving one folder per run (Priority: P2)

**Goal**: the old side's folder goes in every case.

**Independent Test**: governance.temp_leak_extended runs or judges the four tests in a temporary folder of their own and
fails when one leaves something there.

- [ ] T011 [P] [US4] tests/cmake/MidiGenesisParamTests.cmake, tests/evidence/entries/CMakeLists.txt, tests/governance/CMakeLists.txt: the four tests become subjects of the existing leak check governance.temp_leak_extended (needs a build)
- [x] T012 [P] [US4] tests/r6/e04/test_e04_entry.py, tests/r6/e50/test_e50_entry.py, tests/r6/e56/test_e56_entry.py, tests/r6/e58/test_e58_entry.py: remove it (FR-015). Run with stand-ins 2026-12-23: before, all four leave `r7_e??_old_*`; after, none does and the new side is still there for the caller

## Phase 7: Polish

- [ ] T013 Register the tests in tests/governance/CMakeLists.txt and the runner's program list, tests/gate_scope.cmake and tests/governance/dispositions.json where the neighbours are; tests/test-audit.tsv is regenerated from a configured tree (integration builder)
- [x] T014 [P] docs/guides/build.md, "Tests under load": run folders, what goes when, how to keep one (FR-016) — docs/guides/build.md, "Tests under load"
- [ ] T015 Plants: each keeping rule taken out of a copy in turn; the test must fail in exactly the case of that rule; list in converge.md
- [ ] T016 Full product suite once with the new runners, because every test program changes its temporary folder (integration builder)

## Dependencies

T001 and T002 before T003 to T007. T004 before T006. T008 before T009. T015 after T009. T011 to T014 can go beside.

## Implementation strategy

Stories 1 and 2 together stop most of the folders. Story 3 covers what is no test program.

## Phase 8: Convergence

- [ ] T017 Put governance.r6_gate_temp in the product gate (drop its `full` label) or name CI as its proof in the spec, per FR-010, FR-011, FR-012, FR-013, FR-014, SC-004 (partial)
