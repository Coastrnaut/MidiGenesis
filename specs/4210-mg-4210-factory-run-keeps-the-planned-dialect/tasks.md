# Tasks: A planned run reads its songs in the dialect it was planned with (MG-4210)

**Input**: Design documents from `specs/4210-mg-4210-factory-run-keeps-the-planned-dialect/`

**Tests**: written before the code; one planted fault (today's silent hold). A task is ticked only when a test result shows it.

## Phase 1: Setup

- [X] T001 The ledger row MG-4210 is on main and names this folder (the lead registers it)

## Phase 2: Foundational

- [X] T002 Add the planned dialect to the options of a run and to planning in include/midigenesis/ai/factory.h; empty means "not given"

## Phase 3: User Story 1 - The run uses the dialect of the plan (P1)

**Goal**: a dialect given once at planning is used by every later command.

**Independent test**: plan with funk, run without; a song cut inside a line is joined.

- [X] T003 [US1] Test in tests/core_standalone/factory_run_check.cpp: a plan with funk holds `"dialect": "funk"`; the run without a dialect joins
  the cut song byte for byte like a run with funk given; envelope.json names funk; a rerun does the same (FR-001, FR-002, SC-001)
- [X] T004 [US1] Test in tests/cli/factory/test_factory_cli_route.cpp: `factory plan --dialect funk` prints `dialect funk`; `factory run` without the
  option delivers the song that is cut inside a line (FR-001, FR-002)
- [X] T005 [US1] Write the dialect of a new folder into the plan and take it from there in the runner in src/ai/factory/factory_run.cpp
- [X] T006 [US1] Pass `--dialect` to planning, also before a detached start, and print the line in src/cli/factory_batch_cli.cpp

## Phase 4: User Story 2 - Another dialect is refused (P1)

**Goal**: the approved dialect cannot be swapped.

**Independent test**: plan with funk, run with industrial, count sends and compare files.

- [X] T007 [US2] Test in tests/core_standalone/factory_run_check.cpp: another dialect at a run, a rerun and at planning gives
  `factory.dialect_changed`, no send and no changed file; the same dialect runs (FR-003, SC-002)
- [X] T008 [US2] Test in tests/cli/factory/test_factory_cli_route.cpp: `factory run --dialect industrial` ends with exit code 2 and the message of
  the contract, also with `--detach` (FR-003)
- [X] T009 [US2] Compare and refuse in src/ai/factory/factory_run.cpp

## Phase 5: User Story 3 - A held song says that the dialect is missing (P1)

**Goal**: the note names the reason.

**Independent test**: a cut inside a line without any dialect.

- [X] T010 [US3] Test in tests/core_standalone/factory_run_check.cpp: a plan without a dialect has no such field and keeps its hash with and without
  `--dialect` at the run; the held cut names the missing dialect, also with digits on both sides; `factory plan --dialect` on it is refused; the
  plan of a brief pool gets no such field (FR-004, FR-005, FR-006, FR-008, SC-003, SC-004)
- [X] T011 [US3] The words of the held cut in src/ai/factory/factory_join.cpp
- [X] T012 [US3] Refuse to extend an older plan in src/ai/factory/factory_run.cpp
- [X] T013 [US3] Planted fault: take the new words out of the note, build, core.factory_run fails (SC-005); put them back

## Phase 6: Polish

- [X] T014 The four rules in docs/cli/README.md (FR-009)
- [X] T015 core.factory_run, core.factory_interleave, core.factory_songs, core.factory_seam_damage and cli.factory_cli_route pass (FR-007)
- [x] T017 [US1] Test in tests/gui/test_factory_panel.cpp: a run planned with funk is started on the studio's page, and a song cut inside a line is joined; the same
  without a dialect is held (FR-002, FR-006)
- [x] T018 [US3] Tests in tests/core_standalone/factory_run_check.cpp: after a run with funk of a plan without a dialect, industrial is refused at a run and a
  rerun, a run without a word uses funk, the summary file counts for an older folder, a damaged file is refused (FR-010, SC-006)
- [x] T019 [US3] Keep and compare the dialect in src/ai/factory/factory_run.cpp; the file's name in include/midigenesis/ai/factory.h (FR-010)
- [x] T020 [US3] Planted faults, each alone: the kept dialect isn't compared; the plan's dialect isn't read; the tests of T017 and T018 fail; put back
- [X] T016 The product guards pass on the branch or on the batch that takes it **Result**: product guards: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: 4,764 tests, 0 failed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Dependencies

- T002 before all others. T003 and T004 before T005 and T006; T007 and T008 before T009; T010 before T011 and T012.
- Stories 1, 2 and 3 change the same two source files, so they are done one after the other. T014 can be done at any time.

## Implementation Strategy

Story 1 alone already ends the lost dialect. Stories 2 and 3 are small and come in the same delivery, because a planned dialect that can be
swapped silently would weaken the approval.

## Converge

Read against commit ca46a299a6, built and run (see the results). File names: run = tests/core_standalone/factory_run_check.cpp, route = tests/cli/factory/test_factory_cli_route.cpp, factory_run.cpp = src/ai/factory/factory_run.cpp, factory_join.cpp = src/ai/factory/factory_join.cpp, factory_batch_cli.cpp = src/cli/factory_batch_cli.cpp, guide = docs/cli/README.md, panel = tests/gui/test_factory_panel.cpp.

| Item | Met by | Gap |
|---|---|---|
| FR-001 | factory_run.cpp:412, factory_batch_cli.cpp:538; test run:2047, route:876 | none |
| FR-002 | factory_run.cpp:288; test run:2071, run:2082, run:2073, route:890, panel:763 | none |
| FR-003 | factory_run.cpp:361; test run:2065 (plan, run and rerun, every file compared), route:885 (with and without `--detach`) | none |
| FR-004 | test run:2088, run:2097, run:2102, run:2151 | none |
| FR-005 | factory_run.cpp:364; test run:2092 | none |
| FR-006 | factory_join.cpp:545; test run:1663, run:2097, run:2096 | none |
| FR-007 | only the plan, the refusal and the reading of replies changed; the request, approval and guard tests of core.factory_run are unchanged and pass | read and by unchanged tests; no test of its own |
| FR-008 | test run:2026 | none |
| FR-009 | guide:2977 | none |
| FR-010 | factory_run.cpp:269, factory_run.cpp:296, factory_run.cpp:367, factory_run.cpp:830; test run:2112, run:2118, run:2122, run:2132 | none |
| SC-001 | as FR-002: the joined text is the same as in the run with the dialect | none |
| SC-002 | as FR-003: 0 sends and every file as before | none |
| SC-003 | as FR-006 | none |
| SC-004 | as FR-004: run.json byte for byte | none |
| SC-005 | the planted fault under T013 | none |
| SC-006 | as FR-010: 0 sends and every file as before | none |
| US1 scenarios 1 to 3 | as FR-002 | none |
| Edge: planned again without a dialect | test run:2053 | none |
| US2 scenarios 1, 2 | as FR-003; run:2082 | none |
| US3 scenarios 1 to 3 | as FR-004 and FR-006 | none |
| US3 scenario 4 | as FR-010 | none |

Results (logs and patches are kept outside the repository, in MidiGenesis-tmp/mg4119-logs and MidiGenesis-tmp/spec-handover):

- 2026-12-23, commit 751711186f: 160 of 163 tests passed in the first run, among them all that this feature names
  (joint-tip-751711186f-ctest.log). The three others were not about this feature: two needed a helper program that was not built and passed
  after it was (joint-tip-751711186f-ledger-rerun.log); docs.jargon_check was corrected in e8b0e48820.
- 2026-12-23, commit cb73a28c24 (adds two test cases of MG-4210 and MG-4250): all 49 factory and docs.jargon tests pass (try-cb73a28c24-ctest.log).
- Planted fault of T013, the note without the reason: core.factory_run fails (planted-five-together.log, lines 66-69 and 113).
- A second planted fault, the read that adds an empty dialect to an older plan: 14 of 14 factory tests fail with `factory.mixed`
  (planted-4210-dialect-key.log). So that line was the cause of those failures in the red run of 2026-12-22 on 1b3d314490
  (joint-try-1b3d314490-ctest.log); cli.factory_from_cell and governance.r6_test_honesty, red there too, are not part of this proof.
- Open: the product guards.
- 2026-12-23, T017 to T019: core.factory_run, core.factory_seam_damage, core.factory_watch, core.factory_filled_row, cli.factory_from_cell and cli.factory_cli_route pass on 011b215ad2
  (green-4210-one-dialect-011b215ad2.log). The line of test_factory_panel in that log doesn't count: its program was older than the code. With the
  current program the new studio test first failed on f589c95775 because of its own arm file (green-4210-studio-f589c95775.log, line 36) and passes on ca46a299a6
  (green-4210-studio-ca46a299a6.log).
- Planted faults of T020 on ca46a299a6, each switched on alone (3 of 3 tests pass with none, planted-MG_PLANT_FACTORY3-none.log): the kept dialect not compared:
  core.factory_run fails (planted-MG_PLANT_FACTORY3-two_dialects.log, lines 13-15); the plan's dialect not read: test_factory_panel and core.factory_run fail
  (planted-MG_PLANT_FACTORY3-plan_unread.log, lines 32, 150 and 151).
