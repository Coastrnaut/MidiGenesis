# /speckit-analyze MG-362 (2026-11-30)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| F1 | Inconsistency | MEDIUM | spec.md FR-010 vs FR-014 | FR-010 says out-of-scope findings are "dropped with an issue"; FR-014 says any issue quarantines the whole result; T005 treats an out-of-scope finding as an invalid fixture. | Make FR-010 quarantine (consistent with all-or-nothing). Applied after the report. |
| F2 | Style | LOW | spec.md FR-013..FR-015 | FR-014/FR-015 appear before FR-013. | Reorder. Applied. |

Coverage: FR-001 T008; FR-002 T011; FR-003..FR-005 T010; FR-006 T009,T010; FR-007,FR-008 T014; FR-009 T011; FR-010 T017; FR-011 T014,T016; FR-012 T017; FR-013 T006; FR-014 T012; FR-015 T010,T017; SC-001 T005; SC-002 T004,T012; SC-003 T013; SC-004 T016; SC-005 T006.

Constitution alignment: no issues (mg_core Qt/network-free, test-first red phase T007, mocks labelled, privacy of events).

Metrics: 15 requirements, 5 success criteria, 20 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.
