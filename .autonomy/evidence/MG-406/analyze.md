# MG-406 analysis (read-only, before implement)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| C1 | Coverage | LOW | tasks T009, spec FR-005 | After the flip, the startup smoke test (no flag) runs Studio 2.0; nothing starts the classic studio from the command line | Covered by the startup table and by FR-007 (classic windows in tests); optionally add a classic smoke run in T013 |
| U1 | Underspecification | LOW | spec FR-004 | Entry points enumerated in the plan (compose Claude/local, provider check, composer session, connection test) rather than in the spec | Acceptable: the spec requires "all"; tests enumerate |

Coverage: FR-001 T003/T005; FR-002 T003; FR-003 T002/T005/T006; FR-004 T003/T007; FR-005 T002/T009/T011;
FR-006 T003/T008; FR-007 T009; SC-001..SC-005 T002/T003/T013. 7/7 FRs and 5/5 SCs covered (100%); 13 tasks;
0 ambiguities, 0 duplicates, 0 critical. Constitution: II, III, V, VI pass.

Next: proceed to implement.
