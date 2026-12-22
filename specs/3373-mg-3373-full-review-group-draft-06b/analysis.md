# Analysis: MG-3373 (2026-12-22)

## Findings

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | MEDIUM | research R4, data-model reason list | R4 names a `direction_unclear` reason that the data model did not allow next to `supported` | Added to data-model.md as the only non-null reason with `supported` |
| U1 | Underspecification | LOW | spec FR-002, plan Design 2 | When every expected pair is missing and there are no rows, it was not said whether that is `no_pairs` or `no_comparable_pairs` | data-model.md: `no_comparable_pairs` with every id `missing`, and `no_pairs` only when neither rows nor expected ids exist |
| C1 | Coverage | LOW | CX015-0133 | Transition usage and the abrupt/smooth contrast have no case | Correct by design: split MG-3373b, which needs a research ruling (spec Assumptions) |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T003, T004 (ac02, ac03) |
| FR-002 | T003, T004 (ac01, ac03, ac06) |
| FR-003 | T003, T007 (ac04), T009 (`expected`) |
| FR-004 | T005, T006 (ac05) |
| FR-005 | touched-area regex (cli.r7_stats_*, core.r7_stats_*, core.r6_stats_parity_reference), the `parity-drift` fault |
| FR-006 | T008, T009 |
| SC-001 | T004, T009 |
| SC-002 | T004 ac02 |
| SC-003 | T006 ac05 |
| SC-004 | touched-area regex |

Asks with cases: CX003-0003 (ac01), CX007-0141 (ac02), CX007-0235 (ac03), CX008-0096 (ac04), codex-wave-009:101 (ac05) and
CX015-0133 (ac06; its transition part is MG-3373b).

## Constitution and result

- No conflict: Qt-free analysis module, the parity port is untouched, no registry row, offline, no song changed.
- 0 critical, 0 high, 1 medium and 2 low. All are fixed or answered.
