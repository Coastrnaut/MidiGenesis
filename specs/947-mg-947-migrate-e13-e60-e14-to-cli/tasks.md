# Tasks: Migrate E13, E60 and E14 to the CLI with equivalence proofs (MG-947)

**Input**: Design documents from `specs/947-mg-947-migrate-e13-e60-e14-to-cli/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/entries-e13-e60-e14.md

Tests are part of the acceptance (equivalence, pinned behaviours, refusals, overrides, key presence).

## Phase 1: Setup

- [x] T001 Register the M7 oracle export (main 99dda71f1, whole scripts/experiments) and the include line in tests/evidence/entries/m7/CMakeLists.txt and tests/evidence/entries/CMakeLists.txt
- [x] T002 Add e13.cpp, e60.cpp, e14.cpp to tools/evidence/CMakeLists.txt and their declarations and registrations (M7 block) to tools/evidence/entries/entry.h and entry.cpp

## Phase 2: Foundational

- [x] T003 Point tests/r6/e13/test_e13.py, tests/r6/e13/test_e13_loader_parity.py, tests/r6/e13/e13_fixture.py (if it loads the analysis), tests/r6/e60/test_e60.py and tests/r6/e14/test_e14.py at MG_R7_ORACLE (load path only, B2) and set FIXTURES_REQUIRED and ENVIRONMENT for research.r6_e13, research.r6_e13_loader_parity, research.r6_e60, research.r6_e14 in tests/evidence/entries/m7/CMakeLists.txt

## Phase 3: User Story 1 - E13 telemetry census (P1)

Independent test: research.r7_equiv_e13 on the old test's synthetic corpus.

- [x] T004 [US1] Implement the E13 analysis (constants, `sources` step, classify, parity, cost table, audit completeness, paper comparison, outcome) in tools/evidence/entries/e13.cpp
- [x] T005 [US1] Rewrite scripts/experiments/e13/analysis.py as a step list (sources step, `studio corpus census|read`, audit export, figures, analyze, census_parity check), 50-120 lines
- [x] T006 [US1] Write tests/r6/e13/test_e13_entry.py: P/S equivalence on the synthetic corpus (support, absent sources, no results, paper figures differ and match), declared extra corpus calls, refusals, missing key, describe census, overrides, source check, I census-count check, real-capture key presence of `corpus census|read` and `audit export` (condition 9), failing-verdict plant
- [x] T007 [US1] Write docs/lab/engineering/rounds/round7/equivalence/e13.md (with the loader path-map row and section)

## Phase 4: User Story 2 - E60 stale-base refusal census (P1)

Independent test: research.r7_equiv_e60 on the old test's simulated host.

- [x] T008 [US2] Implement the E60 analysis (`cases` and `plan` steps, case rows, cases-result.json, rates, codes, per workspace, outcome) in tools/evidence/entries/e60.cpp
- [x] T009 [US2] Rewrite scripts/experiments/e60/analysis.py as a step list keeping the per-case loop, 50-120 lines
- [x] T010 [US2] Write tests/r6/e60/test_e60_entry.py: every planted case of the old test, refusals, kept-file mismatch, missing key, describe, overrides, source check, real-capture key presence of `info`, `snapshot` and `edit apply` (condition 9), real-binary bounded dry run, failing-verdict plant
- [x] T011 [US2] Write docs/lab/engineering/rounds/round7/equivalence/e60.md

## Phase 5: User Story 3 - E14 mocked provider fault grid (P1)

Independent test: research.r7_equiv_e14 on the old test's simulated studio.

- [x] T012 [US3] Implement the E14 analysis (`grid` step, observe, judge, classify, columns, RT-C12-2, outcome) in tools/evidence/entries/e14.cpp
- [x] T013 [US3] Rewrite scripts/experiments/e14/analysis.py as a step list keeping the cell loop, 50-120 lines
- [x] T014 [US3] Write tests/r6/e14/test_e14_entry.py: every planted case of the old test, real run-manifest fixtures (condition 9), refusals, missing key, describe, overrides, source check, real-binary dry run, failing-verdict plant
- [x] T015 [US3] Write docs/lab/engineering/rounds/round7/equivalence/e14.md

## Phase 6: User Story 4 - Merge evidence (P2)

- [x] T016 [US4] Register research.r7_equiv_e13|e60|e14 and their _failing_verdict guards in tests/evidence/entries/m7/CMakeLists.txt and add the harnesses to tests/r6/end_user_paths/honesty-reasons.json
- [x] T017 [US4] Build, run the feature tests and `freeze --check` (frozen: OK)

## Phase 7: Polish

- [x] T018 Merge origin/main, rebuild, run the targeted tests (feature, `^(governance|docs)\.`, `^evidence\.|^research\.r7_`) and record rc and log time (2026-12-08: 00:14 EST run 400/406, then the three fixes rerun with `^(governance|docs).` at 00:44 EST, rc=0, 340/340)

## Dependencies

T001-T003 before the stories; US1, US2, US3 independent of each other (disjoint files); US4 after US1-US3; T018 last.
Parallel: T004/T008/T012 touch disjoint files.

## Implementation strategy

E60 first (smallest, exercises the step pattern), then E14, then E13; one build per entry, one commit per logical unit.

## Phase 8: Convergence

- [X] T019 Run the I-class E13 census-count check (per source, provider and call class counts and manifest hashes through `studio corpus census --root` on the recorded corpus, old loader vs new) once the regenerated MG-286/375/642 sources exist; divergence note: the recorded sources are being regenerated (deviation item 23), so the old census is historical and only dev, synthetic and planted inputs were used (T006 S/P and the real dry run cover every other field) per FR-013, FR-015 (partial)
  Note (2026-12-08, slot-6): done under amendment 001 on the X38 regenerated corpus: old `corpus.py census` and new `studio corpus census` byte-identical (sha256 29d44533..., `--check`: equal), 2452 records (call 2186, cell 252, stage 13, session 1), per-source call counts in docs/lab/engineering/rounds/round7/equivalence/e13.md.
