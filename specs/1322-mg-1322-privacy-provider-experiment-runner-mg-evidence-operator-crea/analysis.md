# Analysis: MG-1322 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | HIGH | spec FR-001 vs FR-002/FR-008 | FR-001 forbade starting a cell after any finish line, but a resume writes a finish line (failed, interrupted) for the cell it then reruns. | FR-001 now excludes the interrupted record written by a resume. |
| U1 | Underspecification | MEDIUM | tasks T009 (C7 case) | The zero-budget planted case was unworkable: kit plan refuses a non-zero no-send budget and a hand edit breaks plan_sha256. | T009 now expects exit 3 malformed for the edited plan; C7 kept as a defence and reported in every report. |
| C1 | Coverage | MEDIUM | spec Edge Cases "interrupted twice" | No task exercised it. | Added to T006 (pause again during the rerun; no third run; check fails C1). |
| A1 | Ambiguity | LOW | tasks T012 "contract reader docs" | Loose wording. | Left: T012 names the run.h header comment and the command summaries. |

Coverage: FR-001 T004, T005; FR-002 T004, T006; FR-003 T003, T006; FR-004 T004, T006; FR-005 T007, T008, T009;
FR-006 T009, T010; FR-007 T008, T010; FR-008 T004; FR-009 T008, T009. SC-001 T005; SC-002 T005; SC-003 T009, T010;
SC-004 T006, T013.
Metrics: 9 FR, 4 SC, 13 tasks, 100% coverage, 0 critical, 1 high (fixed), 2 medium (fixed), 1 low.
Constitution: no conflict (no resend in sending modes, Qt-free, mock-only tests).
