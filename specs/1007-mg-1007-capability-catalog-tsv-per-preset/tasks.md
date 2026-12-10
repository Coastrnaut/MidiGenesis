# Tasks: Capability catalog TSV per preset and platform (MG-1007)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/capability-catalog-cli.md
**Tests**: requested (planted self-test first, then implementation; CTest registrations).

## Phase 1: Setup

- [ ] T001 Create tools/repo_check/checks/capability_catalog.cpp with the MG_REPO_CHECK registration, option parsing (`--census` repeatable, `--taxonomy`, `--critical`, `--removals`, `--known-flaky`, `--previous`, `--out`) and exit 2 on missing `--census`/`--taxonomy`/`--out`

## Phase 2: Foundational

- [ ] T002 Census reader by header name (schema line `mg.test_census/1` required, else exit 2) and registration key per research R1 ("first registration-chain file outside `<src>/cmake/`, `<src>/` stripped") in tools/repo_check/checks/capability_catalog.cpp
- [ ] T003 Taxonomy reader per data model ("unknown kind, empty capability, bad origin, repeated pattern → exit 2") in tools/repo_check/checks/capability_catalog.cpp

## Phase 3: User Story 1 - taxonomy, origin, critical, removals (P1)

**Independent test**: planted core/r6/r7 rows, name and reg patterns, critical list, removal list.

- [ ] T004 [US1] Self-test cases: longest prefix and name-over-reg precedence, origin core/r6/r7 and override, unmapped needs review, removal blocked (unmapped; critical without successor in same config/platform), removal mapped, unknown removal, taxonomy input errors, census schema error, in tools/repo_check/checks/capability_catalog.cpp
- [ ] T005 [US1] Capability, origin, critical and needs_review per row; catalog.tsv (`# schema mg.capability_catalog/1`, sorted by config, platform, name) in tools/repo_check/checks/capability_catalog.cpp
- [ ] T006 [US1] Removal outcomes (`mapped`, `blocked (<why>)`, `unknown`) in summary.txt with defects in tools/repo_check/checks/capability_catalog.cpp

## Phase 4: User Story 2 - denominator and disclosure (P1)

- [ ] T007 [US2] Self-test cases: denominator lines, denominator-change against a previous catalog, critical test dropped, rename covered by a removal successor, previous-catalog schema error, in tools/repo_check/checks/capability_catalog.cpp
- [ ] T008 [US2] Denominator per capability × config/platform (registrations, critical, honest) and `--previous` comparison keyed by (name, config, platform) in tools/repo_check/checks/capability_catalog.cpp

## Phase 5: User Story 3 - honesty flags (P2)

- [ ] T009 [US3] Self-test cases: will-fail, disabled, may-skip (regex and return code), retry by `until-pass` and by known-flaky name, `retry-is-not-pass=<n>`, honest denominator excludes retry, in tools/repo_check/checks/capability_catalog.cpp
- [ ] T010 [US3] Flag derivation per research R3 in tools/repo_check/checks/capability_catalog.cpp

## Phase 6: Polish and registration

- [ ] T011 [P] Draft taxonomy tests/governance/r8/catalog_taxonomy.tsv (registration-folder rows; every row a review item)
- [ ] T012 [P] Driver tests/governance/r8/catalog_run.cmake (ctest --show-only=json-v1 → test-census → capability-catalog; row counts equal; second run byte-identical; no checkout path in outputs)
- [ ] T013 Append registrations governance.r8_capability_catalog_selftest and governance.r8_capability_catalog to tests/repo_check/batches/r8-g2.cmake and the check to tests/repo_check/parity/r8-g2.json (S1 append-only)
- [ ] T014 Build through the build token; run `ctest -R "^governance\.r8_capability_catalog"` and `^(governance|docs)\.` through the test token; record results here

## Dependencies

T001 → T002, T003 → US1 (T004-T006) → US2 (T007-T008) → US3 (T009-T010) → T011-T014. T011 and T012 are parallel.
MVP: US1.
