# Analysis: MG-1082 (spec.md, plan.md, tasks.md)

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | MEDIUM | spec SC-002 vs FR-004, tasks T009 | SC-002 counts "6 planted census defects"; FR-004 (after the checklist fix) has 7 census kinds (unknown, stale, unclassified, pending-without-successor, unapproved-exception, empty-reason, duplicate) and T009 plants 7. | Fixed in spec: SC-002 says 7 (no FR/SC id change). |
| C1 | Coverage | MEDIUM | SC-006 | The 5 s runtime bound has no task. | Fixed in tasks: T013 records the measured run time of `governance.r8_python_census`. |
| U1 | Underspecification | LOW | data-model retention cross-check | Region rows of thin_wrappers_retained.txt (evidence.py kept region) are not whole-file residuals; untagged region rows are out of the cross-check. | Fixed in tasks: T010/T011 tag and check whole-file rows only (empty region), as the data model says. |
| D1 | Dependency | LOW | MG-1015 | The crosswalk is a declared dependency but no task reads it. | By design: the census classes entry analyses by consumer; MG-1085 uses the crosswalk for retirements. Noted. |

Coverage: FR-001 T004/T005, FR-002 T004/T006, FR-003 T008, FR-004 T002/T007/T009, FR-005 T007, FR-006 T010/T011, FR-007
T012, FR-008 T006/T009/T011, FR-009 T005/T008 (no deletion task), FR-010 T013, FR-011 T002/T003; SC-001..006 T008/T009/
T005/T012/T013. 100%.
Constitution: no conflict (C++/CMake check, Qt-free, offline; the Paper v1 run is a one-off read-only `python -I` run,
not a build/test step).
Metrics: 11 FR, 6 SC, 13 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.
