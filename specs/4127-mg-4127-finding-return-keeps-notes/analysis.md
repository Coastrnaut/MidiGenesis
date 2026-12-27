# Analysis: MG-4127 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| U1 | Underspecified | MEDIUM | spec Edge Cases; plan Design 1 | Remembered notes stay with the opened place while it is in the history, so a later Alt+Left to that place, with nothing held, restores them again even after the person deselected them long ago. | State it as an edge case (accepted: the place is the one where those notes were selected; the person can deselect again, no music changes). |
| C1 | Coverage | MEDIUM | tasks T009, T012 | `setEditScope` now emits `selectionChanged` after a drop; other roll tests count selection signals or read the status text. Cycle-time rule 2(c) asks for the product guards when tests/ changes, but the fault brief allows only the branch's own targets. | T012 runs the tests of the touched areas by name: the gui pianoroll, layered roll, inspector and shared selection tests, besides the feature tests; the gate runs the product guards. |
| I1 | Inconsistency | LOW | tasks T008 vs spec FR-003 | T008 says "a note of the finding's track chosen meanwhile is not overridden", but after Alt+Left that note is outside the restored scope and is dropped by it; what FR-003 protects is that the remembered notes are then not forced back. | Word T008 as: the remembered notes are not adopted, and the roll holds what the scope leaves (none). |
| G1 | Coverage | LOW | spec SC-002 | SC-002 is checked in focus mode only; US2 scenario 2 (multi-track, same track) has no named check. | T010 also opens a finding on the same track and checks the two notes stay. |

Constitution: mg_core stays Qt-free (view_history.h has no Qt); nothing stored; no provider; no MGL change. No issues.

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T005 |
| FR-002 | T003, T006, T007, T008 |
| FR-003 | T006, T008 |
| FR-004 | T009, T010 |
| FR-005 | T006 (no document call), T007 (song JSON, undo) |
| FR-006 | T002 (view state field, never serialized) |
| FR-007 | T002 (empty by default), T004 |
| FR-008 | T006 (adoptSelection announces), T010 |
| SC-001 | T007, T008 |
| SC-002 | T010 |
| SC-003 | T007, T010, T012 (planted) |
| SC-004 | T007 |

Metrics: 8 FR, 4 SC, 12 tasks, coverage 100%, ambiguities 1, duplicates 0, critical 0.
Next: apply U1, C1, I1, G1, then implement.
