# Tasks: Family D Python tests converted (slice A)

**Input**: specs/1083-mg-1083-family-d-python-tests-converted/ (spec, plan, research, data-model, quickstart)
**Tests**: requested (FR-002, SC-002): planted cases in the python-census self-test plus the real-tree run.

## Phase 1: Setup

- [x] T001 Record the starting tests of every family D file once from the Release build's `ctest --show-only=json-v1` (tests whose command names the file; agent scratch folder, not committed)

## Phase 2: Foundational

- [x] T002 Map and slice readers in tools/repo_check/checks/python_census.cpp: `family_d.tsv` columns `path	kind	tests	slice	reason`, kind in {active-check, historical-parity, helper, oracle}; `family_d_slices.tsv` columns `slice	area	tests	assertions	expected	hours`, hours a number of at most 4; default paths tests/governance/r8/family_d.tsv and family_d_slices.tsv, options --family-d and --slices; an unreadable file exits 2

## Phase 3: User Story 1 - Disposition map (P1)

- [x] T003 [US1] Map rules in tools/repo_check/checks/python_census.cpp: map-unknown (census MG-1083 row without a map row), map-stale, map-kind, map-duplicate; `FAMILY_D <kind> <n>` count lines
- [x] T004 [US1] Write tests/governance/r8/family_d.tsv for all 138 files using research R1 (historical-parity for files started only by research.r7_equiv_*; oracle for tests/scripts/*; active-check for other started files; helper otherwise, slice of its alphabetically first active-check importer (by path) under the MG-1082 consumer rule, else extended-after-audit)
- [x] T005 [US1] Planted cases: unknown, stale, unknown kind, duplicate

## Phase 4: User Story 2 - Slice plan (P1)

- [x] T006 [US2] Slice rules: map-slice (row names an unlisted slice), slice-unused (slice without row), hours bound; planted cases
- [x] T007 [US2] Write tests/governance/r8/family_d_slices.tsv: area slices MG-1083-B.. (runner, r7, pipeline, stats, paper, evidence oracles, workspace oracles, eNN active checks, split where over 4 h) with tests, assertions kept and expected-value source

## Phase 5: User Story 3 - Historical parity route (P2)

- [x] T008 [US3] Route rule map-route (historical-parity rows and their helpers use `extended-after-audit`; no other row does) with a planted case; record the number of research.r7_equiv_* tests waiting for OD-R8-15 audit rows in quickstart.md notes (open item)

## Phase 6: Polish

- [x] T009 Build mg_repo_check through the token; targeted `^governance\.r8_python_census` and `^(governance|docs)\.`; record results; confirm 0 bytes changed in family D files and registrations (SC-004)

## Dependencies

T001 before T004. T002 before T003/T006/T008. US1 before US2 (rows name slices) and US3.

## Implementation strategy

MVP: US1 + US2 (every family D file mapped to a slice or route). Then US3.

## Phase 5: Research rulings 2026-12-10 section 21 (OD-R8-15, a7 item 5; branch round8/r8-rulings-a5a7)

- [X] T010 [US3] Write `tests/governance/r8/family_d_audit.tsv`: one row per historical-parity map row with research's disposition (24 migrate, 8 keep-then-migrate with conditions, 2 keep for E43 and E63), notes, and the MG-1084 preconditions in the header (FR-007)
- [X] T011 [US3] Extend `tools/repo_check/checks/python_census.cpp`: read the audit file (`--audit`), defects audit-missing, audit-stale, audit-duplicate, audit-disposition, audit-condition and audit-row, `AUDIT <disposition> <n>` lines; planted self-test cases for each (FR-007, SC-002)
- [ ] T012 Run `governance.r8_python_census`, `governance.r8_python_census_selftest` and `^(governance|docs)\.` through the test token; confirm no registration or tier label changed (FR-004)
  (Note 2026-12-12: run deferred to the final test run. An earlier partial run was stopped after 33 of 478 tests and never reached the census tests; "no registration or tier label changed" was checked by diff: none)

## Gate 4c review (2026-12-25)

- T012 stays open: governance.r8_python_census is retired (tests/repo_check/batches/mg-1083.cmake:4) and not in gate 4c; only governance.r8_python_census_selftest passed. converge.md also names a gap (SC-001/SC-005 on the live tree, an owner item).
