# Specification Analysis Report: MG-1672 New asks before replacing unsaved changes

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec FR-006, tasks T005/T003 | The default box's default and Escape buttons are built (T005) but T003 replaces the decider, so the box itself is not exercised. | In T003, also show the default box once with a queued Escape key and expect Cancel. |
| C2 | Coverage | LOW | spec FR-007 | The workspace path has no new task; it is left untouched and keeps its existing tests. | None. |

**Coverage**

| Requirement | Has task? | Tasks |
|-------------|-----------|-------|
| FR-001 | yes | T003, T004 |
| FR-002 | yes | T003, T004 |
| FR-003 | yes | T003, T004 |
| FR-004 | yes | T003, T004 |
| FR-005 | yes | T003, T004 |
| FR-006 | yes | T005 (C1) |
| FR-007 | no change needed | existing workspace tests |
| SC-003 | yes | T003, T006, T007 |

**Constitution alignment**: no issues (no musical work lost without an answer; no core or storage change).

**Metrics**: 7 FR + 1 buildable SC, 7 tasks, coverage 100% (FR-007 is a no-change requirement), ambiguities 0,
duplications 0, critical 0, high 0.

**Next actions**: proceed to /speckit-implement; apply C1 inside T003.
