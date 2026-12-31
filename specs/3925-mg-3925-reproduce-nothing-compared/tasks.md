# Tasks: A reproduction that compared nothing is never "reproduced" (MG-3925)

**Input**: spec.md, plan.md, data-model.md, contracts/reproduce-outcome.md, quickstart.md

## Phase 1: User Story 1 - Nothing compared is reported as nothing compared (P1)

**Independent test**: `evidence.run_all_reproduce_nothing_compared` (planted root, E82 sealed, E83 depending on it).

- [ ] T001 [US1] Set outcome `nothing_compared` and `outcome_reason` ("0 entries were compared (N skipped); nothing was reproduced") when 0 entries were compared and no difference was found, in tools/evidence/reproduce.cpp
- [ ] T002 [US1] With `--track`, force the validation exit (5) for `nothing_compared` after the track verdict, in tools/evidence/reproduce.cpp
- [ ] T003 [P] [US1] Add `nothing_compared` to the outcome enum and the optional `outcome_reason` string to evidence-reproduce.schema.json in tools/evidence/record-schemas.json
- [ ] T004 [P] [US1] Add mode `nothing` (RSK-060..063: exit not 0, outcome, compared.entries "0", reason, report file; RSK-064/065: the same with --track A and the pinned rules, exit not 0) to tests/evidence/run_all_skips/run_all_skips.cpp and register `evidence.run_all_reproduce_nothing_compared` in tests/r6/experiments.cmake

- [ ] T008 [US1] `release check` reports `nothing_compared` as a defect of every release and `release assemble` keeps its reason, in tools/evidence/release.cpp; RSK-053..056 in tests/evidence/run_all_skips/run_all_skips.cpp (written 2026-12-23, not run)

## Phase 2: Polish

- [ ] T005 Build mg_evidence, mg_core_tests, midigenesis and midigenesis_studio_core through the build token (-j 5) in build/windows-msvc-ninja/Release
- [ ] T006 Run the targeted tests `^evidence\.(run_all_|r7_reproduce)` through the test token; all pass, RSK-046/047 (one entry reproduced) included
- [x] T007 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md, sha256 96d7854de8, read at cd0451833d: converge.md of 2026-12-24 is there) Run /speckit-converge against spec.md and record the result in this file

## Dependencies

T001-T004 are in the WIP commit; T005 needs T001-T004; T006 needs T005; T007 needs T006. Code tasks are ticked only after T006 passes.

## Phase 3: Convergence

- [ ] T009 Run evidence.run_all_reproduce_nothing_compared and evidence.run_all_skipped_counts_reported and evidence.r7_reproduce (all labelled full, so left out of the fast gate) in a recorded gate step, or move them out of the full list in tests/gate_scope.cmake, so every FR and SC of this id has a passed gate test per FR-001..FR-006, SC-001..SC-003 (partial)
