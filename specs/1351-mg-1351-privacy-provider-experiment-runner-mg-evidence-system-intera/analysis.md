# Analysis: MG-1351 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| U1 | Underspecification | MEDIUM | spec Edge Cases, tasks T003 | An invalid time inside a wire log had no stated outcome (only command options did). | T003: a `utc` that does not parse is `evidence.outage.damaged`. |
| U2 | Underspecification | MEDIUM | spec FR-006, US3 | The pacing check's scope across runs was unstated; a run's first request follows the previous run's last answer. | Edge case added: each run's record is checked alone; cross-run pacing needs the split's lane pace line. T012 adds that case. |
| C1 | Coverage | LOW | spec SC-004 | Zero-connection claim needs a guard. | Already covered: `governance.r7_evidence_no_qt` in the targeted regex; no change. |

Coverage: FR-001..FR-004 → T005-T009; FR-005 → T010, T012; FR-006 → T011-T013; FR-007, FR-008 → T007, T010, T011, T014;
FR-009 → T003, T006, T011; FR-010 → T008, T012. SC-001..SC-004 → T008, T012, T014. Constitution: no conflict (Qt-free,
offline, no clock read, never pauses, switches or resends; a 429 never an outage). Critical issues: 0. Open: none.
Proposed split recorded in plan.md (rate-limit recording and pacing in the paid client and provider adapter).
