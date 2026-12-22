# Specification Analysis Report: MG-2922

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| F1 | Inconsistency | LOW | spec FR-005/FR-006 order | FR-006 is listed before FR-005 | Accepted (ids are stable; order is cosmetic) |
| U1 | Underspecification | LOW | SC-004 | "0 network connections" is shown by construction (pure function over a record), not measured | Accepted: the function takes no provider and the check uses fixtures only |

**Coverage**: FR-001 T003,T005; FR-002 T003,T005; FR-003 T003,T005; FR-004 T003,T005; FR-005 T003,T004,T006; FR-006 T003,T005;
SC-001..SC-004 T003,T006. Coverage 100%.

Constitution: Qt-free mg_core, offline, no change to existing records, synthetic fixtures labelled as not evidence. No conflict.
Metrics: 6 FR, 4 SC, 7 tasks, ambiguity 0, duplication 0, critical 0. Next: implement.
