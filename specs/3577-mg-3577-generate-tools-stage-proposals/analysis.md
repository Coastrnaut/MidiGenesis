# Analysis: MG-3577

| ID | Category | Severity | Location | Summary | Disposition |
|---|---|---|---|---|---|
| A1 | Inconsistency | MEDIUM | spec Clarifications vs integ code | song.export is declared read only and admissible as Read; listing it as a host control would fail the check on a harmless tool | Fixed in the checklist step: host controls are tools that change the song or workspace |
| A2 | Coverage | LOW | FR-007 | Merge, promotion and autonomy are unchanged; no task | Accepted: no change by design; existing tests hold them |
| A3 | Underspecification | LOW | FR-003 | edit.undo and candidate.discard are CandidateWrite; admissible only on the propose allow list (song.propose only today) | Accepted: the check reads classifyTool, so a future allow-list entry is caught |
| A4 | Scope | LOW | research R1 | No run-time dispatch guard | Accepted and reported to the lead (shared files, rule 10) |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T003, T004 |
| FR-002 | T003, T004 |
| FR-003 | T003, T004 |
| FR-004 | T005, T006, T007 |
| FR-005 | T006, T007 |
| FR-006 | T006, T007 |
| FR-007 | none (unchanged) |
| FR-008 | none (no field added; checked at review) |
| SC-001..003 | T004, T007 |

Constitution: no conflicts (Qt-free, offline, no fixture change). Critical 0, high 0.
