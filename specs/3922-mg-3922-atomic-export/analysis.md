# Analysis: An interrupted export never leaves half a file (MG-3922), 2026-12-22

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| C1 | Coverage | LOW | spec Edge Cases, tasks T002 | The "no existing target" edge case has no task step. | Add one Write-fault export into an empty folder to T002: no file and no leftovers. |
| U1 | Underspecification | LOW | tasks T004 | The part clip move has no new test. | It is covered by the existing `backlog.mg3482` tests (same bytes), which T005 runs. |

**Coverage**: FR-001 T002; FR-002 T002; FR-003 T002; FR-004 T002; FR-005 T001, T004; FR-006 T005. SC-001..003 T002. 6/6 FR and 3/3 SC
covered (100%).
**Constitution**: Qt-free, offline, planted fault, part clip bytes unchanged. No issue.
**Metrics**: 6 requirements, 3 success criteria, 5 tasks, 0 ambiguities, 0 duplications, 0 critical.
**Next**: implement (C1 folded into T002).
