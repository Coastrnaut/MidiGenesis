# Analysis: MG-2440

| ID | Category | Severity | Location | Summary | Remediation (applied) |
|----|----------|----------|----------|---------|-----------------------|
| U1 | Inconsistency | MEDIUM | spec.md Edge Cases | The base is a version (snapshot), not a token, so `ws.bridge.token` cannot occur | Edge case reworded to a foreign base, `ws.reapply.base` |
| C1 | Coverage | MEDIUM | spec.md Edge Cases, tasks T005 | "Head moves again during reapply" and the plan-detach edge had no task | Both added to T005 |
| A1 | Consistency | LOW | FR-003 vs contract | Fixed at the checklist review (preview carries the clash list) | none further |

Coverage: FR-001 T002/T003; FR-002 T004/T005; FR-003 T004/T005; FR-004 T005; FR-005 T009; FR-006 T007; FR-007 T006/T007;
FR-008 T001/T009; SC-001 T005; SC-002 T007; SC-003 T006/T007; SC-004 T009. 12/12 covered, 0 critical, 0 duplicates.
Constitution: Qt-free core, single workspace writer, locks and stale refusal kept: no conflict.
