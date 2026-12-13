# Specification analysis (speckit-analyze), 2026-12-12

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| A1 | Underspecification | MEDIUM | spec Assumptions, T008 | The engine list is unknown until the check runs | Kept open in T008 and reported |

Coverage: FR-001, FR-002 T001; FR-003 T001 T002; FR-004 T003; FR-005, FR-006 T005; FR-007 no task touches those folders. SC-001 T004;
SC-002 T005 T008. Constitution: no conflict. Critical issues: 0. Requirements 7, tasks 8, coverage 100%.

## Second analysis 2026-12-13

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| B1 | Coverage | MEDIUM | FR-001, Edge Cases | A given-up lasso did not bring the selection back, and no test held anything but a drag | W-001, W-002 in amendment 001 |
| B2 | Coverage | LOW | first analysis | FR-008 (T009, T010) was not in the coverage line | Named here |
| B3 | Underspecification | LOW | FR-004 | What the older rule for a lost focus does first was not said | Limit in amendment 001 |

A1 stays open in T008: the engine list can only be filled after the first run. Requirements 8 + W-001 and W-002, all with a task. Critical issues: 0.

Converge, 2026-12-13: FR-001 to FR-008, W-001, W-002 and the edge cases read against the gesture, the roll, the editor, the Studio window, the engine check and its list: no further gap; W3 (compile) and T008, W4 (test run, engine list) are open.
