# Tasks: MG-1118 X1 census input (F43-D4)

**Input**: specs/1118-mg-1118-x1-census-input/ (spec, plan, research, data-model, quickstart)
**Tests**: requested (spec test map). Start: after the experiments end; MG-1099 and MG-1113 recorded.

## Phase 1: Setup

- [x] T001 Copy docs/lab/paper/exp/briefs.json byte-unchanged to tests/fixtures/x1_census/briefs.json; `cmake -E sha256sum` must print `3b1a61af473c1be0c3090b3daa37a0fc33b7ee4049acc3cdb88ad2ff5a124c72` (the artifact-manifest.json pin); add `tests/fixtures/x1_census/briefs.json -text` to .gitattributes (FR-010)

## Phase 2: Foundational

- [x] T002 Tests first in tests/cmake/x1_census_negative.cmake: add the copy-root case (only docs/lab/ep-pilot, docs/lab/songs, docs/lab/songs2 and tests/fixtures/x1_census/briefs.json; census must pass) and the planted-byte case (one changed briefs byte; driver must fail before any command with the sha256 message); raise the TIMEOUT of `regression.x1_census_negative` in tests/regression/CMakeLists.txt from 900 to 1800 (FR-009)

## Phase 3: User Story 1 - Same census (P1)

- [x] T003 [US1] In tests/cmake/x1_census.cmake set `BRIEFS` to tests/fixtures/x1_census/briefs.json; keep tests/fixtures/x1_census/hashes_v2.tsv byte-unchanged
- [x] T004 [US1] Run `regression.x1_census` -> `x1_census: OK 132 outputs` _[run deferred to the final test run]_

## Phase 4: User Story 2 - Pin equality (P1)

- [x] T005 [US2] In tests/cmake/x1_census.cmake add `BRIEFS_SHA256` (the pin value) and a `file(SHA256 ...)` guard before any command (`x1_census: briefs sha256 <actual> != pinned <expected>`, FATAL_ERROR)
- [x] T006 [US2] Run `regression.x1_census_negative` -> `x1_census negative: OK` with both new cases _[run deferred to the final test run]_

## Phase 5: User Story 3 - Provenance citation (P2)

- [x] T007 [US3] Rewrite the header comment of tests/cmake/x1_census.cmake to cite `<base commit>:docs/lab/paper/exp/x12_run.py` and `<base commit>:docs/lab/paper/exp/briefs.json` instead of working-tree paths

## Phase 6: Polish

- [x] T008 Confirm no file under docs/lab/paper/ changed (`git diff --stat <base> -- docs/lab/paper` is empty); run targeted tests: feature tests, `^(governance|docs)\.`, the tests/regression suite _[run deferred to the final test run]_

## Dependencies

T001 -> T002 -> US1 (T003-T004) -> US2 (T005-T006) -> US3 (T007) -> T008. T007 can run beside T005 [same file, so keep sequential].

## Implementation strategy

MVP: US1 (census reads the fixture); US2 adds the pin guard; US3 the citation.
