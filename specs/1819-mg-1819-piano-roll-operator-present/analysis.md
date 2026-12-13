# Specification analysis (speckit-analyze), 2026-12-12

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| A1 | Coverage | LOW | spec Assumptions | Four other roll keys are in no list | Reported as open; outside MG-1819 |

Coverage: FR-001 T001 T003; FR-002 T003; FR-003 T001 T002; FR-004 no change needed (no task touches the roll); FR-005 T004;
FR-006 T003. SC-001 T004; SC-002 T003 T004. Constitution: no conflict. Critical issues: 0. Requirements 6, tasks 7, coverage 100%.

## Second analysis 2026-12-13

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| B1 | Inconsistency | MEDIUM | spec SC-002, Edge Cases | SC-002 and the edge case disagree about Reset all | Corrected by W-004 in amendment 002 |
| B2 | Coverage | MEDIUM | FR-006 | No test looked at the focus rows | W-005, W5 |
| B3 | Inconsistency | LOW | plan, T002 | The keyboard document has another place now | Named in amendment 002 |

A1 is closed by amendment 001. Requirements 6 + W-001 to W-005, all with a task. Critical issues: 0.

Converge, 2026-12-13: FR-001 to FR-006 and W-001 to W-005 read against the two lists, the key handler, the dialog's buttons and the tests: no gap; W6 (compile) and T007, W4, W7 (test run) are open.
