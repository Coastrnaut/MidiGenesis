# Tasks: A registered summary never holds results of a development run

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/run-all-registered-resume.md, quickstart.md
**Tests**: first, with made-up run folders only. Boxes are ticked from a build or test log, its name and sha beside them.
**Logs named at the boxes** (2026-12-30, Windows, in `closeout/`, with the start of their sha256):

- red log: `mg5367-red-2529213a77.log` (49e5999300ee): `evidence.run_all_resume_registered` fails with RRR-001 to RRR-004 only;
- green log: `mg5366-5367-green-6a4e768168.log` (0e7dae99cc3f): all three resume tests pass at 6a4e768168, the tip that holds MG-5366 to MG-5369;
- unchanged log: `chain-unchanged-green-6a4e768168.log` (0f32df404708): the five unchanged tests pass at 6a4e768168.

T007 stays open: the green log proves the message (RRR-003, RRR-004), but no log proves the pointer in the other contract.

## Phase 1: Setup

- [x] T001 (Red log, green log) Add mode `registered` to tests/evidence/run_all_resume/run_all_resume.cpp and the test `evidence.run_all_resume_registered` to tests/r6/experiments.cmake

## Phase 2: Foundational

- [x] T002 (Green log: both modes pass) In tests/evidence/run_all_resume/run_all_resume.cpp, share the finished registered and development runs, the cut folders and the two comparisons (refused, goes on) between the modes `kind` and `registered`; the checks of `kind` stay as they are

## Phase 3: User Story 1 - Development results don't become evidence (P1)

**Independent test**: RRR-001, RRR-002

- [x] T003 [US1] (Red log, green log) Tests in tests/evidence/run_all_resume/run_all_resume.cpp: development folder stopped, older (no kind in the journal), older without a summary, finished: each `--bin-root` resume exits 7 with `evidence.refused.resume_mode` and names the file (RRR-001); every file unchanged, none added or removed, a planted `.tmp` file included (RRR-002)
- [x] T004 [US1] (Green log, RRR-001, RRR-002) In tools/evidence/runall.cpp, `folderKind` collects the first mark of each kind (data-model.md) and `refuseOtherKind` decides for both resumes; called for a `--bin-root` resume after the shared preflight and before plan.json's choice is read (FR-001, FR-002, FR-003, FR-005)

## Phase 4: User Story 3 - The right resume works as before (P1)

**Independent test**: RRR-020 to RRR-022

- [x] T005 [US3] (Red log: they pass there too; green log) Tests: stopped registered run, new and older (RRR-020); older with only a log in the unfinished entry (RRR-021); with a self-check result that says `dev` (RRR-022): the first entry's files unchanged, outcome complete, the summary says registered (FR-006)

## Phase 5: User Story 2 - A folder that is mixed already is named as such (P2)

**Independent test**: RRR-003, RRR-004

- [x] T006 [US2] (Red log, green log) Tests: a development folder whose second entry is registered, resumed with `--bin-root` and with `--dev-bin`: refused, one file of each kind named, unchanged (RRR-003, RRR-004)
- [x] T007 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: runall.cpp:385-405; contracts/run-all-resume-kind.md:17-18) In tools/evidence/runall.cpp, the message for a mixed folder, the same for both resumes (FR-004); specs/5366-mg-5366-resume-keeps-run-folders/contracts/run-all-resume-kind.md points to it

## Phase 6: Polish

- [x] T008 (Red log, green log) Red run on the tests' commit and green run on the tip: quickstart.md steps 1 and 2, logs named here. The gate doesn't run this test, so a green gate is no proof
- [x] T009 (Unchanged log; the first two tests in the green log) The resume tests that must not change pass: quickstart.md step 3 (SC-003): `evidence.run_all_resume_rerun_all`, `evidence.run_all_resume_kind`, `evidence.r7_run_all`, `evidence.run_all_named_sealed_refused`, `evidence.run_all_left_out_recorded`, `evidence.run_preflight_selftest`. A run stopped at every point is MG-5368
- [x] T010 (a text; owner's yes: C:/GIT/MidiGenesis-tmp/closeout/owner-answers-gate-17.txt, sha256 30893fbd46, typed 2026-12-30 ~21:15 EST, "approved as recommended", covering W19-W34 of C:/GIT/MidiGenesis-tmp/closeout/words-gate-28.md, sha256 b17646f7d9, rows W21 and W22 at :52-53; compared word for word with tools/evidence/runall.cpp:396-400 and contracts/run-all-registered-resume.md:11-14 at ede17c2281: equal) The owner approves the two messages of contracts/run-all-registered-resume.md
- [x] T011 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: one row in each table) Rows for `evidence.run_all_resume_registered` in tests/test-audit.tsv and tests/governance/gate_core_step/core-step-dropped-tests.tsv, in a last commit of their own

## Dependencies

T001, T002 → T003, T005, T006 (tests) → T004, T007 (code) → T008, T009 → T011. T010 stands alone. MG-5366 comes first.
All tests lie in one file, so nothing runs in parallel. Smallest useful part: phases 1 to 4.
