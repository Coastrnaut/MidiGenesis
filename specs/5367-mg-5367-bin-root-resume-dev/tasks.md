# Tasks: A registered summary never holds results of a development run

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/run-all-registered-resume.md, quickstart.md
**Tests**: first, with made-up run folders only. Boxes are ticked from a build or test log, its name and sha beside them.

## Phase 1: Setup

- [ ] T001 Add mode `registered` to tests/evidence/run_all_resume/run_all_resume.cpp and the test `evidence.run_all_resume_registered` to tests/r6/experiments.cmake

## Phase 2: Foundational

- [ ] T002 In tests/evidence/run_all_resume/run_all_resume.cpp, share the finished registered and development runs, the cut folders and the two comparisons (refused, goes on) between the modes `kind` and `registered`; the checks of `kind` stay as they are

## Phase 3: User Story 1 - Development results don't become evidence (P1)

**Independent test**: RRR-001, RRR-002

- [ ] T003 [US1] Tests in tests/evidence/run_all_resume/run_all_resume.cpp: development folder stopped, older (no kind in the journal), older without a summary, finished: each `--bin-root` resume exits 7 with `evidence.refused.resume_mode` and names the file (RRR-001); every file unchanged, none added or removed, a planted `.tmp` file included (RRR-002)
- [ ] T004 [US1] In tools/evidence/runall.cpp, `folderKind` collects the first mark of each kind (data-model.md) and `refuseOtherKind` decides for both resumes; called for a `--bin-root` resume after the shared preflight and before plan.json's choice is read (FR-001, FR-002, FR-003, FR-005)

## Phase 4: User Story 3 - The right resume works as before (P1)

**Independent test**: RRR-020 to RRR-022

- [ ] T005 [US3] Tests: stopped registered run, new and older (RRR-020); older with only a log in the unfinished entry (RRR-021); with a self-check result that says `dev` (RRR-022): the first entry's files unchanged, outcome complete, the summary says registered (FR-006)

## Phase 5: User Story 2 - A folder that is mixed already is named as such (P2)

**Independent test**: RRR-003, RRR-004

- [ ] T006 [US2] Tests: a development folder whose second entry is registered, resumed with `--bin-root` and with `--dev-bin`: refused, one file of each kind named, unchanged (RRR-003, RRR-004)
- [ ] T007 [US2] In tools/evidence/runall.cpp, the message for a mixed folder, the same for both resumes (FR-004); specs/5366-mg-5366-resume-keeps-run-folders/contracts/run-all-resume-kind.md points to it

## Phase 6: Polish

- [ ] T008 Red run on the tests' commit and green run on the tip: quickstart.md steps 1 and 2, logs named here. The gate doesn't run this test, so a green gate is no proof
- [ ] T009 The resume tests that must not change pass: quickstart.md step 3 (SC-003): `evidence.run_all_resume_rerun_all`, `evidence.run_all_resume_kind`, `evidence.r7_run_all`, `evidence.run_all_named_sealed_refused`, `evidence.run_all_left_out_recorded`, `evidence.run_preflight_selftest`. A run stopped at every point is MG-5368
- [ ] T010 The owner approves the two messages of contracts/run-all-registered-resume.md
- [ ] T011 Rows for `evidence.run_all_resume_registered` in tests/test-audit.tsv and tests/governance/gate_core_step/core-step-dropped-tests.tsv, in a last commit of their own

## Dependencies

T001, T002 → T003, T005, T006 (tests) → T004, T007 (code) → T008, T009 → T011. T010 stands alone. MG-5366 comes first.
All tests lie in one file, so nothing runs in parallel. Smallest useful part: phases 1 to 4.
