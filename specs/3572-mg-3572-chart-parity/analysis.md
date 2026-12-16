# Specification Analysis Report: MG-3572 (2026-12-14)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| C1 | Coverage | LOW | spec FR-001, tasks T005 | Format 0 files are accepted by FR-001 but no test builds one | Accept: format 0 is a one-track case of the same reader; note in tests if time allows |
| C2 | Coverage | LOW | spec FR-012, tasks T008 | Holdout and overwrite refusals live in the CLI handler, which has no CLI test in this feature | Accept: the CLI suite is registered by the integration lane with the command; refusals reuse the corpus guard |
| U1 | Underspecification | LOW | plan, tasks T012 | Registration of the command is outside this branch (shared registry rule) | Kept explicit in T012 and the report to the lead |

## Coverage

| Requirement | Tasks |
|-------------|-------|
| FR-001..FR-004 | T001, T003, T005 |
| FR-005, FR-006 | T004, T005 |
| FR-007 | T003 (separate file, no chart include), plan |
| FR-008 | T006, T009 |
| FR-009, FR-010 | T007, T009 |
| FR-011, FR-012 | T008 |
| FR-013 | T007, T008 (no network code) |
| SC-001 | T005 (fixture rebuild vs expected.tsv) |
| SC-002 | T005 |
| SC-003, SC-004 | T007, T009 |

Constitution: no conflicts (Qt-free core, offline, deterministic order). Metrics: 13 FR + 4 SC, 12 tasks, coverage 100%,
ambiguity 0, duplication 0, critical 0. Next: implement.
