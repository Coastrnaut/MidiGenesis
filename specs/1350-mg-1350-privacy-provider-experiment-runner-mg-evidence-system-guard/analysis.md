# Analysis: MG-1350 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| U1 | Underspecification | MEDIUM | spec.md Edge Cases | "An uncertain request counts as dispatched and is compared" cannot happen before a cap point: the client stops after an unanswered dispatch. | Edge case reworded: such a run has no cap point and is refused `no_cap_point`; T012 adds that case. |
| C1 | Coverage | MEDIUM | spec SC-003, tasks | No task proves "no network, no program start". | `governance.r7_evidence_no_qt` (mg_evidence links no Qt or network library) added to the targeted regex and the plan's constitution check. |
| U2 | Underspecification | MEDIUM | tasks T011 | "Another command's checkpoint" had no observable rule. | T011: a settings line without the fullsong `windows` and `variant` fields is `unsupported`. |
| C2 | Coverage | LOW | plan Performance Goals | The 2 s goal had no task. | Goal restated as bounded by the test TIMEOUT; T008 adds a 1,000-dispatch case. |

Coverage: FR-001..FR-009 and SC-001..SC-003 each map to at least one task (FR-001..004 → T005-T009; FR-005, FR-008 →
T010-T012; FR-006, FR-007 → T007, T013; FR-009 → T008, T012). SC-004 is a reading outcome of the report (T007).
Constitution: no conflict (Qt-free, offline, no provider, mock labelled). Critical issues: 0. Remaining open: none.
