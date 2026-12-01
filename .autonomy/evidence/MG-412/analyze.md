# MG-412 speckit-analyze report (2026-11-30, read-only pass)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| F1 | Consistency | MEDIUM | spec FR-002 vs contract | Contract also sets `context` for AllEditable candidates; spec only describes Inspect | Acceptable extension (same meaning); test it in T005 |
| C1 | Coverage | LOW | FR-008 | MG-411 fixture unchanged is a regression requirement | T012 covers |
| A1 | Ambiguity | LOW | US1 AS4 | "not editable" active layer vs locked track | FR-003 defines both |

Coverage: FR-001 T005/T006; FR-002 T005/T006; FR-003 T005; FR-004 T010/T011; FR-005 T010/T011; FR-006 T007/T008/T009;
FR-007 T010; FR-008 T012/T013; NFR-001 T013; NFR-002 T007. SC-001 T005; SC-002 T010; SC-003 T007/T009.
Metrics: 10 requirements, 13 tasks, 100% coverage, 0 critical, 0 high. Constitution: no conflicts.
