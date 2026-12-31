# Tasks: A self-check with other programs keeps a registered run's self-check record

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/selfcheck-keeps-record.md, quickstart.md
**Tests**: first, with made-up run folders only. Boxes are ticked from a build or test log, its name and sha beside them.
**Logs named at the boxes** (2026-12-30, Windows, in `closeout/`, with the start of their sha256):

- red log: `mg5369-red-581bcd69cf.log` (c1f35bc9d5e4): `evidence.selfcheck_keeps_record` fails with SKR-002, SKR-003 and SKR-004 only;
- green log: `mg5369-green-6a4e768168.log` (2b009ac6326c): it passes at 6a4e768168 in 1.00 s;
- unchanged logs: `chain-unchanged-green-6a4e768168.log` (0f32df404708) with `evidence.r7_selfcheck` and `evidence.r7_run_all`, and
  `mg5366-5367-green-6a4e768168.log` (0e7dae99cc3f) with `evidence.run_all_resume_registered`: all pass at 6a4e768168.

## Phase 1: Setup

- [x] T001 (Red log, green log) Add tests/evidence/selfcheck_keeps/selfcheck_keeps.cpp as a program of `mg_core_tests` and the test `evidence.selfcheck_keeps_record` to tests/r6/experiments.cmake

## Phase 2: Foundational

- [x] T002 (Red log, green log) In tests/evidence/selfcheck_keeps/selfcheck_keeps.cpp, the made-up root, a run folder with a given record and observation, and one self-check of it with the files before and after (SKR-000)

## Phase 3: User Story 1 - The registered record stays (P1)

**Independent test**: SKR-001 to SKR-004

- [x] T003 [US1] (Red log, green log) Tests SKR-001 to SKR-004 of the contract in the same file
- [x] T004 [US1] (Green log, SKR-001, SKR-002, SKR-004) In tools/evidence/selfcheck.cpp and selfcheck.h, decide by data-model.md before the checks and write neither file when the record is kept (FR-001, FR-002, FR-003)
- [x] T005 [US1] (Green log, SKR-003, SKR-004) In tools/evidence/registry_commands.cpp, the two notes of the contract on the error output (FR-004)

## Phase 4: User Story 2 - Every other self-check saves its result as before (P1)

**Independent test**: SKR-005 to SKR-007

- [x] T006 [US2] (Red log: they pass there too; green log) Tests SKR-005 to SKR-007 of the contract in tests/evidence/selfcheck_keeps/selfcheck_keeps.cpp (FR-005)

## Phase 5: Polish

- [x] T007 (Green log: label `tier_gate` without `full`, 1.00 s) Add `evidence.selfcheck_keeps_record` to `MG_GATE_JOINED_TESTS` in tests/gate_scope.cmake; it leaves the list when it takes over 10 s
- [x] T008 (Red log, green log) Red run on the tests' commit and green run on the tip: quickstart.md steps 1 and 2, logs named here; each shows the test's name
- [x] T009 (Unchanged logs) The tests that must not change pass: quickstart.md step 3 (FR-006, SC-003), log named here
- [x] T010 (a text; owner's yes: C:/GIT/MidiGenesis-tmp/closeout/owner-answers-gate-17.txt, sha256 30893fbd46, typed 2026-12-30 ~21:15 EST, "approved as recommended", covering W19-W34 of C:/GIT/MidiGenesis-tmp/closeout/words-gate-28.md, sha256 b17646f7d9, rows W23 and W24 at :54-55; compared word for word with tools/evidence/registry_commands.cpp:143-145 and contracts/selfcheck-keeps-record.md:7-10 at ede17c2281: equal) The owner approves the two notes of contracts/selfcheck-keeps-record.md
- [x] T011 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: the row stands there; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 3355 Passed) A row for the test in tests/test-audit.tsv and tests/governance/gate_core_step/core-step-dropped-tests.tsv, in a last commit of their own

## Dependencies

T001 → T002 → T003, T006, T007 (tests) → T004, T005 (code) → T008, T009 → T011. T010 stands alone. Nothing runs in parallel.
Smallest useful part: phases 1 to 3.
