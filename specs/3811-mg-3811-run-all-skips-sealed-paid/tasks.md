# Tasks: A full evidence run skips sealed and paid entries and records them as not run (MG-3811)

**Input**: `specs/3811-mg-3811-run-all-skips-sealed-paid/` (plan, spec, research, data-model, contracts/reports.md)

**Tests**: named by the acceptance. Planted roots only (tests/r6/hb, entries E81 to E87).

## Phase 1: Setup

- [x] T001 Create tests/evidence/run_all_skips/run_all_skips.cpp with the planted root (seal and pay a planted entry, commit) and register its five modes in tests/r6/experiments.cmake

## Phase 2: Foundational

- [x] T002 In tools/evidence/status_guard.h and .cpp give the skipped ids of a full set with their reasons ("`holdout_sealed`, else `paid_run_of_record`, else `depends on skipped <id>[, <id>]`")
- [x] T003 Add tools/evidence/coverage.h and .cpp (the block of data-model.md, "`registered = ran + reused + skipped + not_completed`", and one line for people) and list it in tools/evidence/CMakeLists.txt

## Phase 3: User Story 1 - a full run works beside sealed and paid entries (P1)

**Goal**: FR-001, FR-002, FR-010. **Independent test**: `evidence.run_all_skips_sealed`, `evidence.run_all_skips_paid`.

- [x] T004 [US1] Write modes `sealed` and `paid` in tests/evidence/run_all_skips/run_all_skips.cpp: the entry never starts (no folder, no start line, no attempt record), its reason is recorded, the others run; a missing sealed list refuses
- [x] T005 [US1] In tools/evidence/runall.cpp pass the skip set to the plan, write the plan and status rows, and add the skip set to the plan stage's inputs when it is not empty

## Phase 4: User Story 2 - a named entry is still refused (P1)

**Goal**: FR-003. **Independent test**: `evidence.run_all_named_sealed_refused`.

- [x] T006 [US2] Write mode `named` in tests/evidence/run_all_skips/run_all_skips.cpp: the sealed entry, the paid entry and a dependent named by `--only`: exit 7, no output folder
- [x] T007 [US2] Keep the guard for `--only` in tools/evidence/runall.cpp, and replace the full-set case of tests/evidence/status_guard/test_status_guard.cpp

## Phase 5: User Story 3 - what depends on a skipped entry is not run either (P1)

**Goal**: FR-004, FR-005. **Independent test**: `evidence.run_all_dependent_of_skipped_not_run`.

- [x] T008 [US3] Write mode `dependent` in tests/evidence/run_all_skips/run_all_skips.cpp: with older results in place that the unsealed root reuses, a direct dependent and one behind it are `not_run` and name the dependency; a resumed folder with an older record is refused and unchanged
- [x] T009 [US3] Refuse such a resume in tools/evidence/runall.cpp (`evidence.refused.skipped_record`)

## Phase 6: User Story 4 - every report says what was left out (P1)

**Goal**: FR-006, FR-007, FR-008. **Independent test**: `evidence.run_all_skipped_counts_reported`.

- [x] T010 [US4] Write mode `counts` in tests/evidence/run_all_skips/run_all_skips.cpp: summary, self-check line, bundle manifest, reproduction, release manifest, README and printed release, with older results of the skipped entries in place
- [x] T011 [US4] Write the coverage in tools/evidence/runall.cpp, tools/evidence/bundle.cpp and the count line in tools/evidence/selfcheck.cpp
- [x] T012 [US4] In tools/evidence/reproduce.cpp and tools/evidence/reproduce_track.cpp leave skipped entries out of the comparison, list them, and count the table lines left out
- [x] T013 [US4] In tools/evidence/release.cpp write the coverage and the skipped rows with null outcome and p values, the README lines, and the check's findings
- [x] T014 [US4] Describe the new keys in tools/evidence/record-schemas.json

## Phase 7: Polish

- [x] T015 Add the five test rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [x] T016 Build mg_evidence, mg_evidence_poll, mg_core_tests and the touched test programs; run the five tests, the guard, pipeline, journal, self-check, bundle, reproduce and release tests (FR-009) and the test-list checks
- [x] T017 Fail-check each test with its rule taken out and record the results in specs/3811-mg-3811-run-all-skips-sealed-paid/quickstart.md

## Dependencies and order

T001 to T003 first. US1 carries the skip set, so US3 and US4 come after it; US2 can be done beside it. T012 and T013 read
the coverage of T011. T012 and T013 touch different files and can be done in parallel.

## Strategy

US1 with US2 gives a full run that is safe; US3 and US4 must be in the same delivery, because a partial set without its
list would mislead.
