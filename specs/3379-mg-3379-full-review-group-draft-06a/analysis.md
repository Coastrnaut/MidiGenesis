# Analysis: MG-3379 (2026-12-22)

## Findings

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | HIGH | tasks T006 `consistency`, planted fault `count-mismatch` | "Eligible 0 exactly when unknown" contradicts threshold reasons such as "melody shorter than five notes", which are unknown with 1 to 4 eligible notes. The case could not pass | The rule now splits into absence codes (`no_...`, eligible 0) and threshold codes (eligible may be above 0). It is stated in tasks and data-model.md, and FR-003 (eligible 0 implies unknown) is unchanged |
| C1 | Coverage | MEDIUM | tasks T012, spec SC-004 | "A fixture recorded before the change" did not name a file | It now names tests/cli/studio/metrics/fixtures/metrics_default.json, recorded from main and committed with T012 |
| C2 | Coverage | LOW | AC-7 (CX016-0212) | No case in this feature | Correct by design: it is split MG-3379c, with its acceptance in spec Assumptions |
| U1 | Underspecification | LOW | plan Design 3, album_duplicates | Skipping a side with a null overlap could change album output | Album duplicates always screens against the album's other songs (references present), so the path is reached only with an empty album. That is covered by cli.r6_album_duplicates in the touched-area regex |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T005, T011 |
| FR-002 | T003, T006 `ac02_reasons`, `consistency` |
| FR-003 | T005, T006 `ac03_empty`, `consistency` |
| FR-004 | T005, T006 `ac06_no_lead` |
| FR-005 | T007, T008 |
| FR-006 | T009, T010 |
| FR-007 | T012 (default bytes), plan Constitution Check |
| SC-001 | T006 |
| SC-002 | T006 `ac05_real_zero` |
| SC-003 | T008 `ac01_key` |
| SC-004 | T010, T012 |

Asks with cases: CX005-0003 (ac01), CX007-0042 (ac02), CX015-0073 (ac03), CX015-0122 (ac04), CX016-0075 (ac05), CX016-0144 (ac06)
and CX016-0301 (ac08). CX016-0212 is the MG-3379c split.

## Constitution and result

- No conflict: Qt-free analysis module, no metric value or meaning changes, no registry row, offline.
- Ruling needed: `melody.phrase_development` unknown without a lead (a new `@2` metric).
- 0 critical, 1 high, 1 medium and 2 low. All are fixed or answered.
