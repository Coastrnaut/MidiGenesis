# Tasks: Songs of earlier runs stay, and the song index says where each came from

**Input**: design documents in this folder. **Tests**: the feature is a set of tests; written, not run in this build phase.

## Phase 1: Setup

None: the tests and their registrations exist.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - A new run leaves earlier songs alone (P1)

**Goal**: every file of the first run is the same after the second. **Independent test**: the second-run parts of the three tests.

- [X] T001 [P] [US1] Compare all files of the first run before and after the second in `tests/qt/test_real_validation_connect.cpp` (FR-001)
- [X] T002 [P] [US1] Run the planted analysis again at the same time in `tests/r6/r7/run_harness.cpp` and compare the first run's files (FR-002)
- [X] T003 [P] [US1] Compare the first run's files in `tests/r6/runner/runner_harness.cpp` (FR-002)

## Phase 4: User Story 2 - Two songs with one name are both kept (P1)

**Goal**: two files, two rows, two checksums. **Independent test**: the planted analysis.

- [X] T004 [US2] Give the second song other bytes in `tests/r6/r7/run_routes_analysis.py` (FR-003)
- [X] T005 [US2] Check both files, names and rows in `tests/r6/r7/run_harness.cpp` (FR-003)

## Phase 5: User Story 3 - The index says where a song came from (P2)

**Goal**: four right columns in each row. **Independent test**: the index parts of two tests.

- [X] T006 [US3] Read arm, unit, seed and model by column name in `tests/qt/test_real_validation_connect.cpp` (FR-004)
- [X] T007 [US3] Read them for a song with a model and one without in `tests/r6/r7/run_harness.cpp` (FR-004)

## Phase 6: Polish

- [X] T008 Compile `r6_runner_harness`, `r7_run_harness` (linking `mg_core_tests` is left to the full build) and the program of `test_real_validation_connect`; no writer changed (FR-005)
- [x] T009 (gate 32, run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: test_real_validation_connect no. 1554, backlog.mg_3154.ac01_second_run_keeps_songs no. 3335 (the runner case), backlog.mg_3154.ac01_runner_keeps_first_songs no. 4784 (the kept-songs checks of the other harness) Passed; the whole evidence.r7_run_entry runs only in CI; independent reader: yes, with this note, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1, kept as reads-g34d-block1.md, sha256 e95547ca30, read at cd0451833d) Run the three tests (left to the final test run)

## Dependencies

T004 before T005; T002, T005 and T007 change one file and follow each other; T008 after all code; T009 last.

## Parallel example

T001, T002 and T003 change different files.

## Implementation strategy

Story 1, then story 2, then story 3.

## Phase 7: Convergence

- [x] T010 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: backlog.mg_3154.ac01_second_run_keeps_songs no. 3332 Passed) Register a test that runs the `runner` case of r6_runner_harness (tests/r6/runner/runner_harness.cpp:237, MG-3154 check at :312) per FR-002 (missing)
- [x] T011 (the same log, backlog.mg_3154.ac01_runner_keeps_first_songs no. 4781 Passed, a gate test of its own) Bring the kept-songs checks of evidence.r7_run_entry (run_harness.cpp:452) into the gate, or a gate-scoped test of their own, per FR-002, FR-003 and SC-002 (partial)
- [x] T012 (the same log and test, no. 4781; the index rows with and without a model are checked as RE-025, tests/r6/r7/run_harness.cpp:461-467) Check the runner's arm, unit, seed and model columns in a gate test, for a song with and without a model, per FR-004 and SC-003 (partial)

## Gate 4c review (2026-12-25)

- T009 open: test_real_validation_connect passed in gate 4c, but the r6_runner_harness and r7_run_harness tests (evidence.r7_run_entry) are not in the gate's product run.
- T010-T012 open: no registered runner case, the kept-songs checks are outside the gate, and the column check is not a gate test.
