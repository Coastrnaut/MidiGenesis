# Tasks: A run of all entries can be stopped at every point and resumed

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/run-all-stops.md, quickstart.md
**Tests**: they are the feature. Boxes are ticked from a build or test log, its name and sha beside them.
**Logs named at the boxes** (2026-12-30, Windows, in `closeout/`, with the start of their sha256):

- green log: `mg5368-fixed-c9c1f8bbb3.log` (1cf54c5fea72): all three tests pass at c9c1f8bbb3, in 4.52, 4.40 and 3.82 s;
- first log: `mg5368-green-6a4e768168.log` (03d6fb155cf9): two of them fail at 6a4e768168 by a fault of the test: the changed-file and wrong-checksum cases reused a finished run. c9c1f8bbb3 mends it;
- other resume tests: `mg5366-5367-green-6a4e768168.log` (0e7dae99cc3f) and `chain-unchanged-green-6a4e768168.log` (0f32df404708); since then only this test program has changed.

T001 and T002 stay open: they are proven by reading the text or the code, not by a log.

## Phase 1: Setup

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: tests/r6/experiments.cmake:71-83; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 3352-3354 Passed) Add tests/evidence/run_all_stops/run_all_stops.cpp as a program of `mg_core_tests` and the three CTest entries of the contract to tests/r6/experiments.cmake; correct the comment there that still names the retired tests

## Phase 2: Foundational

- [x] T002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: run_all_stops.cpp:3-7, 44-63; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 3352-3354 Passed) In tests/evidence/run_all_stops/run_all_stops.cpp, the stand-in entry (mode `entry`): the files of data-model.md, one line in the list of starts, and the waiting form that stops half-way and ends by itself after 60 s (research R3, R5; FR-009)
- [x] T003 (Green log) In the same file, the made-up root of two entries, the uninterrupted run, the list of points and its check (RSP-000, RSP-001; FR-001, FR-002)
- [x] T004 (Green log) In the same file, the stop at a point, the state of a stopped run, a temporary folder inside the root for the started programs, and the comparison after its resume, with the refusal before the plan is written (RSP-002 to RSP-008; FR-003 to FR-005, FR-007)

## Phase 3: User Story 1 - A run stopped between two records goes on where it stopped (P1)

**Independent test**: `evidence.run_all_stopped_between_records`

- [x] T005 [US1] (Green log, 83 checks) Mode `between` in tests/evidence/run_all_stops/run_all_stops.cpp: every point before a record, and the case with a changed file of a finished entry (RSP-009; FR-008)

## Phase 4: User Story 2 - A record that was cut off is not believed (P1)

**Independent test**: `evidence.run_all_stopped_in_record`

- [x] T006 [US2] (Green log, 107 checks) Mode `record` in the same file: the same points with the first half of the next record added (RSP-010), and one with a wrong checksum (RSP-014); FR-006

## Phase 5: User Story 3 - A file or an entry that was cut off leaves nothing behind (P2)

**Independent test**: `evidence.run_all_stopped_in_file`

- [x] T007 [US3] (Green log, 88 checks) Mode `file` in the same file: every other point (RSP-011, RSP-012), E82 stopped while it works (RSP-013), and a resume stopped while it repairs the journal; FR-007

## Phase 6: Polish

- [x] T008 (Green log: all three tests have the label `tier_gate`, none has `full`; ruling 568) Add the three names to `MG_GATE_JOINED_TESTS` in tests/gate_scope.cmake (FR-010)
- [x] T009 (Green log; other resume tests) Green run and times: quickstart.md steps 2 to 4, log named here; it shows all three names; a test over its limit in FR-010 leaves the list of T008
- [x] T010 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: the rows stand in both tables) Rows for the three tests in tests/test-audit.tsv and tests/governance/gate_core_step/core-step-dropped-tests.tsv, in a last commit of their own

## Dependencies

T001 → T002 → T003 → T004 → T005, T006, T007 → T008 → T009 → T010. All in one file, so nothing runs in parallel.
Smallest useful part: phases 1 to 3.
