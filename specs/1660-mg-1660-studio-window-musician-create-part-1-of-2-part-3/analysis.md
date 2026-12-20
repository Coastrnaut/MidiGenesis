# Specification Analysis Report: MG-1660 panel into reach, reset one layout only

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | LOW | spec FR-005, tasks T005 | "Every other page's and level's" values: the test covers one other page (Edit) and the level key family, not all five pages. | The removal code touches keys of the current pair only; one other page is a sufficient witness. |
| F1 | Inconsistency | LOW | spec FR-001 ("visible and focused inside the usable area"), plan | Docking puts the panel inside the window, which itself may be off-screen. | Out of scope: the window position is the operating system's; noted only. |

**Coverage**

| Requirement | Has task? | Tasks |
|-------------|-----------|-------|
| FR-001 | yes | T003, T004 |
| FR-002 | yes | T002, T003, T004 |
| FR-003 | yes | T002, T003 |
| FR-004 | yes | T005, T006 |
| FR-005 | yes | T005, T006 |
| FR-006 | yes | T002 (no QAction added), T004 |
| SC-003 | yes | T003, T005, T007, T008 |

**Constitution alignment**: no issues.

**Metrics**: 6 FR + 1 buildable SC, 8 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0, high 0.

**Next actions**: proceed to /speckit-implement.
