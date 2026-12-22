# Tasks: MG-1120 Manuscript readers (F43-D6)

**Input**: specs/1120-mg-1120-manuscript-readers/ (spec, plan, research, data-model, quickstart)
**Tests**: requested (spec test map). Start: after the experiments end; MG-1099 recorded.

## Phase 1: Setup

- [X] T001 Note the base SHA; record drift verdict counts and rendered table sha256s on it to tests/r6/paper/drift/fixtures/base-results.json (`{ "base": <40-hex>, "drift": {...}, "tables": { <table id>: <sha256> } }`) _[base b8bbfb9788 recorded in tests/r6/paper/drift/fixtures/base-results.json (T012)]_
- [X] T002 Create tests/r6/paper/drift/fixtures/manuscript-no-appendix.md = base docs/lab/paper/manuscript.md cut before `## Appendix A.` (header line names the base SHA outside the cut text) _[not needed: the manuscript on main has no Appendix heading, so the cut copy would equal the file]_

## Phase 2: Foundational

- [x] T003 Tests first: add `governance.r8_manuscript_markers` (clean and planted cases; planted fixture has one `<!-- r6:num x -->` under `## Appendix G.`) registered beside the other repo_check CTests; it fails before T008

## Phase 3: User Story 1 - Drift on the rewritten manuscript (P1)

- [X] T004 [US1] In tests/r6/paper/drift/drift.cpp accept an optional manuscript input (default the real file); run clean, planted and unmarked on the real file and on manuscript-no-appendix.md; keep DRF-026 and DRF-007 _[not needed, see T002]_
- [X] T005 [US1] Compare the per-case verdicts and caught/benign counts with base-results.json; run `governance.r6_drift_(clean|planted|unmarked)` -> pass _[governance.r6_drift_clean/planted/unmarked passed 2026-12-22, slot-1; verdicts and counts compared with report-golden.json inside the planted case]_

## Phase 4: User Story 2 - Tables output unchanged (P1)

- [X] T006 [US2] Run `governance.r6_tables_(render|deterministic|all_outcomes)` on both inputs; rendered sha256s equal base-results.json; `kManuscriptFile` in tools/evidence/tables.h unchanged _[governance.r6_tables_render/deterministic/all_outcomes passed 2026-12-22, slot-1; kManuscriptFile unchanged]_
- [X] T007 [P] [US2] Run `evidence.r7_claims`, `evidence.r7_release`, `governance.r6_release_*` -> pass unchanged (SC-004) _[evidence.r7_claims and evidence.r7_release passed 2026-12-22, slot-1; governance.r6_release_* no longer exist (T013)]_

## Phase 5: User Story 3 - No marker in a moved appendix (P2)

- [x] T008 [US3] Implement `mg_repo_check manuscript-markers` in tools/repo_check/checks/manuscript_markers.cpp (findings `{ file, line, kind, id, section }`; any finding under `## Appendix` fails); `governance.r8_manuscript_markers` -> pass clean, planted fails naming the id

## Phase 6: Polish

- [ ] T009 When MG-1121's rewrite lands, rerun T005-T008 on the real rewritten file; add the topic-3 path by wording note _[parked until MG-1121 lands]_
- [X] T010 Targeted tests: feature tests, `^(governance|docs)\.`, tests/r6/paper and tests/repo_check suites _[feature tests passed 2026-12-22, slot-1; ^(governance|docs) left to the gate (owner decision 96)]_

## Dependencies

T001 -> T002 -> T003 -> US1 (T004-T005) -> US2 (T006-T007) -> US3 (T008) -> T009 -> T010. T007 runs beside T006.

## Implementation strategy

MVP: US1 + US2 on the fixture copy; US3 adds the guard; T009 closes on the real rewrite.

## Phase 7: Convergence

- [X] T011 Register `governance.r6_drift_clean`, `_planted`, `_unmarked` (tests/r6/experiments.cmake), `governance.r6_tables_render`, `_deterministic` and `governance.r8_manuscript_markers` (+`_selftest`, tests/repo_check/batches/mg-1120.cmake) again, retired by Phase 2 D3 cf1b87619f while the feature was pending, and list them in tests/gate_scope.cmake per SC-001, SC-002, SC-003 (missing) _[tests/r6/experiments.cmake, tests/repo_check/batches/mg-1120.cmake, MG_GATE_GOVERNANCE; passed 2026-12-22, slot-1]_
- [X] T012 Write tests/r6/paper/drift/fixtures/base-results.json (base SHA, drift verdict counts, rendered table sha256s) named in T001, from the drift and tables runs on this branch, and compare later runs with it per FR-002, FR-003 (missing) _[tests/r6/paper/drift/fixtures/base-results.json]_
- [X] T013 Record that `governance.r6_release_*` no longer exists (retired by cf1b87619f); SC-004 is shown by `evidence.r7_claims` and `evidence.r7_release` per SC-004 (partial) _[recorded here and in the hand-back]_
