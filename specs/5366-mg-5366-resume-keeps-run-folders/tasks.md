# Tasks: A development resume never changes a registered run's folder

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/run-all-resume-kind.md, quickstart.md
**Tests**: first, with made-up run folders only. Boxes are ticked from a build or test log, its name and sha beside them.
**Logs named at the boxes** (2026-12-30, Windows, in `closeout/`, with the start of their sha256):

- red log: `mg5366-red-1543328b83.log` (e1fd34e89e9a): `evidence.run_all_resume_kind` fails with RRK-001 to RRK-004 and RRK-010 only;
- red log S2: `mg5366-red-s2-b5e1e55478.log` (3134fdb16c06): it fails only for a result that can't be read beside a development mark (RRK-003, RRK-004);
- green log: `mg5366-5367-green-6a4e768168.log` (0e7dae99cc3f): all three resume tests pass at 6a4e768168, the tip that holds MG-5366 to MG-5369;
- unchanged log: `chain-unchanged-green-6a4e768168.log` (0f32df404708): the five unchanged tests pass at 6a4e768168.

## Phase 1: Setup

- [x] T001 (Red log, green log) Add mode `kind` to tests/evidence/run_all_resume/run_all_resume.cpp and the test `evidence.run_all_resume_kind` to tests/r6/experiments.cmake

## Phase 2: Foundational

- [x] T002 (Red log, green log) In tests/evidence/run_all_resume/run_all_resume.cpp, make one finished registered and one finished development run in a planted root of two entries, and cut copies of them to "stopped after the first entry": the journal ends after that entry's `done` record, the second entry's folder holds only its running state, the summary stays (RRK-000)

## Phase 3: User Story 1 - The records of a registered run survive a wrong resume (P1)

**Independent test**: RRK-001, RRK-002, RRK-010

- [x] T003 [US1] (Red log, green log) Tests in tests/evidence/run_all_resume/run_all_resume.cpp: stopped, stopped and older (no kind in the journal), older without a summary, finished, and mixed: each `--dev-bin` resume exits 7 with `evidence.refused.resume_mode` and names the file (RRK-001); every file has the same sha256, none added or removed, a planted `.tmp` file included (RRK-002)
- [x] T004 [US1] (Red log, green log) Test: the first journal record of a new run holds `mode` `registered` or `dev` (RRK-010)
- [x] T005 [US1] (Green log, RRK-010) In tools/evidence/journal.h and tools/evidence/journal.cpp, `Journal::mode` is written as field `mode` of the record `start plan` (FR-005, FR-008)
- [x] T006 [US1] (Green log, RRK-001, RRK-002) In tools/evidence/runall.cpp, `refuseOtherKind` reads the marks of data-model.md in its order and refuses; called for a `--dev-bin` resume before plan.json's choice is read (FR-001, FR-002, FR-004, FR-006)

## Phase 4: User Story 3 - A resume with the right programs works as before (P1)

**Independent test**: RRK-020..RRK-022, RRK-024

- [x] T007 [US3] (Red log: they pass there too; green log) Tests: the stopped registered run resumes with `--bin-root` (RRK-020), the stopped development run with `--dev-bin`, new (RRK-021) and older (RRK-022), and with a damaged result in the unfinished entry when the journal says `dev` (RRK-024): the first entry's files unchanged, outcome complete, the summary's mode right

## Phase 5: User Story 2 - A folder whose kind can't be told is kept (P2)

**Independent test**: RRK-003, RRK-004, RRK-023

- [x] T008 [US2] (Red log, red log S2, green log) Tests: older folder whose unfinished entry holds only a log, the same with a kind in a journal record whose checksum is wrong, one whose summary can't be read, and one whose unfinished entry holds a development mark and a result that can't be read: refused, named, unchanged (RRK-003, RRK-004); older folder with no entry's files and no summary: resumed (RRK-023)
- [x] T009 [US2] (Green log, RRK-003, RRK-004, RRK-023) In tools/evidence/runall.cpp, the unknown kind in `refuseOtherKind` (FR-003)

## Phase 6: Polish

- [x] T010 (Red log, red log S2, green log) Red run on the tests' commit and green run on the tip: quickstart.md steps 1 and 2, logs named here. The gate doesn't run this test, so a green gate is no proof
- [x] T011 (Unchanged log; the first test in the green log) The resume tests that must not change pass: quickstart.md step 3 (SC-004): `evidence.run_all_resume_rerun_all`, `evidence.r7_run_all`, `evidence.run_all_named_sealed_refused`, `evidence.run_all_left_out_recorded`, `evidence.run_preflight_selftest`. A run stopped at every point is MG-5368
- [x] T012 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: W19 and W20 approved 12-30, about 21:15) The owner approves the two messages of contracts/run-all-resume-kind.md
- [x] T013 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: rows in tests/test-audit.tsv and core-step-dropped-tests.tsv) Rows for `evidence.run_all_resume_kind` in tests/test-audit.tsv and tests/governance/gate_core_step/core-step-dropped-tests.tsv, in a last commit of their own

## Dependencies

T001, T002 → T003, T004, T007, T008 (tests) → T005, T006, T009 (code) → T010, T011 → T013. T012 stands alone.
All tests lie in one file, so nothing runs in parallel. Smallest useful part: phases 1 to 4.
