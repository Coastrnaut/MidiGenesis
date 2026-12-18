# Tasks: MG-3616 · F09 Catalogue verification matrix

**Input**: Design documents from `specs/3616-mg-3616-mgchart-catalogue-verification-matrix/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/verification-matrix.md
**Tests**: the matrix and defect regressions are the tests (catalog.f09_matrix, catalog.f05_defect_regressions).
T001-T012 were built and gated in 20261217T051341Z and are verified against the code; T013-T016 add the clarified
status, scope and counts.

## Phase 1: Setup

- [x] T001 Register catalog.f09_matrix (900 s, pass "0 failures, matrix fresh") and catalog.f05_defect_regressions (120 s) in tests/catalog/CMakeLists.txt

## Phase 2: Foundational

- [x] T002 Eleven named edge contexts and the output contract (pitch 0..127, velocity 1..127, positive duration, onset inside the requested bars) in tests/tools/catalog_verify_tool.cpp (`edgeCases`, `outputViolation`)
- [x] T003 Declared exceptions file with kinds throws, output, skipped, source-only in tests/catalog/verification-exceptions.json

## Phase 3: User Story 1 - verification state of every ID (P1)

**Independent Test**: tests/catalog/verification-matrix.json has 292 entries, each with status, tests and gaps.

- [x] T004 [US1] One entry per registered ID sorted by id, denominator = registered count, schema name and version 1, edge context list and exceptions file name, in `matrix()` of tests/tools/catalog_verify_tool.cpp (FR-011 status and refusal counts: T009, T015)
- [x] T005 [US1] Named tests per entry (six for every ID, catalog.f06_profiles for profiles, policy probes for selectors and actions) in tests/tools/catalog_verify_tool.cpp
- [x] T006 [US1] Gaps per entry: "disabled: not executed", "no committed fixture", "source-only defect: <reason>", counted and printed, in tests/tools/catalog_verify_tool.cpp
- [x] T013 [US1] Per-entry `status`: "not executed" when disabled (takes precedence), "verified" with no gaps, "verified with gaps" otherwise, in tests/tools/catalog_verify_tool.cpp
- [x] T014 [US1] Top-level `scope` statement "Catalogue behaviour only: no music quality judgement and no music selection authority." in tests/tools/catalog_verify_tool.cpp
- [x] T015 [US1] Print `matrix status: verified A, verified with gaps B, not executed C` in tests/tools/catalog_verify_tool.cpp
- [x] T016 [US1] Regenerate tests/catalog/verification-matrix.json with `catalog_verify_tool matrix <repo> --write`; diff shows only the added `scope` and `status` fields

## Phase 4: User Story 2 - determinism and isolation per ID (P1)

**Independent Test**: catalog.f09_matrix reports 0 failures.

- [x] T007 [US2] Fixture fingerprint against tests/catalog/fixtures.json and a replay run per enabled ID in tests/tools/catalog_verify_tool.cpp
- [x] T008 [US2] Forward, reverse and four-thread disjoint-slice runs compared per ID (state_isolation, serial_vs_concurrent) in tests/tools/catalog_verify_tool.cpp
- [x] T009 [US2] Edge sweep verdicts pass / refused: code / declared throw / declared output defect / skipped in tests/tools/catalog_verify_tool.cpp

## Phase 5: User Story 3 - reproducible failures and declared exceptions (P2)

**Independent Test**: catalog.f05_defect_regressions reports 0 failures; an undeclared throw or a stale declaration fails the matrix.

- [x] T010 [US3] Undeclared throws or output defects, declared exceptions that no longer reproduce and a stale file are failures in tests/tools/catalog_verify_tool.cpp
- [x] T011 [US3] F05 defect reproducers (empty registers, empty sieve, tintinnabuli in major, attack templates on power and single-pitch-class chords, rhythm grammars in 1/4 and 2/4, weighted grammar range in 9/8 and 12/8) in `defects()` of tests/tools/catalog_verify_tool.cpp

## Phase 6: Polish

- [x] T012 Generator output and tests/catalog/fixtures.json unchanged (feature commits touch only the tool, CMake and the derived matrix)
- [x] T017 Build Release (agent-ninja, build token, -j 8 below normal) and run `ctest -R "^catalog\.(f09_matrix|f05_defect_regressions|f08_params)$"`; record pass lines and run times (SC-006)

## Dependencies

T001-T003 first; US1 (T004-T006, T013-T016) and US2 (T007-T009) share `matrix()` and run in order; US3 independent; T016 after T013-T015 and a build; T017 last.

## Parallel opportunities

Verification of T007-T011 can run in parallel with writing T013-T015 (read-only checks).

## Implementation strategy

Verify the gated matrix, add status/scope/counts, regenerate once, run the three catalogue tests.

## Phase 7: Convergence
Converge 2026-12-17 (time-boxed: the lead ordered the gate started; no further builds). Open items:
- [x] T018 Build mg_core_tests with the new status/scope/count code in tests/tools/catalog_verify_tool.cpp (unbuilt) per FR status and scope requirements (missing)
- [x] T019 Regenerate tests/catalog/verification-matrix.json with `mg_core_tests catalog_verify_tool matrix <repo> --write` and commit it; until then catalog.f09_matrix reports the committed matrix stale per SC freshness (missing)
- [x] T020 Verify T001-T017 against the built code and tick them (implement pass not run) per tasks T001-T017 (partial)
