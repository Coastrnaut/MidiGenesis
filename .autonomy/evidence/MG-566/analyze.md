# MG-566 /speckit-analyze report (2026-12-01)

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| A1 | Assumption | LOW | Spec Assumptions | Only the local OpenAI-compatible adapter is driven (under "require consent"); the Claude adapter shares the gate but is not exercised here | Stated; MG-496 covers the Claude-like chain with mocks |
| U1 | Underspecification | LOW | FR-002 | Running request may end Cancelled or ConsentRequired depending on where the withdrawal lands | Both accepted, recorded |

Coverage: FR-001..FR-005 T004/T006; FR-006 T007; FR-007 T003. SC-001..003 covered.
Metrics: 7 FR, 3 SC, 9 tasks, coverage 100%, critical 0. Constitution: no conflict.
