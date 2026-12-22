# Specification Analysis Report: MG-2984

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| A1 | Ambiguity | LOW | spec FR-007 | "or is otherwise wrong" leaves the second planted fault open | T005 names it: the byte count includes the hidden content block bytes |
| C1 | Coverage | LOW | spec Edge Cases (failure kind none) | the fail-closed `failed` with kind `none` has no fixture in T004 | Fold into T004: a not-ok response with failure kind none |
| U1 | Underspecification | LOW | SC-003 | 0 provider calls holds by construction (a pure function over a value) | Accepted: the check builds responses in memory only |

**Coverage**: FR-001 T002,T004; FR-002 T003,T004,T005; FR-003 T003,T006; FR-004 T003,T004,T005; FR-005 T003,T004; FR-006 T003;
FR-007 T004,T005,T007; SC-001 T004; SC-002 T005; SC-003 T004. Coverage 100%.

Constitution: Qt-free mg_core, offline, mocks labelled as mocks, no answer text copied into the record, synthetic fixtures
labelled as not evidence. No conflict.
Metrics: 7 FR, 3 SC, 9 tasks, ambiguity 1 (low), duplication 0, critical 0. Next: implement (C1 folded into T004).
