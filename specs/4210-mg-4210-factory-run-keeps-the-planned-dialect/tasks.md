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
- [ ] T016 The product guards pass on the branch or on the batch that takes it

## Dependencies

- T002 before all others. T003 and T004 before T005 and T006; T007 and T008 before T009; T010 before T011 and T012.
- Stories 1, 2 and 3 change the same two source files, so they are done one after the other. T014 can be done at any time.

## Implementation Strategy

Story 1 alone already ends the lost dialect. Stories 2 and 3 are small and come in the same delivery, because a planned dialect that can be
swapped silently would weaken the approval.

## Where this stands (2026-12-23, 01:40 EST)

The joint tip 45f754ec7a (MG-4210, 4200, 4250, 4208, 4253, 4228) was built and tested: 7 of 128 tests failed. round2/factory-2 holds it with
the five test fixes and the fix for empty keys in attempt records; that state is not compiled yet.

Next, once the lead allows builds again:

1. Merge the last commit of batch Q. One conflict is known, in tests/r6/end_user_paths/honesty-reasons.json: keep the entries of both sides.
2. Configure, build, and run the same tests. The tip stays out until they are green.
3. The planted fault that puts the one changing read of the plan's dialect back. Until it has run, the old `factory.mixed` failures are only known
   to pass now, not to have come from that line.
4. The other planted faults, the list of changing reads, the ticks and the converge tables.

## Converge

Read against commit 2686d67ed9. File names: run = tests/core_standalone/factory_run_check.cpp, route = tests/cli/factory/test_factory_cli_route.cpp, factory_run.cpp = src/ai/factory/factory_run.cpp, factory_join.cpp = src/ai/factory/factory_join.cpp, factory_batch_cli.cpp = src/cli/factory_batch_cli.cpp, guide = docs/cli/README.md.

| Item | Met by | Gap |
|---|---|---|
| FR-001 | factory_run.cpp:377, factory_batch_cli.cpp:535; test run:1939, route:873 | none |
| FR-002 | factory_run.cpp:269; test run:1963, run:1974, run:1965, route:887 | none |
| FR-003 | factory_run.cpp:328; test run:1957 (plan, run and rerun, every file compared), route:882 (with and without `--detach`) | none |
| FR-004 | test run:1980, run:1989, run:1994, run:2010 | none |
| FR-005 | factory_run.cpp:331; test run:1984 | none |
| FR-006 | factory_join.cpp:533; test run:1663, run:1989 | none |
| FR-007 | only the plan, the refusal and the reading of replies changed; the request, approval and guard tests of core.factory_run are unchanged and pass | read and by unchanged tests; no test of its own |
| FR-008 | test run:1918 | none |
| FR-009 | guide:2964 | none |
| SC-001 | as FR-002: the joined text is the same as in the run with the dialect | none |
| SC-002 | as FR-003: 0 sends and every file as before | none |
| SC-003 | as FR-006 | none |
| SC-004 | as FR-004: run.json byte for byte | none |
| SC-005 | the planted fault under T013 | none |
| US1 scenarios 1 to 3 | as FR-002 | none |
| Edge: planned again without a dialect | test run:1945 | none |
| US2 scenarios 1, 2 | as FR-003; run:1974 | none |
| US3 scenarios 1 to 3 | as FR-004 and FR-006 | none |

Results (logs and patches are kept outside the repository, in MidiGenesis-tmp/mg4119-logs and MidiGenesis-tmp/spec-handover):

- 2026-12-23, commit 751711186f: 160 of 163 tests passed in the first run, among them all that this feature names
  (joint-tip-751711186f-ctest.log). The three others were not about this feature: two needed a helper program that was not built and passed
  after it was (joint-tip-751711186f-ledger-rerun.log); docs.jargon_check was corrected in e8b0e48820.
- 2026-12-23, commit cb73a28c24 (adds two test cases of MG-4210 and MG-4250): all 49 factory and docs.jargon tests pass (try-cb73a28c24-ctest.log).
- Planted fault of T013, the note without the reason: core.factory_run fails (planted-five-together.log, lines 66-69 and 113).
- A second planted fault, the read that adds an empty dialect to an older plan: 14 of 14 factory tests fail with `factory.mixed`
  (planted-4210-dialect-key.log). So that line was the cause of those failures in the red run of 2026-12-22 on 1b3d314490
  (joint-try-1b3d314490-ctest.log); cli.factory_from_cell and governance.r6_test_honesty, red there too, are not part of this proof.
- The section "Where this stands" above is older; its points 1 to 4 are done.
- Open: the product guards.
