# Analyze report: MG-1052 (run 2026-12-09, /speckit-analyze)

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | MEDIUM | FR-008, T004 vs MG-1051 | the new kinds make native_kit, tests_build and speed_readability need more evidence; the MG-1051 fixture must still reach `complete` | Accepted: the MG-1051 fixture binds every required kind read from the real checklist, so it covers the new kinds; T011 reruns governance.r8_release_candidate |
| U1 | Underspecification | LOW | FR-007 | "report rewritten each run" has no named case | Fixed in tasks: T006 self-test includes an out-file rewrite case |
| A1 | Ambiguity | LOW | FR-005 vs research R6 | several summary rows for one target (hosts, presets) | Accepted: plan R6 (largest median counts, every row listed) is the documented rule |
| C1 | Coverage | LOW | SC-005 | source unchanged needs an end-to-end check | Covered: T008 compares HEAD, refs and status before and after every run |

Coverage: FR-001 T007-T008; FR-002 T007; FR-003 T006; FR-004 T009; FR-005 T010; FR-006 T010; FR-007 T005-T010;
FR-008 T004, T007-T008; FR-009 T005-T010; FR-010 T011 (no docs step, no timing, predecessors untouched by file list).
SC-001 T008; SC-002 T009; SC-003 T010; SC-004 T005, T009, T010; SC-005 T008. 10/10 FR, 5/5 SC.

Constitution: no conflict. Metrics: 10 FR, 5 SC, 12 tasks, coverage 100%, 0 critical, 0 high, 1 medium (accepted with
evidence), 3 low (1 fixed, 2 accepted/covered).
