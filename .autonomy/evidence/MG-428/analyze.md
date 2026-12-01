# MG-428 speckit-analyze report (2026-12-01, read-only pass)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| U1 | Underspecification | MEDIUM | US1 "song transport only" vs bridge | The roll has no notion of which song the transport loaded | Bridge compares the transport owner (Song) and the snapshot `stale` flag; hosts invalidate the song owner on edits (MG-512 rule) |
| F1 | Inconsistency | LOW | US4 mentions snapping for Shift+double-click seek | Seek snapping not in FR-006 | Snap the seek tick with the roll's snap settings when snapping is on (implementation detail, test covers both) |
| C1 | Coverage | LOW | Edge "follow while dragging" | Covered only by core deferral | T002 gesture deferral + widget test drags while updating |
| A1 | Ambiguity | LOW | NFR-002 "measured" | No threshold | Report median/max per update in the verification log; no target claimed |

Coverage: FR-001 T002/T004/T005/T010; FR-002 T009/T010; FR-003 T002/T006/T007; FR-004 T002/T006/T007/T010; FR-005 T002/T004/T008/T010;
FR-006 T009/T010; FR-007 T010; FR-008 T002/T004/T007. SC-001 T002; SC-002 T002; SC-003 T010; SC-004 T010. NFR-001 T004/T006; NFR-002 T010/T011; NFR-003 T009.
Constitution: no conflicts (Qt-free core, MG-512 single transport, no writes).
Metrics: 11 FR/NFR, 11 tasks, 100% coverage, 0 critical, 0 high, 1 ambiguity, 0 duplications.
