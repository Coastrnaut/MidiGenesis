# Specification Analysis Report: MG-1031

Run of `/speckit-analyze` on spec.md, plan.md and tasks.md (after `/speckit-tasks`, before implement), 2026-12-09.
Constitution 2.3.0 checked. Dispositions applied in the same commit.

## Findings

| ID | Category | Severity | Location(s) | Summary | Disposition |
|----|----------|----------|-------------|---------|-------------|
| C1 | Coverage | MEDIUM | spec FR-012; tasks T005 | Report counts "stay as today" had no assertion; parity compared outputs only | Fixed: T005 also compares `secrets`/`emails`/`paths` counts on cases without a new-rule fragment |
| C2 | Coverage | MEDIUM | spec Edge Cases; tasks | Edge cases (empty, placeholder-only, `"[secret]"` value, overlapping listed secret, CRLF/NUL, exact size boundary, concurrent redaction) had no task | Fixed: added to T018 (golden case) |
| D1 | Dependency | LOW | tasks T001; research R8 | Start depends on MG-1029, which is a move only | Accepted: the lead decides; research R8 gives the evidence; T001 handles both outcomes |
| A1 | Ambiguity | LOW | tasks T005 | Generated-corpus fragment list not enumerated | Accepted: fragments are the contract families plus the new-rule forms; the seed and list are recorded in the test source |
| I1 | Inconsistency | LOW | plan Testing list vs tasks T024/T025 | Qt credential tests named as `test_credentials` etc. while CTest names may differ | Accepted: T024/T025 select them by regex (`credentials|key_file|ai_account`), names checked at run time |

No CRITICAL or HIGH findings; no constitution conflicts (Qt-free core, offline, no real keys, test-first all respected).

## Coverage summary

| Requirement | Task IDs |
|---|---|
| FR-001 | T002, T005, T011, T012 |
| FR-002 | T011, T013 |
| FR-003 | T009, T010, T012 |
| FR-004 | T002, T005, T006, T007, T008, T014, T017 |
| FR-005 | T011, T018 |
| FR-006 | T015, T016 |
| FR-007 | T015, T016 |
| FR-008 | T015, T016 |
| FR-009 | T009, T012, T018 |
| FR-010 | T007, T019, T020, T021, T022 |
| FR-011 | T023, T025 |
| FR-012 | T005 |
| FR-013 | T003, T025 (`governance.qt_free_core` in the gov run) |
| FR-014 | T012, T022, T026 |
| SC-001 | T009, T014 |
| SC-002 | T005, T006, T014, T017 |
| SC-003 | T015, T017 |
| SC-004 | T013 |
| SC-005 | T024, T025 |
| SC-006 | T026 |

## Metrics

- Requirements: 14 FR + 6 SC; tasks: 28; coverage 100%.
- Ambiguities 1 (accepted), duplications 0, critical 0.

## Next actions

Proceed to `/speckit-implement` once the start rule holds (MG-1029 commit from the lead, or the lead's decision that it is
not needed).
