# Specification Analysis Report: MG-2495

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| I1 | Inconsistency | LOW | spec FR-005, existing edit code | The existing refusal for a too short note names the note by its number | The text is shared with drag and keyboard and stays; changing it is outside this feature |
| U1 | Underspecification | MEDIUM | spec US1 scenario 5 | A locked note cannot be selected by a click, so a click on a button never meets one selected that way | Found while implementing; scenario 5 reworded, scenario 6 added for a note locked after it was selected |

| Requirement | Tasks |
|-------------|-------|
| FR-001 to FR-003, FR-005, SC-001 to SC-003 | T001, T002, T003 |
| FR-004, FR-006, FR-008 | T002, T004, T005 |
| FR-007 | T005, T006 |
| SC-004 | T007 |

Constitution issues: none. Unmapped tasks: none (T008 documents the new names). Requirements 8, success criteria 4, tasks 10,
coverage 100%, critical 0, open findings 0.
