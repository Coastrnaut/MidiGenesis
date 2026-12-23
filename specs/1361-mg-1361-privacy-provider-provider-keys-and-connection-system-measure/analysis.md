# Analysis: MG-1361 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| I1 | Inconsistency | HIGH | spec US3 scenario 3 vs FR-006 | scenario said the request is sent without a schema; FR-006 (plan step) says it is refused before sending | scenario 3 rewritten to match FR-006 |
| U1 | Underspecification | MEDIUM | tasks T007, contract | test-only `--sample-period-ms` option not in the contract | added to contracts/measure.md |
| A1 | Assumption | LOW | SC-001 | 20/20 depends on machine load | T006 marks the test RUN_SERIAL; the reported `max_gap_ms` makes a coarse run `observer_too_coarse`, never a silent miss |

Coverage: FR-001 T003/T005/T006; FR-002 T004/T007; FR-003 T008/T009/T010; FR-004 T009/T010 (B2); FR-005 T012/T014 (C1)/T015;
FR-006 T012/T015; FR-007 T012/T014 (C2); FR-008 T013/T014 (C4); FR-009 all tests. SC-001 T006; SC-002 T010; SC-003 T011;
SC-004 T014/T016; SC-005 T014.

Constitution: consent before first call (C1), no spend (C2), no resend (C3), Qt-free core (B in mg_core), GUI split
(T015-T016 as MG-1361b-gui). Contract change of passed MG-657 ("never probed") noted for the lead.
Requirements 9, tasks 18, coverage 100%, critical 0.
